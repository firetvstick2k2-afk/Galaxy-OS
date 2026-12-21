# Dependency and external-library audit

Branch: `dev/first-build-preparation`  
Status: Phase 1 – static inventory only  
Last updated: 2026-12-21

## Scope and safety

This document records external framework/library dependencies that can influence constructors, task creation, timers, callbacks, heap use and runtime resource ownership.

- [x] Only the branch `dev/first-build-preparation` was inspected.
- [x] No firmware source was changed.
- [x] No build, GitHub Actions run, or flash was started.
- [ ] Do not infer runtime task counts or memory behavior from dependency names alone.
- [ ] Resolve exact dependency revisions before claiming that a third-party implementation has been audited.

## Mini_OS build and dependency declarations

### Arduino platform

Source: `firmware/ats-mini-os/sketch.yaml`  
Blob SHA: `75185f748d97ae36c3fb0714b9911ac0e1915e8c`

- [x] Both profiles `esp32s3-ospi` and `esp32s3-qspi` declare Arduino-ESP32 platform `3.3.12`.
- [x] Both profiles use the Espressif Arduino package index.
- [x] The sketch manifest does **not** contain a `libraries:` section. The core platform is pinned, but external library versions are not declared there.

### Manual compile workflow dependency installation

Source: `.github/workflows/ats-mini-os-first-compile.yml`  
Blob SHA: `77e75c59c4ed65ec34e7f1aec6845037b41438ff`

The workflow currently:
- [x] Installs ESP32 core `esp32:esp32@3.3.12`.
- [x] Installs PU2CLR SI4735 via `arduino-cli lib install --git-url https://github.com/pu2clr/SI4735`.
- [x] Installs LovyanGFX via `arduino-cli lib install --git-url https://github.com/lovyan03/LovyanGFX`.
- [x] Installs ArduinoJson by unversioned library name `ArduinoJson`.
- [x] Copies the installed LovyanGFX and ArduinoJson source trees into the sketch `src/vendor` tree at workflow runtime, and copies SI4735.cpp to `src/vendor/SI4735Library.cpp`.
- [x] Applies a `sed` source patch to the staged SI4735 implementation, initializing `mjd`, `day`, `month` and `year` to zero in `getRdsDateTime()`.
- [x] The SI4735 and LovyanGFX Git URL installs do not specify a tag, release, or commit SHA. ArduinoJson is also installed without a version constraint.

**Assessment:** the exact external source revision used by a future workflow run is not reproducibly fixed by the current workflow. The SI4735 source patch also means the compiled copy is not byte-identical to the installed upstream source. This is a dependency reproducibility and auditability risk; it is not evidence of a current memory leak or a cause of historical resets.

### Comparison with ATS Mini Dev dependency manifest

Source: `ats-mini/sketch.yaml` in `firetvstick2k2-afk/ats-mini-dev`, branch `development`  
Blob SHA: `36ff02e8ff01b07ac52f90b1873ea266eefd0ed1`

ATS Mini Dev explicitly declares:
- [x] Arduino-ESP32 `3.3.12`
- [x] PU2CLR SI4735 `2.1.8`
- [x] LovyanGFX `1.2.32`
- [x] Async TCP `3.5.0`
- [x] ESP Async WebServer `3.12.1`
- [x] NTPClient `3.2.1`
- [x] ArduinoJson `7.4.2`

The ATS manifest is a useful version-declaration reference. It does not prove that Mini_OS uses every ATS library, nor that the versions are automatically interchangeable. Mini_OS's actual include/call graph must decide which dependencies apply.

## Constructor and global-object consequences

### SI4735 inheritance chain

Sources:
- `firmware/ats-mini-os/ats-mini-os.ino`, Blob `688820a6686f8d09967bdab81a30ea33bad00dbb`
- `firmware/ats-mini-os/src/radio/RadioCore.h`, Blob `a1030f88dd861a3f1e48f99acb2c7fb122205d9e`
- `firmware/ats-mini-os/src/tuner/TunerDriver.h`, Blob `06604753bcbee34896653ab6c733b58991442f39`
- `firmware/ats-mini-os/src/tuner/TunerDriver.cpp`, Blob `1753b49c7db593db80ef214ede19fb24c8aa3923`

- [x] The `.ino` declares global `RadioCore radio` before `setup()`.
- [x] `RadioCore` contains `TunerDriver tuner_` as a member.
- [x] `TunerDriver` contains `TunerSI4735 radio_` as a member.
- [x] `TunerSI4735` publicly inherits from external `SI4735`; no explicit constructor is declared in the adapter, so the base default constructor is invoked during global object construction.
- [x] The visible SI4735 hardware/I²C setup is deferred to `TunerDriver::begin()` from the boot sequence.
- [ ] The actual SI4735 base constructor implementation and any allocations/registrations it performs remain unverified because the workflow does not pin the Git revision it installs.

**Assessment:** the SI4735 base constructor is part of the pre-`setup()` global-construction path. Its resource behavior cannot be safely classified until the exact source revision is fixed and inspected.

### LovyanGFX

- [x] A global `DisplayDriver display` is constructed before `setup()`.
- [x] `DisplayDriver` owns its LovyanGFX device and sprite objects as members.
- [x] The project-level audit already established that display initialization and sprite framebuffer allocation are requested later from `DisplayDriver::begin()`, not merely by declaring the sprite wrapper.
- [ ] The exact LovyanGFX constructor implementation and any hidden allocations must be checked against a pinned version. The current workflow follows an unpinned Git URL.

## Findings and follow-up

- [x] Platform version fixed at Arduino-ESP32 3.3.12 for both profiles.
- [x] Mini_OS external library declarations absent from `sketch.yaml`.
- [x] Workflow installs SI4735 and LovyanGFX from unpinned Git URLs and ArduinoJson without a version.
- [x] Workflow stages vendor sources and applies a local SI4735 source patch at runtime.
- [x] Global SI4735 inheritance chain reaches the external base constructor before `setup()`.
- [ ] Identify and record exact upstream commit IDs/tags for SI4735 and LovyanGFX that the project intends to use. This is a future reproducibility change, not authorized as part of this audit.
- [ ] Decide whether to declare library versions in `sketch.yaml` or pin workflow installs to immutable commit IDs; do not change build behavior during Phase 1.
- [ ] Inspect SI4735 constructor, LovyanGFX constructors and relevant Arduino-ESP32 core constructors only after exact revisions are known.
- [ ] Inventory the remaining core-provided services (WiFi, WebServer, Preferences, LittleFS, HTTPClient, timers/events) against the exact Arduino-ESP32 3.3.12 source, distinguishing application-created tasks from framework-internal tasks.
- [ ] Revisit actual runtime task/heap measurements in the later instrumentation phase.

## Important boundary

This audit is static. No source was modified, no dependency was installed, no build was run, no GitHub Actions workflow was triggered, and no device was flashed. No conclusion is made that unpinned dependencies caused the previously reported resets.


## Arduino-ESP32 3.3.12 – hidden network event worker

Inspected upstream source at the exact platform tag `espressif/arduino-esp32` `3.3.12`:

- `libraries/Network/src/NetworkEvents.cpp`
- `libraries/Network/src/NetworkEvents.h`
- `libraries/Network/src/NetworkManager.cpp`
- `libraries/Network/src/NetworkManager.h`
- `libraries/WiFi/src/WiFiGeneric.cpp`

Relevant upstream source locations:
- `NetworkEvents.cpp`: `initNetworkEvents()` around lines 46–93; worker loop around 115–153; destructor around 20–44; event callback registration around 173–185.
- `NetworkManager.cpp`: `NetworkManager::begin()` around lines 28–37.
- `WiFiGeneric.cpp`: `wifiLowLevelInit()` around lines 276–340; `espWiFiStop()` around lines 376–389; `WiFiGenericClass::mode()` around lines 609–650.

Findings:
- [x] Mini_OS calls `WiFi.onEvent()` during `WifiClient::begin()` through its one-time power-event registration. The Arduino Network event callback list stores registrations in a `std::vector`; these registrations can therefore allocate before WiFi is activated.
- [x] On the first transition from WiFi mode NULL/OFF to an active mode, Arduino-ESP32 calls `wifiLowLevelInit()`, which calls `Network.begin()`.
- [x] `NetworkManager::begin()` calls `initNetworkEvents()`.
- [x] `initNetworkEvents()` allocates an event group, a queue with 32 pointer slots, a mutex and an Arduino event-dispatch task.
- [x] The Arduino event-dispatch task is created with `xTaskCreateUniversal()`; the default `ARDUINO_NETWORK_EVENT_TASK_STACK_SIZE` in this core source is 4096 bytes.
- [x] The worker waits indefinitely on the queue and dispatches registered callbacks. Each posted Arduino event is separately allocated with `new(std::nothrow)` and released with `delete` after dispatch.
- [x] Mini_OS `WifiClient::suspend()` ultimately calls `WiFi.mode(WIFI_OFF)`. In Arduino-ESP32, this stops/deinitializes the WiFi driver and removes the WiFi system callback, but the inspected WiFi shutdown path does not destroy the global `Network` object or invoke `NetworkEvents::~NetworkEvents()`.
- [x] The event worker's normal loop is indefinite; the only explicit task deletion found in this class is in the `NetworkEvents` destructor. No normal WiFi-off stop/sentinel path was found in the inspected source.
- [x] Therefore, after the first actual WiFi activation, the Arduino event-dispatch worker and its queue/group/mutex can remain resident even after Mini_OS suspends WiFi. This is a persistent framework service, not a task leak proven by itself.
- [x] Inspect the ESP-IDF default event-loop task and Wi-Fi driver lifecycle; see the sections below. Effective stack configuration is further refined in the builder-config audit.
- [ ] Verify whether the core tag's default 4096-byte Arduino event-task stack is overridden by the selected ESP32-S3 build configuration; no override has been established in this audit.
- [ ] Include this framework worker in later task-count/stack-HWM measurements before and after the first WiFi activation and after repeated suspend/resume cycles.

**Lifecycle implication:** Mini_OS's own `WifiClient::suspend()` can stop the radio/network interface without returning the Arduino core's event-dispatch infrastructure to the pre-WiFi task baseline. Later memory/task comparisons must distinguish this one-time persistent framework worker from application News/Weather/decoder workers.

**Boundary:** this is a source-level finding against the pinned Arduino-ESP32 3.3.12 tag. It does not establish that the persistent worker caused earlier resets, nor does it quantify the WiFi driver's full memory footprint.


## Arduino-ESP32 3.3.12 – synchronous WebServer and HTTPClient paths

Inspected upstream tag `3.3.12`:
- `libraries/WebServer/src/WebServer.cpp`
- `libraries/Network/src/NetworkServer.cpp`
- `libraries/HTTPClient/src/HTTPClient.cpp`

- [x] Mini_OS's `WebServer` is the synchronous Arduino `WebServer` implementation, not the separate ESP Async WebServer library.
- [x] `WebServer::begin()` delegates to `NetworkServer::begin()`; request processing is performed by `WebServer::handleClient()`.
- [x] Mini_OS calls `server_.handleClient()` from `WifiClient::update()`, so request parsing/handlers execute through the regular update path, not through an application-created WebServer task.
- [x] No `xTaskCreate`/task-handle creation path was found in the inspected `WebServer.cpp` or `NetworkServer.cpp` implementation.
- [x] The inspected `HTTPClient.cpp` provides synchronous `begin()`/request methods such as `GET()`; no application worker is created by those calls in this file.
- [ ] The underlying ESP-IDF/lwIP socket and network-driver infrastructure remains a separate framework layer and must not be mistaken for an application HTTP worker.

**Assessment:** distinguish the persistent Arduino Network event-dispatch task from Mini_OS's synchronous WebServer request handling. News/Weather HTTP calls still run in the context of their own Mini_OS workers where those services invoke HTTPClient; HTTPClient itself is not evidence of another independent task.

## ESP-IDF 5.5 – Default Event Loop, lwIP and Wi-Fi driver lifecycle

### Exact framework family

The Arduino-ESP32 3.3.12 package manifest (package/package_esp32_index.template.json, tag 3.3.12) selects the bundled esp32-arduino-libs package version idf-release_v5.5-b774170f-v3. This identifies the ESP-IDF 5.5 release family. The upstream source paths below were inspected at ESP-IDF tag v5.5. The repository does not contain the effective generated ESP32-S3 sdkconfig; build-specific Kconfig overrides are therefore not claimed as verified.

### Two distinct event workers

Sources:
- Arduino-ESP32 3.3.12 libraries/Network/src/NetworkEvents.cpp
- Arduino-ESP32 3.3.12 libraries/Network/src/NetworkManager.cpp
- ESP-IDF v5.5 components/esp_event/default_event_loop.c
- ESP-IDF v5.5 components/esp_system/include/esp_task.h
- ESP-IDF v5.5 components/esp_system/Kconfig

- [x] NetworkEvents::initNetworkEvents() calls esp_event_loop_create_default() before creating the Arduino-specific arduino_events task.
- [x] The ESP-IDF default event loop creates its own task named sys_evt; it is separate from Arduino's arduino_events task.
- [x] The default event-loop task uses ESP_TASKD_EVENT_STACK, ESP_TASKD_EVENT_PRIO and core 0 in the inspected ESP-IDF v5.5 source.
- [x] Generic ESP-IDF v5.5 Kconfig default is 2304 bytes, but the Arduino ESP32-S3 builder configuration overrides it to 2048 bytes (see the later builder-config correction).
- [x] Stack formula: ESP_TASKD_EVENT_STACK adds TASK_EXTRA_STACK_SIZE (0 with CONFIG_NEWLIB_NANO_FORMAT, otherwise 512 bytes) and adds another 2048 bytes when CONFIG_LWIP_TCPIP_CORE_LOCKING is enabled. The package builder config sets the base to 2048 bytes; the resulting expected stack is 2560 bytes when core locking remains at its ESP-IDF default n. Exact generated sdkconfig is still not extracted.
- [x] The Arduino event task separately defaults to 4096 bytes through ARDUINO_NETWORK_EVENT_TASK_STACK_SIZE; a repository-wide source search found no project override. The core permits a compile-time override.
- [x] No call to esp_event_loop_delete_default() occurs in the inspected Arduino Wi-Fi OFF/deinit path. The default sys_evt loop is therefore not torn down by WiFi.mode(WIFI_OFF) in this path.
- [x] The Arduino NetworkEvents object also has no normal Wi-Fi-off destructor path; its arduino_events task, event group, queue and mutex remain resident after first initialization.

### lwIP TCP/IP task

Sources:
- Arduino-ESP32 3.3.12 libraries/Network/src/NetworkManager.cpp
- ESP-IDF v5.5 components/esp_netif/lwip/esp_netif_lwip.c
- ESP-IDF v5.5 ESP-NETIF API documentation

- [x] NetworkManager::begin() calls esp_netif_init() once through a static initialization guard.
- [x] ESP-NETIF initializes the underlying TCP/IP stack; the lwIP initialization path starts the TCP/IP core thread.
- [x] ESP-IDF v5.5 documents esp_netif_deinit() as not supported yet. The Arduino Wi-Fi OFF path does not deinitialize the TCP/IP stack.
- [x] The lwIP TCP/IP task is therefore another persistent framework task after the first network initialization, independent of whether the Wi-Fi radio is currently on.
- [ ] Verify the effective CONFIG_LWIP_TCPIP_TASK_STACK_SIZE and core-affinity values from the actual ESP32-S3 package configuration; the documented generic default must not be mistaken for a verified project value.

### Wi-Fi driver task and resource release

Sources:
- Arduino-ESP32 3.3.12 libraries/WiFi/src/WiFiGeneric.cpp
- ESP-IDF v5.5 components/esp_wifi/include/esp_wifi.h
- ESP-IDF v5.5 components/esp_wifi/Kconfig

- [x] First Wi-Fi activation calls esp_wifi_init(), which creates the Wi-Fi driver task and initializes driver resources.
- [x] On the OFF transition, Arduino calls esp_wifi_stop(), then wifiLowLevelDeinit().
- [x] wifiLowLevelDeinit() unregisters Wi-Fi event handlers, destroys the default STA/AP netif instances and calls esp_wifi_deinit().
- [x] The ESP-IDF API explicitly describes esp_wifi_deinit() as freeing resources allocated by esp_wifi_init() and stopping the Wi-Fi task. Static Wi-Fi RX/TX buffers are also documented as released at deinit.
- [x] Therefore the Wi-Fi driver task is expected to stop and its driver-owned allocations to be released on a successful Arduino WIFI_OFF transition. Do not classify that driver task as permanently resident.
- [x] This does not delete the ESP-IDF sys_evt default event loop, the Arduino arduino_events task, or the lwIP TCP/IP core task.

### Lifecycle classification after first Wi-Fi activation followed by OFF

| Resource | After successful WIFI_OFF | Classification |
|---|---|---|
| Arduino arduino_events task + queue/group/mutex | Remains | Persistent Arduino framework service |
| ESP-IDF sys_evt default event-loop task | Remains | Persistent ESP-IDF framework service |
| lwIP TCP/IP core task | Remains; ESP-NETIF deinit unsupported | Persistent network-stack service |
| Wi-Fi driver task | Stopped by esp_wifi_deinit() | Expected temporary resource |
| Default STA/AP netif instances | Destroyed by Arduino deinit path | Expected released resources |
| Wi-Fi event-handler registrations | Unregistered by Arduino deinit path | Expected released registrations |

Assessment: after the first WLAN activation and subsequent OFF, Mini_OS should not expect to return to its pre-network task baseline. At least the Arduino event worker, ESP-IDF default event-loop worker and lwIP TCP/IP core task remain part of the framework runtime. The Wi-Fi driver task itself is designed to stop on deinit. This is a lifecycle/resource accounting result, not evidence of a leak or proof of the cause of earlier resets.

ATS Mini-OS design implication: the application should own and stop its own services (News, Weather, TCP remote, scanners and other feature workers) in a coordinated order. Framework-global event and TCP/IP infrastructure must be measured and budgeted as persistent system services unless a supported framework teardown path exists. We must not manually delete framework tasks or call internal destructors as a shortcut.

### Remaining Phase-1 checks

- [ ] Extract the generated sdkconfig from the exact Arduino-ESP32 3.3.12 package for both OSPI and QSPI profiles to close the remaining artifact-level verification.
- [x] Record upstream builder defconfig values for event-loop stack, lwIP stack/affinity, Wi-Fi buffers and SPIRAM Wi-Fi/lwIP allocation preference (see correction section below).
- [ ] Verify the final generated CONFIG_LWIP_TCPIP_CORE_LOCKING and CONFIG_NEWLIB_NANO_FORMAT values from the package's sdkconfig.
- [ ] Include the three persistent network framework tasks in later before/after task-count and stack-HWM measurements.
- [ ] Measure Wi-Fi driver resources before activation, while active and after successful OFF/deinit on hardware.
- [ ] Continue the remaining Phase-1 inventory; no framework teardown or firmware changes are authorized by this audit.

Boundary: static source audit only. No firmware source changed, no build or GitHub Actions run started, and no device was flashed.


## Correction – ESP32-S3 package builder defconfig values (2026-12-21)

The earlier comparison used generic ESP-IDF defaults (event loop 2304 bytes, lwIP TCP/IP stack 3072 bytes). That was too generic for the Arduino ESP32-S3 package: Espressif's upstream Arduino library builder supplies explicit overrides.

Evidence inspected:
- Arduino-ESP32 3.3.12 package manifest: selects `esp32-arduino-libs-idf-release_v5.5-b774170f-v3`; package archive SHA-256 `6650b01ec53cb746cc0e6c7d92b31bffb256617bce552d86e6b24d20dc836121`.
- Matching upstream release asset was published 2026-09-16.
- Upstream builder configuration snapshot `espressif/esp32-arduino-lib-builder` commit `d523be75f992c131930adeac7580e8d2bab9a825`, dated 2026-09-15, immediately before that package asset publication.
- Builder recipe `build.sh` combines `defconfig.common`, `defconfig.esp32s3`, debug config and target feature configs; the ESP32-S3 IDF library build also applies `qio`, `80m` and `qio_ram`. Memory variants include OPI RAM variants too.
- Relevant source files: `configs/defconfig.common`, `configs/defconfig.esp32s3`, `configs/defconfig.qio_ram`, `configs/defconfig.opi_ram`, `configs/builds.json`.

Builder-config findings:
- [x] `CONFIG_ESP_SYSTEM_EVENT_TASK_STACK_SIZE=2048` (not generic default 2304).
- [x] `CONFIG_LWIP_TCPIP_TASK_STACK_SIZE=4096` (not generic default 3072).
- [x] `CONFIG_LWIP_TCPIP_TASK_AFFINITY_CPU0=y`.
- [x] `CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM=8`, `CONFIG_ESP_WIFI_STATIC_TX_BUFFER_NUM=8`, `CONFIG_ESP_WIFI_CACHE_TX_BUFFER_NUM=16`.
- [x] ESP32-S3 target config enables `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y` and `CONFIG_SPIRAM=y`.
- [x] The QIO/OPI memory config files change PSRAM boot/mode details, not the event-loop or lwIP stack overrides; the common and ESP32-S3 values therefore apply to both package memory variants at the builder-config level.
- [x] ESP-IDF v5.5 Kconfig default for `CONFIG_LWIP_TCPIP_CORE_LOCKING` is `n`; builder configs inspected do not override it.
- [x] ESP-IDF v5.5 `esp_task.h` adds `TASK_EXTRA_STACK_SIZE` (512 bytes unless Newlib nano is enabled) to event-loop and lwIP task stack values. Based on the builder's Newlib configuration and core-locking default, expected stacks are 2560 bytes for `sys_evt` and 4608 bytes for lwIP TCP/IP, pending artifact-level sdkconfig confirmation.
- [ ] Extract and inspect the actual generated `sdkconfig` packaged for the exact `b774170f-v3` archive; the builder snapshot is strongly time-aligned with the release asset but is not itself the generated sdkconfig.
- [ ] Confirm whether the Arduino package's selected OSPI/QSPI prebuilt variants carry any generated configuration differences beyond the PSRAM mode.

**Interpretation:** this is a correction to the earlier generic stack estimate, not evidence that a worker is leaking. The Wi-Fi/lwIP PSRAM allocation preference is relevant to future heap/PSRAM measurements; it does not prove that every Wi-Fi/lwIP allocation lands in PSRAM.


## Additional ESP-IDF / FreeRTOS system workers

Sources inspected against ESP-IDF v5.5:
- `components/esp_system/esp_ipc.c`
- `components/freertos/FreeRTOS-Kernel-SMP/tasks.c`
- `components/freertos/FreeRTOS-Kernel-SMP/timers.c`
- `components/freertos/config/include/freertos/FreeRTOSConfig.h`
- `components/freertos/FreeRTOS-Kernel-SMP/portable/xtensa/include/freertos/portmacro.h`
- `components/esp_timer/src/esp_timer.c`
- `components/esp_timer/Kconfig`
- `components/freertos/Kconfig`

### IPC workers

- [x] `esp_ipc_init()` is a static constructor in `esp_ipc.c`; it creates one pinned `ipcX` task for each configured core before normal application execution.
- [x] On the dual-core ESP32-S3 configuration, this means `ipc0` and `ipc1`.
- [x] Both workers wait indefinitely on task notifications and remain resident to service inter-processor calls.
- [x] Builder common config sets `CONFIG_ESP_IPC_TASK_STACK_SIZE=2048`; compiler optimization is Size, so the IPC source selects exactly that stack size (the +256-byte debug/no-optimization branch does not apply).
- [x] The IPC mutex and acknowledgement semaphores use static storage in this source.
- [x] These are persistent system tasks, not WLAN-owned workers; WLAN OFF does not remove their role.

### Idle workers

- [x] FreeRTOS SMP creates one idle task per core at scheduler start; the second core receives a passive idle task.
- [x] Builder common config sets `CONFIG_FREERTOS_IDLE_TASK_STACKSIZE=1024`.
- [x] ESP32 Xtensa FreeRTOS defines `StackType_t` as `uint8_t`; therefore these stack depths are byte counts in this port.
- [x] The two idle tasks are permanent scheduler infrastructure and must be included in the baseline task count.

### FreeRTOS software timer worker

- [x] ESP-IDF Kconfig defaults `CONFIG_FREERTOS_USE_TIMERS` to enabled; FreeRTOSConfig maps it to `configUSE_TIMERS`.
- [x] The ESP32-S3 builder config sets `CONFIG_FREERTOS_TIMER_TASK_STACK_DEPTH=3120`; with the Xtensa `StackType_t=uint8_t`, this is a 3120-byte stack.
- [x] FreeRTOS creates the `Tmr Svc` task during scheduler startup if the timer implementation's `xTimerCreateTimerTask()` is linked.
- [x] ESP-IDF Kconfig notes that this implementation is normally linked when software-timer APIs are used; with trace facility plus event groups there are special cases that can also pull it in. Mini_OS's Arduino NetworkEvents path uses event groups, and the builder config enables trace facility.
- [ ] Confirm from the exact final link map or runtime task list whether `Tmr Svc` is present in the Mini_OS firmware; treat it as likely/conditional until verified.

### ESP Timer worker

- [x] Builder common config sets `CONFIG_ESP_TIMER_TASK_STACK_SIZE=8192`.
- [x] ESP-IDF adds `TASK_EXTRA_STACK_SIZE` to the timer task stack; with Newlib non-Nano configuration this is expected to be 512 bytes, giving 8704 bytes.
- [x] `esp_timer_init()` creates the `esp_timer` task, and the system-init registration is automatically linked when another component references ESP Timer APIs.
- [x] ESP Timer task is not identical to the FreeRTOS `Tmr Svc` task; both may coexist.
- [ ] Audit whether any Mini_OS or linked vendor/core component references ESP Timer APIs and therefore pulls in `esp_timer_init_os`; until then classify the 8704-byte worker as conditional, not guaranteed.

### Task inventory impact

The persistent system baseline is larger than the three WLAN-related tasks alone:
- [x] Two idle tasks: 1024 bytes each.
- [x] Two IPC tasks: 2048 bytes each.
- [x] ESP-IDF `sys_evt`: expected 2560 bytes based on builder override plus task-extra stack, pending generated-sdkconfig verification.
- [x] lwIP TCP/IP: expected 4608 bytes based on builder override plus task-extra stack, pending generated-sdkconfig verification.
- [x] Arduino `arduino_events`: 4096-byte Arduino core default, absent a project override.
- [ ] FreeRTOS `Tmr Svc`: 3120 bytes if linked/created.
- [ ] ESP Timer `esp_timer`: 8704 bytes if ESP Timer API use pulls in initialization.

**Important:** stack reservation values are not equivalent to current stack usage. Later instrumentation must record each task's stack high-water mark and free internal heap/PSRAM separately. Do not sum conditional tasks into a claimed runtime baseline until verified from the actual firmware/task list.


## Phase 1 – gezielte Timer- und Task-Referenzprüfung im aktuellen Mini_OS-Branch (2026-12-21)

**Geprüfter Branch:** `dev/first-build-preparation`. Die folgenden Blob-SHAs beziehen sich auf die tatsächlich abgerufenen Dateien dieses Branches.

- [x] `ats-mini-os.ino` geprüft – Blob `688820a6686f8d09967bdab81a30ea33bad00dbb`: keine direkten Treffer auf ESP-Timer-/FreeRTOS-Timer- oder Task-Erzeugungs-APIs im geprüften Dateiinhalt.
- [x] `ClockService.cpp` geprüft – Blob `3df8eeb04c46786234e700adc15d254ada044c78`: keine direkten Treffer auf die gesuchten Timer-/Task-APIs.
- [x] `PerformanceManager.cpp` geprüft – Blob `fe7a158b571ab33632991c0dc98aac9bfa5476f0`: keine direkten Treffer auf die gesuchten Timer-/Task-APIs.
- [x] `EncoderInput.cpp` geprüft – Blob `432d2de58adcda1528d4bec1dd45eba18b50f322`: zwei GPIO-Interruptregistrierungen über `attachInterrupt()`; kein eigener Timer- oder Workerstart in den gefundenen Treffern.
- [x] `WifiClient.cpp` geprüft – Blob `e2e3bba44b000f1eb9375a73bbe1ac5b68642f44`: in diesem Suchlauf kein Timer-/Task-API-Treffer; der Treffer „News-Ticker“ ist nur UI-Text.
- [x] `NewsService.cpp` geprüft – Blob `733b7ec1362d3ad5a3b76d96e9924f087db505d3`: `xTaskCreatePinnedToCore()` startet den News-Worker; Task-Erzeugung ist bereits Teil des Worker-Lifecycle-Audits.
- [x] `WeatherService.cpp` geprüft – Blob `25cf78d2f7ad8b79967958ceb57c4d052bf99d21`: `xTaskCreatePinnedToCore()` startet `WeatherWorker` mit 12288 Byte angeforderter Stacktiefe; bereits im Worker-Lifecycle-Kontext zu berücksichtigen.
- [x] `AudioCaptureService.cpp` geprüft – Blob `a834fcfeb0e4c7f0a52e9f5d1617319279175101`: `xTaskCreatePinnedToCore()` startet `audio-capture`; außerdem wird `esp_timer_get_time()` zur Zeitmessung/Terminierung in der Task-Schleife verwendet.
- [x] `StationLogoClient.cpp` geprüft – Blob `89e3cca7c8cea35b8bfcba6562256002f7dcb97d`: kurzlebiger `stationLogo`-Task wird über `xTaskCreate()` gestartet; Lifecycle-Risiko bereits separat dokumentiert.
- [x] `FmPanoramaService.cpp` geprüft – Blob `40d762b84ce8a790f48c507f7b962c52ff82cf6c`: keine direkten Treffer auf die gesuchten Timer-/Task-APIs.

### ESP Timer – offene Einordnung

Der Aufruf von `esp_timer_get_time()` in `AudioCaptureService.cpp` belegt eine direkte Nutzung der ESP-Timer-Zeitbasis. Er allein beweist jedoch nicht, dass die separate Callback-Dispatch-Task `esp_timer` initialisiert und erstellt wird. Diese Unterscheidung bleibt ausdrücklich offen, bis der genaue ESP-IDF-5.5-Link-/Init-Pfad für die verwendete API-Referenz nachgewiesen ist.

- [ ] ESP-IDF-v5.5-Quellpfad für `esp_timer_get_time()` und die Systeminitialisierung von `esp_timer_init_os` gegeneinander prüfen.
- [ ] Feststellen, ob die bloße Referenz auf `esp_timer_get_time()` die ESP Timer Callback-Task in diesem konkreten Build einbindet oder ob dafür zusätzliche Timer-API-/Init-Referenzen erforderlich sind.
- [ ] Vollständige Branch-weite Suche nach Timer-APIs, Arduino `Ticker`, Hardwaretimer und Softwaretimer abschließen; dieser gezielte Dateisatz ist noch keine vollständige Quellbauminventur.
- [ ] Laufzeit-Taskliste/Linkmap später durch den Nutzer-Build oder Hardwaremessung ergänzen; keine Task-Präsenz allein aus einem API-Namen ableiten.

**Einordnung:** Die Suche bestätigt vorhandene Taskstarts in News, Weather, AudioCapture und StationLogoClient sowie GPIO-Interrupts am Encoder. Sie liefert noch keinen Nachweis für eine zusätzliche ESP-Timer-Callback-Task. Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Präzisierung – ESP Timer Zeitabfrage gegenüber Callback-Worker (ESP-IDF v5.5) (2026-12-21)

**Quellprüfung:** Espressif ESP-IDF Tag `v5.5`, nicht `master`.

- [x] `components/esp_timer/src/esp_timer_impl_systimer.c` geprüft: `esp_timer_get_time()` ist dort ein Alias auf `esp_timer_impl_get_time()`, das direkt den SYSTIMER-Zähler liest und in Mikrosekunden umrechnet.
- [x] `components/esp_timer/src/esp_timer.c` geprüft: Der separate Task `esp_timer` wird in `init_timer_task()` mit `xTaskCreatePinnedToCore()` angelegt; dies geschieht im vollständigen Initialisierungspfad `esp_timer_init()`.
- [x] `esp_timer_init_os` als Systeminitialisierungsfunktion der Stufe SECONDARY identifiziert. Der Quellkommentar erklärt, dass der Linker diese Initialisierung einbeziehen kann, wenn andere Komponenten ESP-Timer-APIs verwenden.
- [x] ESP-IDF Startup-Code geprüft: Systeminitialisierungsfunktionen werden aus den vom Linker gesammelten Init-Tabellen ausgeführt.
- [x] Frühere Formulierung präzisiert: Der einzelne Aufruf von `esp_timer_get_time()` in Mini_OS `AudioCaptureService.cpp` ist **kein Beleg**, dass der separate Callback-Dispatch-Task `esp_timer` existiert. Die Zeitabfrage nutzt den SYSTIMER-Zähler; der Task gehört zum separaten vollständigen Init-Pfad.
- [ ] Endgültig anhand der exakten Arduino-ESP32-3.3.12-Paket-Linkstruktur bzw. einer Nutzer-Linkmap bestätigen, ob das Objekt mit `esp_timer_init_os` im konkreten Mini_OS-Firmwareimage enthalten ist und ob `esp_timer_init()` tatsächlich ausgeführt wird.
- [ ] Erst nach diesem Nachweis den bedingten 8704-Byte-Stack des `esp_timer`-Tasks in eine tatsächliche Task-Baseline aufnehmen.

**Quellenstände:**
- `esp_timer.c`: ESP-IDF `v5.5`, insbesondere `init_timer_task()`, `esp_timer_init()` und `esp_timer_init_os`.
- `esp_timer_impl_systimer.c`: ESP-IDF `v5.5`, Implementierung/Alias von `esp_timer_get_time()`.
- `components/esp_system/startup.c`: ESP-IDF `v5.5`, Ausführung der gesammelten Systeminitialisierungsfunktionen.

**Status:** Statische Quellcodeanalyse. Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Phase 1 – Anwendungseinheiten: vollständige Timer-/Task-API-Inventur (2026-12-21)

**Prüfumfang:** Der aktuelle rekursive Git-Tree von `dev/first-build-preparation` wurde ausgewertet. Die Anwendungstranslationseinheiten unter `firmware/ats-mini-os` (`.ino`, `.cpp`, `.c`) wurden dateiweise auf Timer-, Interrupt-, Task- und dynamische Allokations-APIs geprüft. Timer-relevante Service-Header wurden ergänzend kontrolliert. Die eingebettete KISS-FFT-DSP-Bibliothek wurde nicht als eigenständige Task-/Timer-Implementierung bewertet; `ft8_lib/common/monitor.c` wurde wegen ihrer PSRAM-Allokationen separat geprüft.

### Timer und Interrupts

- [x] Keine direkte Verwendung von FreeRTOS-Softwaretimer-Erzeugung/-Steuerung (`xTimerCreate`, `xTimerStart`, `xTimerStop`, `xTimerDelete`, `xTimerChangePeriod`) in den geprüften Mini_OS-Anwendungseinheiten gefunden.
- [x] Keine direkte Arduino-`Ticker`-Instanz oder `Ticker`-Callbackregistrierung gefunden.
- [x] Keine direkte Arduino-Hardwaretimer-Erzeugung/-Konfiguration (`timerBegin`, `timerAttachInterrupt`, `timerAlarm`) und keine ESP-IDF-GPTimer-API (`gptimer_*`) gefunden.
- [x] Keine direkte Registrierung von ESP-Timer-Callbacks über `esp_timer_create/start/stop/delete` gefunden.
- [x] Einzige direkte ESP-Timer-API-Nutzung bleibt `esp_timer_get_time()` in `AudioCaptureService.cpp`; sie dient als monotone Zeitbasis für das Sample-Timing und belegt allein keinen ESP-Timer-Callback-Worker.
- [x] Einzige im Anwendungscode gefundene GPIO-Interruptregistrierung: zwei `attachInterrupt()`-Aufrufe für Encoder A/B in `EncoderInput.cpp`. Diese sind GPIO-Interrupts, keine Softwaretimer.
- [x] Zeitgesteuerte Abläufe über `millis()`, `vTaskDelay()` oder Schleifen sind als Polling/Task-Warteverhalten einzuordnen, nicht als zusätzlich erzeugte Timerobjekte.

### Anwendungseigene Taskstarts

Die geprüften Anwendungseinheiten enthalten folgende Taskstarts:

| Worker | Erzeugung | Stack | Lifecycle-Befund |
|---|---|---:|---|
| `audio-capture` | `xTaskCreatePinnedToCore` | 4096 B | Endlosschleife; kein gespeichertes Task-Handle und kein Stop-/Completion-Pfad |
| `ftx-decoder` | `xTaskCreatePinnedToCore` | 8192 B | blockiert auf Queue; `exit()` deaktiviert/entkoppelt Decoder, beendet den Worker aber nicht |
| `WeatherWorker` | `xTaskCreatePinnedToCore` | 12288 B | Endlosschleife mit 1-s-Warteintervall; kein kontrollierter Shutdown |
| `NewsFeed` | `xTaskCreatePinnedToCore` | 8192 B | statischer Workerstatus; kein regulärer Stop-/Completion-Pfad |
| `stationLogo` | `xTaskCreate` | 8192 B | kurzlebiger Lookup; Jobobjekt wird im Task-Einstieg freigegeben, Task löscht sich nach Abschluss selbst |

- [x] Keine weiteren direkten Task-Erzeugungs-APIs in den geprüften Mini_OS-Anwendungseinheiten gefunden.
- [x] Keine direkten `std::thread`-Starts gefunden.
- [ ] Tatsächliche Laufzeit-Taskliste und Stack-High-Water-Marks nach Nutzer-Build/Hardwaremessung erfassen; statische Stackwerte sind keine Messung der tatsächlichen Nutzung.
- [ ] Bedingte Frameworktasks `Tmr Svc` und `esp_timer` weiterhin anhand exakter Linkmap/Taskliste bestätigen.

### Zusätzlicher FTX-Speicherbefund (nur dokumentiert, keine Änderung)

- [x] `ft8_lib/common/monitor.c` – Blob `521f38b793e08bcadf0573736c76d73c1c270ffc` – geprüft.
- [x] Große Monitor-/Waterfall-Puffer werden mit `heap_caps_malloc/calloc(..., MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)` angelegt; `monitor_free()` gibt die regulären Puffer über `free()` frei.
- [x] `FtxDecoder::begin()` prüft die erforderlichen regulären Monitorpuffer und ruft bei fehlgeschlagener Initialisierung `monitor_free()` auf; `FtxDecoder::end()` gibt bei initialisiertem Decoder die Monitorressourcen frei.
- [ ] Bedingter Sonderfall: Unter `WATERFALL_USE_PHASE` wird zusätzlich `me->ifft_work` mit `malloc()` angelegt. `monitor_free()` gibt dieses Feld im geprüften Quellstand nicht frei. Ob dieses Compile-Makro im aktuellen Mini_OS-Build aktiviert ist, ist noch nicht nachgewiesen. Vor einer späteren Decoder-Migration/Änderung muss die effektive Makro-Konfiguration geklärt und der bedingte Freigabepfad behandelt werden.
- [ ] Die DSP-Bibliothek nicht isoliert reparieren: Der Nutzer hat festgelegt, dass die gemeinsamen Decoder später möglichst vollständig aus ATS Mini Dev migriert werden. Dieser Befund ist deshalb ein Migrations-/Integrationshinweis und kein Auftrag, die alte Mini_OS-Decoderimplementierung jetzt umzubauen.

**Relevante aktuelle Blob-SHAs:**
- `AudioCaptureService.cpp`: `a834fcfeb0e4c7f0a52e9f5d1617319279175101`
- `FtxDecoderService.cpp`: `1f49d417fc92ed9fbb00c2fc67a070c0b3f3c1a2`
- `FtxDecoder.cpp`: `08d9375c4a0ae8fec8afcd8e53f80a24cb41ad80`
- `monitor.c`: `521f38b793e08bcadf0573736c76d73c1c270ffc`
- `WeatherService.cpp`: `25cf78d2f7ad8b79967958ceb57c4d052bf99d21`
- `NewsService.cpp`: `733b7ec1362d3ad5a3b76d96e9924f087db505d3`
- `StationLogoClient.cpp`: `89e3cca7c8cea35b8bfcba6562256002f7dcb97d`
- `EncoderInput.cpp`: `432d2de58adcda1528d4bec1dd45eba18b50f322`

**Ergebnis und Grenzen:** In den geprüften Anwendungseinheiten ist kein eigener Software- oder Hardwaretimer-Worker nachgewiesen. Die Timer-API-Inventur ist für die Mini_OS-Anwendungsdateien abgeschlossen; indirekte Timer-/Task-Erzeugung innerhalb der Arduino-/ESP-IDF-/LovyanGFX-/SI4735-Bibliotheken bleibt Gegenstand der Framework-/Linkmap-Prüfung. Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Präzisierung der exakten ESP-IDF-Version aus Arduino-ESP32 3.3.12 (2026-12-21)

Die Paketzuordnung wurde bis zum konkreten ESP-IDF-Commit verifiziert: Arduino-ESP32 3.3.12 verwendet `idf-release_v5.5-b774170f-v3`; der zugehörige ESP-IDF-Commit `b774170ff46c393eeb5e495ea37936038d3f4f4f` setzt die Version auf **ESP-IDF v5.5.5**. Die vorherigen Quellprüfungen gegen Tag `v5.5` waren damit versionsnah, aber nicht der exakte Paketstand. Die folgenden Timer-/Task-Quellen wurden zusätzlich am exakten Commit geprüft.

- [x] `components/esp_timer/src/esp_timer.c` – Blob `8c59fbe40d86ec37ab1b46239f69dea592a49f28`: `esp_timer_init()` ruft `init_timer_task()` auf; `esp_timer_init_os` ist als SECONDARY-Systeminitialisierung registriert. Der Quellkommentar sagt ausdrücklich, dass sie automatisch einbezogen wird, wenn Komponenten ESP-Timer-APIs verwenden.
- [x] `components/esp_timer/src/esp_timer_impl_systimer.c` – Blob `d642db58f8d84dba17bc12ed17b2308e553d4dfa`: `esp_timer_get_time()` ist ein Alias auf `esp_timer_impl_get_time()`.
- [x] `components/esp_system/include/esp_task.h` – Blob `1cde7c8bf76972f8dfef853cafa1dbd89a2fa303`: `TASK_EXTRA_STACK_SIZE` beträgt bei Newlib Nano 0 und sonst 512 Byte. `ESP_TASK_TIMER_STACK` addiert diesen Wert auf `CONFIG_ESP_TIMER_TASK_STACK_SIZE`; Event- und TCP/IP-Stack-Makros wurden ebenfalls direkt am exakten Commit geprüft.
- [x] `components/freertos/Kconfig` – Blob `54cd3a1dc235ae7ea2d9bc85d4bee32ea7156212`: FreeRTOS-Timerkonfiguration und `CONFIG_FREERTOS_TIMER_TASK_STACK_DEPTH` vorhanden.
- [ ] Ob der System-Init-Abschnitt `esp_timer_init_os` im konkreten Mini_OS-Link tatsächlich enthalten ist und ausgeführt wird, bleibt ohne exakte Linkmap/Runtime-Taskliste offen. Die direkte `esp_timer_get_time()`-Referenz und der Quellkommentar sind ein starkes Indiz für die Einbindung, ersetzen aber nicht den Nachweis des finalen Firmwareimages.
- [ ] Generierte SDK-Konfiguration des exakten OSPI-/QSPI-Paketartefakts weiterhin nicht vollständig extrahiert; Builder-Defconfig-Werte bleiben entsprechend als abgeleitete Werte gekennzeichnet.

**Offizielle Quellreferenzen:** ESP-IDF Commit `b774170ff46c393eeb5e495ea37936038d3f4f4f` unter `https://github.com/espressif/esp-idf/tree/b774170ff46c393eeb5e495ea37936038d3f4f4f`; Arduino-ESP32 Release `3.3.12` unter `https://github.com/espressif/arduino-esp32/releases/tag/3.3.12`.

**Einordnung:** Die exakte ESP-IDF-Quellversion ist nun bestätigt. Die Frage, ob bedingte Frameworktasks im konkreten Mini_OS-Firmwareimage tatsächlich entstehen, bleibt bis zur Linkmap/Laufzeitmessung offen.


## Phase 1 – dynamische Speicher- und Ressourcenbesitzer (2026-12-21)

### MemoryManager – tatsächlicher Erfassungsumfang

- [x] `MemoryManager.cpp` – Blob `2cc6df45ed94ddd113f9a390b9a4b7544279d5b9` – geprüft.
- [x] `MemoryManager` hält eine feste Tabelle mit 64 Allocation-Slots und 12 Modul-Slots.
- [x] `MemoryManager::allocate()` verwendet `heap_caps_malloc()`; bei erfolgreicher Allokation werden Größe, Modul, Speicherregion und Zeitpunkt registriert.
- [x] Wenn alle 64 Allocation-Slots belegt sind, wird die gerade angeforderte Allokation wieder freigegeben und als fehlgeschlagen zurückgegeben; es entsteht kein stiller ungetrackter erfolgreicher Wrapper-Allocationspfad.
- [x] `MemoryManager::deallocate()` entfernt den Eintrag und ruft `heap_caps_free()` auf; unbekannte Pointer werden als `untrackedFrees` gezählt und dennoch freigegeben.
- [x] Vorhandene periodische Systemmessung erfasst freien/größten/verfügbaren Mindestblock von SRAM und PSRAM sowie daraus abgeleitete Fragmentierungswerte.
- [ ] Der Manager erfasst nur explizite Aufrufe seines Wrappers. Direkte `heap_caps_malloc/calloc`-Aufrufe, Arduino-`String`, ArduinoJson/HTTPClient-Interna und FreeRTOS-Queue-/Semaphore-Allokationen sind damit nicht automatisch in der Modul-/Allocationstabelle enthalten.
- [ ] `uxTaskGetStackHighWaterMark(nullptr)` misst jeweils nur den Task, der den Report gerade aufruft; daraus entsteht keine vollständige HWM-Liste aller Worker.

### Konkrete Anwendungsressourcen

| Besitzer | Ressource | Erzeugung/Freigabe | Einordnung |
|---|---|---|---|
| AudioCaptureService | feste Subscriber-Tabelle mit 4 Slots | statisch im Objekt | keine dynamische Subscriber-Allokation |
| FtxDecoderService | Queue mit Tiefe 160 und zwei Mutexen | einmal in `begin()`; Fehlerpfad räumt teilweise auf; kein regulärer Destroy-Pfad in `exit()` | bleibt zusammen mit Worker bis Reset/Objektende bestehen |
| FtxDecoder | Monitor-/FFT-/Waterfall-Puffer | direkte PSRAM-/Heap-Allokation; reguläres `end()` ruft `monitor_free()` auf | Decoderpuffer werden bei Exit freigegeben; Queue/Mutex/Worker nicht |
| StationLogoClient | Logo-Mutex und Logo-Cache | Mutex in `begin()`; Logo über MemoryManager, PSRAM zuerst, interner RAM als Fallback; alter Cache wird bei Ersatz freigegeben | ein Logo bleibt als RAM-Cache resident; Maximalgröße 220000 Byte |
| NewsService | HTTP-/XML-/Headline-Strings | temporäre `String`-Allokationen im permanenten Worker | nicht über MemoryManager-Modultracking erfasst |
| WeatherService | URL-/JSON-/HTTP-Strings und Parserdaten | temporär im permanenten Worker | nicht über MemoryManager-Modultracking erfasst |

- [x] `FtxDecoderService.cpp` bestätigt `xQueueCreate(160, sizeof(AudioChunk))`, `engineMutex_` und `resultMutex_`. `exit()` setzt den Queueinhalt zurück und beendet den Decoderzustand, löscht aber Queue/Mutexe nicht und stoppt den Worker nicht.
- [x] `AudioCaptureService.h` bestätigt 4 Subscriber-Slots und 24 Samples je Audio-Block; die Subscriberverwaltung selbst ist statisch.
- [x] `StationLogoClient.cpp` bestätigt maximal 220000 Byte pro Logo, PSRAM-first mit internem Fallback sowie Freigabe des vorherigen Cache-Pointers bei erfolgreichem Ersatz.
- [ ] Spätere Phase-3-FTX-Arbeit muss Queue, Mutexe und Worker-Lifecycle gemeinsam behandeln; keine Queue-/Mutexfreigabe, solange der Worker noch darauf zugreifen kann.
- [ ] Spätere Instrumentierung muss zwischen MemoryManager-getrackten App-Allokationen und nicht erfassten Framework-/String-/Queue-/Parser-Allokationen unterscheiden.

### FTX optionaler Phase-Waterfall – Compile-Konfiguration eingegrenzt

- [x] `firmware/ats-mini-os/sketch.yaml` – Blob `75185f748d97ae36c3fb0714b9911ac0e1915e8c` – enthält für OSPI/QSPI keine `build.flags` oder Definition von `WATERFALL_USE_PHASE`.
- [x] `.github/workflows/ats-mini-os-first-compile.yml` – Blob `77e75c59c4ed65ec34e7f1aec6845037b41438ff` – setzt `compiler.cpp.extra_flags` nur für Include-Pfade; kein `-DWATERFALL_USE_PHASE`.
- [x] Im geprüften Projekt-Buildprofil ist das Makro daher nicht explizit aktiviert; der `ifft_work`-Pfad ist nach aktuellem Repository-Stand voraussichtlich inaktiv. Eine tatsächliche Präprozessor-/Buildbestätigung wird ausdrücklich nicht behauptet.
- [ ] Falls ein späterer Build oder eine lokale Konfiguration `WATERFALL_USE_PHASE` doch aktiviert, muss `monitor_free()` vor Nutzung korrigiert bzw. die Ressource anderweitig sicher freigegeben werden.


## ATS Mini Dev – offene Auflösung des VFO-Initialisierungspfads

Beim Rückverfolgen des ATS-Aufrufs wurde Folgendes bestätigt:

- [x] `ats-mini/ats-mini.ino` – Blob `7e6080223c60184c54b2e540e22a1ad5b9d3bd80`: `initVfo()` wird in `setup()` direkt nach `patchesInit()` und vor der anschließenden Wartezeit/Volume-/Seek-Konfiguration aufgerufen.
- [x] `ats-mini/Menu.h` – Blob `2f96e589f4d90e98795c3f3f4bd938650ef6e00b`: deklariert `void initVfo();` und stellt den zugehörigen VFO-Zustand (`vfos`, `vfoIdx`, `vfoInitialized`) bereit.
- [x] Frühere Suche in naheliegenden ATS-Dateien fand zunächst keinen Funktionskörper; dieser Zwischenstand ist durch den späteren Fund in `Menu_german.cpp.src` überholt.
- [ ] Definition/Implementierung und sämtliche Seiteneffekte weiter lokalisieren. Bis dahin keine Annahme darüber treffen, welche Hardware-, Speicher-, Timer- oder Taskressourcen dieser Startschritt berührt.
- [ ] Für die spätere Mini_OS-Übernahme nicht nur den Aufruf kopieren: zuerst tatsächliche VFO-Initialisierungslogik, Persistenz-/Restore-Reihenfolge und Abhängigkeiten belegen.

**Status:** Aufruf und Deklaration sind bestätigt; Implementierung bleibt ein offener Quellpfad. Dies ist ein Analysepunkt, kein Auftrag zur Änderung von ATS Mini Dev oder Mini_OS.


### Ergänzende Prüfung der eingebetteten FTX-DSP-C-Dateien

- [x] Die C-Implementierungen der mit Mini_OS gebündelten FT8/FT4-DSP-Bibliothek (`kiss_fft.c`, `kiss_fftr.c`, FT8 `constants.c`, `crc.c`, `decode.c`, `encode.c`, `ldpc.c`, `message.c`, `text.c` und `monitor.c`) wurden zusätzlich auf FreeRTOS-Task-, Softwaretimer-, ESP-Timer-, Arduino-Ticker-, Hardwaretimer- und GPIO-Interrupt-APIs geprüft.
- [x] In diesen geprüften DSP-C-Dateien wurden keine Task-/Timer-/Interrupt-Erzeugungs-APIs gefunden.
- [x] Der FTX-Monitor bleibt hinsichtlich dynamischer PSRAM-/Heap-Allokationen separat dokumentiert; die FFT-/Decoderalgorithmen selbst starten keine zusätzlichen Worker.


## Phase 1 – Buildprofil-Drift zwischen Manifest und manuellem Workflow (2026-12-21)

**Quellen erneut direkt vom Branch gelesen:**
- `firmware/ats-mini-os/sketch.yaml` – beide Profile setzen `FlashSize=8M`.
- `.github/workflows/ats-mini-os-first-compile.yml` – der vorherige `arduino-cli compile`-Aufruf setzte fälschlich `FlashSize=16M`; FQBN und nachgelagerte Prüfung wurden auf `8M` / `--flash-size 8MB` korrigiert.
- `firmware/ats-mini-os/README.md` – enthielt zuvor einen inzwischen überholten Hinweis auf die alte Workflow-Abweichung; dieser wurde berichtigt.

Befund:
- [x] Die drei Angaben sind nicht konsistent.
- [x] Die Workflow-Kommandozeile ist für den dortigen Compile-Aufruf maßgeblich; die Werte aus `sketch.yaml` werden durch den expliziten FQBN-Aufruf nicht automatisch zum effektiven Compile-Profil.
- [x] Es ist nicht zulässig, aus dem physischen 16-MB-Flash oder aus einer einzelnen der beiden Konfigurationsdateien die richtige finale Flash-/Partitionskonfiguration abzuleiten.
- [x] Keine dieser Angaben wurde durch einen neuen Build verifiziert; es wurde ausdrücklich kein Build gestartet.
- [ ] Nutzerentscheidung/Hardware- und Bootmanager-Nachweis klären, welches Flash-Profil für die spätere OSPI-/QSPI-Compile- und Dual-Boot-Zielkonfiguration gelten soll.
- [ ] Erst nach dieser Klärung Manifest, Workflow und Dokumentation synchronisieren; keine Konfigurationsänderung während des Phase-1-Audits.

**Risikobewertung:** Konfigurationsdrift mit hoher Relevanz für Build-Reproduzierbarkeit und spätere Image-/Partitionsbewertung. Kein Nachweis eines aktuellen Firmwarefehlers und keine Freigabe zum Flashen.

## Phase 1 – ATS Mini Dev VFO-Initialisierung: Suchstand (2026-12-21)

- [x] Rekursiven ATS Mini Dev-Tree des Branches `development` gelesen; GitHub meldet `truncated=false` (438 Einträge).
- [x] Aufruf `initVfo()` in `ats-mini/ats-mini.ino` nach `patchesInit()` und vor den nachfolgenden Radio-/Display-Startschritten bestätigt.
- [x] Deklaration `void initVfo();` sowie VFO-Zustandsvariablen in `ats-mini/Menu.h` bestätigt.
- [x] Quelltext von `ats-mini/ats-mini.ino` sowie mehreren naheliegenden Root-Implementierungsdateien geprüft; dort wurde keine Definition gefunden.
- [ ] Vollständige Definition/Implementierung und alle Seiteneffekte weiter lokalisieren. Die GitHub-Code-Suche lieferte null Treffer mit `incomplete_results=true` und ist daher kein Vollständigkeitsbeweis.
- [ ] Bis zur belegten Definition keine VFO-Initialisierungslogik nachbilden oder übernehmen.

**Grenze:** Der Aufruf und die Deklaration sind bestätigt; die konkrete Implementierung bleibt offen. Daraus wird ausdrücklich nicht abgeleitet, dass die ATS-Referenz nicht kompilierbar ist.


## ATS Mini Dev – VFO-Initialisierung vollständig lokalisiert (2026-12-21)

**Quellen auf Branch `development`:**
- `ats-mini/Menu.h`: Deklaration `void initVfo();` und globale VFO-Zustandsvariablen.
- `ats-mini/Menu_german.cpp.src`: tatsächliche Definition in Zeilen 978–990; Blob SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- `.github/workflows/build.yml`: Schritt „Prepare German menu“ kopiert `Menu_german.cpp.src` vor dem Compile nach `Menu.cpp`. Die `.src`-Datei ist damit die Build-Eingabe für die deutsche Menüvariante und keine ungenutzte Sprachdatei.
- `ats-mini/Storage.cpp`: VFO-Slots und aktiver Slot werden im Namespace `bands` aus NVS geladen.

**Ablauf und Seiteneffekte:**
1. Vor `initVfo()` lädt `prefsLoad(SAVE_BANDS|SAVE_VERIFY)` die Banddaten, `VFOSlots` und `VFOActive`. Fehlen gültige Slotdaten, werden beide Slots auf Nullzustand und der aktive Slot auf 0 gesetzt.
2. `initVfo()` prüft, ob der aktive Index im Bereich 0–1 liegt und **beide** VFO-Slots valide sind (Band-/Moduskompatibilität, Frequenzgrenzen, Step- und Bandwidth-Indizes).
3. Bei gültigen Slots wird der aktive VFO über `restoreVfo(false)` in den Bandzustand übertragen und `selectBand()` aufgerufen.
4. Bei ungültigen Slots wird das aktuell ausgewählte Band initialisiert, VFO A/B werden auf den aufgenommenen aktuellen Zustand gesetzt und `prefsRequestSave(SAVE_SETTINGS | SAVE_CUR_BAND)` vorgemerkt.
5. In beiden Fällen wird `vfoInitialized = true` gesetzt.
6. `selectBand()` stoppt zunächst FM-DX, schaltet temporär stumm, lädt bei AM/SSB gegebenenfalls den DSP-Patch, ruft `useBand()` für die SI4735-Band-/Frequenzkonfiguration auf, setzt Bandbreite/SSB-AVC, löscht Stationsdaten und hebt die temporäre Stummschaltung wieder auf.
7. Ein vorhandener benutzerdefinierter AM-/SSB-Patch wird temporär in PSRAM geladen und nach dem Aufruf von `rx.loadPatch()`/ `rx.loadAMPatch()` wieder freigegeben. `patchesInit()` hat den Patch-Mutex bereits vor `initVfo()` angelegt.
8. `prefsRequestSave()` startet keinen eigenen Worker: Es setzt nur eine verzögerte Speicheranforderung, die später im regulären Loop über `prefsTickTime()` und `prefsSave()` abgearbeitet wird.

**Lifecycle-Bewertung:** In den geprüften Anwendungspfaden von `initVfo()`, `restoreVfo()`, `selectBand()`, `useBand()` und `loadDSPPatch()` wurde kein eigener Task-, Timer- oder Interruptstart gefunden. Die konkrete interne Implementierung der externen SI4735-Bibliotheksaufrufe bleibt separat offen, weil Mini_OS deren Git-Quelle derzeit nicht auf eine unveränderliche Revision pinnt.

- [x] Definition, Build-Einbindung, Persistenzreihenfolge und sichtbare Anwendungscode-Seiteneffekte von `initVfo()` lokalisiert.
- [ ] Externe SI4735-Aufrufpfade gegen die später festgelegte, unveränderliche Bibliotheksrevision prüfen.


## Korrektur des Such-Zwischenstands – initVfo() gefunden (2026-12-21)

Die früheren Notizen „nur Aufruf bekannt“ bzw. „Definition nicht gefunden“ waren Zwischenstände der ersten Dateisuche. Der Funktionskörper ist inzwischen in `ats-mini/Menu_german.cpp.src` lokalisiert. Der ATS-Build-Workflow kopiert diese Datei vor dem Compile nach `Menu.cpp`. Die alten Suchnotizen sind deshalb als historischer, überholter Zwischenstand zu lesen; die aktuelle Analyse samt Seiteneffekten steht im Abschnitt „ATS Mini Dev – VFO-Initialisierung vollständig lokalisiert“ bzw. im jeweiligen VFO-Abschnitt.


## ATS Mini Dev – Boot-Initialisierung, Netzwerk und BLE (2026-12-21)

Quellen: ATS Mini Dev `ats-mini/ats-mini.ino`, `Storage.cpp`, `Memories.cpp`, `Patches.cpp`, `StationLogoClient.cpp`, `Network.cpp`, `BleMode.cpp`; Branch `development`.

### Reihenfolge in `setup()`

1. Hardware-Pins, I²C, Backlight und Display/Sprite werden initialisiert.
2. Nur bei gedrücktem Encoderknopf wird NVS gelöscht und `diskInit(true)` aufgerufen; dieser Pfad formatiert LittleFS. Im normalen Start folgt `diskInit()`, das LittleFS bei Versions-/Mountproblem ebenfalls formatieren kann.
3. `logosInit()` erstellt `/logos` und verschiebt alte Root-PNGs dorthin. Dafür wird vorübergehend ein `std::vector<String>` aufgebaut.
4. `dabLogoBegin()` ruft `StationLogoClient::begin()` auf und legt einen dynamischen Mutex an. Der eigentliche Logo-Lookup-Task wird erst später durch `StationLogoClient::update()` mit `xTaskCreate(..., 8192, ...)` gestartet.
5. `memoriesInit()` legt einen statischen FreeRTOS-Mutex an und reserviert den Memory-Array per `ps_calloc()` in PSRAM.
6. SI4735-I²C-Erkennung und `rx.setup()` erfolgen; anschließend werden Preferences für Einstellungen, Memories und Bänder geladen.
7. `patchesInit()` erzeugt einen dynamischen Mutex, bereinigt temporäre Patchdateien und validiert die gespeicherte Patchauswahl.
8. `initVfo()` restauriert/initialisiert VFO A/B und ruft bei Bedarf `selectBand()` auf (Details im vorherigen Abschnitt).
9. Nach dem Zeichnen des Startbildschirms werden zwei Encoder-GPIO-Interrupts registriert.
10. `netInit()` und `bleInit()` werden am Ende des Bootvorgangs aufgerufen.

### Netzwerk- und BLE-Lifecycle

- `Network.cpp` besitzt globale Objekte `AsyncWebServer server(80)`, `WiFiUDP ntpUDP` und `NTPClient ntpClient`.
- `netInit()` ruft zunächst `netStop()`, registriert Wi-Fi-Power-Callbacks und aktiviert abhängig vom Modus Wi-Fi. Bei erfolgreicher Verbindung läuft die NTP-Synchronisierung synchron in einer begrenzten Schleife; anschließend startet `webInit()` den Async-Webserver (außer im reinen `NET_SYNC`-Modus).
- `netStop()` stoppt den separaten TCP-Remote-Server, beendet mDNS, trennt WLAN und setzt den Wi-Fi-Modus auf NULL. In der geprüften `Network.cpp`-Datei wurde kein `server.end()`-Aufruf gefunden. Das ist ein Lifecycle-Prüfpunkt, aber ohne genaue AsyncWebServer-Quellrevision kein Beweis für einen weiterlaufenden Worker oder Leak.
- `bleInit()` ruft zuerst `bleStop()`. `bleStop()` beendet gestartete UART-/HID-Endpunkte und deaktiviert den Controller; der Quellkommentar erklärt ausdrücklich, dass der BLE-Stack nicht vollständig deinitialisiert wird, weil dies zu Abstürzen führte. `BLESerial.begin()` bzw. `BLEHid.begin()` starten den gewählten Endpunkt. Exakte Task-/Stack-/Heap-Effekte hängen von den verwendeten Core-/BLE-Quellen ab.
- Die ATS-Manifestversionen nennen Async TCP 3.5.0 und ESP Async WebServer 3.12.1. Diese ATS-Netzwerkarchitektur ist nicht Mini_OS' Netzwerkpfad: Mini_OS verwendet den synchronen Arduino `WebServer` und startet WLAN in `WifiClient::begin()` zunächst nur als Konfiguration; `started_ = false`, die eigentliche Aktivierung ist auf einen späteren expliziten Request verschoben.

### Bewertung und offene Punkte

- [x] Anwendungscode-Bootreihenfolge und direkte Ressourcenreservierungen für die oben genannten ATS-Initialisierer nachvollzogen.
- [x] StationLogo-Lookup als bedarfsgesteuerten, kurzlebigen Task von der bloßen `dabLogoBegin()`-Mutexinitialisierung getrennt.
- [x] ATS-Netzwerkserver als globale Async-Instanz und Startpfad über `webInit()` identifiziert.
- [x] BLE-Off-Pfad als Controller-Deaktivierung ohne vollständige Stack-Deinitialisierung dokumentiert.
- [ ] Exakte AsyncTCP-/ESPAsyncWebServer-Quellrevisionen prüfen und klären, wie `server.begin()`/`server.end()` und Wi-Fi-Off zusammenwirken.
- [ ] Exakte BLE-/NimBLE-Core-Implementierung prüfen; aktive Controller-/Host-Tasks und Ressourcen nach `bleStop()` bleiben ohne Quellen/Taskliste offen.
- [ ] Mini_OS-Bootpfad separat weiter auf indirekte globale Konstruktor- und Frameworkeffekte prüfen.

**Wichtig:** Das ist eine statische Analyse des ATS-Referenzprojekts. Keine Build-/Actions-/Flash-Aktion wurde ausgeführt.


## Flash-/DualBoot-Architektur – Nutzererklärung und Partitionsnachweis (2026-12-21)

Die Hardware besitzt 16 MB physischen Flash. Der Nutzer nutzt einen DualBoot-Manager, um zwei Firmware-Versionen parallel vorzuhalten. Als Buildvorgabe ist ausdrücklich `FlashSize=8M` gewünscht; das ist die ESP32-/Arduino-FlashSize-Einstellung des Builds und **nicht automatisch die Größe eines einzelnen App-Slots**.

Die bereits im Repository dokumentierte DBFM-v4.2.2-Partitionsübersicht nennt App0 und App1 mit jeweils 3,5 MiB, dazu Recovery, LittleFS und weitere Datenbereiche. Das eingecheckte `partitions.csv` aus der ATS-Mini-Dev-Referenz bildet dagegen ein eigenes 8-MB-Layout mit App0/App1 zu je 3 MiB. Diese Layouts sind nicht austauschbar. Deshalb wird die konkrete Slotgröße nicht aus `FlashSize=8M` abgeleitet.

- [x] Nutzerentscheidung dokumentiert: physischer Flash 16 MB, zwei parallel verfügbare Firmware-Versionen, Build-FlashSize ausdrücklich 8 MB.
- [x] OSPI-/QSPI-Compile-FQBN auf `FlashSize=8M` festgelegt.
- [x] Generierte `flash_args`-Prüfung auf `--flash-size 8MB` festgelegt.
- [x] Die Trennung zwischen FlashSize-Buildoption, App-Slot-Größe und Partitionstabelle dokumentiert.
- [ ] Konkreten DualBoot-Manager/aktives Layout und Slot-Offsets am Gerät bzw. anhand seiner exakten Release-Dateien belegen.
- [ ] Beim nächsten manuellen Build App-Imagegröße, generierte Flash-Argumente und benutzte Partitionstabelle prüfen; ChatGPT startet keinen Build.
- [ ] Sicherstellen, dass kein Erase-/Write-Schritt den jeweils anderen Slot berührt.

**Sicherheitsregel:** `FlashSize=8M` bleibt verbindlich. Keine Aussage über die Größe eines App-Slots oder einen sicheren Flash-Offset ohne den konkreten Bootmanager-Nachweis.


## Verbindliche Nutzeranweisung – Partitionen bleiben unangetastet (2026-12-21)

**Diese Anweisung hat Vorrang vor früheren Audit-Notizen zu Partitionen:** Das bestehende DualBoot-/Partitionslayout ist korrekt und soll nicht verändert werden. Keine Änderungen oder Umbauten an Partitionstabellen, Slotgrößen, Flash-Offsets, Bootloader, Recovery oder DualBoot-Manager. Frühere Hinweise auf abweichende Partitionsdateien waren reine Beobachtungen und sind keine offenen Aufgaben; sie werden nicht weiterverfolgt. `FlashSize=8M` bleibt als vorhandene Buildvorgabe unverändert. Der Arbeitsumfang ist ausschließlich Memorymanagement: RAM, PSRAM, Heap, Stack, Fragmentierung, Task-Stacks, Buffer-Lebenszyklen und Freigabe von Ressourcen.


## Memorymanagement-Audit – Referenz (2026-12-21)

Die statische Prüfung der Memory-/Task-Lifecycle-Pfade ist in `docs/MEMORY_MANAGEMENT_AUDIT.md` zusammengefasst. Offene Punkte und priorisierte Risiken sind dort nach MEM-01 bis MEM-07 dokumentiert. Partitionierung und DualBoot bleiben unangetastet.
