# Übergabe – Mini_OS Stabilitätsaudit / Phase 1

**Stand:** 21.12.2026  
**Repository:** `firetvstick2k2-afk/Mini_OS`  
**Arbeitsbranch:** `dev/first-build-preparation`  
**Zuletzt dokumentierter Branch-Head:** `7ba3fc091743e27a392fafa9b4af2421052b5945`  
**Letzter Commit:** `docs: record MEM-01 Weather heap optimization`

> Diese Übergabe ist die Startstelle für die Fortsetzung. Vor jeder weiteren Änderung müssen Branch-Head, vollständiger aktueller Dateiinhalt und Blob-SHA erneut gelesen werden. Die hier genannten SHAs sind der zuletzt dokumentierte Stand und können sich durch spätere Commits ändern.

## 1. Verbindliche Arbeitsregeln

- [x] Ausschließlich auf `dev/first-build-preparation` arbeiten.
- [x] `main` nicht verändern, außer der Nutzer sagt ausdrücklich: **„Please Main überschreiben“**.
- [x] Vor jeder Dateiänderung vollständigen aktuellen Inhalt und Blob-SHA lesen.
- [x] Jeden Arbeitsschritt, Befund, offenen Punkt und jede neue Idee in den passenden `.md`-Dateien dokumentieren.
- [x] Erledigte Aufgaben mit `[x]`, offene Aufgaben mit `[ ]` markieren.
- [x] Keine GitHub Actions starten.
- [x] Keine Builds starten.
- [x] Kein Flashen; nach Abschluss der Phase-1-Inventur sind nur die ausdrücklich freigegebenen, schrittweisen Memorymanagement-Änderungen zulässig.
- [x] Keine Erfolgsaussagen ohne tatsächliche Verifikation.
- [x] Das gesperrte GitHub-Konto `13HN2709` nicht verwenden; nur das primäre Konto `firetvstick2k2-afk`.

## 2. Ziel und Architekturprinzip

Mini_OS soll stabilisiert werden, indem Worker-Lebensdauern, Ressourcenbesitz, Speicherverbrauch und Framework-Abhängigkeiten systematisch untersucht werden. Die früheren Neustarts sind **nicht** als Speicherfehler bewiesen.

**Best-of-both-Regel des Nutzers:** ATS Mini Dev ist keine pauschale Vorlage, die Mini_OS vollständig ersetzen soll. Pro Funktion wird die technisch bessere Lösung gewählt oder gezielt kombiniert. Wenn Mini_OS etwas bereits besser und ressourcenschonender macht, bleibt diese Lösung erhalten. Übernommen werden nur belegte Verbesserungen. Keine doppelten Worker, parallelen Implementierungen oder konkurrierenden Ressourcenbesitzer.

## 3. Bereits erledigt und dokumentiert

### Vergleich und Planung
- [x] Vergleichsgrundlage ATS Mini Dev auf Branch `development` und Mini_OS auf dem oben genannten Branch festgelegt.
- [x] Architekturprinzip „beste Lösung aus beiden Projekten“ in `docs/IMPLEMENTATION_SEQUENCE.md` festgehalten.
- [x] Decoder-Matrix und Migrationsplan erstellt bzw. aktualisiert.
- [x] Gemeinsame Decoder CW, FTX und RTTY als spätere Migrationskandidaten identifiziert.
- [x] ATS-only Decoder NAVTEX und WEFAX erfasst; SSTV/PSK31 nicht als aktive ATS-Zielmodule gewertet.

### Worker- und Timerinventur
- [x] Direkte Anwendungscode-Suche nach FreeRTOS-Softwaretimern, ESP-Timer-Callback-APIs, Arduino-Ticker, Arduino-Hardwaretimern, GPTimer und Taskstarts durchgeführt.
- [x] Keine direkte Verwendung von `xTimerCreate/Start/Stop/Delete/ChangePeriod`, Arduino `Ticker`, `timerBegin`, `timerAttachInterrupt`, `timerAlarm` oder `gptimer_*` in den geprüften Anwendungseinheiten gefunden.
- [x] `esp_timer_get_time()` in AudioCapture als Zeitbasis-/Zählerabfrage eingeordnet; dieser Aufruf allein beweist keinen separaten ESP-Timer-Callback-Task.
- [x] Zwei GPIO-Interruptregistrierungen für Encoder A/B in `EncoderInput.cpp` dokumentiert.
- [x] Anwendungseigene Taskstarts auf fünf Pfade eingegrenzt: AudioCapture, FTX Decoder, Weather, News und kurzlebiger StationLogo-Lookup.
- [x] Eingebettete FT8/FT4-DSP-C-Dateien zusätzlich auf Task-/Timer-/Interruptstarts geprüft; keine zusätzlichen Worker-/Timerstarts gefunden.
- [x] ATS-Aufruf und Deklaration gefunden; die zunächst noch offene Definition wurde inzwischen in `Menu_german.cpp.src` lokalisiert (siehe VFO-Abschlussabschnitt).

### Worker-/Ressourcenbefunde
- [x] AudioCapture: Worker bleibt dauerhaft aktiv; kein gespeichertes Task-Handle und kein kontrollierter Stop-/Completion-Pfad belegt.
- [x] FTX: Queue-Worker bleibt nach `exit()` bestehen; Queue (Tiefe 160) und zwei Mutexobjekte werden nicht regulär zerstört. Phase 3 muss Worker-Stop, Wakeup, Completion und Ressourcenfreigabe zusammen behandeln.
- [x] Weather und News: langlebige Worker ohne regulären Shutdown-Pfad dokumentiert.
- [x] StationLogo: kurzlebiger Lookup-Task; langlebiger Mutex und Logo-Cache (bis 220000 Byte, PSRAM bevorzugt, interner RAM als Fallback) dokumentiert.
- [x] MemoryManager: 64 Allocation-Tracking-Slots und 12 Modul-Slots; freie/größte SRAM-/PSRAM-Blöcke und Fragmentierungsindikatoren werden erfasst.
- [x] Grenze des MemoryManager-Trackings dokumentiert: direkte Heap-Caps-, String-, HTTP-/JSON- und FreeRTOS-Queue-/Semaphore-Allokationen werden nicht automatisch als Modulallokationen erfasst.
- [x] Optionaler FTX-Pfad `WATERFALL_USE_PHASE` geprüft. Im Sketch-Profil und Workflow-Compilerflags kein explizites Define gefunden; Pfad daher nach aktuellem Repository-Stand voraussichtlich inaktiv. Eine echte Präprozessor-/Buildbestätigung liegt ohne Build nicht vor.

### Framework-/ESP-IDF-Prüfung
- [x] Arduino-ESP32 3.3.12 auf den zugehörigen ESP-IDF-Commit `b774170ff46c393eeb5e495ea37936038d3f4f4f` (v5.5.5) zurückgeführt.
- [x] ESP-Timer-Initialisierung, SYSTIMER-Zeitabfrage, Stack-Extra-Makros und FreeRTOS-Timer-Kconfig am exakten ESP-IDF-Commit geprüft.
- [x] Arduino NetworkEvents, ESP-IDF Default Event Loop, lwIP TCP/IP Core, IPC-Tasks, Idle-Tasks sowie bedingte Timerdienste als Framework-Ressourcen untersucht.
- [x] Wi-Fi-Off-Pfad eingeordnet: Wi-Fi-Treiber-Task wird deinitialisiert; Arduino-Event-, ESP-IDF-Event- und lwIP-TCP/IP-Frameworktasks können persistent bleiben.
- [x] Framework-Stackwerte als Konfigurations-/Quellwert und nicht als gemessene Stacknutzung gekennzeichnet.

## 4. Noch zu erledigen – nächste Arbeitsschritte

### A. Phase 1 vollständig abschließen
- [x] Aktuellen Mini_OS-Branch rekursiv inventarisiert; vollständiger Git-Tree (`truncated=false`) und 115 Firmware-Quell-/Headerdateien mit Blob-SHAs in `docs/SOURCE_TREE_INVENTORY.md` dokumentiert. Keine zusätzlichen Firmware-Quellpfade außerhalb der erfassten Struktur im geprüften Commit gefunden.
- [ ] Indirekte Worker und Timer in den tatsächlich verwendeten Bibliotheken untersuchen (insbesondere LovyanGFX, SI4735 und Arduino-/ESP-IDF-Netzwerkpfade); nur die zum Projektprofil gehörenden Pfade bewerten.
- [ ] Exakte generierte SDK-Konfiguration der Arduino-ESP32-3.3.12-Paketartefakte für OSPI und QSPI ermitteln. Die Builder-Defconfigs sind kein Ersatz für die erzeugte `sdkconfig`.
- [ ] Prüfen, ob `esp_timer_init_os` im konkreten Firmwareimage gelinkt und ausgeführt wird. Ohne Linkmap/Runtime-Taskliste nicht als garantierten Task-Baselineposten behandeln.
- [ ] Prüfen, ob FreeRTOS `Tmr Svc` im konkreten Image tatsächlich erzeugt wird. Kconfig-/Linkhinweise allein sind kein Laufzeitnachweis.
- [ ] Tatsächliche Taskliste, Tasknamen, Prioritäten, Core-Zuordnung und Stack-High-Water-Marks später durch einen vom Nutzer ausgeführten Build bzw. Hardwaremessung erfassen. Keine Builds selbst starten.
- [x] ATS Mini Dev `initVfo()` bis zum tatsächlichen Funktionskörper und den sichtbaren Anwendungscode-Seiteneffekten zurückverfolgt; siehe VFO-Abschnitt weiter unten.
- [ ] Weitere globale Konstruktoren, statische Ressourcen, Callbacks, dynamische Allokationen und Ressourcenfreigaben vollständig gegen die rekursive Quellbauminventur abgleichen.
- [ ] Phase-1-Abschlussbericht mit bestätigten, bedingten und noch nicht messbaren Befunden erstellen.

### B. Danach gemäß freigegebener Reihenfolge
- [ ] **Phase 2 – AudioCaptureService:** Lifecycle-Mutex, Task-Handle, Start bei erstem Subscriber, kooperatives Ende bei null Subscriber, Race-Schutz und wiederholter Start.
- [ ] **Phase 3 – FTX:** kooperativer Stop, Queue-Wakeup, Completion-Semaphor, Decoder sauber beenden, dynamische/PSRAM-Puffer freigeben und Queue/Mutex erst nach bestätigtem Task-Ende löschen. Bei Timeout Ressourcen nicht vorzeitig freigeben.
- [ ] **Phase 4 – Weather/News:** kontrollierter Shutdown, sicherer Neustart, WLAN Suspend/Resume und Schutz vor doppelten Workern.
- [ ] **Phase 5 – Instrumentierung:** Stack-HWM je Task, Taskanzahl, Lifecycle-Ereignisse, freier interner Heap, größter zusammenhängender Heap-Block, PSRAM und Vorher-/Nachher-Messungen.
- [ ] **Phase 6 – Decoder-Migration:** erst nach Stabilitätsmaßnahmen und Abhängigkeitsanalyse. Gemeinsame ATS-Decoder möglichst vollständig übernehmen; Mini_OS-exklusive Decoder wären separat zu behandeln. Keine parallelen Alt-/Neuimplementierungen.

## 5. Wichtige technische Leitplanken

- Statisch angeforderte Stackgröße ist nicht gleich tatsächlicher Stackverbrauch.
- Frameworktasks nicht pauschal als garantiert vorhanden zählen, solange Linkmap oder Laufzeitmessung fehlt.
- Ein persistenter Frameworktask ist nicht automatisch ein Leak und nicht automatisch die Ursache früherer Neustarts.
- MemoryManager-Modultracking ist keine vollständige Heap-Aufzeichnung.
- Decoderbefunde an alten Mini_OS-Implementierungen sind bei gemeinsamen Decodern primär Migrationshinweise, keine Aufforderung zu einer separaten Altcode-Reparatur.
- Keine Ressourcen freigeben, solange ein Worker sie noch verwenden kann.
- Keine Firmwareänderungen vor Abschluss der Phase-1-Inventur und entsprechender Nutzerfreigabe.

## 6. Maßgebliche Dokumente

- `docs/DEPENDENCY_AUDIT.md` – Quellpfade, Blob-SHAs, Framework- und Timerbefunde.
- `docs/WORKER_LIFECYCLE_COMPARISON.md` – Worker, Ressourcenbesitz und Lifecycle-Vergleich.
- `docs/IMPLEMENTATION_SEQUENCE.md` – verbindliche Reihenfolge und Fortschritt.
- `docs/DECODER_MATRIX.md` – Decoderbestand und Vergleich.
- `docs/DECODER_MIGRATION_PLAN.md` – spätere Decoder-Migration.

## 7. Letzter dokumentierter Arbeitsstand

**Phase 1 ist weit fortgeschritten, aber noch nicht abgeschlossen.** Der direkte Anwendungscode-Timer-/Task-Audit und die zusätzliche FTX-DSP-Abgrenzung sind dokumentiert. Offen bleiben insbesondere indirekte Bibliotheks-/Frameworkpfade, exakte OSPI-/QSPI-SDK-Konfiguration, Linkmap-/Runtime-Nachweise und die ATS-`initVfo()`-Implementierung.

**Bis zur ausdrücklichen Freigabe gilt:** nur Analyse und Dokumentation; keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Ergänzung – vollständige rekursive Firmware-Quellinventur (2026-12-21)

- [x] Branch-Head vor der Inventur erneut verifiziert: `eedfbe1291b8a90da96c07947f7c6ebca788c849`.
- [x] Rekursiven Git-Tree dieses Commits abgerufen; GitHub meldete `truncated=false`.
- [x] 223 Tree-Einträge insgesamt und 173 Dateien im Repository erfasst.
- [x] 115 Firmware-Quell-/Headerdateien unter `firmware/ats-mini-os/` vollständig aufgelistet und jeweils mit Blob-SHA dokumentiert.
- [x] Inventur nach Sketch root, Audio, CW, Digital/FTX, Display, EiBi, Input, Logo, Menüs, Netzwerk, News, Radio, Settings, Storage, System, Tuner, Weather und Tests gruppiert.
- [x] Neue Datei `docs/SOURCE_TREE_INVENTORY.md` erstellt.
- [ ] Bedingte Kompilierung und tatsächliche Link-/Runtime-Aktivität bleiben durch Tree-Inventur allein unbestätigt; dafür sind effektive SDK-Konfiguration, Linkmap oder Hardwaremessung erforderlich.

**Inventur-Commit:** `74f702b86bdfd699bcaac468eef432a36a13228b`.

**Sicherheitsgrenze:** Nur Markdown-Dokumentation geändert. Keine Firmwaredatei, kein Build, keine GitHub Actions, kein Flash.


## Fortsetzung Phase 1 – Buildprofil-Drift und VFO-Suchstand (2026-12-21)

- [x] Branch-Head vor der Fortsetzung verifiziert: `482f0bb48a6a3d11871fb460b7c08501f7d6bcbd`.
- [x] Rekursiver ATS Mini Dev-Tree auf `development` vollständig abgerufen: 438 Einträge, `truncated=false`.
- [x] ATS-Aufruf `initVfo()` nach `patchesInit()` in `ats-mini/ats-mini.ino` und Deklaration in `ats-mini/Menu.h` bestätigt.
- [x] ATS-Implementierung von `initVfo()` in `Menu_german.cpp.src` lokalisiert; Build-Einbindung und sichtbare Anwendungscode-Seiteneffekte dokumentiert. Externe SI4735-Interna bleiben separat offen.
- [x] Frühere Abweichung zwischen `sketch.yaml` (8 MB) und manuellem Workflow (16 MB) korrigiert: Nutzer bestätigt `FlashSize=8M` ausdrücklich als Buildvorgabe; Workflow-FQBN und `flash_args`-Prüfung sind synchronisiert.
- [x] Build-FlashSize von App-Slot-Größe und physischem 16-MB-Flash getrennt dokumentiert.
- [x] Partitionierungs-/DualBoot-Prüfung ausdrücklich aus dem Arbeitsumfang entfernt; bestehendes Layout bleibt unangetastet.
- [ ] LovyanGFX-/SI4735-Konstruktoren anhand unveränderlicher, festgelegter Upstream-Revisionen untersuchen. Der Workflow pinnt diese Git-Abhängigkeiten derzeit nicht.
- [ ] Exakte Paket-`sdkconfig`, Linkmap und reale Task-/Stackwerte bleiben ohne Build bzw. Hardwaremessung offen.

**Sicherheit:** Keine Firmwarequelle geändert. Kein Build, keine GitHub Actions, kein Flash.


## Phase 1 – ATS VFO-Initialisierung lokalisiert (2026-12-21)

- [x] Tatsächliche Definition von `initVfo()` gefunden: `ats-mini/Menu_german.cpp.src`, Zeilen 978–990, Blob `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] Build-Einbindung geklärt: ATS-Workflow kopiert die deutsche Quelldatei vor dem Compile nach `Menu.cpp`.
- [x] Persistenzreihenfolge nachvollzogen: `prefsLoad(SAVE_BANDS|SAVE_VERIFY)` lädt VFO-Slots/aktiven Slot vor `initVfo()`.
- [x] Beide Pfade der VFO-Initialisierung und die sichtbaren Seiteneffekte über `selectBand()`, `loadDSPPatch()`, `useBand()` und verzögertes `prefsRequestSave()` dokumentiert.
- [x] In den geprüften Anwendungscodepfaden keinen eigenen Task-/Timer-/Interruptstart gefunden.
- [ ] Interne SI4735-Bibliotheksaufrufe bleiben bis zur Festlegung einer unveränderlichen Upstream-Revision separat zu prüfen.

**Details:** siehe `docs/DEPENDENCY_AUDIT.md`, Abschnitt „ATS Mini Dev – VFO-Initialisierung vollständig lokalisiert“.


## Korrektur des Such-Zwischenstands – initVfo() gefunden (2026-12-21)

Die früheren Notizen „nur Aufruf bekannt“ bzw. „Definition nicht gefunden“ waren Zwischenstände der ersten Dateisuche. Der Funktionskörper ist inzwischen in `ats-mini/Menu_german.cpp.src` lokalisiert. Der ATS-Build-Workflow kopiert diese Datei vor dem Compile nach `Menu.cpp`. Die alten Suchnotizen sind deshalb als historischer, überholter Zwischenstand zu lesen; die aktuelle Analyse samt Seiteneffekten steht im Abschnitt „ATS Mini Dev – VFO-Initialisierung vollständig lokalisiert“ bzw. im jeweiligen VFO-Abschnitt.


## Phase 1 – Bootpfadvergleich ATS Mini Dev / Mini_OS (2026-12-21)

- [x] ATS-`setup()` in Reihenfolge nachvollzogen: Storage/LittleFS, Logo-Migration, Logo-Mutex, PSRAM-Memory-Array, Tuner, Preferences, Patch-Mutex, VFO-Restore, Encoder-Interrupts, Netzwerk und BLE.
- [x] Direkte Ressourcen im ATS-Startpfad dokumentiert: dynamische Patch-/Logo-Mutexe, statischer Memory-Mutex, PSRAM-Memory-Array, temporärer `std::vector<String>` in Logo-Migration und späterer 8192-Byte-Logo-Lookup-Task.
- [x] ATS Netzwerkstart als synchroner Wi-Fi-/NTP-Start plus AsyncWebServer-Startpfad eingeordnet; `NET_SYNC` trennt danach die Verbindung wieder.
- [x] ATS BLE-Off-Pfad dokumentiert: Endpunkte beenden und Controller deaktivieren, aber Stack nicht vollständig deinitialisieren.
- [x] Mini_OS-Bootreihenfolge direkt in `ats-mini-os.ino` geprüft: Storage/Settings, Diagnostics/MemoryManager, Services, Display/Sprite, Memories, Radio, danach `wifi.begin()` mit `started_ = false`.
- [x] Mini_OS aktiviert layoutabhängiges WLAN erst aus dem ersten Loop bzw. durch explizite Online-Funktion; der Bootpfad startet WLAN nicht unmittelbar.
- [ ] Externe BLE-/Async-Netzwerk-Interna der ATS-Referenz bleiben bis zur exakten Quellenprüfung offen; diese Dienste dürfen nicht mit Mini_OS' synchronem WebServer gleichgesetzt werden.
- [ ] Restliche globale Konstruktoren und alle indirekten Mini_OS-Treiber-/Bibliotheksressourcen weiter prüfen.

**Details:** `docs/DEPENDENCY_AUDIT.md` und `docs/WORKER_LIFECYCLE_COMPARISON.md`.


## Flash-/DualBoot-Arbeitsgrenze

`FlashSize=8M` bleibt als bestätigte Buildvorgabe bestehen. Die bestehende Partitionierung und DualBoot-Konfiguration gelten laut Nutzer als korrekt. Keine Änderungen oder weitere Analyse an Partitionstabellen, Slotgrößen, Offsets, Bootloader, Recovery oder DualBoot-Manager.



## Verbindliche Nutzeranweisung – Partitionen bleiben unangetastet (2026-12-21)

**Diese Anweisung hat Vorrang vor früheren Audit-Notizen zu Partitionen:** Das bestehende DualBoot-/Partitionslayout ist korrekt und soll nicht verändert werden. Keine Änderungen oder Umbauten an Partitionstabellen, Slotgrößen, Flash-Offsets, Bootloader, Recovery oder DualBoot-Manager. Frühere Hinweise auf abweichende Partitionsdateien waren reine Beobachtungen und sind keine offenen Aufgaben; sie werden nicht weiterverfolgt. `FlashSize=8M` bleibt als vorhandene Buildvorgabe unverändert. Der Arbeitsumfang ist ausschließlich Memorymanagement: RAM, PSRAM, Heap, Stack, Fragmentierung, Task-Stacks, Buffer-Lebenszyklen und Freigabe von Ressourcen.


## Phase 1 – Memorymanagement-Audit abgeschlossen (2026-12-21)

- [x] Statische Prüfung von MemoryManager, AudioCapture, FTX-Service/Monitor, Weather, News, StationLogo, CW und FM-FFT abgeschlossen.
- [x] Neue Detaildokumentation erstellt: `docs/MEMORY_MANAGEMENT_AUDIT.md`.
- [x] Hauptrisiken priorisiert: Weather hält mehrere Response-Strings/JSON-Dokumente im selben Funktionsscope; FTX-PSRAM ist im Tracker nicht sichtbar; FTX-Queue/Worker und AudioCapture-Task bleiben resident; Stack-HWM erfasst nicht alle Worker.
- [x] Nutzeranweisung umgesetzt: ausschließlich Memorymanagement; Partitionen und DualBoot bleiben unangetastet.
- [ ] MEM-01 bis MEM-07 nach Mess-/Implementierungsfreigabe in separaten, kleinen Schritten umsetzen.
- [ ] Laufzeitmessungen vom Nutzergerät abwarten; keine Build-/Actions-/Flash-Aktion durch ChatGPT.

**Status:** Statischer Memorymanagement-Audit ist abgeschlossen. Die Optimierungen selbst sind bewusst noch nicht implementiert, damit die Änderungen auf Grundlage des dokumentierten Befunds kontrolliert erfolgen.


## Fortsetzung – Memorymanagement-Implementierung MEM-01 (2026-12-21)

- [x] Nutzer hat die Umsetzung in der festgelegten Reihenfolge freigegeben.
- [x] Vor jeder Änderung aktuellen vollständigen Quelltext und Blob-SHA gelesen.
- [x] MEM-01 in firmware/ats-mini-os/src/weather/WeatherService.cpp umgesetzt: Locality-, Geocoding-, Current-Weather- und Forecast-Verarbeitung in getrennte Lebensdauerbereiche aufgeteilt.
- [x] HTTP-Response-Strings nach erfolgreicher Deserialisierung freigegeben; Forecast-Filterdokument endet vor der Tagesaggregation.
- [x] Bestehende Response-Grenze von 65.536 Byte, Forecast-Filter, Anbieter, Datenfelder und Snapshot-Schnittstelle beibehalten.
- [x] Stage-Diagnostik für freien Heap, größten Allokationsblock und Minimum-Free ergänzt.
- [x] Audit und Implementierungsreihenfolge aktualisiert; Nutzerhinweis zum ATS-Mini-Dev-1:1-Port für MEM-02/03/04 aufgenommen.
- [ ] Nutzerseitiger Compile-/Gerätetest und Auswertung der [WEATHER][MEM]-Logs.
- [ ] Vor MEM-02/03/04 die ATS Mini Dev Gegenstücke auf Branch development prüfen, damit Portverbesserungen nicht doppelt implementiert werden.

**Code-Commit:** e48e1e0df71467b69ed19ae266053f7cfe41922c  
**Audit-Doku-Commit:** 2390b8f5da90a2755c71faf29dfad3a7db9eb5a5  
**Reihenfolge-Doku-Commit:** 7ba3fc091743e27a392fafa9b4af2421052b5945

**Nicht ausgeführt:** kein Build, keine GitHub Actions, kein Flash. Keine Partition-/DualBoot-/FlashSize-Datei verändert; FlashSize=8M bleibt unverändert.
