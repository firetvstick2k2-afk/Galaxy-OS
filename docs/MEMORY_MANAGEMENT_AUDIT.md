# Memory Management Audit – Phase 1

**Repository:** `firetvstick2k2-afk/Mini_OS`  
**Branch:** `dev/first-build-preparation`  
**Audit date:** 2026-12-21  
**Scope:** RAM, PSRAM, heap, stack, dynamic allocations, task/queue lifetimes and memory instrumentation.  
**Explicitly out of scope:** Partition tables, DualBoot layout/manager, flash offsets, bootloader and recovery. No changes to these areas. The existing `FlashSize=8M` build setting remains as-is.

## Executive summary

The static source audit identifies a few concrete memory-management risks. The most significant is WeatherService's peak heap usage: multiple HTTP response strings and ArduinoJson documents are declared in one function scope and can remain allocated together until `fetchWeather()` returns. The FTX decoder and its service also hold significant long-lived resources: PSRAM DSP buffers, a 160-entry audio queue, two mutexes and a persistent worker task. AudioCaptureService retains its sampler task even when it has no subscribers. News and Weather each use persistent worker tasks with relatively large requested stack depths.

The existing MemoryManager provides useful heap snapshots and allocation tracking, but its tracked-allocation view is not a complete view of system memory. The FTX DSP library allocates directly through `heap_caps_malloc/calloc`; Arduino `String`, ArduinoJson, TLS/HTTP and FreeRTOS queue/task allocations also bypass the wrapper. Stack high-water reporting currently measures the calling task (the main loop during periodic updates), not all worker tasks.

No firmware source code was changed as part of this audit. No build, GitHub Actions run or flash was started.

## 1. MemoryManager instrumentation

Source: `src/system/MemoryManager.h/.cpp`.

- [x] Captures total/free/largest/minimum-free blocks for PSRAM and internal SRAM.
- [x] Reports fragmentation estimate from free bytes vs largest free block.
- [x] Tracks allocations made through `MemoryManager::allocate/deallocate`, grouped by module and memory region.
- [x] Tracks peaks, live allocations, failures, 64 allocation records and 12 module slots.
- [x] Emits boot, stage and periodic (15-second) snapshots.
- [ ] Add coverage for allocations that bypass the wrapper (FTX monitor, ArduinoJson, String, TLS/HTTP, FreeRTOS objects) or explicitly label tracker totals as partial.
- [ ] Add per-worker stack high-water snapshots; current periodic `uxTaskGetStackHighWaterMark(nullptr)` only measures the calling task.
- [ ] Add task/queue inventory and stack-watermark logging at meaningful high-water points, not only at worker start.
- [ ] Review tracker overflow semantics and whether all callers are guaranteed to pass only wrapper-owned pointers to `deallocate()`.

### Important coverage finding

The logo client uses the wrapper for its retained logo buffer. The FTX monitor uses direct `heap_caps_malloc/calloc` in `ft8_lib/common/monitor.c`; Weather/News use Arduino-managed strings/documents and HTTP/TLS allocations; FreeRTOS task stacks, queues and mutexes are also allocated outside this tracker. Therefore `[MEM][TRACKED]` must not be interpreted as total dynamic RAM/PSRAM consumption.

## 2. Task, queue and persistent-resource inventory

| Component | Requested stack depth | Other long-lived resources | Lifecycle observed |
|---|---:|---|---|
| AudioCaptureService | 4096 | Sampler's local sample block and subscriber snapshots | Created once; infinite task. With no subscribers it delays 25 ms but remains allocated. No stop/delete API. |
| FtxDecoderService | 8192 | Queue depth 160 of `AudioChunk`, engine mutex, result mutex, decoder object | Worker waits forever on queue. `exit()` unsubscribes, resets queue and ends DSP buffers, but does not delete worker, queue or mutexes. |
| WeatherService | 12288 | HTTP/TLS state, response Strings, ArduinoJson documents | Persistent worker; created only when a valid postal code is configured; infinite loop. |
| NewsService | 8192 | HTTP/TLS state, feed snapshots and parser Strings | Persistent worker; global worker state; infinite loop. |
| StationLogoClient lookup | 8192 | Temporary `LookupJob`, response String, retained PSRAM/internal logo copy | Short-lived task self-deletes after lookup; job is deleted at task entry. |
| CwDecoderService | none | Decoder object and mutex | No dedicated worker; mutex is retained after initialization; samples arrive through shared AudioCapture task. |
| FmAudioFftService | none | Fixed sample ring, waterfall and smoothing arrays in global object | No dedicated worker; fixed buffers remain reserved in the global service object. |

Requested stack depths are copied from the application source. Their exact interpretation and actual committed/unused stack must be confirmed against the pinned Arduino-ESP32/FreeRTOS core and runtime high-water marks; source constants alone do not prove actual stack use.

## 3. High-priority findings

### MEM-01 – WeatherService retains several large response buffers/documents in one function scope

Source: `src/weather/WeatherService.cpp`, especially `fetchWeather()`.

The function declares, in sequence, `localityBody`, `localityDoc`, `geoBody`, `geo`, `currentBody`, `currentDoc`, `forecastBody`, `forecastFilter` and `forecast`. The response body limit is 65,536 bytes. Since these variables share the function scope, earlier response Strings and JSON documents may remain allocated while later requests and deserialization run. The forecast response is particularly large because it contains hourly records.

**Risk:** avoidable peak heap pressure and fragmentation during a weather refresh, potentially competing with display, radio, TLS and other services.

**Recommended correction (not yet implemented):** use narrow scopes for each request/parse phase; extract only the required fields into the fixed-size `Snapshot`; destroy each response String and JSON document before starting the next request. Keep the existing response-size guard and JSON filtering. Measure heap/largest-block before and after each phase.

### MEM-02 – FTX DSP allocations are invisible to MemoryManager's allocation tracker

Source: `src/digital/ftx/ft8_lib/common/monitor.c`, `FtxDecoder.cpp`.

The FTX monitor explicitly places its window, last-frame, time/frequency buffers, FFT work area and waterfall in PSRAM using `heap_caps_malloc/calloc(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)`. The wrapper does not see these allocations. `FtxDecoder::begin()` checks required pointers and calls `monitor_free()` on partial initialization failure; `end()` releases the monitor buffers.

**Risk:** tracked module totals under-report FTX PSRAM use. Actual PSRAM pressure cannot be attributed from `[MEM][TRACKED]` alone.

**Recommended correction (not yet implemented):** add explicit FTX allocation-size accounting or route the library allocations through a tracked allocator with matching PSRAM capabilities. Keep the current PSRAM-only policy; do not silently fall back to internal RAM.

### MEM-03 – FTX queue and worker remain allocated after decoder exit

Source: `src/digital/ftx/FtxDecoderService.cpp/.h`.

The service creates a 160-entry queue of `AudioChunk`, two mutexes and an 8192-depth worker task. `exit()` stops active processing, unsubscribes and resets the queue, and frees decoder DSP buffers, but it does not delete the task, queue or mutexes. The worker remains blocked on `xQueueReceive(..., portMAX_DELAY)`.

**Risk:** persistent internal-heap and task-stack reservation while FTX is inactive. This may be intentional to make subsequent entry fast, but it must be measured and explicitly accepted.

**Recommended correction (not yet implemented):** decide whether FTX is intentionally a resident service or should fully release queue/task/mutex resources after an inactivity timeout. If retained, document the permanent RAM cost and log queue/stack watermarks. Avoid task deletion while callbacks or queue operations can still be in flight.

### MEM-04 – AudioCapture sampler task remains resident with no subscribers

Source: `src/audio/AudioCaptureService.cpp/.h`.

The sampler is created once with a 4096-depth stack and loops indefinitely. When no subscribers exist it resets its local sampling state and delays 25 ms; the task and stack remain allocated.

**Risk:** fixed internal-heap reservation even when no audio decoder/FFT feature is active.

**Recommended correction (not yet implemented):** measure the actual idle/active stack watermark and decide whether the permanent shared sampler is an intentional trade-off. If dynamic stop/restart is desired, design a synchronized shutdown protocol first; do not simply delete the task while a consumer callback may be executing.

### MEM-05 – Task stack high-water visibility is incomplete

The periodic MemoryManager report calls `uxTaskGetStackHighWaterMark(nullptr)` from the caller (the main loop). Weather and News log their own task watermark at worker start, but this does not capture their minimum remaining stack after parsing/TLS/decode work. AudioCapture, FTX and logo lookup have no corresponding per-task watermark report.

**Risk:** stack overflow risk cannot be assessed from the current periodic line, and startup-only measurements may miss peak stack use.

**Recommended correction (not yet implemented):** record each task's own watermark from inside its task context at start and after worst-case work; include task name, minimum-ever-free stack and timestamp in diagnostics.

### MEM-06 – News feed response handling is comparatively bounded

Source: `src/news/NewsService.cpp`.

News uses a stream parser rather than buffering the full RSS XML response. It caps content length at 98,304 bytes, stores title text in a reserved/bounded String, and limits published headlines to 12 with 192 bytes per title. The worker itself and TLS/HTTP allocations remain persistent/indirect and are not represented in wrapper totals.

**Assessment:** better bounded response handling than Weather's current full-body JSON approach. Keep the streaming design; focus instrumentation on TLS/worker stack and temporary String churn.

### MEM-07 – Station-logo RAM retention and lookup peak

Source: `src/logo/StationLogoClient.cpp/.h`.

A logo copy is allocated in PSRAM first, then internal RAM as fallback. The old retained image is freed when the new image is installed. A temporary response `String` and the copied image coexist during storage, so peak use can briefly approach both sizes. Lookup tasks are short-lived and self-delete; the retained logo buffer and mutex persist.

**Assessment:** lifecycle is broadly bounded by the maximum logo size and one retained image, but the temporary response/copy overlap should be included in peak measurements. Logo allocation is currently the visible use of the MemoryManager wrapper.

## 4. Lower-risk fixed buffers

- `FmAudioFftService` uses fixed arrays for its 512-sample ring, 64×64 waterfall and smoothed bins. They are part of the global service object rather than transient heap allocations.
- `FtxDecoder` stores its 640-sample frame and up to eight decoded messages in its object; the larger monitor/DSP buffers are separate PSRAM allocations.
- `NewsService::Snapshot` and Weather's published `Snapshot` are fixed-size value objects.
- `BootDiagnostics::printf` uses a fixed 512-byte local formatting buffer and a mutex-protected log file.

## 5. Recommended implementation order (no code changes made yet)

- [ ] MEM-01: reduce WeatherService peak heap by shortening response/JSON object lifetimes.
- [ ] MEM-02: expose FTX monitor PSRAM allocation totals to diagnostics.
- [ ] MEM-05: add per-task stack high-water instrumentation for AudioCapture, FTX, Weather, News and logo lookup.
- [ ] MEM-03: decide/document FTX resident-vs-release lifecycle and implement only after safe shutdown ordering is designed.
- [ ] MEM-04: decide/document AudioCapture resident-vs-release lifecycle and implement only after safe shutdown ordering is designed.
- [ ] MEM-06/07: measure News TLS/parser and logo temporary-copy peaks; optimize only if measurements show pressure.
- [ ] Run no build or GitHub Actions from this workflow. User performs manual build/runtime tests and shares logs for verification.

## 6. Verification status

- [x] Static source review completed for MemoryManager, AudioCapture, FTX service/monitor, Weather, News, StationLogo, CW and FM FFT services.
- [x] Major task/queue/PSRAM allocation paths recorded.
- [x] Partition/DualBoot configuration explicitly excluded and left unchanged.
- [ ] Runtime free-heap/largest-block/minimum-free measurements not available in this static audit.
- [ ] Per-task stack high-water values require device runtime logs.
- [ ] No firmware changes, build, Actions run or flash performed.
