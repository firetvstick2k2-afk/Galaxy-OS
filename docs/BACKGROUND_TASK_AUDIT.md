# Background Task Audit – Mini_OS

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Audit date:** 2026-12-21  
**Source baseline:** `b58eb1f5998bc9e5aa76654d87110b8745ab5a12`  
**Scope:** Application-created FreeRTOS tasks and the boundary to Arduino-ESP32 / ESP-IDF background services.  
**Method:** Static source inspection only. No task was stopped or changed as part of this audit.

## 1. Executive result

The current firmware source contains a small, identifiable set of application-created FreeRTOS workers. The AudioCapture, FTX, News and Weather workers already have cooperative lifecycle handling. StationLogo creates a one-shot lookup task that releases itself after the lookup; it is not a permanent background worker.

Wi-Fi, lwIP/TCP-IP, event-loop, mDNS and SNTP internals belong to the Arduino-ESP32 / ESP-IDF networking stack. The application uses their public lifecycle APIs and does not own their internal task handles. Manually deleting those tasks would risk breaking networking, DNS, event delivery or time synchronization. No such intervention is recommended from the present evidence.

## 2. Application-owned task inventory

| Component | Requested stack depth | Creation / lifetime | Current shutdown behavior | Audit assessment |
|---|---:|---|---|---|
| AudioCaptureService | 4096 | Created when the first subscriber registers; shared by digital decoder consumers. | When no subscribers remain, waits 25 ms, rechecks under the lifecycle mutex and self-deletes. A later subscriber can start a fresh task. | Lifecycle already addressed. Keep the synchronized recheck; do not force-delete during callbacks. |
| FtxDecoderService | 16384 | Created with the FTX service resources; consumes a 160-entry audio queue. | Stop request wakes the worker; service waits for worker completion before releasing queue, mutexes, semaphore and task resources. | Lifecycle already addressed. Keep completion-gated cleanup. |
| NewsService | 8192 | Created only when News is enabled and at least one feed is configured. | Cooperative stop before refresh / between feed fetches; self-deletes after returning from active network work. WifiClient starts it again when data services resume. | Lifecycle already addressed. DNS/HTTPS stop latency still needs device measurement. |
| WeatherService | 12288 | Created when Weather is configured and data services are available. | Cooperative stop after active fetch returns; self-deletes, marks the snapshot stale and preserves cached data. WifiClient restarts it when needed. | Lifecycle already addressed. Active HTTP/DNS latency still needs device measurement. |
| StationLogoClient lookup | 8192 | One-shot task created for a station lookup; one lookup at a time via `busy_`. | Deletes its temporary job at task entry and self-deletes after `runLookup()`. HTTP connect/response timeouts are configured. | Not a persistent task. Measure stack watermark and worst-case lookup duration before considering any change. |

Stack values above are the values passed at task creation in source. They are not measurements of actual committed stack usage or peak stack consumption.

### StationLogo detail

- The lookup checks local LittleFS logo directories first.
- Remote lookup is skipped when `WiFi.isConnected()` is false; the lookup does not start or control Wi-Fi.
- Remote HTTP calls configure a 5-second connect timeout and a 7-second HTTP timeout.
- The task is one-shot and self-deleting. Its temporary `LookupJob` is deleted at task entry.
- The retained logo image is allocated only after a lookup succeeds and is released when the layout becomes inactive.
- The logo mutex is now created on demand when the logo layout is first activated; it is no longer allocated during firmware setup.
- No cancellation mechanism was added. A stop request during DNS/HTTP would need a carefully designed lifetime protocol; there is no evidence that such complexity is currently justified.

## 3. Arduino / ESP-IDF services – do not delete internal tasks

| Service | Application usage found | Ownership / safe control |
|---|---|---|
| Wi-Fi driver and event delivery | `WiFi.mode()`, connect/disconnect, event callbacks, status polling | Framework-owned. Use the existing WifiClient lifecycle and public Wi-Fi APIs; do not delete internal tasks. |
| lwIP / TCP-IP stack | Network sockets and Wi-Fi clients/servers used by HTTP and TCP services | Framework-owned. Required for DNS, sockets and transport; do not delete internal tasks. |
| Arduino WebServer | Routes registered once; `server_.begin()`; request handling is polled from the application loop | No application-created worker was found. Start/stop through the server API and existing WifiClient mode handling. |
| TCP remote server | `WiFiServer` is started/stopped by TcpRemoteService and serviced from `update()` | No application-created worker was found. Existing `stop()` closes client and listener. |
| mDNS | `MDNS.begin()`, `MDNS.addService()`, `MDNS.end()` | Component-owned. WifiClient already calls `MDNS.end()` when the network mode no longer supports it. Do not manipulate internal task handles. |
| SNTP | `configTzTime()`, `esp_sntp_restart()`, `esp_sntp_stop()` | Asynchronous system service controlled through ESP SNTP API. Existing ClockService stops it when Wi-Fi is unavailable. Do not delete internal tasks. |
| Wi-Fi network scan | `WiFi.scanNetworks(true, ...)`, `WiFi.scanComplete()`, `WiFi.scanDelete()` | Driver-managed asynchronous scan; WifiScanner owns scan state, not a FreeRTOS task handle. Use scan APIs. |

This table records the ownership visible at the application source boundary. Exact internal task names and stack sizes vary by Arduino-ESP32 / ESP-IDF version and configuration and must be obtained from a runtime task snapshot on the target device.

## 4. Other application services inspected

- CW decoder: decoder work is driven by the shared AudioCapture subscriber callback; no separate CW worker task was found.
- FM Audio FFT: processing is updated from the main loop and uses fixed buffers; no dedicated FFT worker task was found.
- EiBi download, News/Weather UI updates, scan/seek control and TCP remote handling are initiated/serviced through existing loop-driven service methods. StationLogo lookup is the explicit one-shot task listed in the inventory above; its mutex is allocated only when the logo layout is activated.
- Display and Waterfall rendering remain on the existing display/main-loop path. This audit makes no rendering, FFT, timing or pixel-loop changes.

## 5. Safe next steps

- [x] Verify branch `dev/first-build-preparation` and source baseline HEAD before the audit.
- [x] Statically scan all 43 firmware `.cpp` files plus the main sketch for application task creation/deletion and background-service APIs; inspect task-owning modules and lifecycle implementations.
- [x] Inspect task ownership, stack constants and shutdown paths for each application-created worker found.
- [x] Separate application-owned workers from framework-managed networking/time services.
- [ ] On-device: capture task list and free heap at boot, after Wi-Fi connect, during FTX, after FTX exit and after Wi-Fi suspend.
- [ ] On-device: capture stack high-water marks from within AudioCapture, FTX, News, Weather and StationLogo under representative worst-case work.
- [ ] On-device: measure News/Weather stop latency during DNS/HTTPS and repeated Wi-Fi suspend/resume.
- [ ] On-device: measure StationLogo lookup duration and stack watermark for local hit, offline skip and remote lookup.
- [ ] Confirm the runtime task inventory against the exact Arduino-ESP32 / ESP-IDF version used by the user's build environment.

## 6. Changes deliberately not made

- No forced deletion of Wi-Fi, lwIP, TCP/IP, event-loop, mDNS or SNTP internals.
- No change to application task priorities, stack sizes, core affinity, decoder algorithms, DSP or audio sampling.
- No change to the Waterfall/FFT rendering path.
- No build, GitHub Actions run, flash or hardware test was started.

**Conclusion:** The next meaningful step is runtime measurement, not more task deletion. Any future lifecycle change must be tied to a measured, application-owned resource and must preserve a synchronized cooperative shutdown.


## 7. Startup resource deferral – on-demand policy

The source-level startup path was rechecked against the requirement to keep idle RAM use low without changing decoder/audio timing paths.

- [x] Wi-Fi remains deferred in `WifiClient::begin()`; setup loads configuration but does not activate the Wi-Fi driver. `ensureStarted()` is called only by a layout or feature that requires networking.
- [x] News and Weather workers are started only after Wi-Fi is connected, data services are allowed, and the respective configuration requires a worker. Both workers are stopped cooperatively when data services are unavailable.
- [x] TCP remote listener is serviced only when network availability and the saved enable setting allow it; no application worker is created for the listener.
- [x] EiBi startup performs a local availability check only. A download is started by an explicit request and a ready network connection.
- [x] StationLogo lookup remains a one-shot task and is created only for an active logo layout with a station PI. Its mutex is now allocated on first layout activation instead of during setup. Allocation failure leaves the feature inactive and retries on a later loop pass.
- [x] Scan and Seek are started only by user actions.
- [ ] Continue reviewing non-decoder startup allocations and fixed global buffers; do not alter timing-sensitive FFT/waterfall or protected decoder/audio paths.
- [ ] Runtime comparison of free heap and task list at boot versus first activation remains a user-run hardware check; no early hardware test is requested.

**Scope guard:** No decoder, AudioCapture, FTX, CW, RTTY, DSP, PSRAM allocation, task stack, queue, mutex, partition, bootloader or recovery implementation was changed in this step.

## 8. GitHub Actions verification routine and StationLogo default layout

### Actions result verification

- [x] Use the repository Actions overview as the entry point: https://github.com/firetvstick2k2-afk/Mini_OS/actions
- [x] Check the newest run at the top of the overview, not an earlier run ID remembered from the previous check.
- [x] Confirm branch `dev/first-build-preparation`, commit SHA/message, final `status=completed` and `conclusion=success` before reporting a green result.
- [x] If the newest run failed, inspect its job and logs; do not infer success from a later-looking commit or from an older successful run.
- [x] Latest verified result at this audit update: Run #137, commit `0d9aace43724175daac1bb8a6895d3a6db5749a7`, completed with `conclusion=success`: https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50875830298
- [x] Runs #135 and #136 were failed intermediate workflow runs; Run #137 is the successful later run for the StationLogo mutex-on-demand change.

### StationLogo default layout startup path

- [x] Setup restores the saved FM layout from NVS with fallback value `0`; `DisplayDriver.h` defines FM layout `0` as DAB Style. Thus a fresh/default configuration selects the DAB-style logo layout unless the user has saved another layout.
- [x] The main loop activates StationLogo when `display.fmLayout() == 0` and the current modulation is FM.
- [x] On that active layout, `setLayoutActive(true)` allocates the mutex on demand; if allocation fails, the activation flag remains false and the main loop retries on a later pass.
- [x] Logo lookup and logo-related Wi-Fi startup are gated on successful layout activation. A default FM/DAB-logo layout therefore initializes the logo service on the first main-loop evaluation after radio/display initialization; it is deferred only when the logo layout is not selected.
- [x] No setup-time eager mutex allocation is required, and no decoder/audio/DSP code was changed.
- [ ] Continue source review of remaining non-decoder startup allocations and fixed global buffers before requesting any hardware validation.

## 9. Setup-time service activation review

Static review of `setup()` and the corresponding service entry points:

| Setup call / component | Startup behavior verified | Assessment |
|---|---|---|
| `ClockService::begin()` | Applies timezone rules and initializes sync-state flags only. SNTP is started later by `update()` only while Wi-Fi is connected. | No time-sync worker is started during setup. |
| `EiBiService::begin()` | Checks whether the local schedule file exists and updates status text. Download requires an explicit request and an already connected Wi-Fi interface. | No download or worker at boot. |
| `FileManager::begin()` | Copies storage-ready state into a boolean. | No worker or persistent dynamic allocation in this entry point. |
| `TcpRemoteService::begin()` | Stops any old listener/client and stores service pointers. The TCP listener is opened only in `update()` when networking is available and the saved enable setting allows it. | No listener/task at setup. |
| `WifiClient::begin()` | Loads saved settings and registers power events; explicitly leaves `started_ = false`. Wi-Fi/AP, web server, mDNS and scan are deferred until `ensureStarted()`. | No radio/network startup at setup. |
| News / Weather | Workers are started only after Wi-Fi connection and data-service permission; News also requires enabled configuration and at least one feed, Weather requires a configured location. | Demand/configuration gated. |
| Audio capture / digital decoders | Setup comment and service call paths confirm on-demand activation. | Protected decoder/audio lifecycle; no changes made. |

- [x] Review the setup entry points for Clock, EiBi, FileManager, TCP remote and Wi-Fi.
- [x] Confirm no Wi-Fi driver, AP, web server, mDNS, SNTP, EiBi download or TCP listener is activated by these setup calls.
- [x] Confirm News/Weather startup is gated by connection and configuration.
- [ ] Continue static inventory of resident global objects and fixed buffers; identify only evidence-backed opportunities before changing ownership or lifetimes.

**Conclusion:** The reviewed setup calls perform configuration, readiness checks or pointer wiring. They do not create the optional network workers/services during normal boot. The default DAB StationLogo path remains the intentional exception that activates its small mutex and can request Wi-Fi when a remote logo is actually needed.

## 10. GitHub Actions verification routine

- [x] Use the repository Actions overview filtered to `dev/first-build-preparation`: https://github.com/firetvstick2k2-afk/Mini_OS/actions?query=branch%3Adev%2Ffirst-build-preparation
- [x] Always inspect the newest run at the top before reporting build status; do not assume an earlier run ID is still the latest.
- [x] Verify the run's branch, commit SHA, commit message, workflow/job conclusion and relevant compile/artifact steps. If several runs target the same commit, report the newest relevant completed run and distinguish older failures.
- [x] Never manually dispatch GitHub Actions or builds; repository pushes trigger the configured workflow. Hardware build/test remains user-run.
- [x] Run #139 completed successfully for commit `81904fad809f030cb113535ada9e3e3907385fd0` (`perf(memory): remove duplicate News config storage`). Run #138 for the same commit attempt failed; #139 is the later successful run.
- [x] Run #140 for commit `22da59234f7d27166421d26285c288999291c4c1` (`perf(memory): allocate FileManager entries on demand`) completed with `conclusion=success`; the Compile-only / esp32s3-ospi job, app-slot validation, firmware preparation and artifact upload all completed successfully. https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50882775743
- [ ] Hardware validation remains user-run and must wait until the remaining non-decoder startup/memory audit is complete.


## 11. MEM-13 – News snapshot lazy allocation

- [x] Static audit confirmed the News worker is started only after Wi-Fi/data services are available and News is enabled with at least one configured feed.
- [x] News snapshot storage is now allocated on demand by `NewsService::begin()`, tracked as internal 8-bit RAM under module `NewsSnapshot`; no snapshot buffer is embedded in the global service object during normal boot.
- [x] Snapshot storage is retained across worker stops to preserve the last valid headlines; it is released if a newly allocated snapshot cannot be followed by successful task creation.
- [x] Empty snapshot behavior is defined before allocation; reads return a default empty/stale value.
- [x] Verified Run #143 for commit `05990ea3125d831420c4c868f8586d2128ed7b88` completed successfully; Run #142 also succeeded and #141 was a failed intermediate attempt. https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50899840083
- [ ] Hardware validation remains gated on completion of the remaining non-decoder startup/memory audit and successful compile verification.

**Scope guard:** No decoder/audio, FTX/CW/RTTY, DSP, FFT/waterfall, task stack, queue, PSRAM, partition, bootloader or recovery implementation was changed.

## 12. MEM-16 – Worker stack high-water diagnostics

- [x] Added per-task high-water diagnostics to News, Weather and StationLogo after actual work and at cooperative stop where applicable.
- [x] Readings are taken from within the relevant task context. Raw units are logged without assuming byte/word conversion.
- [x] Decoder/audio/DSP/FFT/waterfall workers remain excluded.
- [x] StationLogo stack-diagnostic compile path verified by successful Run #148 on corrective commit `d6e9629fec00eb4934979b987af88b298e9dacc6`.
- [ ] Device measurements and task-stack interpretation remain required before any stack-size adjustment.
- [ ] Hardware validation remains gated on completion of the remaining non-decoder startup/memory audit and successful compile verification.

## 13. MEM-17 – BootDiagnostics lazy mutex

- [x] Boot log mutex is no longer created when persistent logging is disabled at boot.
- [x] Enabling persistent logging later creates the mutex on demand; disabling logging remains safe when the mutex was never created.
- [x] Compile verification after the corrective include completed successfully in Run #148 (`d6e9629`).
- [ ] Hardware-check persistent logging disabled at boot and enabled later.

## 14. MEM-18 – Weather no-location worker gate confirmed

- [x] Confirmed the service-level postal-code check occurs before completion semaphore and task allocation.
- [x] No Weather task/stack is created when no location is configured; valid settings reset the gate and allow later on-demand startup.
- [x] No source change required; initial concern was disproved by tracing the full call path.

## 11. Latest build failure and corrective include

- [x] Rechecked the newest Actions run from the branch overview: Run #147, commit `26c4e8d07a07069aca3f9a091e15c80fd7a5c99d`, completed with failure.
- [x] Compile log isolated the fatal error to `StationLogoClient.cpp`: `BootDiagnostics` was undeclared at the new worker stack-watermark log call.
- [x] Added the missing `../system/BootDiagnostics.h` include in commit `d6e9629fec00eb4934979b987af88b298e9dacc6`. No task lifecycle, stack depth, decoder/audio or timing-sensitive code changed.
- [x] Verified Run #148 for the corrective commit: `completed / success`; the `Compile-only / esp32s3-ospi` job and compile step succeeded.
- [ ] Hardware testing remains blocked until the remaining static audit is complete; compile success alone does not establish runtime behavior.

Run #147: https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50904159749


## 12. Run #148 – successful compile verification

- [x] Run #148 (`50906670989`) verified on `dev/first-build-preparation`, commit `d6e9629fec00eb4934979b987af88b298e9dacc6`.
- [x] Workflow conclusion: `success`; job `Compile-only / esp32s3-ospi`: `success`.
- [x] Sketch compile, DBFM app-slot validation, firmware binary preparation and artifact upload all completed successfully.
- [x] MEM-16 StationLogo stack-diagnostic and MEM-17 BootDiagnostics include compile gate passed.
- [ ] Continue static audit of remaining non-decoder startup allocations and fixed global buffers.
- [ ] Hardware measurements remain deferred until static audit completion; do not infer runtime stack/heap results from CI compile success.

Run #148: https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50906670989


## 15. Baseline-Hardwaretest – Startup- und Dienstgrenzen erneut bestätigt (2026-12-21)

- [x] Hauptsketch-Setup erneut geprüft: AudioCapture/Decoder werden nicht eager gestartet; WLAN-Konfiguration wird vorbereitet, Funknetzwerk bleibt beim WifiClient::begin() zunächst aus.
- [x] WLAN/AP/WebServer/mDNS werden über ensureStarted() bedarfsabhängig aktiviert.
- [x] News-/Weather-Worker benötigen Netzwerk-/Datenfreigabe und jeweilige Konfiguration; kooperativer Stop bleibt unverändert.
- [x] SNTP startet erst bei WLAN-Verfügbarkeit; EiBi-Download bleibt explizit.
- [x] FileManager-Tabelle wird beim Öffnen angelegt und beim Verlassen freigegeben.
- [x] Keine Änderung an Task-Prioritäten, Stackgrößen, Core-Affinity, Task-Lifecycle, Audio-/Decoderpfaden oder Framework-Tasks.
- [x] Statischer Startup-Batch ist ausreichend für einen Kaltstart-/Idle-Basistest; kein vollständiger Runtime-Audit-Abschluss behauptet.

### Freigegebener erster Gerätetest

- [ ] Kaltstart mit vollständigem seriellen Log bei 115200 Baud.
- [ ] Reset-Grund, Bootdiagnostik, Storage-/Settings-Status, Radio-/Display-Status und Memory-Stufen erfassen.
- [ ] 30–60 Sekunden Radio-Hauptbildschirm im Idle beobachten.
- [ ] Bestätigen, dass WLAN/AP beim Boot deferred bleibt und keine optionalen Worker unerwartet starten.
- [ ] Logs auf Watchdog-/Panic-/Reset-Hinweise prüfen.

Weiterhin offen bleiben reale Stack-High-Water-Messungen, Netzwerk-Stop-Latenzen, Suspend/Resume und die Laufzeit-Taskliste. Erst nach Auswertung des Baseline-Logs wird die nächste Teststufe festgelegt.



## 16. Korrektur: WLAN-Verbindung darf optionale Datenworker nicht starten (22.12.2026)

Die vorherigen Abschnitte 7, 9 und 15 beschrieben die News-/Weather-Worker als verbindungs- und konfigurationsabhängig. Das war unvollständig: Die Kombination aus WLAN-Verbindung und gespeicherter Konfiguration reichte in `WifiClient::update()` tatsächlich zum automatischen Worker-Start. Das Gerätelog bestätigte dies unmittelbar nach der WLAN-Verbindung.

### Geänderte Policy und Codepfade

- [x] News-/Weather-Worker starten nicht mehr allein aufgrund `WL_CONNECTED`, Datenfreigabe und gespeicherter Konfiguration.
- [x] `WifiClient::requestNews()` und `requestWeather()` bilden explizite Startanforderungen.
- [x] News-Anforderung erfolgt bei bewusster Auswahl des FM-Newsfeed-Layouts.
- [x] Wetter-Anforderung erfolgt beim bewussten Öffnen des Wetterberichts bzw. beim ausdrücklichen Speichern der Wetterkonfiguration.
- [x] Bei Verbindungsverlust werden aktive Worker kooperativ gestoppt. Bei Reconnect dürfen nur zuvor ausdrücklich angeforderte Dienste wieder anlaufen.
- [x] Der gespeicherte Newsfeed-Layoutwert allein aktiviert WLAN nicht mehr automatisch beim ersten Loop nach Boot.
- [ ] Nutzer-Compile und Gerätetest stehen aus. Keine Build-/Actions-Ausführung durch den Assistenten.

### Weitere Netzwerkreaktionen, die keine News-/Weather-Worker sind

| Funktion | Verhalten im geprüften Quellcode | Bewertung / nächste Prüfung |
|---|---|---|
| SNTP / ClockService | `systemClock.update(wifi.connected())` startet SNTP automatisch bei bestehender WLAN-Verbindung. | [ ] Nutzerentscheidung/Policy klären; Zeitabhängigkeiten vor Änderung prüfen. |
| StationLogo | Aktives FM-Logo-Layout kann bei fehlendem lokalen Logo `wifi.ensureStarted()` auslösen. | [ ] Prüfen, ob Online-Logoabruf explizit freigegeben werden muss. |
| EiBi-Download | `beginDownload(true)` wird über die Nutzeraktion im Settings-Menü angefordert; bei fehlender Verbindung wird die Anforderung befristet vorgemerkt. | [x] Kein automatischer Download nur durch WLAN-Verbindung gefunden. |
| EiBi-Schedule-Lookup | `EiBiService::update()` prüft lokal gespeicherte Einträge anhand UTC-Zeit und Frequenz. | [x] Kein Netzwerkabruf; nicht mit Download verwechseln. |
| TCP-Remote | `TcpRemoteService::update()` öffnet den Listener nur bei Netzwerkverfügbarkeit und aktivierter Einstellung. | [x] Konfigurationsgesteuerter Netzwerkdienst; kein eigener App-Worker. |
| Webserver / mDNS | Werden durch `ensureStarted()` und WLAN-Modus aktiviert. | [x] Teil des explizit gestarteten WLAN-/Setup-Modus; nicht durch bloße Verbindung zusätzlich gestartet. |
| WLAN-Scan / Reconnect | Bestandteil der WLAN-Verbindungsverwaltung. | [x] Notwendige Verbindungspflege; kein optionaler Inhaltsdienst. |

### Verifikation nach Nutzer-Build

- [ ] WLAN verbinden, 60 Sekunden im Radio-Hauptbildschirm warten: keine `[NEWS] begin entered`- oder `[WEATHER] begin entered`-Meldung.
- [ ] Wetterbericht öffnen: WeatherWorker darf starten.
- [ ] Newsfeed-Layout ausdrücklich auswählen: NewsFeed darf starten.
- [ ] Reconnect testen: nur explizit angeforderte Dienste dürfen fortgesetzt werden.
- [ ] Watchdog-/Brownout-Verhalten anhand vollständigem seriellen Log separat prüfen.

**Hinweis:** Die neue Start-Gating-Logik belegt keine Behebung des zuvor beobachteten WeatherWorker-Watchdogs. Sie verhindert zunächst den ungefragten Start und macht den nächsten Gerätetest reproduzierbar.


### Ergänzende Korrektur – StationLogo darf WLAN nicht aktivieren

- [x] Automatischen `wifi.ensureStarted()`-Aufruf aus dem aktiven StationLogo-Layout entfernt.
- [x] Lokale Logos bleiben unverändert verfügbar.
- [x] Online-Logos dürfen nur geladen werden, wenn WLAN bereits durch den Nutzer bzw. eine andere ausdrücklich gewählte Funktion eingeschaltet wurde.
- [ ] Auf dem Gerät prüfen: FM/DAB-Logo-Layout mit fehlendem lokalem Logo bei ausgeschaltetem WLAN öffnen; WLAN muss aus bleiben.
- [ ] Bei bereits eingeschaltetem WLAN prüfen, dass Online-Logo-Lookup weiterhin funktioniert.


## 17. Nutzerentscheidung: EiBi explizit, Uhrzeit automatisch; Dienstewarteschlange als Architekturziel (22.12.2026)

### EiBi – genauer Startpfad

- [x] Menüaktion `menuPage == 5 && menuSelection == 8` ist die einzige im geprüften Hauptsketch gefundene Stelle, die `eibiDownloadPending` setzt bzw. `eibi.beginDownload(true)` direkt aufruft.
- [x] Bei fehlender WLAN-Verbindung wartet nur diese zuvor ausdrücklich angeforderte Aktion auf den Router; der Pending-Request läuft über den vorhandenen 60-Sekunden-Zeitrahmen aus.
- [x] `EiBiService::update()` führt bei vorhandener lokaler Schedule-Datei nur den lokalen Frequenz-/Zeit-Lookup aus. Es startet keinen Netzwerkdownload.
- [x] Nutzerentscheidung: kein automatischer EiBi-Download allein durch WLAN-Verbindung. Eine bereits bewusst ausgelöste, noch wartende Anforderung darf nach Verbindung fortgesetzt werden.

### ClockService / Zeitzone

- [x] Nutzerentscheidung: SNTP darf bei WLAN-Verbindung automatisch synchronisieren; nicht auf manuelle Auswahl beschränken.
- [x] Quellcode setzt `TZ=CET-1CEST,M3.5.0/2,M10.5.0/3`, hält Epoch-Zeit in UTC und konvertiert lokale Zeit mit Europe/Berlin-Regeln. Das entspricht Münster: Winter UTC+1, Sommer UTC+2.
- [x] SNTP startet bei `wifi.connected()`, stoppt bei Verbindungsverlust und ist auf fünf Minuten Synchronisationsintervall eingestellt.
- [ ] UI-Audit: Zeit-/Datumsfelder in Settings auffinden und nachvollziehen, warum die Anzeige laut Nutzer nicht automatisch aktualisiert wird. Backend-Zeitzonenregel und UI-Anzeige getrennt prüfen.

### Dienstewarteschlange – noch nicht implementiert

- [ ] Vollständige Klassifizierung vorhandener Worker und größerer Vorgänge nach Echtzeitkritikalität, Ressourcenbedarf und Abhängigkeiten.
- [ ] Startkoordinator für geeignete optionale Hintergrunddienste spezifizieren (nicht für Audio-/Decoder-Echtzeitpfade).
- [ ] Zustandsautomat, Prioritäten, kooperativen Abbruch, Timeouts und begrenzte Retry-Regeln definieren.
- [ ] Nur ressourcenintensive Startphasen serialisieren; unabhängige, leichte Systemdienste wie Uhrzeit-/Netzwerkpflege nicht unnötig verzögern.
- [ ] Status-/Bitte-warten-Meldung nicht blockierend in die UI integrieren.
- [ ] Heap-/Largest-block-/Stack-High-Water-Daten aus dem vorhandenen MemoryManager als Diagnosebasis verwenden; Grenzwerte erst nach realen Messungen festlegen.
- [ ] Watchdog und Brownout als separate Fehlerklassen behandeln; Warteschlange nicht als garantierte Fehlerbehebung darstellen.

**Quellcode-Stand:** MemoryManager erfasst bereits freien/größten Speicherblock, Fragmentierungsindikatoren, Allokationsfehler, Modulstatistiken und Stack-High-Water des aufrufenden Tasks. Er ist derzeit ein Diagnose-/Tracking-System, kein Scheduler und keine automatische Speicherreservierungs- oder Task-Startverwaltung.


## 18. ATS Mini Dev Vergleich – erste Quellcodebefunde (22.12.2026)

Referenzrepo `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, read-only. Geprüfte Dateien: `ats-mini/ats-mini.ino`, `ats-mini/sketch.yaml`, `ats-mini/EibiTime.h`, `ats-mini/PageConfig.h`, `ats-mini/PageMemory.h`, `README.md`.

| Prüfpunkt | ATS Mini Dev – Befund | Status |
|---|---|---|
| Hauptarchitektur | setup()/loop()-zentriert; periodische Arbeit im zentralen Loop | [x] |
| Eigene FreeRTOS-Tasks | Im geprüften Hauptsketch keine expliziten xTaskCreate-/xTaskCreatePinnedToCore-Aufrufe gefunden | [x] |
| Wetter/Band Opening | Service-Update nur bei aktiver jeweiliger Ansicht | [x] |
| NTP | Zeitgesteuerter Aufruf aus Hauptloop, 60-s-Prüfintervall | [x] |
| PSRAM | Bootprüfung; Display-Sprite explizit in PSRAM; Fehler bei fehlender PSRAM | [x] |
| Task-/Bibliotheksdetails | Intern erzeugte Tasks und alle Bibliotheks-Callbacks noch nicht vollständig untersucht | [ ] |
| Heap-/Stack-Metriken | Direkter Vergleich mit Galaxy-MemoryManager noch offen | [ ] |

### Erste Arbeitshypothese

ATS Mini Dev könnte einen Teil seiner Stabilität dadurch erreichen, dass mehr Arbeit kooperativ und inkrementell im Hauptloop erledigt wird, statt mehrere eigene Worker parallel zu starten. Diese Hypothese ist plausibel, aber noch nicht bewiesen. Die eigentliche Ursache kann zusätzlich oder stattdessen in Stackgrößen, blockierenden Calls, Heap-Fragmentierung, PSRAM-Verwendung oder Nebenläufigkeitsfehlern liegen.

### Konkrete nächste Prüfschritte

- [ ] Galaxy OS Task-Inventur inkl. xTaskCreate*, Task-Stack, Core, Priorität und Lebensdauer.
- [ ] ATS Mini Dev Suche über den gesamten relevanten Quellbaum und eingebundene Bibliotheken nach Tasks, Timern, Async-Callbacks und Allokationen.
- [ ] Wetter/News/EiBi/NTP/WLAN/TCP/Webserver sowie Decoder-/FFT-Puffer paarweise gegenüberstellen.
- [ ] Prüfen, ob einzelne Galaxy Worker in nicht-blockierende Loop-Services umgebaut werden können.
- [ ] Erst danach Dienstekoordination bzw. gezielte Task-Reduktion entwerfen.

**Abgrenzung:** MemoryManager in Galaxy OS ist derzeit Diagnose/Tracking und kein Ressourcen-Scheduler. ATS-Vergleich ist rein lesend; Referenzrepo nicht verändert. Kein Build/Actions-/Hardwaretest ausgeführt.


## 19. Vertiefter News-/Weather-Lifecycle-Audit – erster Befund (22.12.2026)

Geprüfte Dateien auf `dev/first-build-preparation`: `WifiClient.cpp/.h`, `NewsService.cpp/.h`, `WeatherService.cpp/.h`. Die Start-Gating-Änderung ist vorhanden; der Lifecycle ist damit aber noch nicht abschließend freigegeben.

### Bestätigte Implementierung

- [x] `WifiClient::requestNews()` und `requestWeather()` setzen getrennte explizite Nutzeranforderungen.
- [x] `startDataWorkers()` prüft die jeweilige Anforderung; News benötigt zusätzlich aktivierte Konfiguration und mindestens einen Feed.
- [x] Weather benötigt eine gültige PLZ; ohne PLZ wird kein Weather-Task angelegt.
- [x] Reconnect darf nur zuvor angeforderte Dienste erneut starten.
- [x] News verwendet einen Worker mit 8192 Stack-Einheiten, Priorität 1, Core 0.
- [x] Weather verwendet einen Worker mit Stackparameter 12288, Priorität 1, Core 0.
- [x] Beide Worker prüfen kooperative Stop-Flags und besitzen Completion-Semaphoren.
- [x] Weather begrenzt HTTP-Antwortkörper auf 65.535 Byte; News begrenzt Feed-Antworten auf 98.304 Byte.

### Neu erkannte Risikostellen – noch keine Fehlerursache abschließend bewiesen

1. **Synchroner Stop im WLAN-Updatepfad:** `WifiClient::update()` ruft bei fehlender Verbindung oder nicht erlaubten Datendiensten `stopDataWorkers()` auf. Diese Funktion fordert beide Worker zum Stop auf und ruft anschließend `waitForStop()` für News und Weather synchron auf. Die Warteoperation verwendet `portMAX_DELAY`. Damit kann der WLAN-/Hauptloop auf das Ende von Netzwerkoperationen warten.
2. **Nicht sofort abbrechbare HTTP-/TLS-Operationen:** Weather verwendet HTTP-Timeouts von 8 Sekunden und führt mehrere Requests nacheinander aus. News verwendet Connect-/Read-Timeouts von 5 Sekunden und kann mehrere Feeds nacheinander abrufen. Stop-Flags werden zwischen Phasen geprüft, können einen bereits blockierenden Netzwerkaufruf aber nicht zwingend sofort unterbrechen.
3. **Watchdog-Relevanz:** Die Kombination aus synchronem Warten im Loop und noch laufenden HTTP-/TLS-Aufrufen ist ein konkreter Kandidat für zu lange Blockierzeiten. Das ist eine statische Risikobewertung, keine bestätigte Erklärung des früheren Watchdog-Logs.
4. **Completion-/Restart-Grenze:** Beide Worker signalisieren ihre Completion unmittelbar vor dem Task-Ende. Die genaue Reihenfolge von Semaphore-Signal, Statusflag/TaskHandle-Rücksetzung und möglichem Neustart muss auf Race Conditions geprüft werden.
5. **News-Zustand global:** News nutzt mehrere namespace-globale Worker-/Semaphore-/Stop-Variablen. Sicherstellen, dass nur eine Instanz existiert und dass Start/Stop nicht aus konkurrierenden Kontexten ausgelöst werden.

### Nächste Audit-Schritte

- [ ] Alle Aufrufstellen von `stopDataWorkers()`, `requestStop()`, `waitForStop()`, `begin()` und `requestRefresh()` einschließlich Event- und UI-Kontext erfassen.
- [ ] Exakte HTTP-/TLS-Timeouts, Retry-Schleifen, Stream-Leseverhalten und Stop-Latenz beider Services vollständig nachverfolgen.
- [ ] Prüfen, ob ein Worker-Stop im Hauptloop überhaupt synchron warten darf; bevorzugt nicht-blockierende Zustandsmaschine/Completion-Polling entwerfen.
- [ ] Completion-Semaphoren und Worker-Zustandsflags gegen gleichzeitigen Stop, Disconnect, Reconnect und erneute Nutzeranforderung prüfen.
- [ ] Prüfen, ob News und Weather bei gleichzeitiger expliziter Anforderung gleichzeitig starten können und ob ihre Speicherpeaks kollidieren.
- [ ] Task-Stackgrößen nur anhand echter HWM-Messungen bewerten; keine vorschnelle Verkleinerung.
- [ ] Danach erst Korrekturen implementieren und die Änderungen hier abhaken.

**Wichtig:** Die aktuelle Start-Gating-Änderung bleibt bestehen. Dieser Audit hebt sie nicht auf. Es werden keine Decoder-/Audio-/DSP-/FFT-Pfade angefasst. Noch keine Quellcodeänderung, kein Build und kein Hardwaretest in diesem Audit-Schritt.

## 20. ATS Mini Dev – vertiefter Taskvergleich und Korrektur der ersten Hypothese (22.12.2026)

Die erste Loop-zentrierte Arbeitshypothese wird nach Prüfung weiterer ATS-Quellen ausdrücklich präzisiert. ATS Mini Dev verwendet eigene FreeRTOS-Tasks; die Loop-Steuerung bedeutet nicht, dass die Firmware ohne Worker arbeitet.

### Bestätigte ATS-Taskbefunde

| Dienst | ATS-Befund | Vergleich / Status |
|---|---|---|
| Weather | `WeatherWorker`, Stackparameter 12288, Priorität 1, Core 0 | Galaxy nutzt dieselben Taskparameter. |
| Weather HTTP | Client- und HTTP-Timeout jeweils 3000 ms | Galaxy aktuell jeweils 8000 ms. |
| Band Opening | `BandOpenWorker`, Stackparameter 12288, Priorität 1, Core 0 | ATS besitzt ebenfalls einen separaten Netzwerkworker. |
| Audio Capture | `audio-capture`, Stack 4096, Priorität 3, Core 0 | Gemeinsamer Capture-Ansatz; Echtzeitpfad bleibt geschützt. |
| FTX Decoder | Stack 16384, Priorität 2, Core 1; Queue-Tiefe 160 | Nicht Teil des aktuellen Memory-Refactors. |
| NAVTEX / WEFAX | Eigene Capture-Tasks vorhanden | Weitere Taskarchitektur muss gesondert verglichen werden. |
| StationLogo | One-shot-Task, Stack 8192 | Galaxy hat ebenfalls eine One-shot-Logo-Task. |

### Konsequenz für Galaxy OS

- [x] Die Annahme „ATS ist stabil, weil es keine eigenen Tasks verwendet“ ist widerlegt.
- [x] Galaxy Weather und ATS Weather haben dieselben dokumentierten Taskparameter (Stack/Priorität/Core).
- [x] Ein konkreter Unterschied im Wetter-Netzwerkpfad wurde gefunden: ATS setzt 3-s-Timeouts, Galaxy 8-s-Timeouts.
- [x] Beide Wetterimplementierungen verwenden beim Stop eine synchrone Completion-Warteoperation; die Stop-Aufrufkontexte und vollständigen Abbruchlatenzen müssen verglichen werden.
- [ ] ATS-UI-Aufrufstellen für Weather/Band Opening verifizieren: wann wird begin() ausgelöst und wann stop() aufgerufen?
- [ ] Requestanzahl und maximale Gesamtdauer eines Wetterabrufs in beiden Implementierungen vergleichen.
- [ ] News gibt es im bisherigen ATS-Vergleich nicht als gleichwertig geprüften Dienst; Galaxy News muss separat bewertet werden.
- [ ] Bibliotheksinterne Tasks, Async-Webserver und Framework-Tasklast weiter inventarisieren.

**Neue Arbeitshypothese:** Stabilität könnte weniger von „Task oder Loop“ abhängen, sondern von begrenzter Netzwerklaufzeit, kontrollierter Aktivierung nur während der benötigten Ansicht, sauberer Stop-/Reconnect-Sequenz und niedrigerem gleichzeitigen Ressourcenpeak. Noch nicht bewiesen.

## 21. UI-gebundene Dienst-Lebensdauer – konkreter Galaxy-Befund (22.12.2026)

- [x] ATS Weather UI startet den Dienst beim Eintritt und stoppt ihn beim Verlassen (`WeatherUi.cpp`, begin/stop).
- [x] Galaxy startet Weather beim Eintritt in Menüseite 18, hat im geprüften Hauptsketch aber keinen passenden Stop-/Release-Aufruf beim Verlassen.
- [x] Galaxy `weatherRequested_` bleibt sticky; nach WLAN-Reconnect wird der Dienst erneut gestartet, auch wenn die Wetterseite inzwischen verlassen wurde.
- [x] Galaxy `newsRequested_` ist ebenfalls sticky; ein Release beim Wechsel des FM-Layouts wurde in den geprüften Aufrufstellen nicht gefunden.
- [ ] Alle Wege identifizieren, über die Wetterseite bzw. Newsfeed-Layout verlassen oder deaktiviert werden.
- [ ] Zentrale Demand-Lease-API für UI-gebundene Dienste spezifizieren; keine verteilten Einzel-Flags ohne klare Freigabe.
- [ ] Release nicht-blockierend gestalten; Loop darf nicht per `portMAX_DELAY` auf Netzwerkworker warten.
- [ ] Reconnect nur für weiterhin aktive Leases erlauben.
- [ ] UI-/Menüwechsel testen, einschließlich Zurück, Encoder, Schnellwechsel und Wi-Fi-Suspend.

**Wichtig:** ATS hat ebenfalls einen WeatherWorker. Der relevante Vergleich ist hier sein ansichtsgebundener Lebenszyklus (Start beim Öffnen, Stop beim Verlassen), nicht das vollständige Vermeiden eigener Tasks.



## 22. Vollständigerer Aufrufkontext – WLAN-Stop, News/Weather-Requests und Completion (22.12.2026)

Geprüft wurden zusätzlich die vollständigen relevanten Aufrufstellen in galaxy-os.ino, WifiClient.cpp/.h, NewsService.cpp/.h und WeatherService.cpp/.h.

### Tatsächliche Stop-Aufrufkontexte

- [x] WifiClient::update() ruft stopDataWorkers() in jedem Loop-Durchlauf auf, solange WLAN nicht verbunden ist oder Datendienste im aktuellen WLAN-Modus nicht erlaubt sind.
- [x] stopDataWorkers() fordert zuerst beide Worker kooperativ zum Stop auf und wartet danach synchron auf News und Weather.
- [x] Beide waitForStop()-Implementierungen verwenden xSemaphoreTake(..., portMAX_DELAY).
- [x] WifiClient::suspend() ruft ebenfalls stopDataWorkers() auf; der Aufruf erfolgt unter anderem beim Wechsel in einen Decoder-Scope.
- [x] WifiClient::setMode() ruft stopDataWorkers() für Modi außerhalb AP_CONNECT/CONNECT auf.
- [ ] Diese Stop-Pfade auf asynchrones Anfordern plus nicht-blockierendes Completion-Polling umstellen; insbesondere darf WifiClient::update() nicht auf HTTP/TLS-Ende warten.

### Netzwerk-Laufzeit und Ressourcenlast

- [x] Galaxy Weather führt pro vollständiger Aktualisierung bis zu vier serielle HTTP-Phasen aus: Postleitzahl-/Ortsauflösung (OpenPLZ), Geocoding, aktuelle Bedingungen und Vorhersage.
- [x] Galaxy Weather setzt sowohl WiFiClientSecure als auch HTTPClient auf 8.000 ms Timeout.
- [x] News kann bis zu vier konfigurierte Feeds nacheinander abrufen; Connect-/Read-Timeouts sind jeweils mit 5.000 ms definiert.
- [x] Stop-Flags werden zwischen Netzwerkphasen und während der Feed-Verarbeitung geprüft. Ein bereits blockierendes GET() bzw. eine blockierende Stream-Leseoperation wird dadurch nicht unmittelbar unterbrochen.
- [ ] Effektive Gesamtlaufzeit und Abbruchlatenz anhand konkreter Arduino-ESP32-/HTTPClient-Semantik weiter eingrenzen; keine pauschale Maximaldauer behaupten.
- [ ] ATS-Weather-Requestanzahl und Abbruchlatenz exakt gegenüberstellen; 3-s-Timeouts allein beweisen noch keine 3-s-Gesamtzeit.

### Startanforderungen und UI-Kontext

- [x] Wetterseite 18 fordert Weather beim Eintritt an und fordert es zusätzlich in jedem Loop-Durchlauf erneut an, solange menuPage == 18.
- [x] requestWeather() setzt dabei weatherConfigChecked_ jedes Mal zurück. Ohne gültige PLZ kann dies wiederholte Startversuche auslösen; die Prüfung ist noch nicht sauber an eine neue Konfigurationsgeneration gebunden.
- [x] Beim Verlassen der Wetterseite über den Encoder wird zu PROGRAMME zurückgekehrt, ohne die Wetteranforderung freizugeben.
- [x] News wird beim expliziten Wechsel auf FM-Layout 3 angefordert; ein Release beim Wechsel auf ein anderes FM-Layout fehlt im geprüften Adapter.
- [x] newsRequested_ und weatherRequested_ sind sticky Flags; Reconnect startet deshalb auch Dienste erneut, deren ursprüngliche Ansicht inzwischen verlassen wurde.
- [ ] Alle weiteren Navigation-/Sleep-/Quick-Menu-/WLAN-Modus-Übergänge in eine zentrale Zustandsverwaltung einbeziehen.

### Completion-/Restart-Grenze

- [x] News-Worker gibt die Completion-Semaphore und setzt danach workerRunning = false, bevor vTaskDelete(nullptr) ausgeführt wird.
- [x] Weather-Worker gibt die Completion-Semaphore unmittelbar vor vTaskDelete(nullptr) frei; taskHandle_ wird erst vom wartenden Aufrufer zurückgesetzt.
- [ ] Beide Implementierungen gegen Disconnect, doppelten Stop, bereits abgeschlossenen Worker und unmittelbaren Neustart formal absichern.
- [ ] Für den neuen Lifecycle eine eindeutige Zustandsfolge definieren: Idle → Starting → Running → StopRequested → Stopped/CompletionConsumed → Idle.
- [ ] Semaphore-/TaskHandle-Besitz genau einem Lifecycle-Koordinator zuordnen; keine Wiederverwendung einer Completion-Semaphore, solange der alte Worker noch im Exit-Pfad ist.

### Vorläufige Architekturentscheidung

- [ ] UI-gebundene Demand-Leases statt dauerhaft gesetzter requested-Flags: Weather-Lease nur während Wetteransicht; News-Lease nur während Newsfeed-Layout.
- [ ] Ein Release setzt die Demand-Anforderung sofort zurück und fordert Stop an, wartet aber nicht synchron.
- [ ] Reconnect darf nur aktive Leases wieder aufnehmen.
- [ ] Ein optionaler einmaliger Refresh aus der Web-Konfiguration muss von einer dauerhaften UI-Lease getrennt modelliert werden.
- [ ] Worker-Neustart bleibt gesperrt, bis Completion sicher konsumiert und der alte Task-Exit abgeschlossen ist.

**Quellcode-Stand:** Weiterhin keine Quellcodeänderung in diesem Audit-Schritt. Keine Build-/Actions-Ausführung und kein Hardwaretest.


## 23. Eigene FreeRTOS-Tasks – Quellbaum-Inventur (22.12.2026)

Die relevanten C++-Quellen unter firmware/galaxy-os/src wurden nach Task-Erzeugung, Timer-Erzeugung, dynamischer Allokation und unbeschränkten Semaphore-Warteoperationen durchsucht. In den geprüften Projektquellen sind folgende eigene Task-Erzeugungen bestätigt:

| Task | Erzeuger / Zweck | Stackparameter | Priorität | Core | Lebensdauer / Einordnung |
|---|---|---:|---:|---:|---|
| audio-capture | AudioCaptureService, periodische ADC-Samples für registrierte Consumer | 4096 | 3 | 0 | Start bei erstem Subscriber; beendet sich nach ausbleibenden Subscribern selbst |
| ftx-decoder | FtxDecoderService, Decoder-/DSP-Verarbeitung | 16384 Bytes laut Service-Konstante | 2 | 1 | Explizite Decoder-Session; Exit wartet auf Workerabschluss |
| NewsFeed | NewsService, RSS-/Atom-Abruf und Parsing | 8192 | 1 | 0 | Explizite News-Anforderung; kooperativer Stop |
| WeatherWorker | WeatherService, Wetterabruf und JSON-Verarbeitung | 12288 | 1 | 0 | Explizite Wetteranforderung; kooperativer Stop |
| stationLogo | StationLogoClient, einmalige Logo-Suche | 8192 | 1 | nicht explizit gepinnt | One-shot-Task; beendet sich nach Lookup |

### Weitere geprüfte Dienste ohne eigene Task-Erzeugung im Projektcode

- [x] WifiScanner: asynchroner Scan-/Zustandsablauf, aber keine eigene Task-Erzeugung in der geprüften Implementierung gefunden.
- [x] TcpRemoteService: Listener-/Client-Verarbeitung im bestehenden Updatepfad; keine eigene Task-Erzeugung gefunden.
- [x] EiBiService: Download wird über den expliziten Menüpfad gestartet; keine eigene Task-Erzeugung gefunden.
- [x] ClockService: SNTP-/Zeitverwaltung; keine eigene Task-Erzeugung im Projektcode gefunden.
- [x] ScanService, SeekService, CwDecoderService, RttyDecoder und FmAudioFftService: in den geprüften Quellen keine eigene Task-Erzeugung gefunden.
- [x] Kein eigenes xTimerCreate-/std::thread-Muster in den geprüften Projektquellen gefunden.
- [ ] Bibliotheks-/Framework-interne Tasks (Wi-Fi, TCP/IP, Async-/HTTP-Stack, Display-/Audio-Bibliotheken) sind damit ausdrücklich nicht inventarisiert.

### Echtzeit- und Lifecycle-Grenzen

- [x] AudioCapture beendet seinen Task selbst, wenn keine Consumer mehr registriert sind; die Subscriber-Lifecycle-Mutexoperationen verwenden portMAX_DELAY.
- [x] FTX besitzt eigene Queue-/Mutex-/Worker-Ressourcen und wartet beim Exit auf den Decoder-Worker. Dieser Pfad bleibt im aktuellen News-/Weather-Refactor unverändert.
- [x] StationLogo startet einen One-shot-Task nach aktivem Logo-Lookup; der Pfad ist vom News-/Weather-Start-Gating getrennt.
- [ ] Framework-Tasklast und reale Task-Stack-HWM-Werte erst nach dem Nutzer-Build/Hardwaretest bewerten.

**Abgrenzung:** Diese Inventur erfasst eigene Task-Erzeugungsstellen in den geprüften Projektquellen, nicht sämtliche Tasks des ESP32-/Arduino-Frameworks. Decoder-, Audio-, DSP- und FFT-Pfade bleiben unangetastet.


## 24. Architekturentscheidung – Demand aus aktivem UI-Zustand ableiten (22.12.2026)

Nach dem vollständigen Aufrufpfad-Review wird die Freigabe nicht über einzelne Menü-Klick-Handler verteilt. Das wäre bei Encoder-Zurück, Long-Press, Schnellmenü, Parent-Menüs und späteren Navigationserweiterungen fehleranfällig.

### Vorgesehene Demand-Quelle

- [x] Wetteransicht ist Menüseite 18; ihr Verlassen erfolgt unter anderem über den Encoder-Back-Pfad in PROGRAMME.
- [x] Newsfeed ist FM-Layout 3; Layoutwechsel werden über die FM-Layoutauswahl gesetzt.
- [x] Der Hauptloop kennt den tatsächlich aktiven Menü-/Radio-/Layoutzustand bereits zentral.
- [ ] Zentrale Aktualisierung der Netzwerk-Demands aus dem effektiven UI-Zustand im Hauptloop ergänzen.
- [ ] Weather-Demand nur aktiv, wenn Wetterseite 18 tatsächlich sichtbar/aktiv ist.
- [ ] News-Demand nur aktiv, wenn kein Menü/Overlay die Radioansicht verdeckt, FM-Modulation aktiv ist und FM-Layout 3 dargestellt wird.
- [ ] Demand-Wechsel idempotent behandeln; nur Flanken (inactive→active / active→inactive) lösen Start/Stop aus.

### Nicht-blockierender Worker-Lifecycle

- [x] Aktueller Stop wartet synchron mit portMAX_DELAY; das ist im WifiClient::update()-Pfad nicht zulässig.
- [x] Beide Worker besitzen Completion-Semaphoren, die derzeit über waitForStop() konsumiert werden.
- [ ] Service-API um pollStopCompletion()/stopPending()-Semantik erweitern; kein Warten im Hauptloop.
- [ ] Stop-Anforderung darf mehrfach und idempotent erfolgen.
- [ ] Ein Worker darf erst erneut gestartet werden, nachdem seine Completion konsumiert und sein Lifecycle-Zustand auf Idle zurückgesetzt wurde.
- [ ] Task-Exit-Reihenfolge so festlegen, dass nach Completion-Signal keine gemeinsam genutzten Worker-Globals mehr verändert werden.
- [ ] News-Worker-Completion/Start gegen die namespace-globalen Flags und den globalen workerInstance-Zeiger absichern.
- [ ] Weather-TaskHandle und Semaphore erst im Polling-Pfad nach konsumierter Completion freigeben.
- [ ] Suspend/Modewechsel fordern Stop an, bleiben aber nicht im Hauptloop auf Netzwerkoperationen stehen.

### WLAN- und Konfigurationsereignisse

- [x] WLAN-Reconnect startet derzeit sticky angeforderte Services erneut.
- [x] Web-Konfigurationsspeichern kann derzeit Weather über requestWeather() unabhängig vom sichtbaren Wetterbildschirm anfordern.
- [ ] Reconnect soll nur aktive UI-Demands fortsetzen.
- [ ] Speichern einer News-/Weather-Konfiguration darf keine dauerhafte Hintergrundanforderung erzeugen; bei aktivem Demand darf ein Refresh markiert werden.
- [ ] SYNC_ONLY bleibt ausschließlich für Zeit-Synchronisierung reserviert; News/Weather dürfen dort nicht anlaufen.
- [ ] TCP Remote und SNTP bleiben von News-/Weather-Demand getrennt.

### Begrenzung gleichzeitiger Starts

- [ ] Netzwerkdienste über einen kleinen Coordinator starten: pro Loop maximal eine neue speicherintensive Worker-Erzeugung.
- [ ] Bereits laufende Audio-/FTX-Echtzeit-Tasks nicht in diese Startwarteschlange einbeziehen und nicht verzögern.
- [ ] Ein aktiver Weather-Worker und ein aktiver News-Worker dürfen weiter parallel laufen, sofern beide Demands bestehen; erst die Initialstarts werden entzerrt.
- [ ] Startversuche bei fehlender Konfiguration/fehlendem Speicher mit Backoff behandeln, nicht jede Loop-Runde erneut versuchen.

**Status:** Architektur festgelegt, Quellcodeänderung noch nicht begonnen. Vor dem Patch werden die Service-Completion- und globalen Zustandsvariablen nochmals gegen den neuen Zustandsautomaten geprüft.


## 25. Worker-Completion-Rennen und Loop-Reihenfolge (22.12.2026)

### News-Completion

- [x] News-Worker setzt workerInstance auf nullptr, signalisiert workerStopped und setzt workerRunning vor vTaskDelete(nullptr) zurück.
- [x] News waitForStop() prüft workerRunning vor dem Semaphore-Take. Wenn der Worker zwischen requestStop() und waitForStop() bereits workerRunning=false setzt, kann waitForStop() zurückkehren, ohne die Completion-Semaphore zu konsumieren.
- [x] begin() leert die Completion-Semaphore beim nächsten Start mit xSemaphoreTake(..., 0); das kaschiert den nicht zentral verwalteten Abschlusszustand, ersetzt aber keine eindeutige Lifecycle-State-Machine.
- [ ] News-Lifecycle auf einen expliziten Zustand umstellen; Completion muss auch dann konsumiert werden, wenn workerRunning bereits false ist.
- [ ] Vor erneutem Start muss der alte Worker seinen gemeinsamen Zustand verlassen haben; Worker darf nach dem Completion-Signal keine weiteren globalen Worker-Variablen verändern.

### Weather-Completion

- [x] Weather behält taskHandle_ bis zum Completion-Take; dadurch bleibt running() während des Exit-Fensters true.
- [x] waitForStop() konsumiert Completion, setzt danach taskHandle_ zurück und löscht die Semaphore.
- [ ] Nicht-blockierendes Polling muss den Weather-Handle/Semaphore-Paarbesitz eindeutig verwalten; kein Begin während StopRequested/CompletionPending.
- [ ] Bei mehrfachen Stop-Anforderungen darf weder eine Semaphore doppelt gelöscht noch ein Handle vor Completion verworfen werden.

### Loop-Reihenfolge als Designbedingung

- [x] Hauptloop ruft aktuell wifi.update() vor newsService.update() und weatherService.update() auf.
- [x] Die aktuellen Service-Updates übertragen nur WLAN-Status; sie leiten keine UI-Nachfrage ab.
- [x] Menü-/Encoder-Ereignisse werden erst nach diesen Service-Updates verarbeitet; ein neu geöffneter Dienst kann daher frühestens im nächsten Loop-Tick angefordert werden.
- [ ] Demand-Synchronisierung nach Verarbeitung der Eingabeereignisse und vor dem Rendern durchführen, damit Start/Release den finalen UI-Zustand dieses Loop-Durchlaufs abbildet.
- [ ] WifiClient::update() soll Completion pollen und Startanforderungen verwalten; der Hauptsketch meldet nur gewünschte Demand-Zustände.
- [ ] Beim Disconnect Stop anfordern und pollen, nicht in jedem Loop-Durchlauf erneut synchron stoppen.
- [ ] Reconnect und Demand-Update müssen in definierter Reihenfolge laufen: Completion poll → Verbindungszustand → Demand/Startfreigabe → höchstens ein neuer Workerstart.

### Konfigurationsspeichern

- [x] handleWeatherSave() ruft aktuell requestWeather() auf und erzeugt damit unabhängig vom sichtbaren UI eine dauerhafte Weather-Anforderung.
- [x] handleNewsSave() aktualisiert die Service-Konfiguration; der Worker kann über das gesetzte refreshRequested einen Abruf durchführen, sofern er bereits läuft.
- [ ] Konfigurationsänderung nur als Refresh-Pending markieren; sie darf keinen eigenständigen UI-Demand oder Workerstart erzeugen.
- [ ] Wenn die passende Ansicht gerade aktiv ist, darf der laufende/neu startende Worker die geänderte Konfiguration übernehmen.

**Status:** Weitere Race- und Loop-Abhängigkeiten sind dokumentiert. Noch keine Firmwarequelle geändert.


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


## Aktueller Branch-Abgleich – Weather UI-/Worker-Lifecycle (22.12.2026)

Geprüft gegen `Galaxy-OS` / `dev/first-build-preparation`, HEAD `e903c056e095c5621a565ba703c608874b0ad40c`.

- [x] Aktiver Einstieg über PROGRAMME-Seite 46, Auswahl 6.
- [x] Weather-Seite 18 wird über ShortPress zurück zu Seite 46 verlassen; LongPress schließt das Menü.
- [x] Kein Demand-Release in diesen Exit-Pfaden vorhanden.
- [x] `weatherRequested_` bleibt sticky und kann nach Reconnect einen Workerstart auslösen.
- [x] `handleWeatherSave()` startet durch `requestWeather()` einen Worker auch unabhängig von der UI-Sichtbarkeit.
- [x] Kein wiederholter `requestWeather()`-Aufruf pro Hauptloop im geprüften HEAD gefunden; ältere Notiz im Memory Audit wurde korrigiert.
- [x] `WifiClient::update()`, `suspend()` und `setMode()` erreichen aktuell einen synchronen Stop über `waitForStop()`; Weather wartet unbeschränkt mit `portMAX_DELAY`.
- [ ] WLAN-Suspend-/Modewechsel als asynchronen Übergang modellieren, damit die Funkhardware nicht vor Workerabschluss abgeschaltet wird.
- [ ] UI-Demand nach der vollständigen Eingabeverarbeitung zentral ableiten.
- [ ] Completion-Signal/Task-Selbstlöschung und Ressourcenfreigabe gegen unmittelbaren Neustart absichern.

**Hinweis:** Diese Dokumentation ist ein Quellcode-Audit, keine Runtime-Verifikation. Keine Firmwaredatei wurde geändert; kein Build, keine Action und kein Gerätetest wurde gestartet.


## Ergänzung – asynchroner WLAN-Suspend und Decoder-Orchestrierung (22.12.2026)

Die vollständigen Aufrufstellen wurden auf dem aktuellen Branch geprüft:

- `suspendWifiForDecoder()` ruft `wifi.suspend()` auf und wird vor CW- und FTX-Starts verwendet.
- FTX kann aus mehreren Menüpunkten gestartet bzw. bei einer Offline-Sync-Einstellungsänderung erneut gestartet werden.
- CW besitzt sowohl einen Presetstart als auch einen direkten Menüstart.
- Die aktuellen Aufrufer starten den Decoder unmittelbar nach dem Suspend-Aufruf und übergeben `wifi.isOff()` als Freigabebedingung.
- `wifi.setMode()` wird aus dem WLAN-Einstellungsmenü aufgerufen. Der aktuelle Aufruf erwartet eine unmittelbar abgeschlossene Modusänderung.
- `WifiClient::update()` ruft bei SYNC_ONLY-Timeout selbst `suspend()` auf.

**Konsequenz für den Refactor:**

- [ ] Ein asynchroner Suspend muss einen Pending-Zustand bereitstellen und darf die Funkhardware erst nach konsumierter Weather-Completion abschalten.
- [ ] CW-/FTX-Startanforderungen müssen bis zum bestätigten WLAN-Off-Zustand zwischengespeichert werden; ein Decoderstart bei noch aktivem WLAN ist nicht zulässig.
- [ ] Preset-Preview-/Commit-/Rollback-Verhalten bei verzögertem Decoderstart muss erhalten bleiben.
- [ ] WLAN-Moduswechsel benötigen einen Pending-Mode-Abschluss; angeforderter und tatsächlich aktiver Modus dürfen nicht verwechselt werden.
- [ ] Wiederholte Suspend-/Mode-Anforderungen sowie SYNC_ONLY-Timeout müssen idempotent sein.

Die Decoder-/Audio-/DSP-/FFT-Implementierungen bleiben außerhalb des Refactors. Noch keine Firmwarequelle geändert; keine Builds, Actions oder Gerätetests gestartet.


## Ergänzung – Weather Cross-Task-State (22.12.2026)

- [x] `snapshot_` ist durch `snapshotMux_` geschützt.
- [x] `stopRequested_`, `wifiConnected_` und `refreshRequested_` werden von Hauptloop/Webserver und WeatherWorker geteilt, sind aber nur `volatile bool`.
- [x] `refreshRequested_` wird auf beiden Seiten geschrieben.
- [x] `postalCode_` kann im Webserver-Handler aktualisiert werden, während der Worker daraus die Requests aufbaut.
- [ ] Synchronisierte Konfigurations-Snapshots und eindeutige atomare/geschützte Demand-/Stop-/Refresh-Übergänge entwerfen.
- [ ] Kein Firmware-Patch, bis der Lifecycle-Koordinator auch diese Cross-Task-Zugriffe abdeckt.

Statische Risikoidentifikation; kein Runtime-Race nachgewiesen.


## 26. Galaxy-OS – verifizierter FreeRTOS-Worker-Retire-Pfad (2026-12-22)

Dieser Abschnitt ist der aktuelle Plattformabgleich für das aktive Repository `firetvstick2k2-afk/Galaxy-OS`, Branch `dev/first-build-preparation`. Frühere Mini_OS-Abschnitte bleiben historische Auditnotizen; die nachfolgende Entscheidung gilt für den aktuellen Weather-Refactor.

### Quellbelege

- [x] Firmware-Manifest `firmware/galaxy-os/sketch.yaml` pinnt Arduino-ESP32 3.3.12.
- [x] Arduino-ESP32 3.3.12 verwendet das ESP-IDF-5.5-Paket aus der offiziellen Paketmanifest-Referenz.
- [x] ESP-IDF 5.5 `FreeRTOSConfig.h` definiert `INCLUDE_vTaskDelete=1`, `INCLUDE_vTaskSuspend=1`, `INCLUDE_eTaskGetState=1`.
- [x] ESP-IDF 5.5 `tasks.c`: Self-Delete und Delete eines auf einem Core noch laufenden Tasks werden in die Termination-Liste gelegt; die Idle-Task gibt den Task-Speicher später frei.
- [x] ESP-IDF 5.5 `tasks.c`: Ein nicht laufender Zieltask wird im externen `vTaskDelete()`-Aufruf direkt durch `prvDeleteTCB()` freigegeben.
- [x] Ein bloßer Loop-Tick nach einem Self-Delete-Signal ist kein garantierter Speicherfreigabenachweis.

### Neue Abschlussentscheidung für Weather

- [x] Kein `vTaskDelete(nullptr)` im normalen Weather-Worker-Abschluss.
- [x] Worker beendet zuerst alle Netzwerk-/JSON-/Snapshotzugriffe, setzt dann den geschützten Zustand `CompletionPending` und suspendiert sich mit `vTaskSuspend(nullptr)`.
- [x] Der Koordinator prüft non-blockierend `eTaskGetState(taskHandle_)`.
- [x] Nur wenn der Task `eSuspended` meldet, löscht der Koordinator ihn extern mit `vTaskDelete(taskHandle_)`.
- [x] Weil der Task dann auf keinem Core läuft, wird TCB/Stack im externen Delete-Aufruf synchron freigegeben.
- [x] Erst danach setzt der Koordinator den Handle zurück; ein optionaler Ein-Update-Retire-Gate dient nur der Ablaufklarheit, nicht der Speicherfreigabe.
- [ ] Vor Implementierung alle fremden Resume-/Delete-Zugriffe auf den Weather-Handle ausschließen und die Zustands-Lock-Reihenfolge festlegen.

**Keine Firmwarequelle geändert.** Kein Build, keine Actions, kein Flash und kein Gerätetest.


## Galaxy OS – Implementierungsnachweis Worker-Retire und Coordinator (22.12.2026)

- [x] WeatherWorker und StationLogo-Worker setzen Completion und suspendieren sich; sie löschen sich nicht mehr selbst.
- [x] Der Loop-Koordinator prüft `eTaskGetState()==eSuspended` und löscht den Task extern.
- [x] TCB-/Stack-Freigabe ist damit an den externen Delete des nicht laufenden Tasks gebunden.
- [x] Gemeinsames Worker-Gate verhindert gleichzeitige Starts der beiden speicherintensiven Services.
- [x] Weather-Demand ist eine UI-Lease; StationLogo ist nachrangig.
- [x] StationLogo stoppt kooperativ zwischen LittleFS-/HTTP-Phasen und nutzt einen Generation-Check vor Veröffentlichung.
- [x] Weather-Control-State wird durch einen eigenen Critical-Section-Lock geschützt; keine `volatile`-Flags mehr für Stop/WLAN/Refresh.
- [x] PLZ-Snapshot plus Generation verhindert das Publizieren von Daten für einen während des Fetches geänderten Standort.
- [x] WifiClient-Moduswechsel und `suspend()` warten non-blockierend im Loop auf den Retire-Abschluss, bevor Hardware-Off/Mode-Apply ausgeführt wird.
- [x] SYNC_ONLY wird nur einmal pro explizitem Auftrag gestartet.

### Noch nicht abgeschlossen

- [ ] Decoder-Einstieg verwendet derzeit `suspendAndWait()` als synchrone Kompatibilitätsbrücke. Pending-CW-/FTX-Start muss diese letzte Blockierung ablösen.
- [ ] FTX-Restart-/Preset-Preview-Transaktion in Pending-Start integrieren.
- [ ] Statischer Gesamt-Review der Modus-/Suspend-/Decoder-Übergänge.
- [ ] Build/Hardwaretest sind ausdrücklich nicht Bestandteil der aktuellen Implementierungsrunde.

### Reviewhinweis

Der Coordinator wird im Hauptloop nach der UI-/Encoder-Verarbeitung aktualisiert. Der WifiClient kann während eines pending Moduswechsels Starts blockieren und pollt den Retire-Status vor dem Hardwarewechsel. Der Decoder-Kompatibilitätspfad wartet dagegen bewusst synchron, damit bestehende CW-/FTX-Aufrufer nicht mit noch aktivem WLAN starten.


## Decoder-Scope – Korrektur vom 22.12.2026

- [x] FT8 Original und FT8 Experimental sind die beiden funktionierenden Varianten; beide sind zu schützen.
- [x] CW-Bestand ist nicht brauchbar und wird später separat portiert/ersetzt.
- [x] RTTY und weitere nicht brauchbare/nicht portierte Decoder sind nicht Teil dieses Arbeitspakets.
- [ ] Pending-Start zunächst nur für FT8 Original/Experimental.
- [ ] Keine Änderungen an FT8-DSP, Audio-Sampling oder Decoderalgorithmen.
- [ ] FT4 bleibt bis zur separaten Klärung außerhalb dieses eng definierten Schritts.
- [ ] CW-/RTTY-Änderungen sind ausdrücklich ausgeschlossen.


## 28. Startup-Inventur – Galaxy OS gegenüber ATS Mini Dev (22.12.2026)

**Prüfumfang:** statischer Vergleich der vollständigen sichtbaren `setup()`-Initialisierungssequenz und des Loop-Einstiegs. ATS Mini Dev bleibt read-only.

### Verifizierte Quellstände

| Repository / Datei | Branch | Blob-SHA |
|---|---|---|
| Galaxy OS `firmware/galaxy-os/galaxy-os.ino` | `dev/first-build-preparation` | `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7` |
| ATS Mini Dev `ats-mini/ats-mini.ino` | `development` | `7e6080223c60184c54b2e540e22a1ad5b9d3bd80` |
| ATS Mini Dev `ats-mini/sketch.yaml` | `development` | `36ff02e8ff01b07ac52f90b1873ea266eefd0ed1` |

### Galaxy OS – beobachtete Setup-Reihenfolge

1. Serial, Performance und ClockService initialisieren.
2. Storage Discovery und SettingsStore initialisieren; FTX-Einstellungen laden.
3. BootDiagnostics und MemoryManager initialisieren; erste Speicherphase protokollieren.
4. EiBi und FileManager initialisieren.
5. Encoder und gespeicherte Display-/CPU-Einstellungen laden.
6. Display initialisieren und Theme/Layout/FFT-Referenz setzen; Speicherphase protokollieren.
7. Memory-/Radio-Service initialisieren; Tuner starten und gespeicherte Radioeinstellungen anwenden.
8. Speicherphase `RADIO_INIT_DONE` protokollieren.
9. WeatherService und NetworkWorkerCoordinator an WifiClient anbinden.
10. TCP Remote initialisieren und anbinden.
11. `wifi.begin()` aufrufen; danach `WIFI_INIT_DONE` und Heapwerte protokollieren.
12. Setup abschließen und Boot-Splash anzeigen.

**Wichtige positive Beobachtung:** `wifi.begin()` ist im Galaxy-Setup als Konfigurations-/Verdrahtungsschritt dokumentiert. Die eigentliche WLAN-Aktivierung erfolgt später über `ensureStarted()`. Layoutabhängige Netzwerkaktivität wird ausdrücklich nicht im Setup gestartet.

### ATS Mini Dev – beobachtete Setup-Reihenfolge

1. UTC-Zeitzone setzen und Serial initialisieren.
2. Encoder-, Verstärker-, Audio-Mute- und Power-Pins konfigurieren; Verstärker zunächst deaktiviert, Audio stumm.
3. I2C initialisieren.
4. Display/Backlight initialisieren und großen Display-Sprite explizit in PSRAM anlegen.
5. Optionaler Encoder-Resetpfad: NVS löschen und Disk initialisieren.
6. Disk, Logos und DAB-Logo-Unterstützung initialisieren.
7. PSRAM und `memoriesInit()` prüfen; bei Fehlschlag sichtbare Fehlermeldung und Setup-Abbruch.
8. SI4735-Adresse prüfen; bei Nichterkennung sichtbare Fehlermeldung und Setup-Abbruch.
9. Tuner initialisieren und Preferences laden.
10. Erinnerungen/Bänder laden, Verstärker aktivieren und Patch-/VFO-Konfiguration initialisieren.
11. Lautstärke/Seek-Konfiguration anwenden, Splash/Display zeichnen und Encoder-Interrupts aktivieren.
12. Netzwerk (`netInit`) und BLE (`bleInit`) initialisieren.

### Vergleich – gesicherte Unterschiede, keine Wertung

- [x] Galaxy initialisiert Storage/Settings und Diagnoseinstrumentierung vor Display und Radio.
- [x] ATS konfiguriert Hardware-Pins und Audio-Mute/Amplifier-Schutz vor I2C, Display und Tuner.
- [x] ATS prüft PSRAM explizit vor Tuner-/Preferences-/Radio-Abschluss und bricht bei fehlender PSRAM ab.
- [x] Galaxy protokolliert mehrere Heap-/Memory-Phasen, die ATS im geprüften Setup nicht in gleicher Form sichtbar ausgibt.
- [x] Galaxy bindet Netzwerkdienste im Setup an, verschiebt die eigentliche WLAN-Aktivierung aber auf einen späteren expliziten Start.
- [x] ATS ruft `netInit(wifiModeIdx)` und `bleInit(bleModeIdx)` am Ende von Setup auf; die internen Start-/Connect-/Callback-Details von `netInit` sind mit diesem Setup-Auszug noch nicht bewertet.
- [ ] Vor-/Nachher-Zustände von Audio-Mute, Amplifier, Power-On und Tuner-Reset in Galaxy gegen ATS vergleichen.
- [ ] Fehler-/Abbruchverhalten bei fehlender PSRAM, Storage, Display oder Tuner paarweise vergleichen.
- [ ] Globale Objektkonstruktion und statische Initialisierer beider Sketches ergänzend inventarisieren.
- [ ] ATS `netInit`/BLE-Start sowie Galaxy `wifi.begin`/`ensureStarted` intern vollständig vergleichen.
- [ ] Loop-Reihenfolge nach dem Setup für Clock, WLAN, Netzwerkworker, EiBi, UI-Ereignisse und Coordinator als Zeit-/Abhängigkeitsdiagramm dokumentieren.

### Nächster Inventurschritt

**Paket START-02:** Netzwerk- und Funkaktivierung nach dem Setup untersuchen – nicht verändern. Zuerst ATS `netInit`/BLE und Galaxy `WifiClient::begin()`/`ensureStarted()`/erste Loop-Ticks direkt nebeneinander lesen. Ziel ist zu klären, welche Tasks/Callbacks durch Netzwerkstart entstehen und welche Dienste nur auf expliziten Bedarf reagieren.

**Abgrenzung:** Dies ist ein statischer Quellvergleich. Keine Firmwaredatei wurde geändert; kein Build, keine GitHub Action, kein Flash und kein Hardwaretest wurden gestartet.


## 29. Netzwerkstart nach Setup – ATS `netInit` gegenüber Galaxy WifiClient (22.12.2026)

**Prüfumfang:** ATS Netzwerkstart/Verbindungsauftrag und Galaxy WLAN-Client/Worker-Koordinator. Beide Repositories wurden ausschließlich gelesen.

### Verifizierte Quellstände

| Repository / Datei | Branch | Blob-SHA |
|---|---|---|
| ATS `ats-mini/Network.cpp` | `development` | `90a305d8dba225ab33745bb99184b76273b97fb0` |
| ATS `ats-mini/ats-mini.ino` | `development` | `7e6080223c60184c54b2e540e22a1ad5b9d3bd80` |
| Galaxy `firmware/galaxy-os/src/network/WifiClient.cpp` | `dev/first-build-preparation` | `66ece9d6011b946c429b2f851a37da38077c9795` |
| Galaxy `firmware/galaxy-os/src/network/NetworkWorkerCoordinator.cpp` | `dev/first-build-preparation` | `6948f9b4bd0183020138b632ba5b3477436084c2` |
| Galaxy `firmware/galaxy-os/galaxy-os.ino` | `dev/first-build-preparation` | `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7` |

### ATS Mini Dev – Netzwerkstart

- [x] `netRequestConnect()` setzt einen Zeitstempel und ein Request-Flag; der eigentliche Start wird verzögert.
- [x] `netTickTime()` wird aus dem Hauptloop aufgerufen und startet nach `CONNECT_TIME = 3000` ms `netInit(wifiModeIdx)`.
- [x] `netInit()` beendet zuerst den bisherigen Netzwerkzustand über `netStop()`, registriert den WLAN-Power-Callback und setzt danach den Modus.
- [x] `wifiConnect()` liest gespeicherte Zugangsdaten und verwendet `WiFiMulti`; die Schleife ist auf insgesamt 30.000 ms begrenzt.
- [x] Bei erfolgreicher Verbindung versucht `netInit()` bis zu zehnmal die NTP-Synchronisierung, mit jeweils 500 ms Verzögerung zwischen erfolglosen Versuchen.
- [x] Im Anschluss startet ATS Webserver und mDNS; im NET_SYNC-Modus wird WLAN nach dem Synchronisierungsversuch wieder abgeschaltet.
- [x] Der im geprüften Sketch sichtbare Aufruf von `netRequestConnect()` liegt im Web-Konfigurationspfad, wenn Zugangsdaten gespeichert wurden und eine Infrastrukturverbindung angefordert ist.
- [ ] Weitere Aufrufstellen, insbesondere Menü-/Moduswechsel und BLE-Interaktion, abschließend repo-weit prüfen.

**Wichtige Einordnung:** ATS verwendet hier einen verzögerten, aber im anschließenden `netInit()`-Pfad teilweise synchronen Verbindungs-/NTP-Ablauf. Der Quelltext enthält damit selbst längere Warteabschnitte. Dass das Gerät in der Nutzerpraxis stabil läuft, beweist nicht, dass diese Wartezeiten allgemein watchdog-sicher oder auf Galaxy übertragbar wären.

### Galaxy OS – Netzwerkstart

- [x] `WifiClient::begin()` liest nur Konfiguration, deaktiviert Auto-Reconnect zunächst und setzt `started_ = false`; WLAN-Hardware/AP/Webserver werden dabei nicht aktiviert.
- [x] `ensureStarted()` ist der explizite Aktivierungspunkt. Es wendet den Modus an, setzt den gestarteten Zustand und startet den Webserver – ohne auf die Routerverbindung synchron zu warten.
- [x] `connectNextNetwork()` startet einen asynchronen Scan; Kandidaten werden im späteren `update()`-Ablauf einzeln versucht.
- [x] Verbindungsversuche, Timeout und Reconnect werden über Zeitstempel und Loop-Polling verwaltet.
- [x] `WifiClient::update()` pollt Status, Scan-/Verbindungszustand, mDNS und TCP Remote; SYNC_ONLY endet nach erfolgreicher Zeitsynchronisierung oder Timeout über den Suspend-Pfad.
- [x] `NetworkWorkerCoordinator::update()` pollt Worker-Lifecycle zuerst, respektiert Startfreigaben und erlaubt höchstens einen speicherintensiven App-Netzwerkworker zur selben Zeit.
- [x] Weather-Demand wird im Hauptsketch nach der Eingabe-/Menüverarbeitung aus `menuOpen && menuPage == 18` abgeleitet und an den Coordinator übergeben.
- [x] StationLogo ist nachrangig; ein fehlender lokaler Treffer aktiviert WLAN nicht selbstständig. Remote-Lookup ist nur bei bereits verfügbarer Datenverbindung erlaubt.

### Vergleich und Bewertung

- [x] Beide Systeme trennen Konfigurations-/Verbindungsanforderung von der laufenden Hauptschleife.
- [x] ATS führt den Verbindungsaufbau und NTP-Versuch im `netInit()`-Aufruf synchron aus; Galaxy pollt Scan und Verbindungsversuche inkrementell.
- [x] Galaxy besitzt eine explizite zentrale Worker-Koordination für Weather und StationLogo; ATS-Netzwerkcode verwendet im geprüften Pfad keine entsprechende projektweite Worker-Warteschlange.
- [x] Galaxy hält WLAN-Verbindung und optionalen Weather-/Logo-Demand getrennt. Eine Verbindung ist kein eigenständiger Weather-Auftrag.
- [ ] ATS vollständige WiFi-/NTP-/Webserver-Start- und Stop-Übergänge sowie die zugehörigen Callbacks weiter prüfen.
- [ ] Galaxy alle `ensureStarted()`-Aufrufer nach Grund und UI-/Feature-Demand klassifizieren; insbesondere Wetter, EiBi, FT8/NTP und WLAN-Einstellungsseiten getrennt betrachten.
- [ ] Prüfen, ob ein Aufrufer WLAN startet, ohne dass anschließend ein aktiver Dienstbedarf besteht, und ob der WLAN-Grundbetrieb danach bewusst resident bleiben soll.
- [ ] Framework-/Bibliothekstasks und Callback-Kontexte beider Systeme bleiben ein eigener Inventurpunkt.

### Nächster Schritt

**Paket START-03:** Alle Galaxy-`ensureStarted()`-Aufrufstellen klassifizieren und den ATS-Netzwerkstart-/Stop-Aufrufpfaden gegenüberstellen. Danach globale Konstruktoren, Setup-Fehlerpfade und die erste vollständige Loop-Reihenfolge erfassen.

**Abgrenzung:** Ausschließlich statische Quellprüfung und Dokumentation. Keine Firmwarequelle geändert; kein Build, keine Action, kein Flash und kein Hardwaretest gestartet.


## 30. START-03 – Klassifizierung aller Galaxy-WLAN-Aktivierungsstellen (22.12.2026)

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Geprüfter HEAD vor Dokumentationsupdate:** `554b9d608bc0b171982756825b4bb198e73a7e00`  
**Prüfumfang:** alle textuellen `wifi.ensureStarted()`-Aufrufstellen in `firmware/galaxy-os/galaxy-os.ino`, WLAN-Grundverhalten, Weather-Demand, Worker-Koordination und relevante UI-/Feature-Aufrufpfade.

### Verifizierte Quellstände

| Datei | Blob-SHA |
|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | `60793053ed7d2319f4ee9b4f4c591539a9ea22fd` |
| `firmware/galaxy-os/src/network/WifiClient.cpp` | `66ece9d6011b946c429b2f851a37da38077c9795` |
| `firmware/galaxy-os/src/network/WifiClient.h` | `7a9ac24fd47a3f600e52c0dfa1ef47ba9c00006b` |
| `firmware/galaxy-os/src/network/NetworkWorkerCoordinator.cpp` | `6948f9b4bd0183020138b632ba5b3477436084c2` |
| `firmware/galaxy-os/src/weather/WeatherService.cpp` | `33808d3508a51dbebe659c71d518f054decf4a8f` |
| `firmware/galaxy-os/src/weather/WeatherService.h` | `0bee6c498685b408399bc157baf961c13ee7067e` |

### Vollständige Klassifizierung der `ensureStarted()`-Aufrufstellen

| Stelle | Anlass | Statische Bewertung |
|---|---|---|
| `restoreWifiAfterDecoder()` (ca. Zeile 355) | WLAN nach einem Decoder wiederherstellen, sofern es zuvor aktiv war und für den Decoder pausiert wurde. | Bedarfsgebunden; `wifiPausedForDecoder` verhindert einen Start, wenn WLAN vorher aus war. |
| `requestFtxTimeSyncNetwork()` (ca. Zeilen 624/630) | Ausstehender FT8-Start benötigt UTC/NTP. | Expliziter Featurebedarf. Sonderfall: Bei Modus `SYNC_ONLY` wird der One-Shot erneut angefordert; in anderen Modi wird `ensureStarted()` verwendet. Bei zuvor ausgeschaltetem WLAN kann der OFF-Fallback auf `AP_CONNECT` umschalten – siehe offene Bewertung. |
| Loop-One-Shot (ca. Zeile 1036) | Führt einen zuvor explizit angeforderten `SYNC_ONLY`-Start aus, sobald der Moduswechsel abgeschlossen ist. | Kein spontaner Start: durch `syncOnlyStartPending()` und `Mode::SYNC_ONLY` begrenzt. |
| Settings `SettingsWifi` (ca. Zeile 1464) | Nutzer öffnet WLAN-Einstellungen. | Explizite UI-Aktion; startet bei OFF den Default-/Fallback-Modus und damit ggf. AP/Webserver. Prüfen, ob das für reine lokale Einstellungsansicht nötig ist. |
| Settings-Verbindung, Auswahl 0 (ca. Zeile 1481) | Nutzer öffnet WLAN-Modus-/Verbindungsseite. | Explizite UI-Aktion; gleicher möglicher OFF-Fallback. |
| Settings-Verbindung, Auswahl 1 (ca. Zeile 1482) | Nutzer öffnet einen weiteren WLAN-/Verbindungs-Unterpunkt. | Explizite UI-Aktion; gleicher möglicher OFF-Fallback. |
| Programme > Wetter (ca. Zeile 1501) | Nutzer öffnet Wetteransicht. | Richtiger Anlass. Weather-Worker startet nicht direkt hier, sondern nur über den sichtbaren UI-Demand und bei verfügbarer Datenverbindung. |
| Main-Menü-Adapter (ca. Zeile 1555) | Adapterpfad für eine Zielseite 18. | Im aktuellen Main-Menu-Target-Array ist Seite 18 nicht enthalten; nach aktuellem Routing nicht erreichbar. Zusätzliche defensive/Legacy-Aufrufstelle, kein derzeit bestätigter aktiver Einstieg. |
| Legacy-WLAN-Menü (ca. Zeile 1632) | Nutzer öffnet WLAN-Einstellungen über den älteren Menüpfad. | Explizite UI-Aktion; gleicher möglicher OFF-Fallback. |
| EiBi-Download (ca. Zeile 1645) | Nutzer fordert den Download des Frequenzplans an. | Expliziter Featurebedarf; Download wartet bis zu 60 Sekunden auf Datenverbindung. WLAN wird nach Abschluss/Timeout an dieser Stelle nicht automatisch wieder abgeschaltet. |

### Gegenprüfung: Dienste, die WLAN nicht selbst aktivieren

- [x] `WifiClient::begin()` lädt Einstellungen, registriert Ereignisse und setzt `started_ = false`; es startet nicht selbst AP, Station oder Webserver.
- [x] `WeatherService::update()` übermittelt nur den aktuellen Datenverbindungsstatus; es startet kein WLAN und keinen Worker.
- [x] `WeatherService::requestRefresh()` erhöht nur die Refresh-Generation; es aktiviert weder WLAN noch einen Worker.
- [x] Das Speichern der Wetter-PLZ über `/weather/save` setzt Refresh-Bedarf, startet aber keine neue WLAN-Verbindung.
- [x] Weather startet ausschließlich über `NetworkWorkerCoordinator`, wenn die Wetteransicht sichtbar ist, Datenservices verfügbar sind und kein anderer priorisierter Netzwerkworker läuft.
- [x] Beim Verlassen der Wetteransicht wird der Weather-Demand zurückgenommen; der Coordinator fordert den Worker-Stop an.
- [x] StationLogo darf WLAN nicht aktivieren. Remote-Lookup wird nur bei bereits verfügbarer Datenverbindung freigegeben.
- [x] `systemClock.update()` und `eibi.update()` erhalten den Verbindungszustand, aktivieren WLAN aber nicht selbst.

### Relevante offene Punkte – keine Änderung vor Entscheidung

- [ ] **FT8 bei WLAN-Modus OFF:** `requestFtxTimeSyncNetwork()` ruft außerhalb von `SYNC_ONLY` `ensureStarted()` auf. `ensureStarted()` setzt `Mode::OFF` auf `Mode::AP_CONNECT`. Dadurch kann ein reiner NTP-Bedarf statt eines begrenzten Sync-Pfads auch AP und Webserver aktivieren. Prüfen, ob dies beabsichtigt ist; Decoder-/FTX-Code bleibt bis zu einer separaten Freigabe eingefroren.
- [ ] **EiBi-Nachlauf:** Nach erfolgreichem Download, Ablehnung oder 60-Sekunden-Timeout wird WLAN nicht an dieser Stelle zurückgenommen. Klären, ob WLAN absichtlich resident bleiben soll (Webserver/weitere Dienste) oder ob ein Demand-/Lease-Modell erforderlich ist.
- [ ] **WLAN-Einstellungsseiten:** Öffnen der lokalen Einstellungen aktiviert WLAN selbst dann, wenn der gespeicherte Modus OFF ist. Klären, ob die Einstellungsansicht den AP/Webserver tatsächlich benötigt oder nur den gespeicherten Zustand anzeigen soll.
- [ ] **Weather bei `SYNC_ONLY`:** Weather-Demand kann sichtbar sein, aber Workerstart ist nur bei `dataServicesAllowed()` möglich. Prüfen/definieren, ob Weather in diesem Modus bewusst nicht verfügbar sein soll.
- [ ] **Legacy-Aufrufstelle Seite 18:** Nach aktuellem Target-Array nicht erreichbar; bei späterer Menü-Routing-Bereinigung entfernen oder korrekt integrieren, nicht isoliert ändern.
- [ ] Nach Nutzerentscheidung mögliche Änderungen als zusammenhängendes Paket umsetzen; vorher keine WLAN-/FTX-Verhaltensänderung vornehmen.

### Ergebnis

- [x] Alle im aktuellen Hauptsketch gefundenen `wifi.ensureStarted()`-Aufrufstellen klassifiziert.
- [x] Kein spontaner WLAN-Start durch WeatherService, StationLogo, ClockService oder EiBi-Polling im geprüften Ablauf gefunden.
- [x] Weather-Workerstart ist an sichtbare Wetteransicht und verfügbare Datenverbindung gebunden.
- [x] Mindestens drei bewusste Produkt-/Lebenszyklusfragen bleiben offen: FT8-OFF-Fallback, EiBi-WLAN-Nachlauf und WLAN-Settings-OFF-Fallback.
- [ ] ATS vollständige WLAN-/NTP-/Webserver-Start-/Stop-Übergänge und Callbacks abschließend inventarisieren.
- [ ] Globale/statische Konstruktoren, Setup-Fehlerpfade und vollständige erste Loop-Reihenfolge weiter erfassen.

**Verifikationsgrenze:** Ausschließlich statische Quellcodeprüfung. Keine Firmwarequelle geändert. Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests gestartet. ATS Mini Dev blieb read-only.


## 31. Nutzerentscheidung – WLAN bleibt nutzergesteuert, Workerstarts zentral gestaffelt (22.12.2026)

### Verbindliche Zielarchitektur

Der Nutzer schaltet WLAN bewusst manuell ein, bevor er eine Funktion startet, die Netzwerkzugriff benötigt. Er schaltet WLAN nach seiner Nutzung selbst wieder aus. Dass WLAN nach einem Download oder einer Netzwerkanfrage eingeschaltet bleibt, ist daher **kein Fehler und kein Änderungsziel**.

Das eigentliche Stabilitätsproblem waren Resets/Watchdog-Auslösungen nach dem WLAN-Start, weil mehrere Worker offenbar gleichzeitig oder eigenständig auf die neu verfügbare Verbindung reagierten und starteten.

**Leitprinzip:** WLAN-Verfügbarkeit ist ausschließlich eine Voraussetzung, niemals ein Startsignal für beliebige Worker. Der Nutzer entscheidet, wann WLAN eingeschaltet wird. Die Firmware entscheidet anhand expliziter Feature-Demands und einer zentralen Koordination, welcher einzelne Worker wann starten darf. Worker dürfen nicht nach dem Muster „WLAN ist da, also starte ich“ selbstständig loslaufen.

### Neubewertung der vorherigen offenen Punkte

- [x] FT8/NTP-Start bei WLAN-Modus OFF / möglicher `AP_CONNECT`-Fallback: Für den beschriebenen normalen Nutzerablauf kein Änderungsbedarf, da WLAN vorher bewusst eingeschaltet wird. Der Befund bleibt dokumentiert, ist aber kein aktueller Fehlerauftrag. Decoder-/FTX-Code bleibt eingefroren.
- [x] EiBi-WLAN bleibt nach Download/Timeout eingeschaltet: ausdrücklich akzeptiertes Verhalten; der Nutzer schaltet WLAN selbst aus. Kein Demand-/Lease-Umbau erforderlich.
- [x] WLAN-Einstellungsseiten dürfen im Rahmen der bewussten Nutzeraktion WLAN aktivieren; kein Änderungsauftrag allein wegen des OFF-Fallbacks.
- [ ] Weather bei `SYNC_ONLY`: nur weiter prüfen, falls es für die zentrale Workerstart-Koordination oder einen reproduzierbaren Fehler relevant wird.
- [ ] Legacy-Aufrufstelle Seite 18: bleibt Teil der späteren Menü-Routing-Bereinigung, nicht Teil der WLAN-Stabilitätskorrektur.

### Konkrete Stabilitätsanforderungen

- [ ] Alle netzwerkabhängigen Worker und asynchronen Dienste inventarisieren, einschließlich Startauslöser, Queue/Demand, Task-Erzeugung, Priorität und Stop-/Completion-Verhalten.
- [ ] Für jeden Worker nachweisen, dass WLAN-Connect-/Reconnect-Callbacks keinen eigenständigen Start auslösen.
- [ ] Startberechtigung ausschließlich aus explizitem Feature-Demand ableiten; WLAN-Verfügbarkeit nur als notwendige Bedingung behandeln.
- [ ] Zentrale Koordination muss konkurrierende speicher-/CPU-intensive Workerstarts serialisieren bzw. staffeln; nicht mehrere Starts im selben WLAN-Connect-Ereignis auslösen.
- [ ] Reconnect darf nur aktuell angeforderte Dienste wieder aufnehmen, nicht alle jemals registrierten oder zuvor verwendeten Worker.
- [ ] Worker-Lifecycle (Stop-Anforderung, Completion-Publikation, Task-Retirement und Handle-Freigabe) race-frei prüfen.
- [ ] Logs so auswerten, dass Ursache und Reihenfolge jedes Workerstarts eindeutig erkennbar sind.

### Nächster Fokus

Nicht WLAN-Verweildauer oder AP-/Webserver-Fallback „aufräumen“, sondern den vollständigen Startpfad nach manuellem WLAN-Einschalten untersuchen: Connect-Event → Demand-Auswertung → Coordinator → einzelner Workerstart → Abschluss/Retirement → nächster zulässiger Worker. Insbesondere prüfen, ob außerhalb von Weather/StationLogo weitere Worker auf WLAN-Verfügbarkeit reagieren und dadurch Watchdog-/Reset-Spitzen verursachen.

**Scope:** Stabilitäts- und Lifecycle-Prüfung. Keine Decoderänderungen. ATS Mini Dev bleibt read-only. Keine Builds, Actions, Flash-Vorgänge oder Hardwaretests durch den Assistenten.
