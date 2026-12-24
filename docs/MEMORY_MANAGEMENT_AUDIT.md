# Memory Management Audit – Phase 1

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Audit date:** 2026-12-21  
**Scope:** RAM, PSRAM, heap, stack, dynamic allocations, task/queue lifetimes and memory instrumentation.  
**Explicitly out of scope:** Partition tables, DualBoot layout/manager, flash offsets, bootloader and recovery. No changes to these areas. The existing `FlashSize=8M` build setting remains as-is.

## Executive summary

The static source audit identified several concrete memory-management risks. The first implementation step, MEM-01, narrowed WeatherService's HTTP/JSON object lifetimes into separate request/parse scopes. Each response body is released after deserialization, and the full forecast response is released before daily aggregation. Runtime heap impact remains to be measured on-device. Subsequent lifecycle work now gives AudioCapture, FTX, News and Weather cooperative worker shutdown paths. The current source-level inventory and framework-task boundaries are recorded in `docs/BACKGROUND_TASK_AUDIT.md`; actual heap and stack effects still require device measurements.

The existing MemoryManager provides useful heap snapshots and allocation tracking, but its tracked-allocation view is not a complete view of system memory. The FTX DSP library allocates directly through `heap_caps_malloc/calloc`; Arduino `String`, ArduinoJson, TLS/HTTP and FreeRTOS queue/task allocations also bypass the wrapper. Stack high-water reporting currently measures the calling task (the main loop during periodic updates), not all worker tasks.

MEM-01 source changes are committed and documented below. No build, GitHub Actions run or flash was started; runtime behavior and heap improvement are not yet verified.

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
| AudioCaptureService | 4096 | Sampler's local sample block and subscriber snapshots | Created on first subscriber; after the last subscriber leaves, waits 25 ms, rechecks under the lifecycle mutex and self-deletes. New subscribers can safely start a fresh task. |
| FtxDecoderService | 16384 | Queue depth 160 of `AudioChunk`, engine/result mutexes, worker-completion semaphore, decoder object and DSP buffers | Cooperative stop request wakes worker; `exit()` waits for worker completion before releasing task, queue, mutexes and semaphore. |
| WeatherService | 12288 | HTTP/TLS state, response Strings, ArduinoJson documents | Cooperative stop after active network work returns; task self-deletes and is restarted when data services resume. |
| NewsService | 8192 | HTTP/TLS state, feed snapshots and parser Strings | Cooperative stop before the next refresh/between feed fetches; task self-deletes and is restarted when data services resume. |
| StationLogoClient lookup | 8192 | On-demand mutex, temporary `LookupJob`, response String, retained PSRAM/internal logo copy | Mutex is created only when the logo layout is activated. One-shot lookup task starts only when needed and self-deletes after completion; retained image is released when the layout becomes inactive. |
| CwDecoderService | none | Decoder object and mutex | No dedicated worker; mutex is retained after initialization; samples arrive through shared AudioCapture task. |
| FmAudioFftService | none | Fixed sample ring, waterfall and smoothing arrays in global object | No dedicated worker; fixed buffers remain reserved in the global service object. |

Requested stack depths are copied from the application source. Their exact interpretation and actual committed/unused stack must be confirmed against the pinned Arduino-ESP32/FreeRTOS core and runtime high-water marks; source constants alone do not prove actual stack use.

## 3. High-priority findings

### MEM-01 – WeatherService response/JSON lifetimes narrowed

Source: firmware/ats-mini-os/src/weather/WeatherService.cpp, fetchWeather().

**Implemented on branch dev/first-build-preparation:**
- [x] Locality lookup body/document live only in the postcode-resolution scope; only the normalized place name survives.
- [x] Geocoding body/document live only in the geocoding scope; only latitude/longitude survive.
- [x] Current-weather body/document are released before the forecast request starts; required values are copied into the fixed-size Snapshot.
- [x] Forecast filter document is destroyed after deserialization; the full response String is released before daily aggregation.
- [x] Existing HTTP response-size guard, JSON field filter, provider URLs, parsing rules, forecast aggregation and published Snapshot contract are preserved.
- [x] Added stage memory diagnostics for free heap, largest allocatable block and minimum free heap around each request/parse phase.

**Expected effect:** reduce overlapping large allocations and avoid carrying completed response bodies/documents into later HTTP/TLS phases. This is a source-level lifetime improvement, not yet a measured runtime result.

**Remaining verification:** user-run compile and device test; compare [WEATHER][MEM] stage values before/after each phase and confirm weather values/forecast remain unchanged. No build or Actions run was started here.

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

A logo copy is allocated in PSRAM first, then internal RAM as fallback. The old retained image is freed when the new image is installed. A temporary response `String` and the copied image coexist during storage, so peak use can briefly approach both sizes. Lookup tasks are short-lived and self-delete. The logo mutex is now created on demand when the logo layout becomes active; the retained image is released when that layout becomes inactive.

**Assessment:** lifecycle is broadly bounded by the maximum logo size and one retained image, but the temporary response/copy overlap should be included in peak measurements. Logo allocation is currently the visible use of the MemoryManager wrapper.

## 4. Lower-risk fixed buffers

- `FmAudioFftService` uses fixed arrays for its 512-sample ring, 64×64 waterfall and smoothed bins. They are part of the global service object rather than transient heap allocations.
- `FtxDecoder` stores its 640-sample frame and up to eight decoded messages in its object; the larger monitor/DSP buffers are separate PSRAM allocations.
- `NewsService::Snapshot` and Weather's published `Snapshot` are fixed-size value objects.
- `BootDiagnostics::printf` uses a fixed 512-byte local formatting buffer and a mutex-protected log file.

## 5. Aktuelle Reihenfolge und Abgrenzung

- [x] MEM-01: WeatherService-Response-/JSON-Lebensdauer eingegrenzt und Phasen-Heapdiagnostik ergänzt; Runtime-Verifikation steht aus.
- [x] MEM-03: FTX-Worker/Queue/Mutex-Lifecycle besitzt bereits kooperativen Stop und Completion-gesteuerte Freigabe. **Für die aktuelle Optimierungsphase eingefroren; keine weiteren Änderungen.**
- [x] MEM-04: AudioCapture-Sampler beendet sich nach dem letzten Subscriber selbst und synchronisiert den Lifecycle über einen Mutex. **Für die aktuelle Optimierungsphase eingefroren; keine weiteren Änderungen.**
- [ ] MEM-02: FTX-DSP-/PSRAM-Instrumentierung ist Decoder-intern und daher ausdrücklich zurückgestellt; keine Änderung im aktuellen Nicht-Decoder-Scope.
- [ ] MEM-05: Stack-HWM nur für Nicht-Decoder-Tasks (z. B. Weather, News, StationLogo und weitere Systemdienste) ergänzen. AudioCapture-/FTX-Task-Instrumentierung bleibt zurückgestellt.
- [ ] MEM-06/07: News-TLS/Parser- und Logo-Temporärkopie-Spitzen messen; nur bei nachgewiesenem Druck optimieren.
- [ ] Nicht-Decoder-Module, globale Ressourcen, Bibliotheks-/Framework-Tasks und Boot-/Suspend-/Resume-Lifecycle vervollständigen.
- [ ] Nutzer führt spätere Hardwaretests durch und stellt Messlogs zur Auswertung bereit; keine ungeprüften Stabilitätsbehauptungen.

## 6. Verification status

- [x] Static source review completed for MemoryManager, AudioCapture, FTX service/monitor, Weather, News, StationLogo, CW and FM FFT services.
- [x] Major task/queue/PSRAM allocation paths recorded.
- [x] Partition/DualBoot configuration explicitly excluded and left unchanged.
- [ ] Runtime free-heap/largest-block/minimum-free measurements not available in this static audit.
- [ ] Per-task stack high-water values require device runtime logs.
- [x] MEM-01 source change committed; no build, Actions run or flash performed.
- [ ] Runtime heap/functional verification for MEM-01 pending.


## ATS Mini Dev 1:1 Port – Decoder-/AudioCapture-Abgrenzung

- [x] Nutzerentscheidung aufgenommen: Decoder-Worker und AudioCapture bleiben aus der aktuellen allgemeinen Speicheroptimierung heraus.
- [x] Vorhandene ATS-Lifecycle-Übernahmen für FTX und AudioCapture werden nicht erneut verändert.
- [ ] Späterer Quellvergleich mit ATS Mini Dev dient ausschließlich der Bestätigung und Dokumentation der Integrationskonformität.
- [ ] Keine Änderung an FTX-PSRAM-Allokation, Worker-/Queue-/Mutex-Lifecycle oder AudioCapture-Task ohne gesonderte Nutzerfreigabe.
- [ ] Decoderbezogene Stack-Messung/Instrumentierung erst im späteren Decoder-Integrationsabschnitt prüfen, nicht in der aktuellen Nicht-Decoder-Optimierung.

**Status:** Decoder-/AudioCapture-Bereich eingefroren. Aktuelle Arbeit betrifft ausschließlich die Nicht-Decoder-Dienste und das allgemeine System.


## FT8-Port – Memory-Integration nach Codeabgleich (2026-12-21)

- [x] Original-Monitor-PSRAM-Allokationen über `FtxMemoryBridge` an `MemoryManager::allocate/deallocate` angebunden; Capability bleibt PSRAM-only.
- [x] Experimental-Monitor-Allokationen (inkl. IRAM/32-bit/default capability selection) über dieselbe Bridge angebunden; ursprüngliche Capability-Auswahl bleibt erhalten.
- [x] FTX-Offline-Sync-Puffer an MemoryManager-Tracking angebunden.
- [x] ATS-FTX-Service mit Mini_OS-Diagnoseadapter verbunden; Worker-Stack aus ATS (16 KiB) übernommen.
- [ ] Verifizieren, dass alle Monitor-Pointer ausschließlich über Bridge alloziert und freigegeben werden; statische Prüfung nach Portabschluss wiederholen.
- [ ] Stack-High-Water-Mark, Queue-Spitzenlast, PSRAM-Belegung und largest-free-block unter beiden Engines auf Hardware messen.
- [ ] Sicherstellen, dass UI-Snapshot-/Waterfall-Kopien keinen unnötigen internen-RAM-Spitzenbedarf erzeugen (siehe `docs/FT8_UI_INTEGRATION.md`).

**Hinweis:** Die Bridge ist eine Buchhaltungs-/Diagnoseanbindung und ändert nicht die PSRAM-/IRAM-Capability-Policy. Reale Memory-Balance ist erst nach Gerätelauf und Messlogs bestätigt.


## Amberwave Waterfall – Performance-Schutz (Nutzeranforderung, 2026-12-21)

- [x] Nutzer bestätigt, dass der ATS-Mini-Dev-Wasserfall außergewöhnlich flüssig und schnell läuft.
- [x] Waterfall-Zeichenfunktion im Mini_OS statisch mit ATS verglichen: nach Normalisierung ausschließlich des Canvas-Parameters exakt identisch (Pixel-Schleifen, Farbkurve, Zeilen-/Bin-Mapping, Reihenfolge und Highlight-Pixel).
- [x] Rendering-Snapshot als langlebiges Objekt außerhalb des UI-Task-Stacks; `FtxDecodedMessage`-Zwischenpuffer statisch.
- [ ] Keine Heap-Allokation, Speicherdiagnostik, zusätzliche Kopie oder Rechenarbeit im Waterfall-Pixelpfad.
- [ ] Bildwiederholrate/Framezeit auf Hardware messen; Speicheroptimierungen nur außerhalb des zeitkritischen Rendering-Pfads.

**Verbindliche Regel:** Keine Verringerung der FFT-/Waterfall-Auflösung, keine Änderung der Pixel-Schleifen, Farbkurve, Datenrate, Update-Frequenz oder zusätzlicher Bildfilter. Bei messbarer Verlangsamung wird die betreffende Änderung zurückgenommen. Der ATS-Laufzeitpfad ist Referenz.

## Korrektur – FTX- und AudioCapture-Worker nach ATS-Lifecycle-Port (2026-12-21)

Die Abschnitte MEM-03/MEM-04 oben beschreiben den früheren Mini_OS-Altstand. Nach dem ATS-Port gelten folgende Quellbefunde:

- [x] AudioCapture-Sampler: Subscriber-Lifecycle mit Mutex; Task beendet sich selbst nach bestätigtem Null-Subscriber-Zustand und kann durch neuen Subscriber neu gestartet werden.
- [x] FTX-Worker: kooperativer Stop-Request, Queue-Wakeup und Completion-Semaphore; Queue/Mutexes/Semaphore werden erst nach Workerende freigegeben.
- [x] Fehlgeschlagene FTX-Teilstarts rufen jetzt exit() auf und geben die angelegten Ressourcen nach Worker-Completion frei.
- [ ] MEM-03/MEM-04 Laufzeitbilanz (Heap/PSRAM, Taskzahl, Stack-HWM) nach Start/Stop bleibt offen; Quellcode allein belegt keine tatsächlichen Laufzeitwerte.
- [ ] FTX-Worker- und AudioCapture-Stack-HWM unter realer Decoderlast erfassen (zurückgestellt bis zur späteren Decoder-Integrationsprüfung; nicht Teil der aktuellen Optimierungsphase).
- [x] News-/Weather-Worker beim WLAN-Suspend kooperativ stoppen und ihre Task-Stacks nach Rückkehr aus Netzwerkaufrufen freigeben; Framework-/lwIP-Tasks bleiben davon unberührt.

**Abgrenzung:** Die alten MEM-03/MEM-04 Risikoformulierungen sind als historische Vor-Port-Analyse zu lesen, nicht als Beschreibung des aktuellen ATS-portierten Quellstands.

## News-/Weather-Taskstack – WLAN-Suspend und Wiederanlauf (2026-12-21)

- [x] Statische Analyse: News reserviert 8.192 Byte Taskstack, Weather 12.288 Byte; beide Tasks blieben zuvor beim WLAN-Suspend resident.
- [x] Kooperative Stop-Anforderung ergänzt; keine Task wird während DNS-/HTTPS-/Parsingcode gewaltsam gelöscht.
- [x] Nach Rückkehr aus dem aktuellen Netzwerkvorgang beendet jeder Worker sich selbst und gibt seinen Taskstack frei.
- [x] WifiClient stoppt die Worker bei WLAN-Suspend, fehlender Verbindung und Modi ohne Datendienst (OFF/AP_ONLY/SYNC_ONLY).
- [x] Bei wiederhergestellter Verbindung startet WifiClient die benötigten Worker erneut; Running-Status verhindert parallele Doppelstarts.
- [x] Letzter Wetter-Snapshot und News-Cache bleiben erhalten; Wetter-Snapshot wird beim Stop als stale markiert.
- [ ] Heap-/Tasklistenmessung vor/nach Start, Stop und Resume auf Hardware.
- [ ] DNS-/HTTPS-Abbruchlatenz und wiederholte Suspend-/Resume-Races unter realer Netzlast messen.

**Wichtig:** Quellcodeänderung implementiert, aber noch nicht gebaut oder auf Hardware verifiziert. Der frei werdende Speicher ist der jeweilige Taskstack; Framework-/lwIP-/Eventloop-Tasks bleiben davon unberührt.


## Aktuelle Hintergrund-Task-Prüfung – ESP-IDF/Arduino-Abgrenzung (2026-12-21)

- [x] Alle aktuellen Anwendungspfade mit FreeRTOS-Task-Erzeugung in den Firmware-Quellen statisch geprüft.
- [x] AudioCapture, FTX, News und Weather gegen die inzwischen implementierten kooperativen Stop-/Freigabepfade abgeglichen.
- [x] StationLogo als kurzlebigen Einmal-Task identifiziert; kein dauerhaft residenter Logo-Worker.
- [x] WebServer, TCP-Remote, mDNS, SNTP und WLAN-Scan als Arduino-/ESP-IDF-Komponenten bzw. synchron aus dem Hauptloop bediente Dienste abgegrenzt.
- [ ] Laufzeit-Taskliste, Heap/PSRAM und Stack-High-Water-Marks am Gerät messen; statische Stack-Konstanten sind keine Messwerte.
- [ ] Logo-Lookup-Stack-HWM und maximale Laufzeit bei lokalem Treffer, WLAN-Ausfall und Remote-Treffer erfassen.
- [ ] Tatsächliche Tasknamen/Stacks der eingesetzten Arduino-ESP32-/ESP-IDF-Version anhand eines Geräte-Task-Snapshots bestätigen.

**Ergebnis:** Aus dieser Bestandsaufnahme ergibt sich derzeit kein sicher begründeter Grund, Framework-/lwIP-/Eventloop-/Wi-Fi-/SNTP-Tasks manuell zu beenden. Keine Änderung an diesen Systemdiensten vorgenommen. Sie werden ausschließlich über die vorgesehenen Arduino-/ESP-IDF-APIs bzw. den vorhandenen WLAN-Lifecycle gesteuert.

**Verweis:** Vollständige Komponentenabgrenzung und Begründung siehe `docs/BACKGROUND_TASK_AUDIT.md`. Keine Builds, GitHub Actions, Flashvorgänge oder Hardwaretests gestartet.


## MEM-08 – StationLogo RAM an Layoutbedarf koppeln (Vergleich 2026-12-21)

**Quellvergleich:** `firetvstick2k2-afk/Mini_OS` Branch `dev/first-build-preparation` gegen `firetvstick2k2-afk/ats-mini-dev` Branch `development`.

- Beide `StationLogoClient`-Implementierungen halten genau einen zuletzt geladenen Logo-Block dauerhaft im RAM (PSRAM bevorzugt, interner RAM als Fallback).
- Beide geben den bisherigen Block beim erfolgreichen Ersetzen durch ein neues Logo frei.
- In den verglichenen Dateien existiert kein expliziter `clear/release`-Pfad für einen Layoutwechsel.
- Mini_OS verwendet für die retained Logo-Kopie `MemoryManager::allocate/deallocate`; ATS verwendet direkte `heap_caps_malloc/heap_caps_free`. Die Mini_OS-Anbindung ist für die vorhandene Speicherbilanzierung vorzuziehen.
- Mini_OS `DisplayDriver::setFmLayout()` setzt aktuell nur die Layout-ID und invalidiert das Redraw-Generation-Flag. Im Renderer wird das Logo nur bei `fmLayout_ == 0` und FM-Modulation gelockt/angezeigt.
- Der Lookup ist ein kurzlebiger Task ohne gespeichertes Task-Handle/Completion-Steuerung durch den Layoutwechsel. Ein bloßes Freigeben des aktuellen Puffers reicht deshalb nicht: Ein bereits laufender Lookup könnte anschließend erneut einen Logo-Block installieren.

**Zielverhalten nach Nutzerentscheidung:**
- Logo-RAM bleibt belegt, solange das DAB-/FM-Standardlayout aktiv ist und das Logo gebraucht wird.
- Beim Wechsel auf ein anderes Layout wird der nicht mehr benötigte retained Logo-Block freigegeben.
- Bei erneutem Eintritt ins DAB-Layout muss ein Lookup wieder möglich sein.
- Freigabe und Installation müssen unter dem Logo-Mutex race-sicher koordiniert werden; kein Renderer darf einen bereits freigegebenen Pointer verwenden.
- Keine Änderung an Decoder-Workern oder AudioCaptureService.

**Status:** Vergleich und Anforderung dokumentiert; Quelländerung noch offen. ATS Mini Dev besitzt in den verglichenen Logo-Dateien ebenfalls keinen Layoutwechsel-Freigabepfad. Mini_OS soll hier gezielt besser werden, ohne das ATS-Logo-/Radioverhalten zu verlieren.


## MEM-08 Umsetzung – StationLogoClient Layout-Retention

**Geänderte Quellen:** `StationLogoClient.h/.cpp` und der zentrale Main-Loop in `ats-mini-os.ino`.

- [x] Öffentliche Layout-Aktivierung ergänzt; Logo-Block wird beim Verlassen des FM-DAB-Standardlayouts unter dem bestehenden Mutex freigegeben.
- [x] Renderer hält den Mutex während der Bildverwendung; Freigabe kann daher keinen noch verwendeten Bildpointer invalidieren.
- [x] Generationstoken verhindert, dass ein Lookup, der vor dem Layoutwechsel gestartet wurde, nach der Freigabe einen neuen RAM-Block installiert.
- [x] Deaktivierung setzt Request-Throttle zurück; Re-Entry ermöglicht einen neuen lokalen/Remote-Lookup.
- [x] Logo bleibt beim bloßen Öffnen eines Menüs erhalten; die Retention endet nur bei anderem FM-Layout oder Wechsel weg von FM.
- [ ] Compile-Ergebnis aus dem automatisch ausgelösten Workflow auswerten.
- [ ] Gerätetest mit Layoutwechseln und parallelem Lookup durchführen.
- [ ] Freien Heap, größten Block, PSRAM und MemoryManager-Modulbilanz messen.

**Abgrenzung:** Keine Decoder-/AudioCapture-Datei geändert. ATS Mini Dev bleibt unverändert und wurde nur als Referenz gelesen.


## MEM-09 – Weather-/News-HTTP-Body und Task-Stack (2026-12-21)

### WeatherService – Befund

- Mini_OS verwendet `HTTPClient::getString()`, um den vollständigen HTTP-Body in einem `String` abzulegen.
- Die Prüfung `length > kMaxJsonBytes` greift nur bei bekannter positiver Content-Length. Ein unbekannter Wert (z. B. -1 bei Chunked-/fehlender Content-Length) wird nicht abgewiesen.
- Die tatsächliche Prüfung `body.length() > kMaxJsonBytes` erfolgt erst nach `getString()`. Sie begrenzt daher den bereits entstandenen Peak nicht.
- Das aktuelle Limit von 65.536 Byte ist somit keine harte Obergrenze für die temporäre HTTP-Body-Allokation.
- Mini_OS hat gegenüber ATS bereits eine bessere Lebensdauertrennung: HTTP-Body und JsonDocument werden in getrennten Phasen verarbeitet; Response-Strings werden vor Folgeanfragen geleert; Forecast-JSON wird per Filter auf benötigte Felder reduziert. Diese Verbesserungen beibehalten.
- Weather erfasst Heapwerte an mehreren Phasen, den Task-Stack-HWM derzeit jedoch nur beim Workerstart.

### NewsService – Befund

- News liest RSS direkt aus dem HTTP-Stream und parst mit begrenzten Tag-/Titelpuffern, statt den vollständigen XML-Body in einem String zu puffern.
- Content-Length wird auf 98.304 Byte begrenzt; unbekannte/ungültige Längen unter 32 Byte werden abgewiesen.
- `logNewsResources()` erfasst den Stack-HWM im News-Task nicht nur beim Start, sondern auch vor/nach TLS-Setup, HTTP-GET und Stream-Parsing.
- Der News-Ansatz ist für den Body-Speicher bereits strenger begrenzt als Weather; keine Änderung am News-Parser ohne konkreten Mess- oder Fehlerbefund.

### ATS Mini Dev Vergleich

- Der geprüfte ATS-`WeatherService::fetchJson()`-Pfad verwendet dieselbe Grundstrategie: bekannte Content-Length oberhalb des Limits ablehnen, danach `getString()` und erst anschließend die tatsächliche Bodygröße prüfen.
- Damit besteht die unbekannte-Länge-/Peak-Begrenzungslücke in beiden Ständen.
- ATS verwendet kürzere HTTP-Timeouts (3 s gegenüber 8 s in Mini_OS). Diese Werte werden nicht ungeprüft übernommen; sie beeinflussen Verfügbarkeit und Abbruchlatenz und müssen separat bewertet werden.
- Mini_OS behält seine besseren Phasen-Lebensdauern, JSON-Filter und Heapdiagnostik.

### Bewertung und nächste Schritte

- [x] Quellvergleich Mini_OS ↔ ATS durchgeführt.
- [x] Risiko als potenziell unbeschränkte temporäre Body-Allokation bei unbekannter Länge dokumentiert.
- [x] News-Stack-HWM-Phasenmessung im aktuellen Quellstand bestätigt; ältere MEM-05-Kurzbeschreibung ist insoweit zu präzisieren.
- [ ] HTTPClient-Verhalten der tatsächlich aufgelösten ESP32-/Arduino-Version für Chunked-Responses prüfen.
- [ ] Danach eine harte Body-Obergrenze implementieren, die auch unbekannte Länge abdeckt und Transfer-Encoding korrekt behandelt.
- [ ] Weather-Stack-HWM nach den ressourcenintensiven Netzwerk-/JSON-Phasen protokollieren.
- [ ] Compile- und Hardwaremessungen (Heap, Largest Block, Stack-HWM, Suspend/Resume) nach Umsetzung durchführen.

**Status:** Statische Prüfung abgeschlossen; noch keine Quelländerung. Decoder-Worker, AudioCapture, Partitionierung und DualBoot bleiben unangetastet.


## MEM-09 – Weather HTTP-Response: harte Body-Grenze umgesetzt (2026-12-21)

### Änderung

- `HTTPClient::getString()` wurde entfernt, da es laut ESP32-Core-3.3.12-Implementierung den gesamten Body in einem `StreamString` puffert und bei unbekannter Länge ohne vorherige Reserve arbeitet.
- Ein lokaler `BoundedStringStream` nimmt Antwortdaten nur an, wenn die resultierende Body-Länge innerhalb von 65.535 Byte bleibt.
- Die String-Kapazität wird kontrolliert und nie über dieselbe Grenze hinaus reserviert.
- `HTTPClient::writeToStream()` transportiert die Antwort blockweise in diesen Sink. Der geprüfte Core 3.3.12 behandelt sowohl Identity- als auch Chunked-Transfer-Encoding.
- Bei Überschreitung liefert der Sink einen Short-Write; HTTPClient bricht den Schreibvorgang mit Fehler ab. Der möglicherweise teilweise Body wird verworfen.
- Bekannte Content-Length oberhalb des Limits wird bereits vor dem Body-Lesen abgelehnt.
- Der Grenzwert wurde auf 65.535 Byte gesetzt, passend zur maximalen Arduino-String-Kapazität ohne Terminator in der geprüften Core-Version.

### Diagnose

- Weather-Heapdiagnostik pro Verarbeitungsphase enthält jetzt zusätzlich `uxTaskGetStackHighWaterMark(nullptr)`.
- Der Messwert stammt aus dem Weather-Worker-Kontext, da `fetchWeather()` dort synchron ausgeführt wird.
- News-Parser und dessen vorhandene Stackdiagnostik bleiben unverändert.

### Offene Verifikation

- [x] Quell-API im tatsächlich festgelegten ESP32 Arduino Core 3.3.12 geprüft.
- [x] Harte Grenze für bekannte, Chunked- und unbekannte Response-Längen implementiert.
- [x] Teilantwort nach Schreib-/Transportfehler wird verworfen.
- [ ] Automatischen Compile-Workflow auswerten.
- [ ] Auf Hardware normale Wetterantwort, unbekannte Länge/Chunked, Übergröße und Netzwerkabbruch testen.
- [ ] Vor/nach Abruf freien Heap, größten Block, Minimum-Free-Heap und Weather-Stack-HWM vergleichen.

**Risiko-/Scope-Hinweis:** Die Grenze schützt den gespeicherten Body-Puffer. HTTPClient benötigt zusätzlich seinen festen Empfangspuffer und TLS-/Netzwerkressourcen; diese sind nicht Teil des 65.535-Byte-Body-Limits. Decoder und AudioCapture bleiben unberührt.


### MEM-09 – Compile-Fehler und Korrektur

Run #111 scheiterte beim Kompilieren, weil `String::capacity()` im ESP32 Arduino Core 3.3.12 als geschützte Methode deklariert ist. Der begrenzte Sink fragt diese Methode nicht mehr ab. Er führt nun einen eigenen `reservedCapacity_`-Zähler und wächst die String-Reserve kontrolliert bis höchstens zum Body-Limit. Damit bleibt die harte Größenbegrenzung erhalten, ohne auf interne String-Implementierungsdetails zuzugreifen.

- [x] Ursache anhand des vollständigen GitHub-Actions-Logs identifiziert.
- [x] Zugriff auf geschützte Methode entfernt.
- [x] Reservierung mit lokal verwalteter Kapazität umgesetzt.
- [ ] Erneuten Compile-Lauf abwarten und auswerten.


## MEM-10 – WLAN-Suspend und Nicht-Decoder-Worker (2026-12-21)

### Statische Befunde

- `WifiClient::suspend()` fordert über `stopDataWorkers()` das kooperative Stoppen von News und Weather an und fährt danach Webserver, AP/STA und WLAN herunter. Eine bestätigte Completion beider Worker wird vor dem WLAN-Abschalten nicht abgewartet.
- Weather prüft `stopRequested_` im Workerloop und nach Rückkehr aus `fetchWeather()`. Die einzelnen HTTP-Aufrufe sind synchron und besitzen 8-Sekunden-Timeouts; während DNS/TLS/HTTP/JSON kann der Worker daher noch aktiv sein.
- News prüft Stop vor dem nächsten Feed und nach dem Feed-Durchlauf. Ein bereits laufender DNS-/TLS-/HTTP-/Stream-Parse-Pfad wird nicht aktiv unterbrochen. Connect- und Read-Timeout sind jeweils 5 Sekunden.
- Beim Resume wird der Workerstart in `WifiClient::update()` erneut versucht. Ein alter Worker kann noch als laufend markiert sein; `begin()` meldet dann bereits „worker already running“, obwohl ein Stop angefordert wurde. Nach dem tatsächlichen Ende kann der Startversuch erneut erfolgen.

### Bewertung / nächste Prüfung

- [x] Stop-/Startpfade von `WifiClient`, `WeatherService` und `NewsService` statisch nachverfolgt.
- [x] Fehlende Completion-Barriere vor WLAN-Abschaltung als Lifecycle-Risiko dokumentiert.
- [ ] ATS-Referenzverhalten und API-Möglichkeiten für sichere Completion vergleichen.
- [ ] Sichere Strategie für Suspend während DNS, TLS, HTTP-Body und JSON-Parsing entwerfen.
- [ ] Race-Fälle und Resume-Wiederanlauf spezifizieren.
- [ ] Hardwaretest mit wiederholtem Suspend/Resume während aktiver Abrufe.

**Historischer Auditbefund vor Umsetzung:** Kein belegter Laufzeitfehler. Die fehlende Completion-Barriere wurde anschließend im MEM-10-Implementierungsschritt behoben. Decoder-Worker und AudioCapture blieben ausgeschlossen.

### MEM-09 Compile-Nachweis

- [x] Run #112 (`50854973208`) erfolgreich: `Compile-only / esp32s3-ospi` abgeschlossen mit `success`.
- [ ] Hardwaretests für Body-Grenze, Heap/Largest-Block und Weather-Stack-HWM.


### MEM-10 – ATS-Referenzvergleich (2026-12-21)

- ATS `WeatherService` besitzt `SemaphoreHandle_t workerStopped_`. `taskEntry()` signalisiert das Semaphore nach Rückkehr aus `taskLoop()`; `stop()` wartet mit `xSemaphoreTake(..., portMAX_DELAY)` auf diese Completion, bevor es das Semaphore freigibt und zurückkehrt.
- ATS prüft `stopRequested_` in `taskLoop()` sowie in `fetchJson()` vor dem HTTP-Aufbau, nach `GET()` und nach dem Body-Lesen. Ein bereits blockierender Netzwerkaufruf wird nicht gewaltsam beendet; der Stop wartet auf dessen Rückkehr.
- ATS setzt 3-Sekunden-Timeouts, Mini_OS 8 Sekunden. Die ATS-Warte-/Completion-Semantik ist der relevante übernehmbare Mechanismus; die Timeout-Differenz bleibt eine separate Verfügbarkeitsentscheidung.
- ATS enthält im geprüften Referenzbaum keinen NewsService. Für News muss Mini_OS eine eigene Completion-Synchronisation analog zum Prinzip des WeatherService entwickeln.

**Historische Entwurfsrichtung vor Umsetzung:** WLAN sollte erst nach Completion beider Nicht-Decoder-Worker abgeschaltet werden. Diese Synchronisation wurde im nachfolgenden MEM-10-Implementierungsabschnitt umgesetzt. Keine erzwungene Task-Löschung und keine Änderung an Decoder/AudioCapture.


### MEM-10 – Completion-Synchronisation umgesetzt (2026-12-21)

- Weather verwendet jetzt ein Binary-Semaphore pro Worker-Lauf. `taskLoop()` kehrt bei Stopwunsch zurück; erst `taskEntry()` signalisiert die Completion. `waitForStop()` räumt Task-Handle und Semaphore erst nach dem Signal auf.
- Weather prüft den Stopwunsch vor jedem Request, nach HTTP-GET und nach dem begrenzten Body-Transfer. Ein Stop während einer API-Phase verhindert die nachfolgenden Geocoding-/Current-/Forecast-Requests.
- News verwendet ein persistentes Binary-Semaphore für seinen einzelnen globalen Worker. Das Completion-Signal wird nach dem Schließen des HTTP-Clients und dem Verlassen des Parserpfads gesendet. Der Worker wird nicht von außen gelöscht.
- News prüft den Stopwunsch vor/nach DNS, vor/nach HTTP-GET sowie in der Streamparser-Schleife. Ein gerade blockierender DNS-/Socketaufruf wird nicht gewaltsam unterbrochen; der Worker beendet sich kooperativ nach Rückkehr.
- `WifiClient::stopDataWorkers()` sendet zuerst beiden Workern den Stopwunsch und wartet erst anschließend auf beide Completion-Signale. Damit laufen die beiden Worker parallel aus und nicht nacheinander.
- `WifiClient::suspend()` schaltet WLAN/Webserver/mDNS erst nach dieser Completion-Barriere ab.
- Die Stop-/Wait-API bleibt synchron und wird aus dem zentralen WifiClient-/Main-Loop-Aufrufkontext verwendet. Decoder- und AudioCapture-Worker sind nicht Teil dieser Synchronisation und wurden nicht verändert.

### Verifikation und Restrisiken

- [x] Completion-Semaphore für Weather und News integriert.
- [x] Kooperative Stop-Prüfungen an Netzwerk-/Parsergrenzen ergänzt.
- [x] Beide Stopwünsche vor dem Warten ausgelöst.
- [x] Kein externes `vTaskDelete()`; Worker geben ihre Ressourcen regulär frei und löschen sich selbst.
- [ ] Automatischen Compile-Workflow für die MEM-10-Quelländerungen prüfen.
- [ ] Hardwaretest mit Stop während DNS, TLS-Handshake, HTTP-GET, Body-Transfer und RSS-Streamparser.
- [ ] Resume-Test: Worker nach WLAN-Neustart erneut starten und keine doppelten News-Tasks erzeugen.

**Timeouts:** Weather: HTTPClient-Connect-Standard 5.000 ms im Core 3.3.12, Read-Timeout 8.000 ms. News: Connect 5.000 ms, Read 5.000 ms. Die Arduino-API `WiFi.hostByName()` bietet hier keinen eigenen Timeout-Parameter; die DNS-Auflösung folgt dem internen lwIP-Resolver. Die Completion-Wartephase bleibt deshalb bewusst `portMAX_DELAY`: WLAN wird nicht abgeschaltet, solange ein Worker noch Netzwerkressourcen verwendet. Die reale DNS-Abbruchlatenz muss auf Hardware geprüft werden.

  
## Hardware-Referenz: Dual-Boot-Slots und Recovery-Schutz (Nutzerangaben/Fotos, 2026-12-21)

Die auf dem Gerät angezeigte Partitionstabelle bestätigt zwei gleich große App-Slots:

- `app0`: Start `0x010000`, Größe **3584 KB**.
- `app1`: Start `0x390000`, Größe **3584 KB**.
- Damit beträgt die feste Obergrenze je Slot **3.670.016 Byte**.
- Die übrigen angezeigten Partitionen: nvs 20 KB, otadata 8 KB, ffat 1344 KB, recovery 1664 KB, littlefs 5716 KB, rec_settings 32 KB, settings 128 KB, coredump 128 KB.

**Vom Nutzer bestätigtes Recovery-Verhalten:** Ein Image oberhalb der vorhandenen App-Slotgröße wird vor dem eigentlichen Flashen abgewiesen. Ebenso wird ein Image mit unpassender 16-MB-FlashSize-Konfiguration auf dem für 8 MB vorgesehenen Gerät vor dem Schreiben abgewiesen. Das ist eine wertvolle zusätzliche Schutzschicht gegen unpassende Images.

- [x] Tatsächliche Slotgrößen anhand der Gerätefotos dokumentiert.
- [x] Recovery-Preflight-Verhalten als Nutzer-Hardwarebeobachtung dokumentiert.
- [ ] Implementierung der Recovery-Prüfung bei Gelegenheit separat anhand des Recovery-Quellcodes verifizieren.

**Nicht verhandelbar:** Keine Änderung an Partitionstabelle, Slotgrößen, Startadressen, Flash-Offsets, DualBoot, Bootloader oder Recovery. Die Compile-/Image-Prüfung bleibt zusätzlich bestehen und muss die feste Grenze von 3584 KB je Slot verwenden. Ein zu großes Image wird durch Code-/Build-Optimierung verkleinert; die Partition wird nicht vergrößert. Die falsche FlashSize-Konfiguration wird korrigiert; es wird nicht auf 16 MB umgestellt.


## MEM-10 – Compile-Nachweis Run #122 (2026-12-21)

- [x] GitHub Actions Run #122 direkt geprüft: `ATS Mini OS - First Compile (commit + manual)`.
- [x] Trigger: `push` auf `dev/first-build-preparation`.
- [x] Getesteter Commit: `165039b8d6d42fed8bdd575f8b318e62e65d6102` (`fix: stop WiFi data workers concurrently before shutdown`).
- [x] Run abgeschlossen mit `status=completed`, `conclusion=success` (Run-ID `50857977969`).
- [x] Der Nutzer übergab als erfolgreiche Job-Prüfpunkte: ESP32-S3-Target, Abhängigkeiten, Compile ATS Mini OS scaffold, read-only Slot-Limit-Validierung, Firmware-Binary-Vorbereitung und Artefakt-Upload.
- [x] Der Erfolg bezieht sich ausschließlich auf Compile und die im Workflow ausgeführte Slotprüfung; Artefakt-Upload ist kein Geräte-Flash.
- [ ] Hardwarevalidierung gemäß MEM-10 durchführen. Run #122 ersetzt keinen realen WLAN-Suspend-/Resume-Test.

**Nachweis:** https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50857977969

**Status:** MEM-10 ist quellcode-seitig implementiert und Compile-seitig erfolgreich geprüft. Hardwarevalidierung bleibt offen; DNS-Latenz und kooperatives Auslaufen synchroner Netzwerkoperationen sind weiterhin gezielt zu beobachten.


### MEM-08 – StationLogo startup mutex deferred

**Implemented on branch `dev/first-build-preparation`:**
- [x] Removed the eager `StationLogoClient::begin()` mutex allocation from firmware setup.
- [x] Create the logo mutex only when the logo layout is first activated.
- [x] If allocation fails, keep the layout inactive and retry activation on a later main-loop pass.
- [x] Gate logo lookup and its associated Wi-Fi activation on successful layout activation.
- [x] Keep the one-shot lookup task, logo cache behavior, allocation policy and image-release behavior unchanged.
- [x] No decoder/audio, FFT/waterfall, DSP, PSRAM, task-stack or queue code changed.

**Expected effect:** one optional FreeRTOS mutex and its control block are no longer reserved during normal boot when the logo layout is not used. Exact heap savings must be measured on the device; no numeric saving is claimed.

**Remaining verification:** user-run build and later hardware comparison of free internal heap at boot and after activating/deactivating the logo layout. No build, Actions run or flash was started as part of this source change.

## MEM-11 – News resident buffers and snapshot-copy pressure (2026-12-21)

### Static source findings

- `NewsService` owns a persistent `Configuration` containing four 192-byte URL buffers (768 bytes of URL payload) and a persistent `Snapshot` containing twelve 192-byte headline buffers plus per-headline/source metadata (at least 2,316 bytes of headline payload, before structure padding and snapshot metadata).
- `WifiClient` also owns a second `NewsService::Configuration` with the same four URL buffers. The configuration is copied into `NewsService` by `setConfiguration()`; the duplicate URL storage therefore remains resident even while News is disabled and no worker exists.
- `NewsService::snapshot()` returns the complete Snapshot by value and copies it while holding `snapshotMux_`. The main loop obtains a full local Snapshot for display each iteration. The News worker also builds/publishes complete Snapshot values.
- `NewsService::configuration()` similarly returns a complete Configuration by value; WifiClient makes local configuration copies when deciding whether to start News.

### Assessment

This is fixed resident RAM and stack-copy pressure, not an unnecessary FreeRTOS worker. The data is useful for the News feature, but the duplicated configuration and repeated whole-snapshot copies are candidates for a carefully synchronized memory/API redesign. The current critical-section copy also deserves timing review because it copies the entire headline array while holding the snapshot spinlock.

### Next steps

- [x] Confirm buffer dimensions and ownership in `NewsService.h` and `WifiClient.h`.
- [x] Confirm by-value snapshot/configuration accessors and copy sites in `NewsService.cpp` and `WifiClient.cpp`.
- [ ] Measure exact `sizeof(NewsService::Snapshot)` and `sizeof(NewsService::Configuration)` with the target toolchain or compile-time diagnostics; do not infer ABI padding from source alone.
- [ ] Measure main-loop and News-worker stack high-water marks with a populated 12-headline snapshot.
- [ ] Evaluate one authoritative configuration owner to remove the duplicate resident URL buffers without weakening thread safety or web-configuration behavior.
- [ ] Evaluate a bounded/double-buffered snapshot handoff to reduce large copies inside critical sections and on the main-loop stack; preserve renderer snapshot lifetime and concurrency safety.

**Scope guard:** No News parser, worker lifecycle, queue, decoder/audio, DSP, FFT/waterfall, PSRAM, partition or boot code was changed. No source optimization is claimed yet; this is a documented candidate pending measurements and a safe design.

### MEM-11 – implementation: single News configuration owner

- [x] Removed the persistent duplicate `NewsService::Configuration` member from `WifiClient`; the four 192-byte URL buffers are no longer stored twice in the two global service objects.
- [x] `WifiClient::loadNewsConfig()` now builds a temporary configuration and publishes it to the attached `NewsService` after settings are loaded. If NVS is unavailable, the default disabled configuration is still applied.
- [x] The setup attachment order is preserved: a service attached before `WifiClient::begin()` receives the loaded configuration during begin; a service attached later reloads configuration when Preferences are ready.
- [x] The web setup page reads a configuration snapshot from `NewsService` only when the page is requested. Saving News settings writes the new configuration directly to the service.
- [x] Verified both `WifiClient.h` and `WifiClient.cpp` contain no remaining `newsConfig_` member/reference.
- [ ] Check the newest automatic GitHub Actions run from the repository Actions overview; do not start a workflow manually.
- [ ] Validate that the web page still displays saved values, saving settings updates the worker configuration, and News remains disabled/unstarted when configured off.
- [ ] Measure exact `sizeof(NewsService::Configuration)` with the target toolchain; the change removes one persistent object containing four 192-byte URL buffers plus scalar metadata, but no exact byte saving is claimed before ABI measurement.

**Scope:** Only duplicated News configuration ownership was changed. News parser, worker/task lifecycle, snapshot structure/copying, network behavior, decoder/audio, DSP, FFT/waterfall, PSRAM, partition and bootloader paths remain unchanged.

## MEM-12 – FileManager entry table lazy allocation (2026-12-21)

### Static source finding

- Before this change, the main sketch declared `FileManager::Entry fmEntries[FileManager::MAX_ENTRIES]` globally. The current implementation uses a nullable pointer initialized to `nullptr`.
- `MAX_ENTRIES` is 24. Each entry contains `name[48]`, `path[96]`, a directory flag and a `size_t` file size.
- The field payload alone is at least 3,576 bytes across the array on the ESP32 target (24 × (48 + 96 + 1 + 4)); compiler alignment can increase the actual `sizeof` result. Exact ABI size is not yet measured.
- The table is used only by the FileManager flow: directory refresh/selection and the display renderer. It is now reserved only while the FileManager is active; normal boot no longer reserves this table.
- FileManager is entered through the Storage menu and the ATS Settings Storage shortcut. It can be exited through the FileManager exit row or the long-press/back handling; every transition must be mapped before changing its lifetime.

### Implemented optimization

The entry table is allocated when FileManager is opened and released after the render call on the first loop pass where the FileManager page is no longer active. Allocation uses the tracked MemoryManager wrapper with explicit internal-RAM capabilities. Allocation failure leaves a safe zero-entry view and displays a low-memory message.

### Next steps

- [x] Confirm the global declaration, all direct uses and the 24-entry capacity.
- [x] Confirm the MemoryManager API supports tracked capability-specific allocation and deallocation.
- [x] Map both `fmOpen()` entry points (Storage menu and ATS Settings Storage shortcut), the exit row and long-press/back handling. A centralized cleanup immediately before `display.render()` can release the table after all input handling when `menuOpen` is false or `menuPage != 6`; the loop has no early return between input processing and render.
- [x] Confirm `drawFileMenu()` dereferences `entries` only when `entryIndex < count`; with a null pointer and `count == 0`, the allocation-failure view can still render its parent/new-folder/exit rows safely.
- [ ] Measure exact `sizeof(FileManager::Entry)` with the target toolchain; runtime allocation now logs the exact requested byte count.
- [x] Replace the global 24-entry array with a nullable pointer allocated only when FileManager opens, using tracked internal 8-bit RAM via `MemoryManager`.
- [x] Handle allocation failure without dereferencing a null table: count remains zero, the FileManager view can still render its navigation/action rows, and a clear low-memory message is shown.
- [x] Release the tracked table after the display render on the first loop pass where the FileManager page is no longer active; this preserves pointer validity throughout input handling and rendering.
- [x] Add allocation, allocation-failure and release diagnostics under the `[FILE MANAGER]` prefix.
- [x] Confirmed preceding News single-owner change via newest successful Actions run #139 (`81904fad809f030cb113535ada9e3e3907385fd0`); the older #138 failed attempt was superseded by #139.
- [x] Verified newest Actions overview run #140 for commit `22da59234f7d27166421d26285c288999291c4c1`; branch `dev/first-build-preparation`, final conclusion `success`, Compile-only / esp32s3-ospi job and app-slot validation completed successfully. https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50882775743
- [ ] Verify menu rendering and repeated open/close cycles on hardware; compare boot free heap and MemoryManager live-allocation counts.
- [ ] Verify allocation-failure behavior under constrained internal RAM on hardware or a controlled test build.

**Scope guard:** The FileManager table's storage lifetime was changed; its file operations, entry layout, decoder/audio, DSP, FFT/waterfall, PSRAM policy, partition, bootloader and recovery remain untouched.


### MEM-12 implementation record – FileManager lazy entry table

- Commit: `22da59234f7d27166421d26285c288999291c4c1` (`perf(memory): allocate FileManager entries on demand`).
- The 24-entry table is no longer a static global array. Its pointer starts as `nullptr` and is allocated at FileManager entry with `sizeof(Entry) * MAX_ENTRIES` using `MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT` and module label `FileManager`.
- The table is released through `MemoryManager::deallocate()` only after the render call has completed and the page/menu is no longer FileManager. This keeps it alive through the entire input/render pass.
- Allocation failure leaves a valid zero-entry view and does not pass a null table to `FileManager::list()`.
- The exact ABI size and actual free-heap delta remain unmeasured until target build/runtime observations. The change removes the table's permanent boot-time reservation; it does not claim an exact net heap saving before measurement.


### MEM-11 – additional consumer/lifetime audit (2026-12-21)

- [x] Confirmed the News snapshot is required by the display only for FM layout 3 (TEF6686 Newsfeed); all other FM layouts return through separate rendering branches without reading headline data.
- [x] Confirmed the main loop nevertheless calls `newsService.snapshot()` and copies the complete snapshot on every loop pass, regardless of selected layout or whether News is enabled.
- [x] Confirmed the renderer receives a pointer to the loop-local copy and reads headline data synchronously during `display.render()`; the pointer must remain valid until that render call returns.
- [x] Confirmed the worker builds a local `Snapshot fresh` and publishes it under `snapshotMux`; the current accessor and publisher copy the full fixed-size structure while holding the spinlock.
- [x] Designed and implemented a lifetime-safe lazy snapshot allocation; details and retained-cache rules are recorded in MEM-13 below.
- [x] Runtime target ABI allocation size is logged by MEM-13; device heap and task/loop stack measurements remain open.

**Assessment:** The snapshot is a stronger resident-RAM candidate than the already-removed duplicate URL configuration, but its renderer lifetime and worker synchronization make a direct pointer conversion unsafe without a dedicated design. No News snapshot code was changed in this audit.


## MEM-13 – News snapshot allocation on demand (2026-12-21)

### Implementation

- [x] Replaced the permanently embedded `NewsService::Snapshot` object with a nullable pointer initialized to `nullptr`.
- [x] Allocate the snapshot through `MemoryManager::allocate(sizeof(Snapshot), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT, "NewsSnapshot")` only when `NewsService::begin()` is called. The existing WifiClient gate calls begin only after Wi-Fi/data services are available and News is enabled with at least one valid feed.
- [x] Construct the object with placement new and log the exact target ABI allocation size at runtime as `[NEWS][MEM]`.
- [x] Keep the allocated snapshot across cooperative worker stops so the last valid cached headlines remain available to the display and a later worker restart does not lose them.
- [x] Keep snapshot reads/writes protected by the existing `snapshotMux`; when no allocation exists, `snapshot()` returns a default empty/stale snapshot and publish/markStale safely do nothing.
- [x] If worker task creation fails after a new snapshot allocation, release that new allocation through `MemoryManager::deallocate()` and restore the pointer to null. Existing retained cache is not discarded on a later restart failure.
- [x] No News parser, feed configuration, worker stop protocol, network request, decoder/audio, DSP, FFT/waterfall, PSRAM, partition, bootloader or recovery code was changed.

### Expected effect and verification

- The global NewsService object no longer embeds the twelve-headline snapshot during normal boot. Its storage is deferred until the News worker is genuinely needed; exact bytes are emitted by the runtime allocation diagnostic and must be measured on hardware.
- Once News has started successfully, the snapshot remains resident for the remainder of that device session to preserve cached headlines, including across Wi-Fi suspend/resume. This is intentional and avoids unsafe freeing while the renderer or worker may use the data.
- [x] Verified News snapshot source changes via Run #143; compile and app-slot validation succeeded. https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50899840083
- [ ] On hardware, compare free internal heap and MemoryManager live allocations before Wi-Fi/News activation, after News starts, after worker stop, and after restart. Confirm the snapshot is allocated once and retained as documented.
- [ ] Confirm News layout shows the empty/waiting state before first activation, displays cached headlines after fetch, and retains them across Wi-Fi suspend/resume.
- [ ] Confirm allocation-failure and task-creation-failure paths leave no dangling pointer and permit a later retry.

**Status:** Source implementation committed and compile-verified in Run #143. Device measurements and functional hardware validation remain pending.


## MEM-14 – MemoryManager diagnostic footprint review (2026-12-21)

- [x] Confirmed `MemoryManager::begin()` is called during setup after storage/settings and BootDiagnostics are ready, before optional Wi-Fi/News worker startup.
- [x] Confirmed the tracker uses fixed static tables: 64 allocation records and 12 module records, plus static statistics/snapshot storage and a spinlock. The tracking arrays do not allocate a task or heap block at boot.
- [x] Confirmed the tracked allocator reserves a slot before returning success; if all 64 records are occupied, it frees the just-created heap block, reports a tracking overflow and returns `nullptr`. This prevents untracked ownership from silently proceeding.
- [ ] Do not shrink the 64-slot table based on guesswork. Capture peak live allocation count and tracking-overflow count on hardware under representative feature use first.
- [ ] Measure exact static tracker footprint with the target toolchain before deciding whether any diagnostic-table reduction is worthwhile.

**Assessment:** MemoryManager is an intentional diagnostic subsystem, not an optional worker. Its fixed tracking tables are retained for reliable allocation accounting; changing their capacity before runtime evidence risks rejecting valid feature allocations. No MemoryManager source change was made.


## MEM-15 – Weather snapshot resident-state assessment (2026-12-21)

- [x] Confirmed `WeatherService` is a global service object and its compact `Snapshot` stores the current conditions plus five daily forecast summaries and weekday labels.
- [x] Confirmed the Weather worker is not started at setup; it is started only after Wi-Fi/data services are available and a valid postal code is configured.
- [x] Confirmed the snapshot is retained after worker stop so the UI can continue to show the last successful weather result as stale data; the weather screen consumes it on menu page 18.
- [x] Reviewed the snapshot fields: three short text fields, scalar measurements, five compact `Day` records and five short weekday labels. This is materially smaller than the 12 × 192-byte News headline payload.
- [ ] Exact target ABI size and loop-stack high-water remain to be measured with the target toolchain/runtime.

**Assessment:** Keep the Weather snapshot embedded for now. Its compact cached state is useful across worker stops, and converting it to tracked dynamic storage would add lifetime/failure complexity for a comparatively small saving. Revisit only if target measurements show meaningful internal-RAM pressure. No Weather source change was made.

## MEM-16 – Non-decoder worker stack high-water diagnostics (2026-12-21)

- [x] Added News worker stack high-water logging after each refresh cycle and immediately before cooperative worker shutdown.
- [x] Added Weather worker stack high-water logging after a complete refresh attempt and immediately before cooperative shutdown.
- [x] Added StationLogo one-shot lookup stack high-water logging after lookup work and before task teardown.
- [x] All readings are taken from the respective task context using `uxTaskGetStackHighWaterMark(nullptr)`; log field is named `high_water_raw` because the unit interpretation must be confirmed against the exact Arduino-ESP32/FreeRTOS version.
- [x] No instrumentation was added to AudioCapture, CW/RTTY or FTX/decoder workers, DSP, FFT or waterfall paths.
- [ ] Verify the automatic Actions run for diagnostic commits `521f309`, `02b95ef` and `2ab0354` and confirm compile/app-slot validation.
- [ ] On hardware, collect `[NEWS][STACK]`, `[WEATHER][STACK]` and `[LOGO][STACK]` values under representative worst-case operation; confirm the framework's units before considering any stack reduction.

**Assessment:** Observability only; requested worker stack depths remain unchanged. No stack is reduced based on an unmeasured assumption.

## MEM-17 – BootDiagnostics mutex only when persistent logging is enabled (2026-12-21)

- [x] Confirmed `BootDiagnostics::begin(false)` previously created a FreeRTOS mutex before checking the disabled setting, reserving a kernel object even when persistent boot logging was off.
- [x] Deferred mutex creation until persistent logging is enabled and LittleFS is available.
- [x] Updated `setEnabled(true)` to create the mutex on demand, including retrying a prior mutex-allocation failure; `setEnabled(false)` remains safe when no mutex exists.
- [x] Serial diagnostics remain available when persistent file logging is disabled; no log-file mount/format behavior, task, decoder/audio, DSP, FFT/waterfall or partition code changed.
- [ ] Verify the newest automatic Actions run and inspect the compile/app-slot validation.
- [ ] Hardware-check toggling persistent logging off/on and confirm file logging resumes without duplicate mutexes or lost synchronization.

**Assessment:** Removes one unnecessary FreeRTOS mutex allocation from boot when persistent logging is disabled. Exact heap delta is not claimed before device measurement.

## MEM-18 – Weather worker no-location gate verified (2026-12-21)

- [x] Traced `WifiClient::startDataWorkers()` into `WeatherService::begin()` rather than assuming that the begin call creates a worker.
- [x] Confirmed `WeatherService::begin()` loads settings and checks `hasConfiguredLocation()` before creating its completion semaphore or calling `xTaskCreatePinnedToCore()`.
- [x] With no postal code, begin returns immediately; no Weather worker task or 12,288-byte stack is allocated. `weatherConfigChecked_` is then set so the main loop does not repeatedly retry.
- [x] Confirmed the web settings handler resets `weatherConfigChecked_` after a valid postal code is saved and starts the worker immediately when connected, or lets the normal reconnect path start it later.
- [x] No code change was needed. The initial suspicion that an empty location could still allocate a worker was disproved by the service-level guard.

**Assessment:** Existing implementation already satisfies the on-demand requirement. Keep as verified behavior; do not add redundant gating or alter the Weather worker lifecycle.

## 15. Build verification follow-up – StationLogo diagnostic include

- [x] Checked the newest branch Actions run (#147) for commit `26c4e8d07a07069aca3f9a091e15c80fd7a5c99d`; it completed with failure.
- [x] The compile step failed because `StationLogoClient.cpp` called `BootDiagnostics::printf()` without including the declaration from `../system/BootDiagnostics.h`.
- [x] Added the missing direct include in source commit `d6e9629fec00eb4934979b987af88b298e9dacc6` (`fix(build): include BootDiagnostics in StationLogo worker`). No runtime behavior or stack size changed.
- [x] Verified automatic Actions Run #148 for commit `d6e9629fec00eb4934979b987af88b298e9dacc6`: completed with `conclusion=success`.
- [x] `Compile-only / esp32s3-ospi` job succeeded, including `Compile ATS Mini OS scaffold`, app-image slot-limit validation, firmware binary preparation and artifact upload.
- [x] MEM-16/MEM-17 compile-verification items are closed for this source commit.
- [ ] Hardware validation remains deferred until the remaining static audit is complete; runtime stack and memory values are not established by compile success.

**Build evidence:** Run #147 log identified one compiler error: `BootDiagnostics has not been declared` at the StationLogo worker stack diagnostic. Other output included warnings, but this was the reported fatal compile error. Run #147: https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50904159749

### Run #148 – corrective commit verified green

- [x] Run #148 (`50906670989`) completed with `status=completed`, `conclusion=success` on `dev/first-build-preparation`.
- [x] Head commit: `d6e9629fec00eb4934979b987af88b298e9dacc6` – `fix(build): include BootDiagnostics in StationLogo worker`.
- [x] Job `Compile-only / esp32s3-ospi` completed successfully.
- [x] `Compile ATS Mini OS scaffold` succeeded.
- [x] App image DBFM slot-limit validation succeeded.
- [x] Firmware binary preparation and artifact upload succeeded. This is not a device flash or hardware test.
- [x] The missing direct `BootDiagnostics.h` include is therefore compile-verified.
- [ ] Runtime high-water values, task lifecycle behavior and actual heap/stack savings still require later hardware measurement.

Run #148: https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50906670989


## 15. Startup-/Global-Ressourcen – statischer Abschluss für Baseline-Hardwaretest (2026-12-21)

- [x] Hauptsketch und globale Service-Instanzen erneut geprüft.
- [x] Setup-Reihenfolge und Speicherdiagnose-Messpunkte geprüft: STORAGE_AND_SETTINGS_READY, DISPLAY_INIT_DONE, RADIO_INIT_DONE, WIFI_INIT_DONE und setup complete.
- [x] WifiClient::begin() bestätigt als Konfigurations-/Verdrahtungsschritt mit started_ = false; WLAN/AP/WebServer/mDNS werden erst über ensureStarted() aktiviert.
- [x] ClockService startet SNTP erst bei WLAN-Verfügbarkeit; EiBi lädt nicht automatisch herunter.
- [x] FileManager-Eintragstabelle wird nur beim Öffnen allokiert und beim Verlassen freigegeben.
- [x] Restliche feste globale Puffer bewertet; vor dem ersten Gerätetest keine weitere risikoarme, belegte Lazy-Allokation gefunden.
- [x] Keine Quellcodeänderung aus diesem Audit-Batch.

### Bewusst resident belassene Speicherbereiche

- FmAudioFftService: 512-Sample-Ring, 64×64-Waterfall und 64 geglättete Bins. Das ist Feature-Zustand im zeitkritischen FFT-Pfad; keine Änderung ohne separates Performance-/Lifecycle-Konzept.
- DisplayDriver: zusätzlicher 64×64 FFT-Renderpuffer und LovyanGFX-Geräte-/Sprite-Zustand. Eine Umstellung könnte Renderlatenz oder Speicherfragmentierung beeinflussen.
- FtxUiState/Decoderobjekte bleiben im eingefrorenen Decoder-Scope.
- Netzwerk-/Remote-/EiBi-Objekte halten begrenzte feste Status-/Zeilenpuffer. Die teuren Netzwerkdienste selbst sind bereits bedarfsabhängig; kein hinreichender Befund für dynamische Neuinstanziierung.
- Kernobjekte für Radio, Display, Eingabe und UI bleiben resident.

### Hardwaretest-Freigabe – nur Baseline

- [x] Der erfolgreiche Run #148 bleibt der Compile-Nachweis für den aktuellen Code-Stand; er ist kein Runtime-Nachweis.
- [x] Der statische Startup-Review ist ausreichend, um einen risikoarmen Kaltstart-/Idle-Basistest freizugeben.
- [ ] Kaltstart-Serienlog mit Reset-Grund und allen MEM-Stufen erfassen.
- [ ] Nach 30–60 Sekunden Idle freien Heap, größten freien Block und Minimum-Free erfassen.
- [ ] Unerwartete Resets, Watchdog-Meldungen und Radio-/Display-Fehler prüfen.
- [ ] WLAN-Deferred-Verhalten im Log bestätigen.
- [ ] Nach Baseline-Ergebnis die nächste Teststufe (WLAN, Suspend/Resume, dann gezielte Funktionslast) festlegen.

Interpretation: MEM SYSTEM liefert reale Heap-Capability-Messungen des Systems. MEM TRACKED bleibt eine Teilmenge und darf nicht als vollständiger RAM-Verbrauch gelesen werden. Stack-HWM-Werte sind nur dann aussagekräftig für einen Worker, wenn sie im Kontext dieses Workers gemessen wurden.

Die offenen Messungen zu Stack-HWM, HTTP/TLS-Peaks, Worker-Stop-Latenz, FTX/Audio und tatsächlicher Framework-Taskliste bleiben offen. Decoder-/Audio-/DSP-/FFT-/Waterfall-Code bleibt unangetastet.


## Stabilitätsfokus – News-/Weather-Worker und Stop-Latenz (22.12.2026)

- [x] Bestehende explizite Startanforderungen für News und Weather im WifiClient erneut bestätigt.
- [x] News-Snapshot wird bei Bedarf im internen RAM angelegt; HTTP-Feedantworten sind begrenzt.
- [x] Weather-Snapshot bleibt bewusst eingebettet; JSON-Antworten sind auf 65.535 Byte begrenzt.
- [x] Stack-HWM-Diagnostik für News und Weather ist vorhanden; reale Hardwarewerte fehlen weiterhin.
- [x] Beide Worker besitzen kooperative Stop-Flags und Completion-Semaphoren.
- [ ] Synchronen Stop aus `WifiClient::update()` vollständig bewerten: `stopDataWorkers()` wartet aktuell mit `portMAX_DELAY` auf beide Worker.
- [ ] HTTP-/TLS-Operationen auf tatsächliche Abbruchlatenz bei gesetztem Stop-Flag prüfen.
- [ ] Gleichzeitige News-/Weather-Anforderung und kombinierte SRAM-/Stack-Peaks vermessen bzw. statisch begrenzen.
- [ ] Worker-Completion und sofortigen Neustart auf Semaphore-/TaskHandle-Races prüfen.
- [ ] Keine Stackgrößen reduzieren, bevor repräsentative Worker-HWM-Werte aus dem Gerät vorliegen.

**Bewertung:** Der MemoryManager liefert System- und Allokator-Diagnostik, verhindert aber nicht selbstständig, dass mehrere Tasks gleichzeitig starten oder dass der Hauptloop synchron auf einen Worker wartet. Für die Stabilitätsphase ist daher neben der Heap-Optimierung vor allem ein watchdog-tauglicher, nicht-blockierender Worker-Lifecycle zu prüfen.



## 16. Netzwerk-Worker – Stop-Latenz und kombinierte Ressourcenlast (22.12.2026)

- [x] WLAN-Updatepfad vollständig bis stopDataWorkers() nachverfolgt: Disconnect oder nicht erlaubte Datendienste führen im Loop zu synchronen Stop-Aufrufen.
- [x] WifiClient::suspend() und bestimmte setMode()-Wechsel verwenden denselben synchronen Stop-Pfad.
- [x] News: Worker-Stackparameter 8192, Priorität 1, Core 0; bis zu vier Feeds nacheinander; Antwortlimit 98.304 Byte; Connect-/Read-Timeout je 5 Sekunden.
- [x] Weather: Worker-Stackparameter 12288, Priorität 1, Core 0; bis zu vier serielle HTTP-Phasen; Antwortlimit 65.535 Byte; Client-/HTTP-Timeout je 8 Sekunden.
- [x] News-Snapshot wird bei Bedarf über MemoryManager::allocate() im internen RAM angelegt und bleibt nach Worker-Ende resident.
- [x] Weather-Snapshot ist Bestandteil der Service-Instanz; pro HTTP-Phase werden Antwort-String und JSON-Dokument lokal gehalten und vor der nächsten Phase freigegeben.
- [ ] Kombinierten Peak aus News-Feedverarbeitung und Weather-HTTP/JSON auf dem Zielgerät messen; keine Schätzung als Messwert ausgeben.
- [ ] Stop-Anforderung vom tatsächlichen Task-Ende entkoppeln; kein portMAX_DELAY im WLAN-/Hauptloop.
- [ ] Completion-Semaphore und Worker-Exit gegen unmittelbaren Restart absichern.
- [ ] Heap-Minimum, Largest Block und Task-Stack-HWM während gleichzeitiger Requests auf Hardware erfassen.
- [ ] Keine Reduktion der bestehenden Worker-Stacks ohne reale HWM-Daten.

**Risikobewertung:** Der synchron blockierende Stop ist ein konkreter Kandidat für lange Loop-Latenzen. Weather kann mehrere Netzwerkphasen seriell durchlaufen; News mehrere Feeds. Ein Stop-Flag beendet einen bereits blockierenden HTTP-Aufruf nicht zwingend sofort. Dies ist ein statisch belegtes Risiko, aber noch kein Beweis für die Ursache des früheren Watchdog-Resets.


## 17. Eigene Task-Erzeugung – Inventur (22.12.2026)

- [x] Eigene Task-Erzeugungsstellen im relevanten Galaxy-OS-Quellbaum identifiziert: audio-capture, ftx-decoder, NewsFeed, WeatherWorker und stationLogo.
- [x] Audio-Capture: Stackparameter 4096, Priorität 3, Core 0; beendet sich ohne Subscriber selbst.
- [x] FTX-Decoder: 16384 Bytes, Priorität 2, Core 1; Queue-/Mutex-Ressourcen und Worker-Exit bleiben im Decoder-Scope.
- [x] NewsFeed: 8192, Priorität 1, Core 0; explizit angeforderter Netzwerkworker.
- [x] WeatherWorker: 12288, Priorität 1, Core 0; explizit angeforderter Netzwerkworker.
- [x] StationLogo: Stack 8192, Priorität 1, nicht explizit gepinnt; One-shot-Lookup.
- [x] Für WifiScanner, TcpRemoteService, EiBiService, ClockService, ScanService, SeekService, CwDecoderService, RttyDecoder und FmAudioFftService wurde in den geprüften Projektquellen keine eigene Task-Erzeugung gefunden.
- [ ] Framework-/Bibliotheks-Tasks separat bewerten; die Projektquelltextsuche kann diese nicht vollständig erfassen.
- [ ] Stack-HWM aller eigenen Tasks auf Hardware erfassen; Stackgrößen bis dahin nicht reduzieren.

**Wichtig:** Audio- und FTX-Tasks sind zeitkritische Pfade und werden nicht pauschal in eine Netzwerk-Dienstewarteschlange aufgenommen.


## 18. Abschlussfenster der Netzwerk-Worker – zusätzliche Race-Befunde (22.12.2026)

- [x] News waitForStop() kehrt sofort zurück, wenn workerRunning bereits false ist; ein unmittelbar zuvor gesetztes Completion-Semaphore-Signal kann dadurch un-konsumiert bleiben.
- [x] News begin() leert die Semaphore beim Start, statt den Abschlusszustand zentral zu konsumieren und zu bestätigen.
- [x] Weather behält taskHandle_ bis zum erfolgreichen Completion-Take und besitzt damit eine klarere, aber weiterhin synchron blockierende Stop-Grenze.
- [ ] Beide Services auf explizite Zustände Idle/Starting/Running/StopRequested/CompletionPending umstellen.
- [ ] Completion non-blockierend pollen und Ressourcen erst nach erfolgreichem Take zurücksetzen.
- [ ] Kein Neustart im selben Lifecycle-Tick, in dem Completion erstmals erkannt wird; dem FreeRTOS-Idle-Task Gelegenheit zur Freigabe des alten Task-Stacks geben.
- [ ] Worker-Stack-HWM und Heap nach tatsächlicher Task-Freigabe messen, nicht unmittelbar vor dem Selbstlöschen als bereits freigegeben interpretieren.

**Bewertung:** Der News-Abschluss ist nicht vollständig synchronisiert. Der Befund beweist keinen aktuellen Crash, zeigt aber, dass Stop/Restart heute keinen einheitlichen, race-sicheren Zustandsautomaten besitzt.


## Entscheidung – vollständige Entfernung des News-Features (22.12.2026)

Der Nutzer hat ausdrücklich bestätigt, dass News in Galaxy OS vollständig entfernt werden soll. Begründung: News wird auf dem ATS-Mini-Dev nicht mehr verwendet und ist auch im persönlichen Einsatz entbehrlich. Ziel ist nicht nur das Abschalten des Workers, sondern die Entfernung sämtlicher News-spezifischer Laufzeit-, UI-, Konfigurations- und Speicherpfade.

- [x] Umfang durch aktuellen Branch-Quellcode konkretisiert: `NewsService`, `WifiClient`-Anbindung, RSS-/Atom-Webkonfiguration (`/news/save`), NVS-Schlüssel (`newson`, `nmin`, `nurl1`–`nurl4`), Cache `/Extra/News`, News-Snapshot und Display-Renderer.
- [x] Alle aktiven Firmware-Referenzen in Hauptsketch, WLAN-Client, Display-Renderer und FM-Menümodell inventarisiert und entfernt.
- [x] Newsfeed-Layoutoption aus FM-Auswahl und Menümodell entfernt; DAB Style, TEF FM, Decoder und Live FFT bleiben erhalten.
- [x] News-Snapshot aus `DisplayDriver`-Schnittstellen und Hauptloop entfernt.
- [x] `NewsService.cpp` und `NewsService.h` gelöscht; News-Worker-/Semaphore-/Snapshot-Pfade entfernt.
- [x] News-Webformular, `/news/save`-Route, POST-Handler, RSS-/Atom-NVS-Konfiguration und `/Extra/News`-Cacheanlage entfernt.
- [x] Veraltete NVS-Schlüssel `newson`, `nmin` und `nurl1`–`nurl4` werden beim WLAN-Start entfernt.
- [x] Zentrale `.md`-Dokumente aktualisiert; historische Watchdog-Befunde bleiben als historische Befunde erhalten.
- [x] Restreferenzsuche in allen bearbeiteten aktiven Quelldateien: keine News-Service-, Request-, Webformular-, Feed-Konfigurations- oder Renderer-Referenzen mehr.
- [ ] Nutzer-Build und Hardwaretest stehen aus. Keine Actions manuell starten.

**Schutzumfang:** Weather, SNTP/ClockService, TCP Remote, EiBi, StationLogo, Audio-Capture, FTX/Decoder, DSP, FFT und WLAN-Grundbetrieb bleiben erhalten. Keine Änderungen an `main`; Arbeitsbranch bleibt `dev/first-build-preparation`.

**Verifizierter Ausgangsbefund:** `galaxy-os.ino` bindet `NewsService` ein, erzeugt den globalen Dienst, initialisiert ihn mit `WifiClient`, ruft `update()` im Hauptloop auf, legt `/Extra/News` an, fordert ihn beim FM-Layout 3 an und kopiert pro Loop einen News-Snapshot in den Display-Renderer. `WifiClient` enthält Workersteuerung, NVS-Konfiguration und ein RSS-/Atom-Webformular. `DisplayDriver` besitzt einen dedizierten TEF6686-Newsfeed-Renderer. Die vollständige Entfernung erfordert daher mehrere zusammenhängende Quelländerungen; sie ist mit diesem Dokumentationseintrag noch nicht implementiert.


**Code-Commits auf `dev/first-build-preparation`:**
- `e4d020d` – News-Worker-/Webkonfiguration aus `WifiClient` entfernt; alte NVS-Schlüssel werden bereinigt.
- `7cb0dac` – News-Schnittstellen und Member aus `WifiClient.h` entfernt.
- `671cd11` / `f3fe0e0` – Newsfeed-Renderer und News-Snapshot aus Display-API entfernt.
- `e5ad1de` / `32191b8` – Newsfeed-Menüeintrag und ID entfernt.
- `ba9f5db` – News-Service-Aufrufe, Snapshot und Layoutauswahl im Hauptsketch entfernt.
- `2a8c0b6` / `e45b8b4` – `NewsService.cpp` und `NewsService.h` gelöscht.

**Wichtige Einordnung:** News ist aus dem aktiven Code entfernt. Das beseitigt den News-Worker als möglichen Last-/WLAN-Auslöser, beweist aber nicht, dass der frühere Task-Watchdog-Reset ausschließlich durch News verursacht wurde. Weather-Lifecycle und der separate Brownout-Befund bleiben eigenständige Stabilitätsprüfpunkte.


## Übergabe für die nächste Sitzung – Stabilität vor Gerätetest (22.12.2026)

Die verbindliche, konsolidierte Arbeitsübergabe liegt in `docs/NEXT_SESSION_HANDOFF.md`. Sie beschreibt den bestätigten Weather-Lifecycle-Befund, den noch nicht implementierten Zustandsautomaten, die offenen Memory-/Task-Audits, Reset-/Brownout-Abgrenzung und die Testfreigaberegel.

- [x] Nutzerentscheidung dokumentiert: keine halben Sachen und kein vorschneller Gerätetest.
- [x] Logs werden erst angefordert, wenn nach statischer Prüfung eine konkrete Runtime-Frage verbleibt.
- [x] News-Entfernung als abgeschlossen und Weather-Lifecycle als weiterhin offen festgehalten.
- [ ] Weather-Aufrufpfade und UI-Übergänge vollständig prüfen.
- [ ] Weather-Worker-Zustandsautomat entwerfen und race-sicher implementieren.
- [ ] Weitere Nicht-Decoder-Memory-/Task-Prüfung abschließen.
- [ ] Buildstatus vom Nutzer abwarten; keine Actions/Builds durch den Assistenten.
- [ ] Gerätetest erst nach statischer Abschlussprüfung und verifiziertem Compile-Stand freigeben.

**Nächster Startpunkt:** Paket A aus `docs/NEXT_SESSION_HANDOFF.md` – vollständige Weather-Aufrufpfade und UI-Zustandsübergänge lesen. In diesem Übergabeschritt wurden keine Firmwaredateien geändert.


## 26. Branch-HEAD-Abgleich und Korrektur des Weather-Aufrufpfads (22.12.2026)

Der Audit wurde gegen `firetvstick2k2-afk/Galaxy-OS`, Branch `dev/first-build-preparation`, HEAD `e903c056e095c5621a565ba703c608874b0ad40c` abgeglichen. Der ältere Repository-Header `Mini_OS` war veraltet und wurde korrigiert.

- [x] Aktiver Weather-Einstieg: PROGRAMME-Seite 46, Auswahl 6 → Seite 18; dort `wifi.ensureStarted()` und `wifi.requestWeather()`.
- [x] Weather-Exit über ShortPress: Seite 18 → Seite 46; LongPress schließt das Menü und setzt Seite 0.
- [x] Beide Exit-Pfade geben den sticky gesetzten `weatherRequested_`-Demand aktuell nicht frei.
- [x] Der vermeintliche zweite Einstieg im Main-Menu-Adapter ist mit dem aktuellen `targetPages`-Array nicht erreichbar, da dieses keinen Wert 18 enthält.
- [x] Web-Konfigurationsspeichern ruft nach erfolgreichem `setPostalCode()` zusätzlich `requestWeather()` auf; damit kann ein Worker unabhängig von der sichtbaren Wetterseite anlaufen.
- [x] Im Hauptloop selbst wurde kein wiederholter `requestWeather()`-Aufruf gefunden. Die frühere gegenteilige Notiz in Abschnitt 22 ist korrigiert.
- [x] WLAN-Disconnect-/Moduspfade können weiterhin synchron bis zum Worker-Ende warten; `portMAX_DELAY` bleibt ein bestätigter Befund.
- [ ] Vollständige Navigation-/Overlay-/Suspend-Prüfung abschließen.
- [ ] Weather-Demand-Lease und nicht-blockierenden Lifecycle implementieren, einschließlich sicherer WLAN-Suspend-/Modewechsel-Sequenz.
- [ ] Task-Completion-/Restart-Fenster formal absichern.
- [ ] Danach Gesamt-Audit und Build-Gate gemäß `docs/NEXT_SESSION_HANDOFF.md`.

**Quellcode unverändert.** Dieser Eintrag dokumentiert ausschließlich den statischen Audit und die Korrektur einer veralteten Audit-Aussage.


## 27. Weather – gemeinsam genutzter Zustand und UI-Lease (22.12.2026)

Zusätzlich zum Aufrufpfad wurde der Zugriff auf WeatherService-Zustand aus Hauptloop/Webserver und Worker geprüft.

- [x] Der Weather-Renderer wird nur bei geöffnetem Menü über Seite 18 dargestellt. Die UI-Lease muss daher aus `menuOpen && menuPage == 18` abgeleitet werden.
- [x] `snapshot_` besitzt einen eigenen Critical-Section-Schutz (`snapshotMux_`).
- [x] `stopRequested_`, `wifiConnected_` und `refreshRequested_` werden taskübergreifend verwendet, sind aktuell aber lediglich als `volatile bool` deklariert.
- [x] `refreshRequested_` hat Schreibzugriffe sowohl aus dem Hauptloop/Webserver-Kontext als auch aus dem Worker.
- [x] `postalCode_` kann durch `setPostalCode()` beschrieben werden, während der Worker denselben Puffer für den Wetterabruf liest. Ohne atomaren Snapshot oder Synchronisierung besteht eine mögliche Race-/Inkonsistenzstelle.
- [ ] Gemeinsame Flags durch klar definierte atomare/geschützte Zustandsübergänge ersetzen; nicht pauschal `volatile` als Thread-Sicherheit behandeln.
- [ ] PLZ-/Konfigurationsdaten als konsistenten Snapshot mit Generation/Refresh-Markierung an den Worker übergeben.
- [ ] Worker-Completion und Task-/Semaphore-Besitz einem einzigen Lifecycle-Koordinator zuordnen.
- [ ] Neue Workerstarts bis zur bestätigten Completion und einem sicheren Retire-/Retry-Fenster sperren.

**Hinweis:** Dies sind statisch nachgewiesene gemeinsame Zugriffspfade und daraus abgeleitete Risiken; ein Runtime-Datenrennen wurde nicht gemessen.


## 30. Gesamt-Audit-Checkpoint – aktueller Galaxy-OS-HEAD (22.12.2026)

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Geprüfter HEAD:** `98c529fd505de3abf7f49b5155722be6bf30b64e`

### Aktuelle Quellstände erneut verifiziert

| Datei | Blob-SHA |
|---|---|
| `src/system/MemoryManager.cpp` | `2cc6df45ed94ddd113f9a390b9a4b7544279d5b9` |
| `src/system/MemoryManager.h` | `7a806a10020ff084f3cc2f445570c99c7e2671fa` |
| `src/digital/ftx/FtxMemoryBridge.cpp` | `770da969109d03748023e4056072df93c9056ec4` |
| `src/network/NetworkWorkerCoordinator.cpp` | `6948f9b4bd0183020138b632ba5b3477436084c2` |
| `src/weather/WeatherService.cpp` | `33808d3508a51dbebe659c71d518f054decf4a8f` |
| `src/logo/StationLogoClient.cpp` | `3628c99079548269402959bfadd6d5bac5ec7440` |

### Bestätigte MemoryManager-Eigenschaften

- [x] Heap-Snapshots lesen PSRAM und internes SRAM getrennt: total, free, largest free block und minimum free.
- [x] Fragmentierung wird als Verhältnis `1 - largest_free/free` je Heap-Region ausgegeben.
- [x] Wrapper-Allokationen werden getrennt nach internem RAM, PSRAM und sonstigen Capabilities bilanziert.
- [x] Modul-/Allokationspeaks, Fehler, Tracker-Überlauf und nicht zugeordnete Freigaben werden protokolliert.
- [x] FTX-Bridge leitet malloc/calloc/free über MemoryManager weiter und erhält die ursprüngliche Capability-Auswahl.
- [x] Weather- und StationLogo-Worker protokollieren eigene Stack-HWM-Werte nach Lastphasen; die zentrale periodische HWM-Zahl misst weiterhin nur den aufrufenden Loop-Task.
- [x] NetworkWorkerCoordinator lässt höchstens einen der beiden speicherintensiven App-Netzwerkworker gleichzeitig starten; Weather erhält bei sichtbarer Wetterseite Priorität.
- [x] Weather-Control-State und PLZ-Konfiguration werden im aktuellen Quellstand über Critical-Section-Snapshots/Generationen geschützt. Die ältere volatile-/PLZ-Race-Notiz in Abschnitt 27 ist ein historischer Vorbefund.
- [x] Worker-Completion wird veröffentlicht, der Worker suspendiert sich, und der Loop-Koordinator löscht den suspendierten Task extern.

### Weiterhin relevante Grenzen und Risiken

- [ ] `uxTaskGetStackHighWaterMark(nullptr)` im zentralen MemoryManager misst nur den aufrufenden Task, nicht alle Tasks.
- [ ] Die 64 Tracker-Slots sind eine feste Obergrenze. Bei voller Tabelle wird eine neue Wrapper-Allokation zurückgewiesen und freigegeben. Die maximale Gleichzeitigkeit muss anhand aller aktiven Call-Sites bewertet werden.
- [ ] `MemoryManager::deallocate()` zählt nicht registrierte Pointer als `untrackedFrees`, ruft danach aber trotzdem `heap_caps_free()` auf. Die API verlangt ausschließlich Wrapper-eigene Pointer; alle Call-Sites und doppelte Freigaben sind abschließend zu prüfen.
- [ ] Arduino-String/Json, HTTP/TLS, Preferences, Framework-/lwIP-Tasks und FreeRTOS-Objekte erscheinen nicht vollständig im Modul-Tracker. System-Heap-Snapshots bleiben die maßgebliche Gesamtbilanz.
- [ ] Angeforderte Task-Stackgrößen beweisen nicht den tatsächlichen Bedarf; Reserve ist nur über Runtime-HWM auf Zielhardware verifizierbar.
- [ ] Globale/statische Objektgrößen, Display-Sprite-/Framebuffer-Reservierungen, temporäre Netzwerkspitzen und Heap-Fragmentierung unter realer Funktionslast sind noch nicht vollständig quellenübergreifend abgeschlossen.
- [ ] Keine pauschale Verkleinerung von Task-Stacks oder Tracker-Kapazitäten ohne belastbare Laufzeitwerte.

### Scope-Schutz

- [x] FTX- und AudioCapture-Worker-/Decoder-Lifecycle bleibt gemäß Nutzerentscheidung eingefroren; keine Änderungen an Decoder-Algorithmen, Audio-Sampling, FFT oder Waterfall.
- [x] Dual-Boot, Partitionen und App-Slot-Kapazität sind nicht Teil dieses RAM-/Heap-Audits. Nutzerbestätigung: 3,5 MB je App-Slot, Image unter 2 MB; Dual Boot Manager prüft Flash-Kompatibilität selbst vor dem Schreiben.
- [ ] Nicht-Decoder-Worker, globale Ressourcen, FileManager-/Logo-Restpfade und alle Wrapper-Call-Sites weiter vollständig inventarisieren.
- [ ] Konsolidierte Risiko-/Maßnahmenliste mit Priorität erstellen; nur konkrete, sichere Quellprobleme in zusammenhängenden Paketen ändern.
- [ ] Gerätelog-Auswertung für Heap, largest block, min-free und Worker-HWM erfolgt erst nach Abschluss der statischen Vorarbeiten und Nutzerfreigabe.

**Verifikationsgrenze:** Statische Quellcodeprüfung. Keine Firmwaredateien geändert, keine Actions/Builds gestartet und keine Hardwaretests ausgeführt.
