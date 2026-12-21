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


---

# Aktuelle Chat-Übergabe – FTX / Amberwave UI (21.12.2026)

**Aktueller Branch:** `dev/first-build-preparation`  
**Beim Übergabecheck verifizierter Branch-Head:** `1bd93ae064c0df12f23f380fb856cad78cbe8acf`  
**Letzter Commit:** `feature: wire FT8 action menu logging and QTH controls`  
**Repository:** https://github.com/firetvstick2k2-afk/Mini_OS/tree/dev/first-build-preparation

> Dieser Abschnitt ist der aktuelle Stand für den nächsten Chat. Ältere Zwischenstände weiter oben, die noch von einer nicht verdrahteten Actions-Navigation sprechen, sind durch die nachfolgend dokumentierte neuere Integration überholt.

## A. Unveränderliche Arbeitsregeln

- [x] Ausschließlich `dev/first-build-preparation` bearbeiten.
- [x] `main` niemals verändern, außer der Nutzer sagt ausdrücklich: **„Please Main überschreiben“**.
- [x] Vor jeder Änderung vollständigen aktuellen Dateiinhalt und Blob-SHA abrufen.
- [x] Alle Arbeitsschritte, erledigten Punkte, offenen Aufgaben und neuen Ideen in passenden Markdown-Dateien dokumentieren.
- [x] Erledigte Punkte mit `[x]`, offene Punkte mit `[ ]` markieren.
- [x] Keine GitHub Actions starten.
- [x] Keine Builds starten.
- [x] Kein Flashen.
- [x] Keine Build-/Test-/Hardware-Erfolge behaupten, solange sie nicht tatsächlich verifiziert wurden.
- [x] Ausschließlich das primäre GitHub-Konto `firetvstick2k2-afk` verwenden; das gesperrte Konto `13HN2709` nicht verwenden.
- [x] ATS-Referenzbranch `development` nur lesen, nicht verändern.

## B. Projektziel

FT8/FT4 aus ATS Mini Dev soll vollständig und möglichst 1:1 in Mini_OS integriert werden – einschließlich beider Decoder-Engines, Worker-/Memory-Lifecycle und beider UI-Designs. ATS ist Referenz, aber Mini_OS-eigene Hardware-, Display-, Radio-, Settings- und Netzwerk-APIs müssen sauber adaptiert werden. Keine ATS-Globals oder Pins blind übernehmen.

Die beiden Engines sind:
1. Original-FTX auf Basis von `ft8_lib`.
2. Experimental/Amberwave-FTX mit eigenem FFT-/Monitor-/Decoder-Unterbau.

FT8 und FT4 sind Betriebsarten, keine separaten Engines.

## C. Bereits umgesetzt

### Decoder / Memory / Services
- [x] Original-FTX-Engine und Experimental/Amberwave-Engine in den aktiven Mini_OS-Quellbaum portiert.
- [x] Zugehörige DSP-Unterbauten portiert.
- [x] FTX-Service-/Worker-Lifecycle aus ATS übernommen und mit Mini_OS-Diagnostik verbunden.
- [x] AudioCapture-Lifecycle aus ATS übernommen.
- [x] Original- und Experimental-Monitor-Allokationen über Memory-Bridge an den MemoryManager angebunden; jeweilige Capability-Auswahl bleibt erhalten.
- [x] Offline-Sync-Puffer in das MemoryManager-Tracking eingebunden.
- [ ] Laufzeitmessung für Task-Stack-HWM, Queue-Spitzenlast, PSRAM, Heap und largest-free-block steht noch aus.
- [ ] Nach Portabschluss vollständige Pointer-/Allokationsprüfung wiederholen.

### Amberwave-Layout / Darstellung
- [x] Canvas-basiertes `DecoderMenuUi.h` portiert.
- [x] Amberwave Split-, Waterfall-, Log- und Map-Ansichten in Mini_OS aktiv portiert.
- [x] Flaggenzeichnung und Callsign-Länderzuordnung portiert.
- [x] Map-Bitmap byte-identisch übernommen.
- [x] DisplayDriver-Menüseite 41 mit Original-FTX-Ansicht und Amberwave-Ansichten verbunden.
- [x] Waterfall-Zeichenfunktion statisch mit ATS verglichen: nach reiner Canvas-Parameter-Normalisierung identische Pixel-Schleifen, Bin-/Zeilen-Mapping, Farbkurve, Zeichenreihenfolge und Highlight-Pixel.
- [x] Präsentations-Snapshot und dekodierter Zwischenpuffer liegen langlebig außerhalb des UI-Task-Stacks.

### Actions-Menü – neuester Integrationsstand
- [x] ATS-Referenz `AmberwaveFtxUi.cpp` vollständig geprüft (391 Zeilen).
- [x] Mini_OS-Renderseiten 42–45 für Actions, Presets, Volume und QTH vorhanden.
- [x] Encoder-Rotation für Seite 42 (Actions) angebunden.
- [x] Encoder-Rotation für Seite 43 (FT8-/FT4-Preset-Auswahl) angebunden.
- [x] Encoder-Rotation für Seite 44 (Lautstärke 0–63 über Radio-API) angebunden.
- [x] Encoder-Rotation für Seite 45 (6-stelliger Maidenhead-QTH-Locator) angebunden.
- [x] Actions-Menü mit den bestehenden Menüseiten und Auswahlzuständen in `ats-mini-os.ino` verdrahtet.
- [x] Offline-Sync-Einstellung wird aus SettingsStore geladen, im Actions-Menü umgeschaltet und gespeichert.
- [x] QTH-Locator wird aus SettingsStore geladen und nach Bestätigung gespeichert.
- [x] FTX-Logging kann über Actions gestartet/gestoppt werden; LittleFS-Fehler wird protokolliert.
- [x] FTX-Log-Service wird regelmäßig aus dem Hauptloop aktualisiert.
- [x] Actions ermöglichen Ansichtswechsel, Ergebnisliste/Scroll-Verhalten, Auto-Scroll, Ergebnis-Clear und Verlassen/Stoppen.
- [x] Display-Render-Aufruf erhält den aktuellen `FtxUiState` (u. a. Offline-Sync, Volume, Logging, QTH).
- [ ] Vollständige Funktionsprüfung am Gerät für alle Encoder-/Tastenpfade.
- [ ] ATS-Verhalten im Detail gegen Mini_OS vergleichen und verbleibende Abweichungen dokumentieren.

**Wichtig zur Genauigkeit:** Der aktuelle Stand zeigt eine direkte Integration in `ats-mini-os.ino`; es ist nicht mehr korrekt zu behaupten, dass Actions-Menü und QTH noch überhaupt nicht verdrahtet seien. Ein eigenständiger `FtxUiController` ist im aktuellen Commit nicht als separater Controller nachgewiesen; die Zustands-/Ereignislogik sitzt derzeit im Sketch-Loop.

## D. Noch offen – nächste sinnvolle Arbeit

### 1. Actions-/Preset-Funktionen vervollständigen
- [ ] ATS-Preset-Preview-Verhalten prüfen: vorübergehendes Tuning, 2-Sekunden-Vorschau, Abbruch und Wiederherstellung von VFO/BFO.
- [ ] Prüfen, ob RadioCore alle nötigen Restore-Informationen zuverlässig liefert; keine ATS-Globals übernehmen.
- [ ] Start-/Stop-Ablauf gegen ATS abgleichen: Wi-Fi/AP-Zustand, UTC-Synchronisation, FTX-Start, Audio-/Speaker-/Amp-Zustand.
- [ ] Prüfen, ob Lautstärke-/Audiozustand bei Decoder-Ende wie in ATS korrekt wiederhergestellt wird.
- [ ] QTH-Validierung und Persistenz mit ATS-Verhalten abgleichen.
- [ ] Preset-Listen und Sonderfrequenzen (einschließlich ATS-FT8-Erweiterungen) vollständig abgleichen.
- [ ] Seitenwechsel, Long-Press, Abbruch und schnelles Encoder-Drehen auf Seiteneffekte prüfen.
- [ ] Keine separate Controller-Abstraktion erzwingen, solange die bestehende Sketch-Integration stabil und nachvollziehbar ist; bei Bedarf erst nach API-Mapping refaktorieren.

### 2. Waterfall-Performance schützen
- [x] Statischer Quellvergleich der Waterfall-Pixelroutine abgeschlossen.
- [x] Keine absichtliche Reduktion der Auflösung, FFT-Größe, Pixelzahl oder Farbkurve vorgenommen.
- [ ] Hardware-Framezeit/Bildrate und subjektive Flüssigkeit mit ATS Mini Dev vergleichen.
- [ ] Sicherstellen, dass Snapshot-Updates außerhalb des Pixel-Loops bleiben.
- [ ] Keine Heap-Allokationen, Logs, zusätzlichen Kopien, Filter oder zusätzliche Rechenarbeit in den Waterfall-Pixelpfad einbringen.
- [ ] Bei jeder messbaren Verlangsamung die verursachende Änderung zurücknehmen.

**Harte Nutzeranforderung:** Der ATS-Wasserfall läuft außergewöhnlich flüssig und schnell. Dieses Verhalten muss erhalten bleiben. Keine Reduzierung von FFT-/Waterfall-Auflösung, Pixelzahl, Datenformat, Refresh-/Update-Frequenz oder Farbkurve. Keine Zwischenbilder, Glättung oder zusätzlichen Filter. Speicheroptimierungen nur außerhalb des zeitkritischen Renderpfads.

### 3. Restliche FTX-Portierung / Bereinigung
- [ ] Haupt-FTX-UI vollständig gegen ATS abgleichen (Flaggen, Distanz, Logging, Presets, Darstellung).
- [ ] Alle Referenzdateien und aktiven Dateien Datei-für-Datei mit ATS vergleichen; zulässige Mini_OS-Adapter klar dokumentieren.
- [ ] Alte Mini_OS-FTX-Implementierung erst entfernen, wenn beide Engines, UI, Navigation, Lifecycle und Abhängigkeiten vollständig integriert und geprüft sind.
- [ ] Danach CW-Port vollständig abgleichen und umsetzen.
- [ ] Danach RTTY-Port vollständig abgleichen und umsetzen.

### 4. Nutzerseitige Verifikation
- [ ] Nutzer führt den Build selbst aus.
- [ ] Nutzer prüft GitHub Actions selbst; Assistent startet keine Runs.
- [ ] Nutzer führt Hardwaretest durch: Empfang/Decoding FT8 und FT4, Original und Experimental, Menübedienung, Presets, QTH, Logging, Wi-Fi/UTC, Lautstärke-/Audio-Restore und Waterfall-Performance.
- [ ] Fehlerlogs und Laufzeitmessungen auswerten und danach gezielte Korrekturen durchführen.

## E. Memorymanagement-Vorgeschichte

- [x] Statischer Audit zu MemoryManager, AudioCapture, FTX, Weather, News, StationLogo, CW und FM-FFT dokumentiert.
- [x] MEM-01 WeatherService: Response-/JSON-Lebensdauern in getrennte Scopes aufgeteilt; HTTP-Response-Strings nach Verarbeitung freigegeben; Forecast-Filterdokument endet vor Tagesaggregation; bestehende 65.536-Byte-Grenze, Filter, Anbieter, Datenfelder und Snapshot-Schnittstelle beibehalten.
- [ ] MEM-01 Laufzeitwirkung und Wetterfunktion am Gerät prüfen.
- [x] FTX-Monitor-Speicherpfade an MemoryManager-Tracking angebunden; PSRAM-/IRAM-Capability-Regeln nicht stillschweigend ändern.
- [ ] Alle FTX-Allokationen/Freigaben statisch und später auf Gerät verifizieren.
- [ ] Task-Stack-HWM und Heap-/PSRAM-Spitzenwerte auf Hardware erfassen.
- [ ] News-/Logo-Peaks nur bei nachgewiesenem Druck optimieren.

## F. Strikte Scope-Grenzen

- Keine Änderungen oder Analysen an Partitionstabellen, Slots, Offsets, Bootloader, Recovery oder DualBoot-Manager.
- `FlashSize=8M` bleibt unverändert. Nutzer hat erklärt, dass dies beabsichtigt ist; physischer Flash und DualBoot-Aufteilung werden nicht neu bewertet.
- Keine Änderung an Package-/Application-ID, Lizenzsystem, TSL1, Licence Studio, Product Claim oder anderen nicht betroffenen Systemen.
- Keine unnötigen Änderungen an Board-Pins, Hardwareabstraktion oder RadioCore.
- Keine Build-/Actions-/Flash-Aktion durch den Assistenten.

## G. Relevante Dateien und Dokumente

- `firmware/ats-mini-os/ats-mini-os.ino` – aktuelle Menü-/Encoder-/FTX-Steuerung und Hauptloop.
- `firmware/ats-mini-os/src/digital/ftx/` – FTX-Engines, Services, Layouts und Präsentation.
- `firmware/ats-mini-os/src/display/DisplayDriver.cpp` – Darstellung und Seiten 41–45.
- `firmware/ats-mini-os/src/digital/ftx/DecoderFrequencyList.h` – Decoder-Preset-Daten.
- `firmware/ats-mini-os/reference/ats-mini-dev/ftx/` – ATS-Referenzkopien; nicht als aktive Buildquellen behandeln.
- `docs/FT8_UI_INTEGRATION.md` – UI-Mapping, Waterfall-Regeln und Integration.
- `docs/FT8_PORT_STATUS.md` – Portstatus und Dateiinventur.
- `docs/DECODER_MIGRATION_PLAN.md` – Gesamtmigration, CW/RTTY als spätere Schritte.
- `docs/MEMORY_MANAGEMENT_AUDIT.md` – Memory-Befunde und Messbedarf.
- `docs/IMPLEMENTATION_SEQUENCE.md` – Reihenfolge der Stabilitäts-/Portarbeiten.

## H. Konkreter Einstieg im nächsten Chat

1. Branch `dev/first-build-preparation` und HEAD neu verifizieren.
2. Aktuellen vollständigen Inhalt plus Blob-SHA von `ats-mini-os.ino`, `DisplayDriver.cpp`, `FtxUiState`-Definition, `SettingsStore`, `RadioCore` und `DecoderFrequencyList.h` abrufen.
3. ATS-Referenz `AmberwaveFtxUi.cpp` und zugehörige Radio-/Storage-Funktionen gegen den aktuellen Mini_OS-Code vergleichen.
4. Als Nächstes gezielt Preset-Preview/Restore und Start-/Stop-/Audio-Restore vervollständigen; dabei vorhandene Actions-/QTH-/Logging-Steuerung nicht beschädigen.
5. Änderungen in kleinen, logisch zusammengehörigen Commits vornehmen und diese Markdown-Übergabe nach jedem Schritt aktualisieren.

**Letzter verifizierter Code-Commit:** `1bd93ae064c0df12f23f380fb856cad78cbe8acf`.  
**Nicht durchgeführt:** kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest durch den Assistenten.
