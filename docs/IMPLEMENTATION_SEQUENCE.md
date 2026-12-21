# Mini_OS – verbindliche nächste Arbeitsschritte

**Projekt:** `firetvstick2k2-afk/Mini_OS`  
**Branch:** `dev/first-build-preparation`  
**Status:** Reihenfolge vom Nutzer bestätigt; Umsetzung noch nicht begonnen.

## Aktuell gültige Reihenfolge

- [ ] **1. Vollständige Start- und Modul-Inventur (Quellbaum vollständig erfasst; technische Abschlussprüfung läuft):** Rekursiver Git-Tree ist vollständig geprüft (`truncated=false`); 115 Firmware-Quell-/Headerdateien sind mit Blob-SHAs in `docs/SOURCE_TREE_INVENTORY.md` erfasst. Direkte Anwendungscode-Task-/Timerpfade und wesentliche Boot-/Worker-Lifecycles sind dokumentiert. Offen bleiben insbesondere indirekte Bibliotheks-/Frameworkpfade, effektive OSPI-/QSPI-SDK-Konfiguration und Link-/Runtime-Nachweise.
- [ ] **2. Nicht-Decoder-Dienste und Worker:** Weather/News, StationLogoClient sowie weitere nicht zu Decoder-/Audio-Capture-Pfaden gehörende Dienste auf Start/Stop, Wiederstart, Ressourcenbesitz und Fehlerpfade prüfen. Bereits umgesetzte Weather-/News-Lifecycle-Verbesserungen nur noch verifizieren, nicht ohne Messbefund erneut umbauen.
- [ ] **3. Allgemeines Speicherverhalten:** Globale und modulweite RAM-/PSRAM-Puffer, Heap-Spitzen, Fragmentierung, temporäre Strings/JSON/HTTP-Daten sowie Freigabepfade außerhalb der Decoder untersuchen.
- [ ] **4. Systemweites Monitoring:** Task-Anzahl und Stack-High-Water-Marks der relevanten Nicht-Decoder-Tasks sowie freien internen Heap, Largest Block und PSRAM erfassen. Decoder-Worker dabei nicht verändern oder instrumentieren.
- [ ] **5. Hardware-Verifikation:** Nach Abschluss der nicht decoderbezogenen Änderungen reproduzierbare Start-/Stop-/Suspend-/Resume-Abläufe testen und Messwerte vergleichen.

## Verbindliche Abgrenzung – Decoder und Audio-Capture bleiben unangetastet

Die Worker und Ressourcenpfade der Decoder (u. a. FT8/FT4, CW, RTTY sowie später NAVTEX/WEFAX) sind ausdrücklich **nicht** Teil der aktuellen allgemeinen Memory-Optimierung. Gleiches gilt für den gemeinsam genutzten `AudioCaptureService`, soweit er die Decoder-Audioaufnahme und deren Subscriber bedient.

- Keine Lifecycle-Umbauten, Stop-/Restart-Änderungen oder neue Task-Instrumentierung an Decoder-Workern.
- Keine Änderung an Decoder-Queues, Mutexes, Completion-Synchronisation, DSP-/PSRAM-Allokationen oder zeitkritischen Signal-/Waterfall-Pfaden.
- Bereits aus ATS Mini Dev übernommene Lifecycle-Mechanismen bleiben bestehen; sie werden nicht ein zweites Mal optimiert.
- Ein späterer Quellvergleich mit ATS Mini Dev dient nur dazu, die Übereinstimmung und Integrationsgrenzen zu bestätigen. Abweichungen werden zunächst dokumentiert; Änderungen erfolgen nur als Teil des ausdrücklich geplanten Decoder-Ports bzw. nach gesonderter Freigabe.
- Reine Build-Kompatibilitätskorrekturen an FTX-Dateien (wie Canvas-Overload und Makro-Isolation) sind keine Freigabe für Lifecycle- oder Speicherumbauten.

Die Decoder sollen später möglichst vollständig samt bewährtem Worker-Verhalten aus `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, übernommen werden. Die aktuelle Stabilitätsarbeit konzentriert sich ausschließlich auf das System und die Nicht-Decoder-Dienste rundherum.

## Arbeitsregeln

- Ausschließlich auf `dev/first-build-preparation` arbeiten; `main` nicht anfassen.
- Vor jeder Codeänderung vollständigen aktuellen Dateiinhalt und Blob-SHA abrufen.
- Änderungen klein und nachvollziehbar gruppieren; Dokumentation bei jedem Schritt aktualisieren.
- Keine GitHub Actions und keine Builds starten. Builds und Hardwaretests führt der Nutzer selbst durch.
- Keine Stabilität oder erfolgreiche Tests behaupten, bevor diese tatsächlich durch Nutzer-Build und Gerätetest bestätigt sind.

## Inventur-Zwischenstand (2026-12-21)

- [x] Zentrale Hauptschleife und bisher bekannte Worker-Services als Ausgangsbasis geprüft.
- [x] FM-Audio-FFT, FM-Panorama, Live-Panorama, WiFiScanner, TcpRemoteService, FileManager, StorageDiscovery und EiBiService auf eigene Tasks/Timer bzw. Loop-Verarbeitung geprüft.
- [x] Zusätzlichen kurzlebigen Task `stationLogo` in StationLogoClient entdeckt und im Lifecycle-Audit ergänzt.
- [ ] Übrige Module/Quell- und Headerdateien vollständig auf weitere Task-Erzeugung, Timer, Callback-Lebensdauer und asynchrone Ressourcen prüfen.
- [ ] StationLogoClient-Task auf Objektlebensdauer, parallele Starts und Fehler-/Ressourcenpfade vertieft prüfen.

## Erweiterung: Bootvergleich (2026-12-21)

- [x] Zentrale `setup()`-Reihenfolge in Mini_OS und ATS Mini Dev anhand der Quellstände gegenübergestellt.
- [x] Erste Unterschiede bei Hardware-Pins, Display, Storage, Tuner, Audio/Decoder, Netzwerk und Boot-Diagnostik festgehalten.
- [ ] Alle aufgerufenen Initialisierungs-Unterfunktionen bis zu ihren indirekten Task-/Timer-/Treiberstarts verfolgen.
- [ ] Globale Konstruktoren und statische Ressourcen vor `setup()` erfassen.
- [ ] Tatsächlich aktive Dienste nach abgeschlossenem Boot für beide Firmwarestände vollständig bestimmen.

## Fortschrittsprotokoll

- [x] Reihenfolge der nächsten Arbeiten vom Nutzer bestätigt.
- [x] Decoder-1:1-Austausch als spätere Zielvorgabe festgehalten, ohne die aktuelle Reihenfolge zu ändern.
- [ ] Modul-Inventur abgeschlossen.
- [x] AudioCapture-/FTX-Lifecycle-Port bereits im Quellstand vorhanden; für die aktuelle Optimierungsphase ausdrücklich eingefroren.
- [x] Decoder-Worker und Audio-Capture als Änderungsbereich ausgeschlossen.
- [ ] Nicht-Decoder-Inventur und offene Weather-/News-/Logo-/Systempfade abschließen.
- [ ] Systemweites Speicher-/Stack-Monitoring außerhalb der Decoder ergänzen.
- [ ] Nutzer-Build und Hardwaretests ausgewertet.

**Aktueller technischer Stand:** Noch keine Codeänderungen aus dieser Arbeitsreihenfolge. Kein Build, keine Actions, kein Flash.


## Erweiterung: Bluetooth-/BLE-Abgleich (2026-12-21)

- [x] Mini_OS-Hauptdatei auf Bluetooth-/BLE-Header und explizite Startaufrufe geprüft: kein entsprechender Eintrag gefunden.
- [x] Rekursive Dateiliste von Mini_OS geprüft: keine Bluetooth-/BLE-spezifisch benannten Quell- oder Headerdateien gefunden.
- [x] ATS-Aufruf `bleInit(bleModeIdx)` und Implementierung in `BleMode.cpp` geprüft.
- [x] ATS-BLE-Modi dokumentiert: BLE-Off, BLE-UART/Ad-hoc, BLE-HID und Unpair-All; tatsächliche Aktivität ist modusabhängig.
- [x] Bluetooth vorläufig als nicht vorhandenen eigenen Mini_OS-Bootdienst und nicht als aktuelle Lifecycle-Umbauaufgabe eingeordnet.
- [ ] Build-Konfiguration und sämtliche Abhängigkeiten abschließend prüfen, bevor eine Aussage über vollständig fehlende Bluetooth-Unterstützung auf Plattform-/Framework-Ebene getroffen wird.

**Hinweis:** Der Nutzer verwendet Bluetooth kaum. Es wird keine BLE-Funktion in Mini_OS ergänzt und keine bestehende Funktion entfernt. Der Audit bleibt auf den vorhandenen Quellstand beschränkt.


## Vertiefte Unterfunktionsprüfung – Fortschritt 2026-12-21

### Mini_OS

- [x] `StorageDiscovery::begin()` inkl. Partitionserkennung, Mount ohne Formatierung, Anchor-Suche und Logo-Organisation verfolgt.
- [x] `SettingsStore::begin()` und NVS-Handle-Verhalten geprüft.
- [x] `DisplayDriver::begin()` inkl. dauerhaftem PSRAM-Sprite und Fallback geprüft.
- [x] `RadioCore::begin()` bis `TunerDriver::begin()` verfolgt; synchroner Hardware-/I²C-Start, kein eigener Worker im geprüften Pfad.
- [x] `WifiClient::begin()`, `ensureStarted()`, `startDataWorkers()` und `suspend()` geprüft. WLAN bleibt zunächst offline; News-/Weather-Worker werden lazy gestartet, aber durch Suspend nicht beendet.
- [x] `TcpRemoteService::begin()` geprüft; Verarbeitung über den Hauptloop.
- [x] `StationLogoClient::begin()` und Lookup-Worker geprüft; kurzlebiger Task ohne Handle/Completion.
- [x] `MemoryManager::begin()` geprüft; vorhandene Stack-HWM-Ausgabe bezieht sich auf den aufrufenden Task.

### ATS Mini Dev

- [x] `diskInit()` geprüft: Formatierungs-/Remount-Fallback bei Mountfehler bzw. Force.
- [x] `logosInit()` geprüft: dynamischer Root-PNG-Kandidatenvektor und Migration.
- [x] `dabLogoBegin()` bis zur globalen StationLogoClient-Instanz verfolgt.
- [x] `memoriesInit()` geprüft: statischer Mutex plus dynamische PSRAM-Allokation.
- [x] `patchesInit()` geprüft: Mutex, Bereinigung temporärer Dateien und ungültige Patchauswahl.
- [x] `netInit()` geprüft: WiFi-Modus, synchroner Verbindungs-/NTP-Pfad, AsyncWebServer und mDNS.
- [x] `initVfo()`-Definition in `Menu_german.cpp.src` lokalisiert; der Build-Workflow kopiert sie vor dem Compile nach `Menu.cpp`.

### Neue Erkenntnisse / Risiken

- [x] Dokumentiert: Mini_OS formatiert LittleFS in `StorageDiscovery` nicht; ATS besitzt einen Formatierungs-Fallback.
- [x] Dokumentiert: ATS StationLogoClient verwendet ebenfalls einen kurzlebigen Task ohne gespeichertes Handle/Completion; er ist dafür kein Lifecycle-Vorbild.
- [x] Dokumentiert: MemoryManager misst Stack-HWM aktuell für den Aufrufer, nicht automatisch für alle Worker.
- [x] Dokumentiert: ATS AsyncWebServer und dessen asynchrone Laufzeitinfrastruktur in der Boot-/Aktivitätslandkarte berücksichtigen.

**Phase 1 bleibt offen.** Keine Codeänderung, kein Build, keine Actions, kein Flash. Weitere Module, globale Konstruktoren, Timer/Callbacks und aktive Dienste nach Boot müssen noch geprüft werden.


## Ergänzende Modul-Inventur – Interrupts und Mutexes (2026-12-21)

- [x] BootDiagnostics: dynamischen Log-Mutex und synchronen Dateizugriff geprüft.
- [x] EncoderInput: zwei GPIO-Interrupts, globalen Instanzzeiger und Loop-Ereignisverarbeitung geprüft.
- [x] CwDecoderService: Mutex und AudioCapture-Subscriber-Lifecycle geprüft; kein eigener Task.
- [x] FmAudioFftService: Subscriber-Callback und FFT-Verarbeitung im Loop geprüft; kein eigener Task.
- [x] WifiScanner: asynchronen Treiberscan ohne eigenen Modul-Task eingeordnet.
- [x] FileManager, LittleFsStore sowie ClockService, PerformanceManager, PartitionDiagnostics, MoonCalendar, BandManager, ScanService, SeekService, FrequencyKeypad und ThemeManager auf offensichtliche Task-/Timer-/Allokationsmuster geprüft.
- [ ] Indirekte Bibliotheks-/Treiber-Tasks und Callback-Lebensdauern abschließend erfassen.

**Phase 1 bleibt offen.** Keine Codeänderung, kein Build, keine Actions, kein Flash.


## Übergeordnetes Stabilitätsziel – Speicher- und Ressourcenverhalten (Nutzerbestätigung 2026-12-21)

**Leitbild:** Das Speicher- und Ressourcenverhalten von Mini_OS soll sich langfristig an den in der Praxis stabil laufenden ATS Mini Dev / Stock-Firmware-Referenzmechanismen orientieren. Ziel ist nicht das blinde Kopieren einzelner Funktionen, sondern eine nachvollziehbare Übernahme der bewährten Prinzipien für Worker-Lebenszyklen, Ressourcenbesitz, Synchronisation, Allokation und Freigabe.

**Wichtige Einordnung:** Die höhere Stabilität von ATS Mini Dev ist eine Nutzerbeobachtung und ein wertvoller Referenzbefund. Ein kausaler Nachweis, dass die Unterschiede ausschließlich oder überwiegend durch Speicherverwaltung/Worker-Lifecycle verursacht werden, liegt noch nicht vor. Auch Hardware, Bibliotheken, Konfiguration, Treiber und Laufzeitverhalten können beitragen.

### Verbindliche Qualitätsziele für den Vergleich

- [ ] Für jeden Worker klarer Besitzer, Startbedingung, Stop-Bedingung und eindeutiger Lebenszyklus.
- [ ] Keine dauerhaft laufenden Worker ohne nachgewiesenen Bedarf.
- [ ] Ressourcen (Queues, Mutexes, Semaphoren, Puffer, PSRAM-Blöcke) erst nach bestätigtem Ende aller Nutzer freigeben.
- [ ] Start/Stop/Resume idempotent und gegen parallele Aufrufe sowie Race Conditions abgesichert.
- [ ] Fehler- und Timeout-Pfade dürfen keine gemeinsam genutzten Ressourcen vorzeitig freigeben.
- [ ] Heap-/PSRAM-Allokationen, Fragmentierung und Spitzenbedarf messen statt vermuten.
- [ ] Stack-Größen und High-Water-Marks pro relevantem Task erfassen.
- [ ] Nach Boot und nach WLAN-Suspend/Resume die tatsächlich aktiven Tasks und Dienste nachvollziehbar erfassen.
- [ ] ATS-Referenzmechanismen nur übernehmen, wenn sie im Mini_OS-Hardware-/API-Kontext technisch passend sind.

### Nachweisstrategie

1. Phase 1 (Inventur) vollständig abschließen, ohne Firmware-Code zu ändern.
2. Danach gezielte Lifecycle-Umbauten gemäß den bestätigten Phasen durchführen.
3. In der späteren Messphase Task-Anzahl, Stack-HWM, freien internen Heap, größten freien Heap-Block, PSRAM-Belegung und Lifecycle-Ereignisse vor/nach Start und Stop erfassen.
4. Stabilitätsaussagen erst nach reproduzierbaren Nutzer-Hardwaretests und dokumentierten Messwerten treffen. Keine Builds/Actions durch ChatGPT starten; Builds bleiben beim Nutzer.

Neue Nutzerpriorität festgehalten: **Nicht nur einzelne Neustartursachen suchen, sondern das gesamte Speicher- und Ressourcenverhalten von Mini_OS systematisch an die Stabilitätsprinzipien von ATS Mini Dev annähern.**


## Ergänzende globale Objektinventur – Fortschritt 2026-12-21

- [x] ATS-Hauptdatei: globale Hardware-/UI-Objekte (`Rotary`, `ButtonTracker`, `LGFX`, `LGFX_Sprite`, `SI4735_fixed`) erfasst.
- [x] ATS-Netzwerkmodul: globale `WiFiMulti`-/`WiFiUDP`-Objekte, String-Felder und zur Laufzeit registrierte WiFi-Callbacks erfasst.
- [x] Mini_OS-Hauptdatei: globale Service-Instanzen vor `setup()` erfasst; ihre Konstruktor-Nebenwirkungen bleiben zu prüfen.
- [x] `initVfo()`-Aufruf in ATS bestätigt; in den bisher geprüften lokalen Quelldateien und der Repository-Code-Suche keine Definition gefunden.
- [ ] Konstruktoren und indirekte Bibliotheks-/Treiber-Nebenwirkungen der globalen Objekte prüfen.
- [x] `initVfo()`-Definition in `Menu_german.cpp.src` lokalisiert; externe SI4735-Interna bleiben gesonderter Prüfpunkt.
- [ ] Tatsächlich aktive Dienste und Tasks nach abgeschlossenem Boot vollständig erfassen.

**Phase 1 bleibt offen.** Keine Firmware-Codeänderung, kein Build, keine Actions, kein Flash.


## Konstruktor-Audit – Fortschritt 2026-12-21

- [x] Mini_OS: PerformanceManager, ClockService, EiBiService, RadioCore/TunerDriver, MemoryService, ScanService, SeekService, DisplayDriver, SettingsStore, EncoderInput und FrequencyKeypad auf sichtbare Konstruktor-Ressourcen geprüft.
- [x] Mini_OS: AudioCapture-, CW- und FTX-Ressourcenstart von globaler Konstruktion getrennt; Tasks/Queues/Mutexes entstehen in expliziten Startpfaden.
- [x] Mini_OS: Display-Sprite-Framebuffer wird erst in `DisplayDriver::begin()` angefordert.
- [x] Mini_OS: WifiClient registriert WiFi-Callbacks und öffnet Preferences erst in `begin()`; WLAN bleibt zunächst offline.
- [x] Mini_OS: News-/Weather-Worker starten erst über explizite `begin()`-Pfade; News besitzt zusätzlich namespaceweite globale Status-/Mux-Variablen.
- [x] ATS: Rotary-Konstruktor konfiguriert GPIO-Pins bereits vor `setup()`; ButtonTracker-Konstruktor liest `millis()`.
- [x] ATS: LGFX-Konstruktor konfiguriert Bus/Panel; Display-Init und Sprite-Framebuffer folgen erst in `setup()`.
- [x] ATS: globale Netzwerkobjekte (WiFiMulti, AsyncWebServer, WiFiUDP, NTPClient) dokumentiert; Bibliotheksinterne Ressourcen bleiben offen.
- [ ] Externe Bibliothekskonstruktoren und indirekte Memberkonstruktoren auf Heap-/Timer-/Task-Nebenwirkungen prüfen.
- [ ] Restliche globale Mini_OS-/ATS-Objekte abschließend inventarisieren.
- [x] `initVfo()`-Definition in `Menu_german.cpp.src` lokalisiert.
- [ ] Tatsächlich aktive Tasks und Dienste nach abgeschlossenem Boot erfassen.

**Phase 1 bleibt offen.** Keine Firmware-Codeänderung, kein Build, keine Actions, kein Flash.

## Ergänzung: Externe Bibliotheken und Manifestvergleich (2026-12-21)

- [x] Mini_OS-Manifest `firmware/ats-mini-os/sketch.yaml` geprüft: ESP32-Plattform 3.3.12 ist festgelegt; ein expliziter `libraries:`-Block mit Bibliotheksversionen fehlt.
- [x] ATS-Manifest `ats-mini/sketch.yaml` geprüft: PU2CLR SI4735 2.1.8, LovyanGFX 1.2.32, Async TCP 3.5.0, ESP Async WebServer 3.12.1, NTPClient 3.2.1 und ArduinoJson 7.4.2 sind explizit festgelegt.
- [x] ATS `Network.cpp` erneut geprüft: globale Objekte `WiFiMulti`, `AsyncWebServer`, `WiFiUDP` und `NTPClient` bestätigt.
- [x] ATS `SI4735_fixed` geprüft: eigene Klasse ohne eigenen Konstruktor; Konstruktorverhalten der externen Basisklasse bleibt offen.
- [x] Dokumentiert, dass externe Bibliotheksquellen nicht vollständig im Repository liegen und interne Allokationen/Tasks/Timer deshalb nicht aus den lokalen Deklarationen abgeleitet werden dürfen.
- [ ] Tatsächlich aufgelöste Mini_OS-Library-Versionen aus der Nutzer-Buildumgebung erfassen; ChatGPT startet dafür keinen Build.
- [ ] Externe Bibliotheksquellen in exakt den verwendeten Versionen prüfen, sobald verfügbar.
- [ ] Restliche globale Objekte und indirekte Memberkonstruktoren vervollständigen.
- [ ] `initVfo()`-Definition lokalisieren.
- [ ] Aktive Tasks/Dienste nach abgeschlossenem Boot vollständig erfassen.

**Phase 1 bleibt offen.** Keine Firmware-Codeänderung, kein Build, keine Actions, kein Flash.

## Ergänzende Speicherinventur – Decoder, Radio und statische Daten (2026-12-21)

- [x] FTX-Monitor-Allokationen in `monitor.c` verfolgt: FFT-/Waterfall-Arbeitsdaten werden explizit in PSRAM angefordert; Cleanup erfolgt über `monitor_free()`.
- [x] Teilinitialisierungs-Cleanup im FTX-Monitor geprüft; fehlgeschlagene Initialisierung führt in `FtxDecoder::begin()` ebenfalls zu `monitor_free()`.
- [x] Bedingten `WATERFALL_USE_PHASE`-Pfad mit zusätzlichem `malloc()` für iFFT-Arbeitsdaten als konfigurationsabhängig/offen dokumentiert.
- [x] Temporäre Stackpuffer beim FTX-Decoding sowie 256-Einträge-Histogramm (1 KiB) erfasst.
- [x] RTTY-Decoder: feste namespaceweite DSP-/Ring-/Textpuffer ohne eigene dynamische Allokation oder Task geprüft.
- [x] FM-Audio-FFT: dauerhaft vorhandene Memberpuffer der globalen Instanz erfasst.
- [x] FM-Audio-FFT: `processFrame()` mit 512er Real-/Imaginär-Arrays (zusammen 4096 Byte Float-Daten) plus Zeilenpuffer als Stack-Spitzenbedarf dokumentiert.
- [x] Globale FileManager-Eintragsliste mit 24 festen Einträgen als statischen Speicher erfasst.
- [x] RadioCore-Member `TunerDriver` und `RadioSnapshot` sowie fehlende globale Snapshot-Instanz bestätigt.
- [x] TunerDriver: Hardware-/I²C-/SI4735-Start synchron in `begin()`; keine eigene Task-/Timer-/Heap-Erzeugung im geprüften Adapter.
- [x] OsStatus- und MenuSSB-Module auf offensichtliche Ressourcen-/Lifecycle-Nebenwirkungen geprüft.
- [ ] `WATERFALL_USE_PHASE` in der tatsächlichen Zielkonfiguration verifizieren.
- [ ] Stack-HWM des Loop-Kontexts bei FM-FFT und FTX-Decode messen.
- [ ] Externe SI4735-/LovyanGFX-/Netzwerkbibliotheksquellen der tatsächlichen Version prüfen.
- [ ] Restliche globale Instanzen und indirekte Bibliotheks-/Treiberressourcen abschließend inventarisieren.

**Phase 1 bleibt offen.** Keine Firmware-Codeänderung, kein Build, keine Actions, kein Flash.



## Verbindliche Decoder-Audit-Regel – nach ATS-Mini-Dev-Abdeckung (Nutzerentscheidung 2026-12-21)

Die Phase-1-Inventur unterscheidet ab sofort strikt zwischen zwei Gruppen:

1. **In ATS Mini Dev vorhandene Decoder:** Die alten Mini_OS-Implementierungen werden nicht weiter tiefgehend auf Speicher-/Lifecycle-Fehler untersucht, da sie später möglichst vollständig 1:1 durch die ATS-Mini-Dev-Implementierungen ersetzt werden. Vorhandene Erkenntnisse bleiben als Migrationshinweise dokumentiert. Keine zusätzliche Reparaturarbeit an Decoder-Altcode ohne konkreten Integrationsgrund.
2. **Nur in Mini_OS vorhandene Decoder:** Diese müssen vollständig auditiert werden (Speicher, Stack, Heap/PSRAM, Tasks, Worker-Lifecycle, Synchronisation, Start/Stop, Fehlerpfade und Ressourcenfreigabe), da sie nach aktuellem Plan erhalten bleiben.

Nach der Migration werden auch die übernommenen ATS-Decoder im Mini_OS-Kontext erneut geprüft. Dabei geht es um Integration und tatsächliches Laufzeitverhalten, nicht um eine erneute vollständige Analyse der ersetzten Altimplementierungen. Die 1:1-Übernahme ist das Ziel; notwendige Integrationsanpassungen werden dokumentiert. Alte und neue Decoder laufen nicht parallel; es gibt keinen Fallback auf die alte Decoderlogik.

### Aufgabenanpassung

- [x] Neue verbindliche Regel zur Decoder-Inventur aufgenommen.
- [x] Decoder-Matrix Mini_OS/ATS Mini Dev erstellen bzw. vervollständigen (`docs/DECODER_MATRIX.md`).
- [x] Gemeinsame Decoder als spätere Migrationskandidaten markieren und deren Altcode-Detailanalyse beenden.
- [x] Mini_OS-exklusive Decoder identifizieren; im geprüften Quellbaum aktuell keine gefunden.
- [ ] Integrationsprüfung der übernommenen Decoder nach der Migration durchführen.

**Die übrige Phase-1-Inventur bleibt bestehen.** Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Decoder-Matrix und Rückkehr zur allgemeinen Inventur (2026-12-21)

- [x] `docs/DECODER_MATRIX.md` mit dem aktuellen Decoderbestand beider Zielbranches erstellt.
- [x] CW, FT8/FT4 (FTX) und RTTY als gemeinsame spätere Migrationskandidaten markiert.
- [x] NAVTEX und WEFAX als ATS-only-Bestand erfasst; kein Mini_OS-Audit daraus abgeleitet.
- [x] Im geprüften Mini_OS-Quellbaum keinen Mini_OS-exklusiven Decoder gefunden.
- [x] Tiefgehende Altcode-Analyse der gemeinsamen Mini_OS-Decoder beendet; vorhandene Erkenntnisse bleiben Migrationshinweise.
- [ ] Phase-1-Inventur mit den übrigen Mini_OS-Modulen, globalen Objekten, Bibliotheks-/Treiber-Nebenwirkungen und aktiven Boot-Diensten fortsetzen.
- [x] `WATERFALL_USE_PHASE`-Prüfung der alten Mini_OS-FTX-Implementierung aus dem aktiven Audit herausgenommen; bei Bedarf erst im Rahmen der späteren Migration/Integration wieder aufgreifen.
- [ ] FM-Audio-FFT-Stackbedarf separat im Mini_OS-Audit weiterverfolgen; er ist kein Teil des Decoder-Austauschs.
- [ ] Externe Bibliotheksquellen der tatsächlich verwendeten Versionen, übrige globale Ressourcen und tatsächlich aktive Dienste nach Boot weiter untersuchen.

**Nächster Arbeitsschritt:** Allgemeine Phase-1-Inventur an der zuletzt offenen Stelle fortsetzen; keine Decoder-Altcode-Reparaturen vorziehen. Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Fortsetzung Phase 1 – gezielte Suche nach `initVfo()` (2026-12-21)

- [x] ATS-Mini-Dev-Dateibaum auf `development` erneut rekursiv nach Pfaden mit `vfo` durchsucht; kein entsprechend benannter Quell-/Headerpfad gefunden.
- [x] GitHub-Code-Suche nach `initVfo`, `initVfo()` und `initVfo definition` im ATS-Mini-Dev-Repository ausgeführt; keine Treffer erhalten.
- [x] Definition von `initVfo()` in `Menu_german.cpp.src` gefunden; die externe SI4735-Aufrufseite bleibt gesondert offen.
- [ ] Danach übrige globale Instanzen, indirekte Bibliotheks-/Treiberressourcen und tatsächlich aktive Dienste nach Boot weiter inventarisieren.

**Einordnung:** Die Suche ist kein Beweis, dass die Funktion nicht existiert; die Definition ist mit den verfügbaren Repository-Suchen noch nicht gefunden. Keine Codeänderung, kein Build, keine Actions, kein Flash.


## Fortsetzung Phase 1 – globale Objekte und Netzwerk-Bootpfad (2026-12-21)

- [x] ATS globale Hardware-/UI-Objekte erneut anhand der aktuellen Branch-Dateien geprüft: Rotary, ButtonTracker, LGFX/TFT, Sprite und SI4735-Instanz.
- [x] Neue Konstruktor-Nebenwirkung bestätigt: Rotary konfiguriert GPIO-Pins und Pull-ups bereits vor `setup()`.
- [x] ButtonTracker-Konstruktor mit `millis()`-Initialisierung vor `setup()` dokumentiert.
- [x] Globale ATS-Netzwerkobjekte `WiFiMulti`, `AsyncWebServer`, `WiFiUDP` und `NTPClient` sowie globales `Preferences prefs` erfasst.
- [x] ATS-Netzwerkpfad weiter verfolgt: `netInit()` stoppt zuerst vorherige Netzwerkinfrastruktur, registriert den Power-Level-Callback nur einmal, verbindet je nach Modus synchron, versucht NTP-Synchronisierung und startet für Nicht-`NET_SYNC` den AsyncWebServer sowie mDNS.
- [x] Modusabhängigkeit festgehalten: `NET_OFF` startet keinen Webserver; `NET_SYNC` trennt nach Zeitabgleich und startet ebenfalls keinen Webserver/mDNS-Dienst.
- [x] `initVfo()`-Aufrufkontext eingegrenzt: direkt nach `patchesInit()`, vor Lautstärke-/Seek-Konfiguration und Splashscreen.
- [x] `initVfo()`-Definition und Build-Einbindung in `Menu_german.cpp.src` lokalisiert.
- [ ] Exakte externe Bibliotheksquellen auf Konstruktor-, Task-, Timer- und Callback-Nebenwirkungen prüfen.
- [ ] Restliche globale Mini_OS-/ATS-Instanzen vervollständigen und tatsächlich aktive Dienste nach Boot bestimmen.

**Dokumentationsverweis:** Details, Quellstände und Einordnung stehen in `docs/WORKER_LIFECYCLE_COMPARISON.md`, Abschnitt „Fortsetzung Phase 1 – globale ATS-Objekte und Netzwerk-Bootpfad“.

**Status:** Ausschließlich statische Analyse und Dokumentation. Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Ergänzung – BLE und tatsächliche Workerstartbedingungen (2026-12-21)

- [x] ATS statische BLE-Wrapper `BLESerial` und `BLEHid` sowie `remoteBLEState` als globale Objekte erfasst.
- [x] BLE-Startbedingungen anhand `bleInit()` unterschieden: OFF ohne Aktivierung, ADHOC startet UART-Peripheral, HID startet HID-Central, UNPAIR_ALL initialisiert bei Bedarf zum Löschen der Bonds.
- [x] Mini_OS-WLANpfad nochmals bis `WifiClient::update()` verfolgt: ohne `ensureStarted()` bleibt WLAN aus und der Updatepfad kehrt früh zurück.
- [x] News-/Weather-Workerstart an tatsächliche Bedingungen gebunden dokumentiert: WLAN verbunden, Datendienste erlaubt und passende Feed-/Standortkonfiguration.
- [x] Festgehalten: `WifiClient::suspend()` beendet bereits gestartete News-/Weather-Worker weiterhin nicht.
- [ ] BLE-Bibliotheks-/Controller-Nebenwirkungen der exakten Version prüfen.
- [ ] Interne Tasklisten und tatsächliche Stack-/Heap-Werte später auf Hardware erfassen; statische Analyse allein beweist keine Laufzeit-Taskzahl.

**Dokumentationsverweis:** `docs/WORKER_LIFECYCLE_COMPARISON.md`, Abschnitt „Ergänzung – BLE-Objekte und tatsächlicher Workerstart nach Boot“.

**Status:** Nur Analyse und Markdown-Dokumentation. Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Phase 1 – externe Abhängigkeiten und globale Konstruktor-Kette (2026-12-21)

- [x] Mini_OS `sketch.yaml` geprüft: Arduino-ESP32 ist für OSPI und QSPI auf 3.3.12 festgelegt; eine `libraries:`-Liste fehlt.
- [x] Manuelles Compile-Workflow-Manifest geprüft: SI4735 und LovyanGFX werden von unversionierten Git-URLs installiert; ArduinoJson wird ohne Versionsangabe installiert.
- [x] Workflow-Staging geprüft: LovyanGFX-/ArduinoJson-Quellen und SI4735.cpp werden zur Laufzeit nach `src/vendor` kopiert; SI4735.cpp erhält zusätzlich einen lokalen `sed`-Patch zur Initialisierung der MJD-Datumsvariablen.
- [x] ATS Mini Dev Manifest als Vergleich gelesen: dort sind SI4735 2.1.8, LovyanGFX 1.2.32, Async TCP 3.5.0, ESP Async WebServer 3.12.1, NTPClient 3.2.1 und ArduinoJson 7.4.2 explizit deklariert.
- [x] Globale Mini_OS-Konstruktor-Kette bestätigt: `RadioCore radio` → `TunerDriver tuner_` → `TunerSI4735 radio_` → externer `SI4735`-Basiskonstruktor vor `setup()`.
- [x] Exakte SI4735-Basiskonstruktorwirkung ausdrücklich als ungeprüft markiert, da der Workflow keine unveränderliche Revision installiert.
- [x] Neue Datei `docs/DEPENDENCY_AUDIT.md` erstellt und auf dem Branch erneut abgerufen/verifiziert.
- [ ] Exakte SI4735-/LovyanGFX-Revisionen bestimmen und anschließend deren Konstruktoren prüfen.
- [ ] Abhängigkeitspinning nur als separaten, freizugebenden Änderungsschritt planen; keine Buildkonfiguration während Phase 1 verändern.
- [ ] Arduino-ESP32-3.3.12-Corepfade (WiFi, WebServer, Preferences, LittleFS, HTTPClient, Timer/Event-Infrastruktur) weiter auf interne Tasks/Callbacks/Ressourcen prüfen.

**Dokumentationsverweis:** `docs/DEPENDENCY_AUDIT.md` enthält Quellpfade, Blob-SHAs, Befunde und offene Punkte.

**Status:** Ausschließlich statische Analyse und Dokumentation. Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Phase 1 – Arduino-Core Netzwerk-Event-Worker (2026-12-21)

- [x] Arduino-ESP32 3.3.12 `NetworkEvents`-Implementierung untersucht.
- [x] Verifiziert: erste WLAN-Aktivierung initialisiert über `Network.begin()` eine Event Group, Queue (32 Zeiger), Mutex und einen Event-Dispatch-Task.
- [x] Default-Stack des Arduino-Event-Dispatch-Tasks mit 4096 Byte aus dem Core-Quelltext dokumentiert (mögliche Build-Overrides noch offen).
- [x] Verifiziert: Events werden einzeln dynamisch allokiert und nach Dispatch wieder freigegeben.
- [x] Verifiziert: `WiFi.mode(WIFI_OFF)` beendet den WiFi-Treiber, aber der untersuchte Pfad beendet nicht den globalen Arduino-Event-Dispatch-Task; dieser kann nach erstem WLAN-Start resident bleiben.
- [x] Befund als persistente Framework-Ressource und nicht automatisch als Leak eingeordnet.
- [ ] ESP-IDF-Default-Eventloop-Task und WiFi-Treiber-Tasks untersuchen.
- [ ] Task-/Stackmessung vor WLAN, nach Aktivierung und nach Suspend/Resume in der späteren Instrumentierungsphase ergänzen.

**Dokumentationsverweis:** `docs/DEPENDENCY_AUDIT.md` und `docs/WORKER_LIFECYCLE_COMPARISON.md`.

**Status:** Ausschließlich statische Quellcodeanalyse und Dokumentation. Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Phase 1 – WebServer-/HTTPClient-Ausführungskontext (2026-12-21)

- [x] Arduino-ESP32 3.3.12 `WebServer`-/`NetworkServer`-Implementierung geprüft.
- [x] Mini_OS-Webserver verarbeitet Anfragen synchron über `WifiClient::update()` und `server_.handleClient()`; kein eigener Anwendungstask in den geprüften Implementierungen.
- [x] `HTTPClient`-Requestpfad als synchron klassifiziert; News-/Weather-Anfragen laufen im Kontext ihrer jeweiligen Mini_OS-Serviceworker.
- [ ] Socket-/lwIP-/WiFi-Treiberinterne Tasks und deren Shutdown weiter prüfen.

**Dokumentationsverweis:** `docs/DEPENDENCY_AUDIT.md` und `docs/WORKER_LIFECYCLE_COMPARISON.md`.

**Status:** Statische Analyse und Dokumentation; keine Firmwareänderung, kein Build, keine Actions, kein Flash.

## Phase 1 – ESP-IDF Event Loop, lwIP und Wi-Fi Driver Lifecycle (2026-12-21)

- [x] Arduino-ESP32 3.3.12 Paketmanifest geprüft: gebündeltes ESP-IDF-Artefakt idf-release_v5.5-b774170f-v3; Upstream-Quellen gegen ESP-IDF-Tag v5.5 abgeglichen.
- [x] Zweiten Event-Worker identifiziert: esp_event_loop_create_default() wird von Arduino NetworkEvents::initNetworkEvents() aufgerufen und erstellt den separaten ESP-IDF-Task sys_evt.
- [x] Stackgrößen-Notiz präzisiert: 2304 Byte ist der Kconfig-Basiswert; ESP_TASKD_EVENT_STACK addiert Newlib- und optionalen lwIP-Core-Locking-Overhead. Effektive Mini_OS-Größe bleibt ohne tatsächliches ESP32-S3-sdkconfig offen.
- [x] Arduino arduino_events-Worker (4096 Byte Default) und ESP-IDF sys_evt-Worker als zwei getrennte Tasks dokumentiert.
- [x] lwIP TCP/IP core task als weitere persistente Framework-Ressource dokumentiert: esp_netif_init() initialisiert den TCP/IP-Stack; ESP-IDF v5.5 kennzeichnet esp_netif_deinit() als noch nicht unterstützt.
- [x] Wi-Fi driver task korrekt als temporär klassifiziert: esp_wifi_init() erstellt ihn; Arduino OFF ruft esp_wifi_stop() und esp_wifi_deinit() auf; die IDF-API beschreibt Deinit als Stop des Wi-Fi-Tasks und Freigabe der Init-Ressourcen.
- [x] Arduino OFF-Pfad zerstört die Default STA/AP-Netif-Instanzen und meldet Wi-Fi-Event-Handler ab; er löscht aber weder den ESP-IDF Default-Eventloop noch den Arduino Network-Event-Worker oder den lwIP TCP/IP task.
- [x] ARDUINO_NETWORK_EVENT_TASK_STACK_SIZE im Mini_OS-Repository gesucht; kein Projekt-Override gefunden.
- [ ] Effektive ESP32-S3 sdkconfig-Werte für OSPI und QSPI aus dem installierten Arduino-ESP32 3.3.12 Paket ermitteln (Event-Loop-Stack, lwIP-Core-Locking, TCP/IP-Stack, Wi-Fi-Task und Buffer).
- [ ] Die drei persistenten Netzwerk-Framework-Tasks in die spätere Task-/Stack-HWM-Instrumentierung aufnehmen.
- [ ] Hardwaremessung vor WLAN, während WLAN aktiv und nach erfolgreichem OFF/Deinit durchführen.
- [ ] Phase-1-Inventur der übrigen Framework-/Treiber-Tasks und Callback-Lebensdauern fortsetzen.

**Dokumentationsverweis:** docs/DEPENDENCY_AUDIT.md, Abschnitt „ESP-IDF 5.5 – Default Event Loop, lwIP and Wi-Fi driver lifecycle“, sowie docs/WORKER_LIFECYCLE_COMPARISON.md, gleichnamiger Fortsetzungsabschnitt.

**Status:** Ausschließlich statische Quellcodeanalyse und Markdown-Dokumentation. Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Phase 1 – Korrektur der konkreten ESP32-S3 Netzwerk-Stackwerte (2026-12-21)

- [x] Generic ESP-IDF defaults mit Arduino-ESP32 Builder-Defconfigs verglichen; generischer Event-Loop-Wert 2304 und lwIP-Wert 3072 gelten nicht als passende Projektwerte.
- [x] Zeitlich zum Paket `idf-release_v5.5-b774170f-v3` passende Espressif Builder-Config geprüft: Commit `d523be75f992c131930adeac7580e8d2bab9a825` vom 15.09.2026; Paketasset am 16.09.2026 veröffentlicht.
- [x] Gemeinsame Defconfig setzt Event-Loop-Basisstack 2048 Byte und lwIP TCP/IP-Basisstack 4096 Byte; lwIP CPU-Affinität CPU0.
- [x] ESP32-S3 Defconfig aktiviert SPIRAM-Präferenz für Wi-Fi/lwIP; Wi-Fi Pufferkonfiguration RX=8, TX=8, Cache TX=16.
- [x] IDF Stack-Extra-Bytes und Core-Locking-Default berücksichtigt: erwartete Task-Stacks 2560 Byte (`sys_evt`) und 4608 Byte (lwIP), noch unter Vorbehalt der Paket-internen sdkconfig-Verifikation.
- [ ] Exakte generierte sdkconfig aus dem `b774170f-v3` Paketarchiv extrahieren und OSPI/QSPI-Profilwerte endgültig vergleichen.
- [ ] Hardwaremessung der Stack-High-Water-Marks und PSRAM-/internen Heap-Zuordnung bleibt spätere Instrumentierungsarbeit.

**Dokumentationsverweis:** `docs/DEPENDENCY_AUDIT.md`, Abschnitt „Correction – ESP32-S3 package builder defconfig values“; `docs/WORKER_LIFECYCLE_COMPARISON.md`, Abschnitt „Korrektur – konkrete Arduino ESP32-S3 Builder-Stackwerte“.

**Status:** Nur Upstream-Defconfig- und Quellcodeanalyse plus Markdown-Dokumentation. Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Phase 1 – Weitere ESP-IDF-/FreeRTOS-Systemtasks (2026-12-21)

- [x] Zwei permanente IPC-Tasks identifiziert: statischer ESP-IDF-Konstruktor erzeugt auf ESP32-S3 `ipc0` und `ipc1`, je 2048 Byte Stack.
- [x] Zwei FreeRTOS-SMP-Idle-Tasks identifiziert, je 1024 Byte Stack.
- [x] Xtensa-Porttyp `StackType_t=uint8_t` verifiziert; Stacktiefen sind auf diesem Port Bytewerte.
- [x] FreeRTOS Timer Service Task untersucht: Default `CONFIG_FREERTOS_USE_TIMERS=y`, ESP32-S3 Stackkonfiguration 3120 Byte; Erstellung nur, wenn Timerimplementierung gelinkt wird.
- [x] ESP Timer Task untersucht: Builder-Basisstack 8192 Byte, erwartete 8704 Byte inklusive 512 Byte Extraanteil; Systeminitialisierung wird bei Referenz auf ESP Timer APIs automatisch eingebunden.
- [ ] Über Linkmap oder Laufzeit-Taskliste bestätigen, ob `Tmr Svc` tatsächlich vorhanden ist.
- [ ] Mini_OS-/Vendor-/Core-Abhängigkeiten auf ESP Timer API-Referenzen prüfen, um `esp_timer` als aktiv oder nicht aktiv einzuordnen.
- [ ] Diese Systemtasks in spätere Taskanzahl- und Stack-HWM-Baseline aufnehmen; bedingte Tasks erst nach Verifikation als aktiv zählen.

**Dokumentationsverweis:** `docs/DEPENDENCY_AUDIT.md`, Abschnitt „Additional ESP-IDF / FreeRTOS system workers“; `docs/WORKER_LIFECYCLE_COMPARISON.md`, Abschnitt „Weitere permanente und bedingte System-Worker – Phase 1“.

**Status:** Ausschließlich statische Upstream-Quellcode- und Defconfig-Analyse sowie Markdown-Dokumentation. Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Verbindliches Architekturprinzip – beste Lösung aus beiden Firmwareprojekten (Nutzerentscheidung 2026-12-21)

**Zielbild:** Mini_OS soll eine bewusst ausgewählte Kombination der jeweils besseren Lösungen aus Mini_OS und ATS Mini Dev werden. Es gibt keine pauschale Vorrangregel, nach der ATS Mini Dev jede Mini_OS-Implementierung ersetzt.

### Entscheidungsregeln für jeden Vergleich

- [x] Nutzerentscheidung dokumentiert: Gute oder sogar bessere Mini_OS-Lösungen bleiben erhalten; sie werden nicht nur zur Vereinheitlichung verändert.
- [x] ATS-Mini-Dev-Implementierungen dienen als Referenz und Migrationsquelle, nicht als automatischer Ersatz für jede Mini_OS-Lösung.
- [ ] Für jedes relevante Modul/Subsystem beide Implementierungen anhand derselben Kriterien vergleichen: Speicherbedarf, Heap-/PSRAM-Verhalten, Fragmentierung, Stackbedarf, Task-/Worker-Lifecycle, Synchronisation, Ressourcenbesitz und Freigabe, Fehler-/Timeout-Verhalten sowie Hardware-/API-Integration.
- [ ] Entscheidung pro Bereich dokumentieren: **Mini_OS beibehalten**, **ATS Mini Dev übernehmen**, **gezielt kombinieren/anpassen** oder **noch offen**.
- [ ] Vorteile und mögliche Regressionen einer Übernahme vor jeder späteren Codeänderung benennen.
- [ ] Nur nachweisbare Verbesserungen übernehmen; keine Änderungen allein aus optischen Gründen, wegen Namensgleichheit oder um Quellcode künstlich anzugleichen.
- [ ] Bei Gleichstand oder unzureichender Evidenz die bestehende Mini_OS-Lösung zunächst unangetastet lassen und die Frage als offen markieren.
- [ ] Nach einer Integration die resultierende gemeinsame Lösung erneut im Mini_OS-Kontext prüfen; die Bewertung umfasst auch Hardware, Audio, UI, Treiber und Build-Konfiguration.

### Schutz vor Verschlimmbesserungen

- Bestehende Mini_OS-Vorteile sind ausdrücklich zu bewahren.
- Ein in ATS Mini Dev besser gelöster Teil darf übernommen werden, ohne angrenzende, bereits bessere Mini_OS-Teile unnötig umzubauen.
- Eine Kombination darf nicht zu doppelten Implementierungen, parallelen Workern oder konkurrierenden Ressourcenbesitzern führen.
- Speicher- und Stabilitätsvorteile müssen anhand von Quellcode, Konfiguration und späteren Messungen belegt werden; Vermutungen werden als solche gekennzeichnet.
- Decoder-Migrationsregeln bleiben davon unberührt: gemeinsame Decoder sind spätere Migrationskandidaten gemäß Decoder-Matrix; notwendige Mini_OS-Integrationsanpassungen werden separat bewertet und dokumentiert.

**Leitsatz:** Nicht Mini_OS an ATS Mini Dev angleichen, sondern aus beiden Projekten die technisch beste, ressourcenschonendste und stabilste Gesamtlösung formen.

**Arbeitsstatus:** Architekturregel festgehalten. Phase 1 läuft weiter; keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Phase 1 – Anwendungseinheiten: Timer- und Task-Inventur (2026-12-21)

- [x] Rekursiven Git-Tree des Branches `dev/first-build-preparation` als Grundlage der Quellinventur abgerufen.
- [x] Mini_OS-Anwendungstranslationseinheiten (`.ino`, `.cpp`, `.c`) auf direkte FreeRTOS-Softwaretimer-, ESP-Timer-Callback-, Arduino-Ticker-, Arduino-Hardwaretimer- und ESP-IDF-GPTimer-APIs geprüft.
- [x] Keine direkte Verwendung dieser Timer-Erzeugungs-/Callback-APIs in den geprüften Anwendungseinheiten gefunden.
- [x] `esp_timer_get_time()` als einzige direkte ESP-Timer-API-Nutzung identifiziert und korrekt als Zeitbasis-/Zählerabfrage, nicht als Beleg für den separaten ESP-Timer-Callback-Worker, eingeordnet.
- [x] Zwei GPIO-Interruptregistrierungen für den Encoder in `EncoderInput.cpp` dokumentiert.
- [x] Anwendungseigene Taskstarts auf fünf Pfade eingegrenzt: AudioCapture (4096 B), FTX Decoder (8192 B), Weather (12288 B), News (8192 B) und kurzlebiger StationLogo-Lookup (8192 B).
- [x] FTX-Monitor-Speicherpfad geprüft; optionaler `WATERFALL_USE_PHASE`-Pfad enthält eine noch zu bestätigende Freigabelücke für `ifft_work`.
- [x] Sketch-Profil und Workflow-Compilerflags geprüft: kein `WATERFALL_USE_PHASE`-Define gefunden; im Repository-Standardprofil voraussichtlich inaktiv.
- [ ] Exakte Linkmap/Runtime-Taskliste ergänzen, insbesondere für bedingte `Tmr Svc`- und `esp_timer`-Tasks.
- [ ] ATS-Mini-Dev-Aufruf `initVfo()` bis zur tatsächlichen Definition/Implementierung und ihren Abhängigkeiten zurückverfolgen; die Definition wurde in den bisher geprüften naheliegenden ATS-Dateien nicht gefunden.
- [ ] Arduino-/ESP-IDF-/Bibliotheks-interne Worker und indirekte Timerpfade anhand exakter Paketquellen/Linkmap weiter abgrenzen.

**Status:** Anwendungscode statisch geprüft und dokumentiert. Die Phase-1-Gesamtinventur ist noch nicht abgeschlossen, solange bedingte Frameworktasks, Bibliotheks-Worker, effektive Compile-Konfiguration und Laufzeit-Taskliste offen sind. Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Phase 1 – ESP-IDF 5.5.5 Quellen am exakten Arduino-3.3.12-Paketcommit

- [x] Paketversion aufgelöst: Arduino-ESP32 3.3.12 verwendet ESP-IDF Commit `b774170ff46c393eeb5e495ea37936038d3f4f4f`, Version v5.5.5.
- [x] ESP-Timer-Initialisierung, SYSTIMER-Alias von `esp_timer_get_time()`, Stack-Extra-Makros und FreeRTOS-Timer-Kconfig am exakten Commit geprüft.
- [ ] Ob `esp_timer_init_os` im konkreten Mini_OS-Firmwareimage gelinkt und ausgeführt wird, weiterhin durch Linkmap/Taskliste bestätigen.
- [ ] Exakte generierte SDK-Konfiguration für OSPI und QSPI weiterhin ermitteln; die Builder-Defconfigs sind keine Ersatzquelle für die erzeugte Paket-`sdkconfig`.



## Phase 1 – Ressourcenbesitz und MemoryManager-Erfassungsgrenzen

- [x] MemoryManager auf 64 Allocation-Tracking-Slots und 12 Modul-Slots geprüft.
- [x] Systemmessung für freien/größten SRAM-/PSRAM-Block und Fragmentierungsindikatoren bestätigt.
- [x] Grenze dokumentiert: direkte Heap-Caps-, String-, HTTP-/JSON- und FreeRTOS-Queue-/Semaphore-Allokationen werden nicht automatisch vom MemoryManager-Modultracking erfasst.
- [x] FTX Queue-Tiefe 160, zwei Mutexobjekte und deren fehlender regulärer Destroy-Pfad in `exit()` dokumentiert.
- [x] StationLogo RAM-Cache (max. 220000 Byte, PSRAM-first, interner Fallback) und persistenten Mutex dokumentiert.
- [x] `WATERFALL_USE_PHASE` in Sketch-Profil und Workflow-Compilerflags geprüft; kein explizites Define gefunden, Pfad im aktuellen Repository-Buildprofil voraussichtlich inaktiv.
- [ ] Spätere Phase-3-FTX-Änderung muss Worker-Stop/Completion vor Queue-/Mutexfreigabe garantieren.
- [ ] Phase-5-Instrumentierung muss nicht vom MemoryManager erfasste Framework-/Parser-/Queue-Allokationen und HWM je Task separat erfassen.


## Phase 1 – ATS VFO-Initialisierung: Aufruf und Deklaration gefunden

- [x] ATS-Aufruf in `ats-mini/ats-mini.ino` bestätigt: nach `patchesInit()`, vor den nachfolgenden Startkonfigurationen.
- [x] Deklaration in `ats-mini/Menu.h` bestätigt; zugehörige VFO-Zustandsvariablen sind dort extern deklariert.
- [ ] Tatsächliche Funktionsdefinition und Implementierungsdatei weiter lokalisieren; in den bisher untersuchten Kandidaten nicht gefunden.
- [ ] Keine Übernahme oder Nachbildung vornehmen, bevor die konkrete Funktion und ihre Seiteneffekte belegt sind.



## Phase 1 – FTX-DSP-Unterbibliothek

- [x] Eingebettete FT8/FT4-DSP-C-Dateien zusätzlich auf Task-/Timer-/Interrupt-APIs geprüft; keine zusätzlichen Worker- oder Timerstarts gefunden.
- [x] Speicherbedarf und Pufferlebensdauer bleiben im FTX-Service-/Monitor-Lifecycle-Audit.


## Ergänzung: vollständige rekursive Quellinventur (2026-12-21)

- [x] Branch-Head `eedfbe1291b8a90da96c07947f7c6ebca788c849` vor der Inventur verifiziert.
- [x] Rekursiver Git-Tree vollständig abgerufen (`truncated=false`).
- [x] 115 Firmware-Quell-/Headerdateien mit ihren Blob-SHAs in `docs/SOURCE_TREE_INVENTORY.md` dokumentiert.
- [x] Kein zusätzliches Firmware-Quellmodul außerhalb der erfassten Struktur im geprüften Commit gefunden.
- [ ] Quellbaum-Vollständigkeit nicht mit Compile-/Link-/Runtime-Vollständigkeit verwechseln; bedingte Pfade und externe Abhängigkeiten separat abschließen.

**Dokumentationsänderung:** `docs/SOURCE_TREE_INVENTORY.md` neu erstellt; `docs/PHASE1_HANDOVER.md` und dieses Dokument aktualisiert. Nur Markdown-Dateien geändert; kein Build, keine Actions, kein Flash.


## Phase 1 – Buildprofil-Abgleich und VFO-Referenzsuche (2026-12-21)

- [x] Frühere Manifest-/Workflow-Abweichung erkannt und korrigiert: Nutzer bestätigt `FlashSize=8M` ausdrücklich als Buildvorgabe; Workflow-FQBN und `flash_args`-Prüfung sind auf 8 MB synchronisiert.
- [x] README auf die bestätigte 8-MB-Buildvorgabe aktualisiert.
- [x] FlashSize-Buildoption von tatsächlicher App-Slot-Größe und Partitionstabelle unterschieden.
- [x] Partitionierungs-/DualBoot-Prüfung ausdrücklich aus dem Arbeitsumfang entfernt; bestehendes Layout bleibt unangetastet.
- [x] ATS Mini Dev-Branch `development` rekursiv gelesen (`truncated=false)); Aufruf und Deklaration von `initVfo()` bestätigt.
- [x] ATS-Implementierung von `initVfo()` lokalisiert und sichtbare Anwendungscode-Seiteneffekte dokumentiert; SI4735-interne Effekte bleiben separat offen.
- [ ] Exakte SI4735-/LovyanGFX-Revisionen für reproduzierbare Konstruktoranalyse festlegen; aktueller Mini_OS-Workflow verwendet unpinned Git-Installationen.
- [ ] Effektive sdkconfig-/Linkmap- und Laufzeit-Taskdaten bleiben ohne autorisierten Build bzw. Hardwaremessung offen.

**Status:** Dokumentations- und Quellcodeprüfung; keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.


## Phase 1 – ATS VFO-Initialisierung abgeschlossen (2026-12-21)

- [x] `initVfo()`-Definition in `ats-mini/Menu_german.cpp.src` gefunden und den Build-Kopierschritt nach `Menu.cpp` verifiziert.
- [x] Persistenz-/Restore-Reihenfolge und beide Validierungs-/Fallbackpfade nachvollzogen.
- [x] Indirekte Anwendungscode-Aufrufe bis `selectBand()`, `loadDSPPatch()`, `useBand()) und `prefsRequestSave()` geprüft.
- [x] Keine eigenen Task-/Timer-/Interruptstarts in diesen geprüften Anwendungscodepfaden gefunden.
- [ ] SI4735-interne Seiteneffekte separat prüfen, sobald die exakte verwendete Bibliotheksrevision festgelegt ist.



## Korrektur des Such-Zwischenstands – initVfo() gefunden (2026-12-21)

Die früheren Notizen „nur Aufruf bekannt“ bzw. „Definition nicht gefunden“ waren Zwischenstände der ersten Dateisuche. Der Funktionskörper ist inzwischen in `ats-mini/Menu_german.cpp.src` lokalisiert. Der ATS-Build-Workflow kopiert diese Datei vor dem Compile nach `Menu.cpp`. Die alten Suchnotizen sind deshalb als historischer, überholter Zwischenstand zu lesen; die aktuelle Analyse samt Seiteneffekten steht im Abschnitt „ATS Mini Dev – VFO-Initialisierung vollständig lokalisiert“ bzw. im jeweiligen VFO-Abschnitt.


## Phase 1 – Boot-Initialisierung beider Projekte weiter abgeglichen (2026-12-21)

- [x] ATS-Bootreihenfolge bis zu Storage, Logo-Migration, PSRAM-Memory-Array, Patch-/Logo-Mutex, VFO-Restore, Encoder-Interrupts, Wi-Fi und BLE verfolgt.
- [x] ATS-Logo-Lookup als späteren kurzlebigen Task (8192 Byte) eingeordnet; `dabLogoBegin()` selbst legt nur den Mutex an.
- [x] ATS `netInit()`/AsyncWebServer und BLE-Stop-Verhalten dokumentiert; exakte Framework-/BLE-Taskwirkungen bleiben offene Bibliotheksprüfungen.
- [x] Mini_OS-Startreihenfolge bestätigt: Storage/Settings/Diagnostics, Display, Radio und Services; `WifiClient::begin()` lädt Einstellungen und registriert Events, lässt WLAN aber mit `started_ = false` aus.
- [ ] Restliche globale Konstruktoren, indirekte Frameworktasks und Callback-Lebensdauern weiter inventarisieren.



## Flash-/DualBoot-Arbeitsgrenze

`FlashSize=8M` bleibt als bestätigte Buildvorgabe bestehen. Die bestehende Partitionierung und DualBoot-Konfiguration gelten laut Nutzer als korrekt und werden nicht verändert oder weiter untersucht.



## Verbindliche Nutzeranweisung – Partitionen bleiben unangetastet (2026-12-21)

**Diese Anweisung hat Vorrang vor früheren Audit-Notizen zu Partitionen:** Das bestehende DualBoot-/Partitionslayout ist korrekt und soll nicht verändert werden. Keine Änderungen oder Umbauten an Partitionstabellen, Slotgrößen, Flash-Offsets, Bootloader, Recovery oder DualBoot-Manager. Frühere Hinweise auf abweichende Partitionsdateien waren reine Beobachtungen und sind keine offenen Aufgaben; sie werden nicht weiterverfolgt. `FlashSize=8M` bleibt als vorhandene Buildvorgabe unverändert. Der Arbeitsumfang ist ausschließlich Memorymanagement: RAM, PSRAM, Heap, Stack, Fragmentierung, Task-Stacks, Buffer-Lebenszyklen und Freigabe von Ressourcen.


## Phase 1 – Memorymanagement-Quellprüfung abgeschlossen (2026-12-21)

- [x] MemoryManager-Tracking und Messgrenzen untersucht.
- [x] AudioCapture-/FTX-/Weather-/News-/StationLogo-/CW-/FM-FFT-Lifecycle untersucht.
- [x] Weather-Response-/ArduinoJson-Lebensdauer als höchsten Heap-Peak-Verdacht dokumentiert.
- [x] FTX-DSP-PSRAM-Allokationen und Queue-/Worker-Persistenz dokumentiert.
- [x] AudioCapture-Task-Persistenz und unvollständige Task-Stack-Watermarks dokumentiert.
- [x] Detaillierten Audit in `docs/MEMORY_MANAGEMENT_AUDIT.md` abgelegt.
- [x] Partitionierung/DualBoot ausdrücklich aus dem Arbeitsumfang entfernt; keine Änderungen daran.
- [x] MEM-01 Weather-Speicherlebensdauer isoliert verbessert: Request-/JSON-Objekte in getrennte Scopes verschoben, Antwort-Strings nach Deserialisierung freigegeben und Stage-Heap-Diagnostik ergänzt (Commit e48e1e0df71467b69ed19ae266053f7cfe41922c).
- [ ] MEM-01 Runtime-/Funktionsprüfung durch Nutzer-Build und Gerätelog; hier wurde kein Build/Actions-Run gestartet.
- [x] Nutzerentscheidung festgehalten: MEM-02/03/04 und AudioCapture-/FTX-Worker sind kein aktueller Optimierungsauftrag; keine weiteren Lifecycle- oder Decoder-Speicheränderungen.
- [ ] Späterer ATS-Quellvergleich für Decoder/AudioCapture nur als Integrationsprüfung dokumentieren; keine Änderungen allein wegen Abweichungen ohne gesonderte Freigabe.



## Memorymanagement – MEM-01 Umsetzung (2026-12-21)

- [x] Aktuellen vollständigen WeatherService.cpp-Inhalt und Blob-SHA vor Änderung gelesen.
- [x] Nur fetchWeather() geändert; HTTP-/JSON-Verarbeitung in getrennte Phasenscopes gelegt.
- [x] Nach jeder Deserialisierung den vollständigen Response-String freigegeben, bevor die nächste Netzwerkanfrage startet.
- [x] Forecast-Filterdokument nach Deserialisierung beendet und den ungekürzten Forecast-Response vor der Tagesaggregation freigegeben.
- [x] Bestehende Antwortgrößenbegrenzung (65.536 Byte), Forecast-Filter und Snapshot-Ausgabe beibehalten.
- [x] Heap-Diagnostik für freie Heapgröße, größten zusammenhängenden Block und Minimum-Free je Phase ergänzt.
- [x] Quelländerung in firmware/ats-mini-os/src/weather/WeatherService.cpp committed.
- [ ] Nutzerseitiger Compile-/Gerätetest und Vergleich der [WEATHER][MEM]-Werte ausstehend.
- [ ] Nächster Schritt: ATS Mini Dev Vergleich für MEM-02/03/04 vor jeglicher weiterer FTX-/AudioCapture-Änderung.

**Sicherheitsstatus:** Keine Partition-/DualBoot-/FlashSize-Datei geändert. Kein Build, keine GitHub Actions, kein Flash.


## ATS-Preset-Preview und VFO/BFO-Restore – Implementierungsschritt (2026-12-21)

Ausgangsstand vor diesem Schritt: Mini_OS-Branch-HEAD `e6e1dd0dc361be8d24d023456ffefb9711e0e9e5`; ATS-Referenzbranch `development` bei `f018c5181657a5199d897a88bc505a9ba48509d3` (nur gelesen).

- [x] ATS-Referenzverhalten geprüft: 2-Sekunden-Preview nach Encoder-Ruhe, Preset-Frequenz/Modulation/Filter setzen, Klick übernimmt, Long-Press bricht ab.
- [x] Mini_OS-Originalzustand für Band, Modulation, Frequenz, BFO, Bandbreite und Step vor der Vorschau erfassen.
- [x] Bei Presetwechsel vor einer neuen Vorschau den ursprünglichen Radiozustand wiederherstellen.
- [x] Engstes passendes Mini_OS-Band wie im ATS-Prinzip wählen; bei Frequenzen ohne passendes Teilband auf ALL zurückfallen.
- [x] BFO für die FT8-/FT4-Presetvorschau auf 0 Hz setzen und beim Abbruch den vorherigen Wert wiederherstellen.
- [x] Klick übernimmt die ausgewählte Vorschau; Long-Press stellt den ursprünglichen VFO-/BFO-Zustand wieder her.
- [x] Vorschauzustand und Statusanzeige in FTX-Presetseite ergänzt.
- [ ] Nutzerseitiger Build und Hardwaretest von Preview, schnellem Drehen, Klick-Übernahme und Long-Press-Restore.

**Implementierungsgrenze:** Nur RadioCore-/BandManager-APIs und FTX-Menü-State verwendet. Keine Änderungen an Decoderkern, DSP, Waterfall-Renderpfad, Netzwerkstart/-stop oder Audioverstärker. Kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest durch den Assistenten.


**Code-Commit:** `c3ebdd40dc4c5abcaefb77ce9018d484a9721847` (FTX-Preset-Preview/VFO-Restore). Quellcode ist implementiert, aber nicht gebaut oder auf Hardware getestet.

## Phase 1 – FTX Session Start/Stop und Audio-Restore (2026-12-21)

- [x] Aktuellen Stand auf dev/first-build-preparation geprüft; ATS-Referenzkopie von AmberwaveFtxUi.cpp und aktuelle Mini_OS-Servicepfade gelesen.
- [x] FTX-Service: Teilinitialisierungen nach fehlgeschlagenem Engine-/Offline-Sync-Start und fehlgeschlagener Audio-Subscriber-Registrierung werden jetzt intern zurückgerollt. Worker-Completion wird vor Queue-/Mutex-/Semaphore-Freigabe abgewartet.
- [x] Audio-Hardware: GPIO 3 (Mute, aktiv HIGH) und GPIO 10 (Amplifier Enable, aktiv HIGH) über TunerAudioOutputState in TunerDriver und RadioCore kapseln; Umschalten erfolgt mit zuerst gesetztem Mute zur Vermeidung von Schaltgeräuschen.
- [x] FTX-Sessionstart und -stopp zentralisieren; vorherigen Audiozustand erfassen, während der Sitzung Amplifier aktiv halten und vorherige Hörbarkeit respektieren, danach exakt wiederherstellen.
- [x] FTX-Startfehler dürfen weder als erfolgreicher Presetstart behandelt werden noch die Presetvorschau committen.
- [x] WLAN-Modus bleibt in WifiClient::mode_ erhalten; Suspend/Resume nutzt suspend()/ensureStarted() ohne Zugangsdaten oder Preferences zu verändern.
- [x] ClockService-Verhalten bestätigt: SNTP wird bei WLAN-Ausfall beendet und nach Verbindung erneut gestartet; die gültige Systemzeit bleibt zwischenzeitlich erhalten.
- [ ] Nutzer-Build und Hardwareprüfung aller Audio-/WLAN-/UTC-Rückkehrpfade.
- [x] News-/Weather-Worker-Lifecycle bei WLAN-Suspend kooperativ umgesetzt; Runtime-/Hardwareprüfung bleibt offen.
- [ ] Audiozustand während Preset-Preview als eigener Bedienpfad noch ergänzen/verifizieren.

**Nicht durchgeführt:** Kein Build, keine Actions, kein Flash, keine Hardwaretests.

## Phase 1 – News-/Weather-Worker beim WLAN-Suspend freigeben (2026-12-21)

- [x] Vollständige aktuelle Implementierungen und Blob-SHAs von WifiClient, NewsService und WeatherService vor Änderungen abgerufen.
- [x] NewsService: kooperatives Stop-Request-/Running-API; Worker beendet sich selbst zwischen Feedabrufen und gibt den 8-KiB-Taskstack frei.
- [x] WeatherService: kooperatives Stop-Request-/Running-API; Worker beendet sich selbst nach dem aktuellen Abruf und gibt den 12-KiB-Taskstack frei.
- [x] WifiClient::suspend() fordert beide Datenworker zum Stop auf.
- [x] Stop auch bei WLAN-Modi ohne Datendienst (OFF, AP_ONLY, SYNC_ONLY) und bei verlorener Stationsverbindung.
- [x] Resume: tatsächlichen Running-Status prüfen und Worker bei erlaubten Datendiensten/WLAN-Verbindung neu starten; keine parallelen Worker bei verzögertem Exit.
- [x] Letzte Daten-Snapshots und News-Cache bleiben bestehen; Wetter-Snapshot wird als stale markiert.
- [ ] Nutzerseitiger Build und Hardwaretest mit Taskliste/Heap-Messung vor Start, nach Start, nach Suspend und nach Resume.
- [ ] Race-/Stress-Test bei wiederholtem WLAN-Suspend während DNS-/HTTPS-Aufrufen; DNS-Shutdown-Latenz verifizieren.

**Nicht durchgeführt:** Kein Build, keine GitHub Actions, kein Flash, keine Hardwaretests.

## Neue verbindliche Priorität – ATS-Menüsystem zuerst (Nutzerentscheidung 2026-12-21)

Die bisherige Reihenfolge der Decoder-Portierung wird durch die neue Nutzerentscheidung ergänzt und für den nächsten Umsetzungsschritt übersteuert: **Zuerst wird das vollständige ATS-Mini-Dev-Menüsystem in Mini_OS angeglichen.** Erst wenn Hauptmenü, Untermenüs, Programmemenü, Kategorien, Reihenfolge, Navigation und Darstellung vollständig abgeglichen sind, werden die weiteren Decoder integriert.

- [x] Nutzerentscheidung festgehalten: erst vollständige Menüparität, dann weitere Programm-/Decoder-Integration.
- [x] Detaillierten Arbeitsplan `docs/ATS_MENU_MIGRATION_PLAN.md` angelegt.
- [x] ATS-Referenz `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, als read-only Quelle festgelegt.
- [x] FT8/FT4 als bereits fertig bestätigt; keine erneute Portierung. Nur Einbindung in die gemeinsame Menüstruktur abgleichen.
- [ ] Vollständige ATS-Menü-Matrix erstellen: Hauptmenü, Radio-Untermenüs, Einstellungen, UI-Layouts, Programme, Decoder-Kategorien, RF-Monitor, Spektrum und alle weiteren Seiten.
- [ ] ATS-Navigation und Command-/Page-Zustände in Mini_OS integrieren, ohne Hardware-/Service-Nebenwirkungen ungeprüft zu übernehmen.
- [ ] ATS-Schriftarten, Farben, Icons, Auswahlrahmen, Zeilenfenster, Vollbild-/Popup-Verhalten und Rücksprunglogik angleichen.
- [ ] Bestehende Mini_OS-Funktionen und bessere Implementierungen erhalten und sinnvoll einsortieren; keine stillschweigende Funktionsentfernung.
- [ ] Nach Menüabschluss Decoder-Reihenfolge fortsetzen: CW → RTTY → NAVTEX → WEFAX.

**Wichtig:** Mini_OS besitzt bereits eine ATS-inspirierte Full-Screen-Menüoptik, aber noch eine eigenständige Menüstruktur und Navigation. Die vollständige Menüparität ist daher eine eigenständige Migrationsphase und nicht bloß ein Farb-/Schrift-Update.

**Arbeitsgrenze:** Nur Dokumentation und statische Quellprüfung bisher. Noch keine Menü-Codeänderung. Keine GitHub Actions, kein Build, kein Flash und keine Hardwaretests durch ChatGPT.



## ATS-Menüüberführung – erste Quellinventur (2026-12-21)

- [x] ATS-Referenzbranch und Mini_OS-Arbeitsbranch vor der Inventur verifiziert.
- [x] Rekursive Repository-Trees beider Projekte vollständig abgerufen.
- [x] Erste Menü-Gegenüberstellung in `docs/ATS_MENU_MATRIX.md` angelegt.
- [x] Unterschied zwischen ATS-Vollbildlisten, kompakten Popup-/Sidebar-Menüs und Spezialseiten dokumentiert.
- [ ] Command-/Handler-/Renderer-Matrix vervollständigen.
- [ ] Menüarchitektur für Mini_OS festlegen.
- [ ] ATS-Menüsystem in kleinen, nachvollziehbaren Code-Schritten integrieren.

**Stand:** Dokumentation und statische Quellprüfung; keine Menü-Codeänderung. Keine GitHub Actions, kein Build, kein Flash.


## ATS-Menüinventur – dritter technischer Abgleich (2026-12-21)

- [x] ATS-Hauptmenüeinträge 0–22 mit konkreten Commands/Aktionen abgeglichen.
- [x] Getrennte Auswahlindizes für Hauptmenü, Programme, Decoder, RF-Monitor, Spektrum und Einstellungen bestätigt.
- [x] ATS-Menü-Startauswahl KEYPAD (Index 1) dokumentiert.
- [x] Programme-/Decoder-/RF-Monitor-Handler und Rücksprungpfade erneut verifiziert.
- [x] Settings-Dispatch einschließlich Indexversatz und direkter Aktionen dokumentiert.
- [x] Nicht fertigen ATS-Spectrum-Zweitpunkt als offenen Funktionsstand vermerkt.
- [x] Mini_OS-Kopplung über globale `menuPage`/`menuSelection` und numerische Sonderzweige als Migrationsrisiko dokumentiert.
- [ ] Mini_OS-Seiten- und Handler-Inventur vollständig abschließen (auch Seiten oberhalb 27).
- [ ] Mini_OS-Zusatzfunktionen ohne Funktionsverlust in ATS-Kategorien einordnen.
- [ ] Menümodell mit getrennten Menüdefinitionen, Commands, Ansichtstypen und Rücksprungzuständen spezifizieren.
- [ ] Erst nach dokumentierter Spezifikation den Menüumbau beginnen.
- [ ] Nach Menüparität normale UI-Layouts übertragen.
- [ ] Danach weitere Programmports CW → RTTY → NAVTEX → WEFAX fortsetzen; FT8/FT4 nicht erneut portieren.

**Aktueller Stand:** Dokumentation und statische Quellprüfung erweitert. Keine Firmwaredatei geändert. Keine GitHub Actions, Builds, Flash- oder Hardwaretests gestartet.


## Konsolidierte Menüinventur und Modell-Spezifikation (2026-12-21)

- [x] Mini_OS-Bestandsseiten 0–45 einschließlich FT8-Session-Unterseiten dokumentiert.
- [x] `MenuSSB::kPage = 12` als symbolische Überschneidung mit BFO-Seite erfasst.
- [x] Mini_OS-Funktionen einer ATS-Zielkategorie zugeordnet, ohne Funktionen zu streichen.
- [x] Nicht vorhandene oder nicht gleichwertige ATS-Funktionen als offene Portierungen festgehalten.
- [x] Neue Architekturdatei `docs/MENU_MODEL_SPEC.md` erstellt.
- [x] Matrix, Migration Plan und Implementierungsreihenfolge aktualisiert.
- [ ] Spezifikation gegen alle verbleibenden ATS-Renderer-/Settings-Details reviewen.
- [x] Symbolische Menü-/Command-IDs finalisieren.
- [ ] Erst danach strukturelle Firmwaremigration starten.

**Grundsatz für die nächste Phase:** Zuerst Datenmodell und symbolische IDs einführen, ohne das aktuelle Verhalten zu verändern. Danach Controller/Router anschließen, anschließend ATS-Menübaum und Reihenfolge umstellen. Bestehende Spezialansichten, Session-Aufräumarbeiten und Mini_OS-Erweiterungen bleiben erhalten.

**Arbeitsgrenze:** Nur statische Quellprüfung und Markdown-Dokumentation. Keine Firmwaredatei geändert. Keine GitHub Actions, Builds, Flash- oder Hardwaretests.


## ATS-Settings- und Rendererabgleich (2026-12-21)

- [x] ATS Settings-Reihenfolge und Dispatch/Sonderaktionen dokumentiert.
- [x] Settings-Indexversatz als historische Implementierungsbesonderheit festgehalten.
- [x] Fullscreen-Liste, Sidebar, Parameter-Popup und Programmrenderer getrennt spezifiziert.
- [x] Mini_OS-Rendererunterschiede und zu erhaltende Spezialrenderer dokumentiert.
- [x] ATS-Iconheader/Maps inventarisiert; tatsächliche Nutzung in weiteren Quelldateien bleibt offen.
- [ ] Restliche ATS-Quelldateien auf Icon-Map-Verwendung prüfen.
- [ ] Mini_OS-Settings-Einträge einzeln auf ATS-Settings-Commands abbilden.
- [ ] Spezifikation final reviewen.
- [ ] Danach strukturelle Firmwaremigration in kleinen Schritten starten.



## Mini_OS-Settings-Mapping (2026-12-21)

- [x] Alle 22 ATS-Settings einzeln auf Mini_OS abgebildet.
- [x] Vorhandene, teilweise vorhandene und fehlende Settings unterschieden.
- [x] Mini_OS-Erweiterungen als zu erhaltende Funktionen dokumentiert.
- [x] EiBi-Fahrplanladen und Boot-Log-Toggle von ATS-EiBi-ON-AIR bzw. Diagnose-Log abgegrenzt.
- [x] Weitere wahrscheinliche ATS-UI-/Rendererdateien und drei Sprachvarianten ohne Iconheader-Referenztreffer geprüft.
- [ ] Restlichen ATS-Quellbaum bei Bedarf gezielt auf Iconheader-Einbindung prüfen.
- [ ] Fehlende Settings nur nach Funktions-/Hardwareprüfung portieren.
- [ ] Spezifikation final reviewen; danach erst Firmwarecode ändern.



### Korrektur: Legacy-FM-Panorama-Seite 29 (2026-12-21)

- [x] Vorhandenen FM-Panorama-Renderer auf Bestandsseite 29 erkannt.
- [x] Fehlenden aktiven Einstieg im aktuellen Hauptmenü davon getrennt dokumentiert.
- [x] Spezifikation und Matrix korrigiert; keine Löschung oder Wiederbelegung der Seite ableiten.
- [ ] Vor späterer Bereinigung alle Referenz-/Aufrufpfade prüfen.


## ATS-Menüsystem – typisierte ID-Grundlage (2026-12-21)

- [x] Arbeitsbranch dev/first-build-preparation und Ausgangs-HEAD 6610ba0d1f4dffacc44a7da9652e937e7460b788 verifiziert.
- [x] Mini_OS- und ATS-Repository-Trees vollständig abgerufen; beide Antworten waren nicht abgeschnitten.
- [x] Vollständige Menü-Spezifikation, Matrix, Migrationsplan und Implementierungsfolge erneut gelesen.
- [x] Mini_OS-menuPage-/menuSelection-Steuerung und DisplayDriver.cpp::drawMenu() erneut geprüft.
- [x] Neue deklarative Datei firmware/ats-mini-os/src/menus/MenuModelIds.h angelegt.
- [x] Stabile, typisierte IDs von Legacy-menuPage und ATS-CMD-Werten getrennt.
- [x] Fehlende ATS-Programme/Unterfunktionen mit vorbereiteten IDs und Port-Pending-Status modelliert.
- [x] Spezifikation, Matrix und Migrationsplan aktualisiert.
- [ ] ATS-Iconheader-Verwendung im restlichen Quellbaum abschließend verifizieren.
- [x] Menüdefinitionstabellen mit exakter Reihenfolge, Elternmenü, ViewKind und Availability erstellen.
- [ ] Vollständige Legacy-Adapter-/Exit-Matrix fertigstellen.
- [ ] Erst danach Runtime-Integration in kleinen Schritten beginnen.

**Technischer Umfang:** Eine neue Header-Datei plus Markdown-Dokumentation. Noch keine bestehende Firmwaredatei angepasst und keine Laufzeitpfade umgestellt. Keine GitHub Actions, Builds, Flash- oder Hardwaretests.
## Settings-Unterkategorien ergänzt (2026-12-21)

- [x] Mini_OS-Erweiterungen in fünf Settings-Unterkategorien aufgeteilt: Speicher, System/Leistung, Verbindung, Radioempfang und Diagnose.
- [x] Die 22 ATS-Settings bleiben als zusammenhängender, unveränderter Block vor den Mini_OS-Erweiterungen.
- [x] Kategorie-Entry-IDs und eigene Open-Commands im MenuModelIds-Header ergänzt.
- [x] Die konkreten Untermenüpositionen und Rücksprungziele in der Definitionstabelle festlegen.


## ATS-Menüsystem – statische Definitionstabellen (2026-12-21)

- [x] `firmware/ats-mini-os/src/menus/MenuModelDefinitions.h` erstellt.
- [x] Elternmenü, stabile Entry-ID, Command-ID, Entry-Kind, Availability, Zielmenü und ViewKind pro Eintrag festgelegt.
- [x] 23 ATS-Haupteinträge und PROGRAMME-/DECODER-/RF-MONITOR-Hierarchie in Originalreihenfolge definiert.
- [x] Spectrum-Referenzliste separat belassen und nicht mit bestehenden Scanner-/Panorama-Funktionen gleichgesetzt.
- [x] Bestehende UKW/FM- und LW/MW/KW-Layoutoptionen in getrennte Tabellen überführt.
- [x] 22 ATS-Settings in Originalreihenfolge plus fünf Mini_OS-Settings-Unterkategorien definiert.
- [x] Rücksprungziele für alle neu definierten Untermenüs festgelegt.
- [x] PortPending-Einträge mit TODO(PORT)-Kommentaren markiert.
- [x] Statische Größenprüfungen für Hauptmenü, Programme, Decoder, RF-Monitor und Settings ergänzt.
- [ ] Legacy-Page-zu-MenuId-/CommandId-Mapping vollständig erstellen.
- [ ] Alle Entry-Handler, Short-Press-/Long-Press-Verhalten und Rückkehr-/Aufräumaktionen erfassen.
- [ ] Decoder-, FT8-, Dateimanager- und Radio-Sessions auf sichere Wiederherstellung prüfen.
- [ ] Erst danach MenuController und Dispatcher in kleinen, getrennten Schritten einbinden.

**Technischer Umfang:** Die beiden neuen Header-Dateien enthalten ausschließlich deklarative Daten/IDs. Keine bestehende Firmwaredatei angepasst, keine Laufzeitpfade umgestellt. Keine GitHub Actions, Builds, Flash- oder Hardwaretests.


## ATS-Menüsystem – Legacy-Adapter-Inventur (2026-12-21)

- [x] `docs/LEGACY_MENU_ADAPTER_MATRIX.md` erstellt.
- [x] Legacy-Seiten 0–45 und altes Hauptmenü gegen die neue ATS-Hierarchie abgebildet.
- [x] Encoder-Rotation sowie Short-Press-/Long-Press-Sonderverhalten dokumentiert.
- [x] Session-/Restore-Grenzen für CW, FT8/FT4, Dateimanager, Scanner und Seek erfasst.
- [x] Page-15-Layout-Differenz und MenuSSB-/BFO-Page-12-Überlappung als offene Risiken markiert.
- [x] FREQUENZ-LINE bleibt PortPending, Keypad ist ein eigener Flow.
- [x] Page-15-Auswahlgrenze an Renderer und vier Layout-IDs angepasst.
- [x] Page-12/MenuSSB-Überlappung im aktuellen Dispatchpfad als verwaisten Legacy-Zweig eingeordnet.
- [ ] MenuSSB-Altcode erst nach vollständiger Referenzprüfung und separater Freigabe bereinigen.
- [ ] Restliche Radio-Commands/Popups/Exitpfade vollständig abgleichen.
- [ ] Vollständige typisierte Legacy-Page-/Selection-Adaptermatrix fertigstellen.
- [ ] Erst danach Laufzeitcontroller/Dispatcher integrieren.

## Page-15-Layout-Auswahl korrigiert (2026-12-21)

- [x] Fünf sichtbare Positionen (Zurück + vier Layouts) gegen Handler geprüft.
- [x] Encoder-Rotationszähler von sechs auf fünf korrigiert.
- [x] Keine Layoutoption entfernt.
- [ ] Nutzerseitiger Build und Hardwaretest; nicht durch Assistenten ausführen.

## Page-12/MenuSSB-Überlappung eingeordnet (2026-12-21)

- [x] Page 12 im aktuellen Renderer und Encoderpfad als BFO-Seite bestätigt.
- [x] Späteren MenuSSB-Dispatchzweig als im normalen Encoderpfad nicht erreichbar identifiziert.
- [x] Bestehende MenuSSB-Dateien nicht gelöscht oder geändert.
- [ ] Vollständige Referenzprüfung vor einer eventuellen Bereinigung.


## ATS-Command-Baseline-Mapping (2026-12-21)

- [x] ATS-`CMD_*`-Baseline für Radio, Settings und Programme dokumentiert.
- [x] Gleichnamige, aber nicht gleichwertige Funktionen (FREQUENZ-LINE/Keypad, EiBi-Laden/EiBi ON AIR, Scanner/Spectrum, FM-Panorama/RF-Monitor) getrennt gehalten.
- [ ] Vollständige Entry-/Selection-/Renderer-/Exit-Zuordnung je Command fertigstellen.


## 14. Auswahlpfade und Navigationsaktionen – Quellprüfung (2026-12-21)

**Geprüfte Quelle:** `firmware/ats-mini-os/ats-mini-os.ino`, Blob-SHA `7b9408c438c73670bf0f1a3288447396326510a6`, Branch `dev/first-build-preparation`. Die folgenden Zuordnungen stammen aus dem aktuellen Encoder-/ShortPress-/LongPress-Dispatch. Sie beschreiben den Mini_OS-Iststand, nicht bereits die endgültige ATS-Implementierung.

### 14.1 Bestätigte Untermenü-Einstiege und Auswahlbereiche

| Legacy-Seite | Auswahl | Aktion / Ziel | Rückweg / Seiteneffekt |
|---|---:|---|---|
| 3 – Radio | 2 | Seite 8 – Band | Zurück zu Hauptmenü-Auswahl 2 |
| 3 – Radio | 3 | Seite 7 – Bandbreite | Zurück zu Hauptmenü-Auswahl 3 |
| 3 – Radio | 4 | Seite 9 – Schrittweite | Zurück zu Hauptmenü-Auswahl 4 |
| 3 – Radio | 5 | Seite 11 – AGC/Soft-Mute/AVC | Zurück zu Hauptmenü-Auswahl 5 |
| 3 – Radio | 6 | Seite 12 – BFO | Zurück zu Hauptmenü-Auswahl 6 |
| 3 – Radio | 7 | Seite 27 – DSP-Patch | Zurück zu Radio-Auswahl 7 |
| 5 – Einstellungen | 1 | Seite 2 – Display | Display-Untermenü; Zurück zu Einstellungen-Auswahl 1 |
| 5 – Einstellungen | 2 | Seite 17 – CPU-Profil | Zurück zu Einstellungen-Auswahl 2 |
| 5 – Einstellungen | 4 | Dateimanager öffnen (Seite 6) | Eigener Dateimanager-Flow |
| 5 – Einstellungen | 6 | Seite 14 – FM-Layouts | Legacy-Rückweg über Einstellungen-Auswahl 5/6-Kontext; beim neuen Modell auf UI LAYOUTS normalisieren |
| 5 – Einstellungen | 7 | Seite 15 – AM/KW/MW/LW-Layouts | Legacy-Rückweg über Einstellungen-Auswahl 6/7-Kontext; beim neuen Modell auf UI LAYOUTS normalisieren |
| 5 – Einstellungen | 8 | EiBi-Fahrplandownload | Downloadaktion; danach Rückkehr zum Radio |
| 5 – Einstellungen | 9 | Seite 4 – WLAN-Modus | Zurück zu Einstellungen-Auswahl 9 |
| 5 – Einstellungen | 10 | Boot-Diagnose-Log umschalten | Direkte Aktion; kein Untermenü |
| 3 – Radio | 6 / BFO | Seite 12, Auswahl 1 | BFO-Einstellung verlassen; BFO-Drehmodus wird separat aktiviert |
| 3 – Radio | 7 / DSP | Seite 27, Auswahl 1–3 | DSP-Profil anwenden; danach Rückkehr zum Radio |

### 14.2 Bestätigte Parameter-Auswahlseiten

| Legacy-Seite | Auswahlbereich | Bedeutung / Handler |
|---|---|---|
| 7 – Bandbreite | 0 = zurück; 1..n = Bandbreitenoption | `radio.setBandwidthChoice()`; SSB-Auswahl wird zusätzlich in Settings gespeichert |
| 8 – Band | 0 = zurück; 1..n = Band | `radio.selectBand()`; danach Radio-Rückkehr |
| 9 – Schrittweite | 0 = zurück; 1..n = Schrittweite | `radio.setStepChoice()`; danach Radio-Rückkehr |
| 11 – Empfang | 0 = zurück; 1 = AGC Auto; 2–5 = AGC Gain; 6–9 = Soft-Mute-Stufen; 10–13 = AVC-Gain | Jede erfolgreiche Auswahl wird angewendet und beendet das Menü |
| 12 – BFO | 0 = zurück; 1 = BFO-Drehmodus | BFO-Drehmodus verlässt das Menü und wird als eigener Eingabezustand geführt |
| 16 – Modulation | 0 = zurück; 1 = AM; 2 = USB; 3 = LSB (wenn verfügbar) | `radio.setModulation()`; danach Radio-Rückkehr |
| 25 – RX/FM-Optionen | 0 = zurück; 1–7 = Squelch; 8–12 = ATT; 13–15 = UKW-Region; 16–18 = UKW-Stereo | Konkrete Radio-Parameter werden gesetzt; danach Radio-Rückkehr |
| 17 – CPU-Profil | 0 = zurück; 1..n = Profil | Performance-Profil setzen und speichern; danach Radio-Rückkehr |

### 14.3 Eingabe- und Rückkehrregeln, die der Adapter erhalten muss

- [x] Kurzer Druck auf Hauptmenü-Auswahl öffnet die zugeordnete Legacy-Seite bzw. startet die direkte Aktion.
- [x] Auswahl 0 ist auf mehreren Legacy-Unterseiten ein expliziter Zurück-Eintrag; sie darf nicht pauschal als „Menü schließen“ interpretiert werden.
- [x] Slider für Lautstärke (Seite 1/Auswahl 1) und Helligkeit (Seite 2/Auswahl 1) haben einen eigenen Anpassungszustand: Drehen ändert den Wert, kurzer oder langer Druck beendet die Anpassung.
- [x] BFO besitzt einen separaten Drehzustand außerhalb des normalen Menü-Scrollens.
- [x] Lange Taste beendet Scanner (Seite 23) und Seek (Seite 24) mit Service-Aufräumaktion und Rückkehr an die jeweilige ATS-nahe Auswahl.
- [x] Lange Taste beendet CW (Seite 21) über `cwDecoder.exit()` und stellt WLAN über `restoreWifiAfterDecoder()` wieder her.
- [x] Lange Taste beendet FT8/FT4 (Seite 41) über `stopFtxDecoderSession()`; Audiozustand und WLAN werden kontrolliert wiederhergestellt.
- [x] FT8-Unterseiten 42–45 haben jeweils eigene Rückwege; Preset-Preview (43) muss vor dem Zurückkehren erfolgreich zurückgerollt werden.
- [x] Dateimanager (Seite 6) behandelt Long-Press abhängig vom Modus: Bearbeitung speichern, Verzeichnis hoch, Aktion abbrechen oder Manager schließen.
- [x] Speicher (Seite 22) nutzt Long-Press zum Umbenennen bzw. Speichern eines belegten/leeren Slots; dies ist keine allgemeine Zurück-Aktion.
- [x] Die vollständige Hauptmenü-Auswahl-zu-Zielseiten-Tabelle einschließlich aller 24 Legacy-Auswahlindizes gegen Renderer und Dispatch abgeschlossen.
- [ ] Die vollständige Auswahl-/Argument-Matrix für Scanner, Seek, Decoder-Kategorien und alle dynamischen Presets muss in stabile Entry-IDs überführt werden.
- [ ] Die ATS-Command-Ziele und Mini_OS-Handler müssen danach in einem typisierten Adapter zusammengeführt werden; die Legacy-Seitenzahlen dürfen nicht als neue MenuId/EntryId weiterleben.

**Ergebnis dieser Prüfphase:** Die Radio-Untermenüs, Parameterbereiche und kritischen Long-Press-/Restore-Aktionen sind weiter konkretisiert. Die Matrix ist noch nicht vollständig genug für Runtime-Integration. Es wurde keine Firmwaredatei geändert; keine Actions, Builds, Flash- oder Hardwaretests wurden gestartet.


### 14.4 Vollständige Legacy-Hauptmenü-Auswahlabbildung (Display + Dispatch)

Die alte Mini_OS-Hauptmenüliste besitzt 24 Auswahlindizes (0–23). Sie enthält einen eigenen Zurück-Eintrag und entspricht daher nicht direkt den 23 ATS-Haupteinträgen. Die Tabelle wurde gegen `DisplayDriver.cpp::drawMenu()` und `ats-mini-os.ino` (Zielseitentabelle und Short-Press-Dispatch) abgeglichen.

| Legacy-Auswahl | Angezeigtes Label | Zielseite / Verhalten | ATS-Ziel / Entscheidung |
|---:|---|---|---|
| 0 | Zurück | Menü schließen / Radio | Kein ATS-Menüeintrag; globale Zurück-Aktion |
| 1 | Decoder-Frequenzen | Seite 26 – Decoder-Kategorien | PROGRAMME → DECODER → DECODER-FREQUENZEN |
| 2 | FT8 / FT4 Decoder | Seite 28 – FT8/FT4-Auswahl | PROGRAMME → DECODER; vorhandene Implementierung erhalten |
| 3 | CW DECODER | Seite 21 – CW-Decoder | PROGRAMME → DECODER → CW-DECODER |
| 4 | Modulation | Seite 16 | Hauptmenü → MODULATION |
| 5 | Bänder | Seite 8 | Hauptmenü → BAND |
| 6 | Lautstärke | Seite 1 | Hauptmenü → LAUTSTÄRKE |
| 7 | Keypad | Seite 19 | Hauptmenü → KEYPAD |
| 8 | DUAL RX* | Ziel 255 / keine Aktion | Hauptmenü → DUAL RX; PortPending, Stern ist kein Implementierungsnachweis |
| 9 | VFO A/B* | Ziel 255 / keine Aktion | Hauptmenü → VFO A/B; PortPending |
| 10 | Frequenz* | Ziel 255 / keine Aktion | Hauptmenü → FREQUENZ-LINE; PortPending, nicht mit Keypad gleichsetzen |
| 11 | BFO | Seite 12 | Hauptmenü → BFO |
| 12 | STEP | Seite 9 | Hauptmenü → STEPS |
| 13 | Suche | Seite 24 | Hauptmenü → SUCHE |
| 14 | Scannen | Seite 23 | Hauptmenü → SCANNEN |
| 15 | Speicher | Seite 22 | Hauptmenü → SPEICHER |
| 16 | Rauschsperre | Seite 25 | Hauptmenü → RAUSCHSPERRE |
| 17 | Bandbreite | Seite 7 | Hauptmenü → BANDBREITE |
| 18 | AGC/Dämpfung | Seite 11 – Empfang | Hauptmenü → AGC/DÄMPFUNG; genaue ATS-Aufteilung mit AUTO-LAUTSTÄRKE und SOFT-MUTE abgleichen |
| 19 | Auto-Lautstärke | Seite 11 – Empfang | Hauptmenü → AUTO-LAUTSTÄRKE; Handler-/Auswahlargument noch zu verifizieren |
| 20 | Soft-Mute | Seite 11 – Empfang | Hauptmenü → SOFT-MUTE |
| 21 | Einstellungen | Seite 5 | Hauptmenü → EINSTELLUNGEN |
| 22 | Wetterbericht | Seite 18 | PROGRAMME → WETTERBERICHT |
| 23 | Mondkalender | Seite 20 | PROGRAMME → MONDKALENDER |

**Dispatch-Auffälligkeit – Seite 11:** Der Hauptmenü-Dispatch öffnet Seite 11 für die Auswahlindizes 18, 19 und 20, initialisiert die Auswahl aber nur mit Sonderfällen für die alten Indizes 15, 16 und 17. Diese Sonderfälle treffen laut Zielseitentabelle tatsächlich auf Speicher, Rauschsperre und Bandbreite zu – nicht auf die drei Seite-11-Einstiege. Damit starten AGC/Dämpfung, Auto-Lautstärke und Soft-Mute nach dem geprüften Pfad zunächst auf Auswahl 0 („Zurück“). Das ist als bestehende Dispatch-Inkonsistenz dokumentiert; in dieser Inventur wurde sie nicht im Firmwarecode korrigiert.

- [x] Alle 24 alten Hauptmenü-Auswahlindizes gegen Labels, Zielseitentabelle und Short-Press-Dispatch abgeglichen.
- [x] ATS-Zielposition für jeden vorhandenen Eintrag festgelegt; fehlende Funktionen bleiben PortPending.
- [x] Alte direkte Decoder-, Wetter- und Mondpfade als Umzug in die ATS-Programme-Hierarchie markiert.
- [ ] Die Seite-11-Dispatch-Inkonsistenz bei der späteren Adapterimplementierung gezielt korrigieren und durch statische Prüfung absichern.
- [ ] Die Auswahlargumente der drei Empfangsfunktionen (AGC/Dämpfung, Auto-Lautstärke, Soft-Mute) final gegen die ATS-Commands abgleichen.


## 14.5 Decoder-Kategorien und dynamische Frequenz-Presets

**Geprüfte Quellen:**
- `firmware/ats-mini-os/ats-mini-os.ino`, Blob-SHA `7b9408c438c73670bf0f1a3288447396326510a6`
- `firmware/ats-mini-os/src/display/DisplayDriver.cpp`, Blob-SHA `df6db75597b6a41ae61ca6e2e5d32104ecc298d4`
- `firmware/ats-mini-os/src/radio/DecoderFrequencyList.h`, Blob-SHA `998250aeedb90f0b7ef219bbcd57b0318ce1ff6c`

Die Legacy-Seite 26 ist die Kategorieauswahl. Die dynamischen Seiten 30–40 werden über `decoderCategoryForPage(page) = page - 30` auf elf Kategorien abgebildet. Jede Kategorie enthält einen Zurück-Eintrag plus ihre Presets.

| Kategorieindex | Legacy-Seite | Kategorie | Presets | Startindex im Preset-Array |
|---:|---:|---|---:|---:|
| 0 | 30 | CW | 9 | 0 |
| 1 | 31 | FT8 | 10 | 9 |
| 2 | 32 | FT4 | 8 | 19 |
| 3 | 33 | RTTY | 5 | 27 |
| 4 | 34 | DWD / Pinneberg | 9 | 32 |
| 5 | 35 | NCDXF Beacons | 5 | 41 |
| 6 | 36 | Zeitzeichen | 6 | 46 |
| 7 | 37 | Kurzwellen-Rundfunk | 8 | 52 |
| 8 | 38 | SSB QSO | 7 | 60 |
| 9 | 39 | Signal-/Datenfunk | 5 | 67 |
| 10 | 40 | CB-Funk | 2 | 72 |

**Gesamt:** 11 Kategorien, 74 Presets. Die Arraybereiche sind lückenlos und reichen von Index 0 bis 77.

### Bedien- und Preview-Verhalten

- Encoder-Drehung in Seite 26 wählt zwischen Zurück und elf Kategorien.
- Kurzer Druck öffnet die dynamische Kategorie-Seite 30–40.
- Encoder-Drehung in einer Kategorie wählt zwischen Zurück und den dortigen Presets.
- Nach zwei Sekunden ohne weitere Drehung wird das gewählte Preset tatsächlich auf das Radio angewendet (Band ALL, Modulation, Bandbreite, Frequenz); das ist keine rein grafische Vorschau.
- Kurzer Druck auf ein Preset startet den zugehörigen Decoder oder schließt das Menü nach einer reinen Hörfrequenz-Auswahl.
- Long-Press in einer dynamischen Kategorie kehrt zu Seite 26 zurück und setzt die Preview-Auswahl zurück; ein automatisches Zurücksetzen des bereits eingestellten Radios ist in diesem Pfad nicht implementiert.
- Die Auswahl eines Presets mit DecoderKind CW startet CW und öffnet die CW-Ansicht. WLAN wird für den Decoder suspendiert und bei fehlgeschlagenem Start wiederhergestellt.
- Presets mit DecoderKind FT8 oder FT4 starten die bestehende FT8-/FT4-Session und öffnen die FT8-Ansicht. Offline-Synchronisation wird nur für FT8 Original berücksichtigt.
- Presets mit DecoderKind None sind reine Empfangs-/Tuning-Presets; sie beenden das Menü nach erfolgreicher Abstimmung.
- Die FT8-Preset-Vorschau in den separaten Seiten 42/43 besitzt einen Radio-Snapshot und Rollback. Dieser Schutzmechanismus ist **nicht** identisch mit der allgemeinen Decoder-Frequenz-Vorschau auf Seiten 30–40.

### ATS-Zielzuordnung und Grenzen

- Alle elf Frequenzkategorien gehören im Zielbaum unter PROGRAMME → DECODER → DECODER-FREQUENZEN.
- CW, RTTY, FT8 Original, FT8 Waterfall (Amberwave) und NAVTEX bleiben eigenständige Decoder-Einträge gemäß ATS-Hierarchie.
- Mini_OS-FT4 bleibt als vorhandene Erweiterung erhalten, auch wenn FT4 kein eigener Eintrag in der dokumentierten ATS-Decoderliste ist.
- Die vorhandenen RTTY-Frequenz-Presets beweisen keinen fertigen RTTY-Decoder. RTTY-Decoder-Port bleibt separat offen.
- DWD-/Pinneberg-, NCDXF-, Zeitzeichen-, Rundfunk-, SSB-QSO-, Signal-/Datenfunk- und CB-Presets sind überwiegend reine Empfangs-/Tuning-Presets; sie dürfen nicht als fertige Spezialdecoder dargestellt werden.
- Die Decoder-Frequenzliste darf nicht mit dem ATS-Eintrag DECODER-FREQUENZEN oder mit den eigenständigen Decoder-Ansichten verwechselt werden; sie ist die Mini_OS-Bestandsimplementierung, die in den ATS-Zielpfad einzuhängen ist.

- [x] Alle elf dynamischen Kategorie-Seiten und 74 Presets gegen die Quellarrays abgeglichen.
- [x] Auswahl 0, Encoder-Preview, Short-Press und Long-Press-Verhalten dokumentiert.
- [x] CW-/FT8-/FT4-Startpfade von reinen Hörfrequenz-Presets unterschieden.
- [x] Fehlende RTTY-Decoder-Funktion nicht aus vorhandenen RTTY-Presets abgeleitet.
- [ ] Preset-IDs und Kategorien in stabile MenuEntryIds überführen; keine Seitenzahlen 26/30–40 als neue IDs übernehmen.
- [ ] Radio-Preview-Verhalten für den neuen Menücontroller explizit entscheiden: übernehmen, zurückrollen oder bewusst auf der gewählten Frequenz verbleiben.
- [ ] Beim Port die 74 Frequenz-Presets und ihre Reihenfolge/Modulation/Bandbreite erhalten, sofern keine separat dokumentierte ATS-Abweichung beschlossen wird.

## 14.6 Scanner und Seek – Service-, Eingabe- und Exit-Matrix

**Geprüfte Quellen:**
- `firmware/ats-mini-os/ats-mini-os.ino`, Blob-SHA `7b9408c438c73670bf0f1a3288447396326510a6`
- `firmware/ats-mini-os/src/display/DisplayDriver.cpp`, Blob-SHA `df6db75597b6a41ae61ca6e2e5d32104ecc298d4`
- `firmware/ats-mini-os/src/radio/ScanService.h`, Blob-SHA `6f67d3f128a49ee7a831f650a4c162c57a40d8be`
- `firmware/ats-mini-os/src/radio/ScanService.cpp`, Blob-SHA `98ad5f4df4554211d86b38b19b1529a3212f1184`
- `firmware/ats-mini-os/src/radio/SeekService.h`, Blob-SHA `165d0183fe32eb2dcce5c6aa09af084f8b14c076`
- `firmware/ats-mini-os/src/radio/SeekService.cpp`, Blob-SHA `4e05a4fd7e5a738c41373173dc1c27a1737282fc`

### Scanner – Legacy-Seite 23

- [x] Short-Press bei Idle startet `scanner.start(radio)`; die aktuelle Frequenz wird als Rückkehrfrequenz gespeichert.
- [x] Der Scan verwendet das aktive Band und dessen aktuelle Schrittweite.
- [x] Maximal 256 Messpunkte werden aufgenommen. Ist das Band größer, wird ein auf die aktuelle Frequenz zentriertes 256-Punkte-Fenster verwendet; es ist dann kein vollständiger Bandsweep.
- [x] Der Service arbeitet kooperativ: pro Tick maximal ein Tuning- oder Messschritt; Messung frühestens 560 ms nach dem Tuning, passend zum 500-ms-RSSI/SNR-Aktualisierungszyklus.
- [x] Beim vollständigen Scan oder beim Stop wird die gespeicherte Ausgangsfrequenz wieder eingestellt.
- [x] Während des Scans beendet Short-Press den Scan. Nach vorhandenen Messdaten kann der nächste Short-Press den ausgewählten Messpunkt übernehmen und das Menü schließen.
- [x] Encoder-Drehung nach vorhandenen Messdaten sucht zyklisch den nächsten lokalen RSSI-Peak (mit Fallback auf den stärksten erreichbaren Messpunkt) und stimmt das Radio direkt auf diesen Punkt ab.
- [x] Long-Press stoppt den Scan und kehrt zum Hauptmenü zurück; ein bereits vorhandener Teilscan bleibt als Messdatenbasis verfügbar.
- [ ] Scanner ist nicht gleichbedeutend mit ATS VHF SPEKTRUM oder ALL BAND SPEKTRUM. Diese ATS-Ansichten bleiben eigene Port-/Vergleichsaufgaben.
- [ ] Peak-Auswahl und 256-Punkte-Fenster bei der ATS-Menüintegration als bestehendes Mini_OS-Verhalten erhalten oder eine bewusste, dokumentierte Abweichung beschließen.

### Seek – Legacy-Seite 24

- [x] Short-Press startet Seek, wenn der Service nicht läuft; während des Laufens stoppt Short-Press den Suchlauf.
- [x] Der aktuelle Einstieg verwendet fest `direction=1` (aufwärts) und `threshold=12`; im aktuellen Menü ist keine Richtungs-/Schwellenauswahl vorhanden.
- [x] Seek nutzt die aktive Bandgrenze und Schrittweite; bei USB/LSB wird der Suchbereich auf 1800–30000 kHz begrenzt.
- [x] Pro Kandidat wird mindestens 560 ms auf die aktualisierte Signalqualität gewartet. Ab dem ersten Kandidaten gilt RSSI >= 12 als Treffer.
- [x] Am Bandende wird zyklisch am anderen Bandende weitergesucht.
- [x] Bei Treffer bleibt das Radio auf der gefundenen Frequenz. Bei erfolgloser vollständiger Suche wird die Ausgangsfrequenz wieder eingestellt.
- [x] Long-Press stoppt Seek und kehrt zum Hauptmenü zurück. `SeekService::stop()` stellt dabei die Ausgangsfrequenz nicht selbst wieder her; beim Abbruch kann die zuletzt geprüfte Frequenz aktiv bleiben.
- [ ] Die ATS-Funktion SUCHE muss gegen den ATS-Seek-Handler verglichen werden; Mini_OS-Schwelle 12 und feste Aufwärtsrichtung nicht ungeprüft als ATS-Verhalten übernehmen.
- [ ] Für den neuen Adapter explizit festlegen, ob ein Abbruch die Ausgangsfrequenz wiederherstellt oder die zuletzt geprüfte Frequenz beibehält; keine stillschweigende Verhaltensänderung.

### Gemeinsame Navigationsregeln

- Scanner und Seek sind eigenständige Laufzeitansichten/Services, keine gewöhnlichen Listen-Untermenüs.
- Der neue Menücontroller muss den aktiven Service beim Verlassen sauber stoppen und den passenden Radiozustand erhalten.
- Scanner- und Seek-Long-Press sind nicht mit dem globalen Long-Press zum Schließen eines normalen Menüs gleichzusetzen.
- Keine der beiden Mini_OS-Funktionen belegt die ATS-Spectrum-/RF-Monitor-Funktionalität.

- [x] Service-Zustände, Start-/Stop-Aktionen, Dreh-/Klick-/Langdruckpfade und Radio-Rückkehrverhalten dokumentiert.
- [ ] Stabile Entry-/Command-IDs und ViewKind-Zuordnung für SUCHE und SCANNEN ergänzen.
- [ ] ATS-Handler und Mini_OS-Serviceverhalten direkt gegenüberstellen, bevor der Runtime-Adapter geschrieben wird.


## 14.7 ATS-Quellstandprüfung – Radio-Menüimplementierungen nicht auffindbar

**Prüfstand:** ATS-Referenzrepository `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

### Geprüfte Dateien
- `ats-mini/Menu.h` – Deklarationen für `doSideBar()`, `clickHandler()`, `drawRadioMenuPopup()` sowie die Radio-Parameterfunktionen.
- `ats-mini/ats-mini.ino` – Aufrufstellen für `doSideBar()` und `clickHandler()`; in der vollständigen abgerufenen Datei keine Implementierungen dieser Funktionen gefunden.
- `ats-mini/Draw.cpp` – Aufruf von `drawRadioMenuPopup()`; in der vollständigen abgerufenen Datei keine Implementierung gefunden.
- `ats-mini/Common.h`, `ats-mini/Draw.h`, `ats-mini/Button.cpp` – ebenfalls keine Definitionen der gesuchten Funktionen.
- Der rekursive Git-Tree des genannten Commits wurde geprüft; in den versionierten Dateien sind keine offensichtlichen zusätzlichen Menu-/Radio-Implementierungsdateien vorhanden.

### Konsequenz
Die bisherige Funktions-/Bedienmatrix für Radio-Seitenleiste und Parameter-Popups kann anhand dieses aktuell abgerufenen ATS-Quellstands nicht belastbar vervollständigt werden. Deklarationen und Aufrufstellen belegen noch nicht das tatsächliche Verhalten (Encoderbereiche, Short-/Long-Press, Wertebereiche, Rücksprung und Radio-State).

- [x] ATS-Branch und konkreten Referenz-Commit festgehalten.
- [x] Menu.h, ats-mini.ino und Draw.cpp vollständig abgerufen und nach den Funktionsdefinitionen geprüft.
- [x] Rekursiven ATS-Git-Tree auf weitere versionierte Implementierungsdateien geprüft.
- [ ] Klären, ob der ATS-Branch unvollständig ist, die Implementierungen in einem nicht eingecheckten/generated Source liegen oder ein anderer Referenz-Commit/Branch als Vorlage gilt.
- [ ] Erst nach Klärung die tatsächlichen Handler für Lautstärke, Band, Modulation, BFO, Steps, Bandbreite, Squelch, AGC, AVC/Auto-Lautstärke, Soft-Mute, Dual RX und VFO A/B auswerten.
- [ ] Bis dahin keine Radio-Menü-Adapterimplementierung und keine Verhaltensannahmen aus älteren Quellständen übernehmen.

**Sicherheitsentscheidung:** Keine Firmwaredatei geändert. Keine Builds, GitHub Actions, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624); diese Funktionen sind im Sprachquelltext tatsächlich definiert.
- [x] ATS-Radio-Handler und grundlegende Menüaufrufe gefunden: u. a. `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; die IDs sind weiterhin Commands/Zustandswerte, keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs sind in denselben Quellen enthalten.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die zugehörige Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz für die ATS-Bediensemantik verwenden; englische/italienische Variante nur bei unklaren oder abweichenden Handlerdetails vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die tatsächlich kompilierte Firmware eingebunden werden. Keine Build-Aktion ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt nur hinsichtlich des Build-Include-/Generierungswegs und der Referenzvalidierung teilweise offen. Die Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository wurde ausschließlich gelesen. Mini_OS-Code wurde in diesem Schritt nicht geändert. Keine GitHub Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624); diese Funktionen sind im Sprachquelltext tatsächlich definiert.
- [x] ATS-Radio-Handler und grundlegende Menüaufrufe gefunden: u. a. `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; die IDs sind weiterhin Commands/Zustandswerte, keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs sind in denselben Quellen enthalten.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die zugehörige Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz für die ATS-Bediensemantik verwenden; englische/italienische Variante nur bei unklaren oder abweichenden Handlerdetails vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die tatsächlich kompilierte Firmware eingebunden werden. Keine Build-Aktion ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt nur hinsichtlich des Build-Include-/Generierungswegs und der Referenzvalidierung teilweise offen. Die Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository wurde ausschließlich gelesen. Mini_OS-Code wurde in diesem Schritt nicht geändert. Keine GitHub Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624).
- [x] Radio-Handler gefunden: `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624).
- [x] Radio-Handler gefunden: `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624).
- [x] Radio-Handler gefunden: `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** \`firetvstick2k2-afk/ats-mini-dev\`, Branch \`development\`, Commit \`f018c5181657a5199d897a88bc505a9ba48509d3\`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften \`Menu.h\`, \`ats-mini.ino\` oder \`Draw.cpp\`, sondern in den versionierten Sprachquellen \`ats-mini/Menu_english.cpp.src\`, \`ats-mini/Menu_german.cpp.src\` und \`ats-mini/Menu_italian.cpp.src\`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] \`Menu_english.cpp.src\` vollständig abgerufen; Blob-SHA \`e45256e97c9182e5d2899d4842afa5e8e81ab2d3\`.
- [x] \`Menu_german.cpp.src\` vollständig abgerufen; Blob-SHA \`50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb\`.
- [x] \`Menu_italian.cpp.src\` vollständig abgerufen; Blob-SHA \`949ace8eb768bb02d5ecdb0442245aa5f7977724\`.
- [x] Die drei Dateien enthalten u. a. \`doSideBar()\` (ab Zeile 1216), \`clickHandler()\` (ab Zeile 1263) und \`drawRadioMenuPopup()\` (ab Zeile 2624).
- [x] Radio-Handler gefunden: \`doMode\`, \`doStep\`, \`doAgc\`, \`doBandwidth\`, \`doVolume\`, \`doBfo\`, \`doSoftMute\`, \`doBand\`, \`doAvc\`, \`doMemory\`, \`doSquelch\`, \`clickSeek\`, \`clickScan\`, \`clickVfo\`, \`clickMenu\`.
- [x] \`clickMenu()\` ordnet Radio-Menüpunkte den \`CMD_*\`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] \`Draw.cpp\` ruft \`drawRadioMenuPopup(currentCmd)\` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die \`.cpp.src\`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** \`firetvstick2k2-afk/ats-mini-dev\`, Branch \`development\`, Commit \`f018c5181657a5199d897a88bc505a9ba48509d3\`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften \`Menu.h\`, \`ats-mini.ino\` oder \`Draw.cpp\`, sondern in den versionierten Sprachquellen \`ats-mini/Menu_english.cpp.src\`, \`ats-mini/Menu_german.cpp.src\` und \`ats-mini/Menu_italian.cpp.src\`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] \`Menu_english.cpp.src\` vollständig abgerufen; Blob-SHA \`e45256e97c9182e5d2899d4842afa5e8e81ab2d3\`.
- [x] \`Menu_german.cpp.src\` vollständig abgerufen; Blob-SHA \`50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb\`.
- [x] \`Menu_italian.cpp.src\` vollständig abgerufen; Blob-SHA \`949ace8eb768bb02d5ecdb0442245aa5f7977724\`.
- [x] Die drei Dateien enthalten u. a. \`doSideBar()\` (ab Zeile 1216), \`clickHandler()\` (ab Zeile 1263) und \`drawRadioMenuPopup()\` (ab Zeile 2624).
- [x] Radio-Handler gefunden: \`doMode\`, \`doStep\`, \`doAgc\`, \`doBandwidth\`, \`doVolume\`, \`doBfo\`, \`doSoftMute\`, \`doBand\`, \`doAvc\`, \`doMemory\`, \`doSquelch\`, \`clickSeek\`, \`clickScan\`, \`clickVfo\`, \`clickMenu\`.
- [x] \`clickMenu()\` ordnet Radio-Menüpunkte den \`CMD_*\`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] \`Draw.cpp\` ruft \`drawRadioMenuPopup(currentCmd)\` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die \`.cpp.src\`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.9 Detaillierte ATS-Radio-Verhaltensmatrix

- [x] Eigene Referenzmatrix erstellt: [`docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`](ATS_RADIO_MENU_BEHAVIOR_MATRIX.md).
- [x] `enc`/`enca`-Zuordnung, Radio-Parameter-Handler, Short-/Long-Press-Verhalten, VFO-/Memory-/Band-State und Popup-Anzeige anhand der deutschen ATS-Quelle dokumentiert.
- [x] Build-Sprachauswahl verifiziert: `.github/workflows/build.yml` kopiert `Menu_german.cpp.src` nach `Menu.cpp`; `ats-mini/Makefile` kompiliert `Menu.cpp`.
- [ ] Physische Short-/Long-Press-Erzeugung, Parameter-Tabellen, Seek-/Scan-Core und Persistenzpfade noch nachverfolgen.
- [ ] Adapter weiterhin gesperrt, bis die offenen Core-Abhängigkeiten belegt sind.

**Arbeitsregel eingehalten:** Nur Dokumentation im Mini_OS-Branch geändert; ATS-Repository nur gelesen. Keine Builds, Actions, Tests oder Hardwarezugriffe gestartet.

## 14.10 Physische Button-Zeitgrenzen verifiziert

- [x] Button-Debounce: 50 ms; Click: 50–<500 ms; mittlerer Druck: 500–<2000 ms; echter Long-Press: ab 2000 ms während des Haltens.
- [x] `clickHandler(..., bool shortPress)` erhält `true` für den mittleren Druck, nicht für den >=2-s-Long-Press. VFO-A/B-Klickzuordnung entsprechend präzisiert.
- [x] Detaillierte Korrektur und Quellenbelege stehen in `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 8.
- [ ] Mini_OS-Interaktionsentscheidung zum Mitteldruck dokumentieren, bevor ein Adapter diese Bedienung übernimmt.

## 14.11 SEEK-/SCAN-Core geprüft

- [x] SEEK: AM/FM nutzt Hardware-Stationensuche; SSB nutzt BFO-Step-Navigation; Zeitplanmodus nutzt EiBi next/previous.
- [x] SCAN: Center-Sweep mit 10-kHz-Schritten, RSSI/SNR-Messung, Abbruch über Rotary/Button/BLE/Serial/TCP und Wiederherstellung von Frequenz/BFO/Mute dokumentiert.
- [x] Details und Quellenstellen: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 9.
- [ ] `seekMode()`-Persistenz und `SCAN_POINTS`-Konstante nachweisen.
- [ ] ATS-SCAN mit bestehender Mini_OS-Scanner-Engine vergleichen; nichts ersetzen, bevor die Semantik klar ist.

## 14.12 SEEK-/SCAN-Konstanten und SEEK-Zustand abgeschlossen

- [x] SEEK-Modus ist ein nicht persistenter static-RAM-Zustand; Zeitplan ist nur aktiv, wenn kein FM-Modus, EiBi-Daten und Uhr verfügbar sind.
- [x] SCAN verwendet 256 Punkte und 10-ms-Polling; Tune-Complete-Fallback nach 350 ms.
- [x] Detaillierte Belege: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 10.
- [ ] Memory-Speicher-/Löschpfad und VFO-Persistenz noch prüfen.

## 14.13 VFO-/Memory-Persistenz geprüft

- [x] VFO A/B speichert beide Slots plus aktiven Slot persistent im bands-Namespace.
- [x] Memory-Slots liegen im RAM und besitzen einen separaten SAVE_MEMORIES-Preferences-Pfad.
- [ ] clickMemory() ruft setMemory() auf, fordert im sichtbaren Menüpfad aber kein SAVE_MEMORIES an. Klären, ob weiterer Hintergrundpfad speichert oder ein ATS-Referenzfehler vorliegt.
- [x] Details: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 11.
- [ ] Mini_OS-Memory-UX erst nach geklärter Persistenzsemantik festlegen.

## 14.18 Adapter-Design: Lookup vor Runtime-Routing

- [x] Deklarative Eintragsstruktur und 14 Menütabellen geprüft.
- [x] Fehlenden zentralen `MenuId`-Katalog / Entry-Lookup festgestellt.
- [x] Legacy-Eventpfad und `targetPages[24]` geprüft.
- [x] Kritische Indexabweichung dokumentiert: Modellposition 0 = Lautstärke, Legacy-Position 0 = Zurück. Kein positionsbasierter Adapter!
- [x] Adapteranforderungen dokumentiert: Katalog, stabile ID-Suche, Parent-/Availability-Prüfung, explizite Command-Registry, Navigation über Zielmenü und typisierte Fehler.
- [ ] Mapping aller Legacy-Menüseiten zu `MenuId` erstellen.
- [ ] Mapping aller `CommandId` zu bestehenden Mini_OS-Aktionen vervollständigen.
- [ ] Einen risikoarmen Submenu-/Back-Pilot anhand des Mappings auswählen.
- [ ] Adapter implementieren, ohne Legacy-UI oder bestehende Services zu entfernen.
- [ ] Nutzer führt den Build und Hardwaretest aus; keine Actions/Builds durch ChatGPT starten.

**Detaillierte Analyse:** `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 14.1.  
**Status:** Designgrundlage dokumentiert; Runtime-Implementierung ausdrücklich noch nicht begonnen.

## 14.19 Legacy-Anzeige und Sonderseiten klassifizieren

- [x] `DisplayDriver::drawMenu()` als eigenständige Legacy-Menüliste identifiziert.
- [x] Unterschied zur ATS-Modellreihenfolge und zusätzliche Mini_OS-Menüpunkte dokumentiert.
- [x] Dynamische Auswahlseiten (Band, Modulation, Bandbreite, Schrittweite) erkannt.
- [x] Separat gerenderte Spezialseiten (Memory, SEEK, SCAN, Decoder, CW, FT8) erfasst.
- [ ] Legacy-Seiten als ATS-Entsprechung, Mini_OS-Erweiterung oder Spezialansicht klassifizieren.
- [ ] Datenquellen, Interaktion und Rücksprungkontext pro Pilotpfad erfassen.
- [ ] Erst danach Pilot-Command/Submenu auswählen.

**Details:** `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 14.2.  
**Wichtig:** Keine direkte Übergabe der ATS-Modellposition an Legacy-`menuSelection`; Darstellung und Routing müssen über explizite stabile IDs und geprüften Navigationskontext verbunden werden.

## 14.20 Command-Zuordnung abgeschlossen – Pilot vorbereitet

- [x] Hauptmenü-Commands auf Legacy-Pfade abgebildet oder als nicht vorhanden markiert.
- [x] Programme, Decoder und RF-Monitor geprüft.
- [x] UI-Layouts und Settings geprüft.
- [x] Spezialseiten und dynamische Legacy-Seiten berücksichtigt.
- [x] Semantisch ähnliche, aber nicht gleichwertige Funktionen getrennt dokumentiert.
- [x] Erster Pilot gewählt: `MainBack` / `Back` → bestehendes `closeMenuToRadio()`.
- [x] ID-basierter Menü-Katalog und Entry-Lookup implementieren.
- [x] Parent-/Availability-/Kind-Validierung ergänzen.
- [x] MainBack-Pilot geroutet; weitere Commands bleiben einzeln freizugeben.
- [ ] Nutzer-Build und Hardwaretest.

**Mapping-Details:** `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 14.3.  
**Arbeitsgrenze:** Noch keine Runtime-Implementierung; keine Builds/Actions durch ChatGPT starten.



## 14.21 Zentraler ID-Katalog und MainBack-Pilot

- [x] `MenuModelCatalog.h` mit Katalog aller 14 Menübereiche angelegt.
- [x] Lookup für `MenuId` und `MenuEntryId` implementiert.
- [x] `PortPending` und `Conditional` werden bis zur späteren Freigabe blockiert.
- [x] MainBack-Pilot ausschließlich über stabile IDs mit dem bestehenden `closeMenuToRadio()` verbunden.
- [x] Fehlerfall ohne Seiteneffekt dokumentiert und umgesetzt.
- [ ] Weitere Einträge nur nach belegter semantischer Zuordnung integrieren.
- [ ] Legacy-UI erst nach vollständiger Abdeckung migrieren.
- [ ] Nutzer-Build und Hardwaretest durchführen.

**Geänderte Dateien:** `src/menus/MenuModelCatalog.h` (neu), `ats-mini-os.ino`.  
**Buildregel eingehalten:** Keine GitHub Actions oder Builds durch ChatGPT gestartet.


## 2026-12-21 – Build-Workflow nach Nutzerfreigabe automatisiert

- [x] Nutzerfreigabe erhalten: Firmware-Commits sollen den Compile-Workflow automatisch starten, damit ChatGPT Änderungen committen und anschließend den zugehörigen Run auswerten kann.
- [x] Trigger auf `push` für `dev/first-build-preparation` begrenzen.
- [x] Pfadfilter: `firmware/ats-mini-os/**` und die Workflow-Datei selbst.
- [x] `workflow_dispatch` als manueller Auslöser beibehalten.
- [x] Reine `.md`-Dokumentations-Commits lösen keinen Compile-Run aus.
- [ ] Ersten automatisch ausgelösten Compile-Run auswerten und bei Folgefehlern im `docs/BUILD_FAILURES.md` dokumentieren.

**Neue verbindliche Build-Regel ab dieser Freigabe:** Code-Commits im Firmware-Pfad auf `dev/first-build-preparation` lösen automatisch den Compile-only-Workflow aus. ChatGPT startet keine zusätzlichen manuellen oder doppelten Runs; es wertet den durch den Commit ausgelösten Run aus. `main` bleibt unberührt.


## 2026-12-21 – Compile-Fehler aus Run #105 behoben

- [x] Fehlenden Include für `BootDiagnostics.h` in `FtxDecoderService.cpp` ergänzt.
- [x] Zwei fehlerhafte `drawFitText()`-Aufrufe in `AmberwaveFtxLayout.cpp` um das Canvas-Argument ergänzt.
- [x] Ursachen und Korrekturen in `docs/BUILD_FAILURES.md` dokumentiert.
- [ ] Automatisch ausgelösten Folge-Compile-Run prüfen.
- [ ] Erst nach erfolgreichem Compile mit dem nächsten Menü-Routing-Pilot fortfahren.

Die Änderungen liegen ausschließlich auf `dev/first-build-preparation`; `main` und das ATS-Referenzrepository bleiben unverändert.


## 2026-12-21 – Compile-Fehler aus Run #107

- [x] Run #107 ausgewertet: Bibliotheks- und Plattforminstallation erfolgreich, Fehler im Compile-Schritt reproduzierbar.
- [x] Ursache Renderer: FTX-Layout akzeptierte nur `LGFX_Device`, der aufrufende generische Displaycode liefert auch `LGFX_Sprite`.
- [x] Ursache Makro-Leak: `trim` aus `ExperimentalSymbols.h` überschreibt `String::trim()` in fremden Translation Units.
- [x] Gemeinsame Korrektur vorbereitet: Renderer-Overloads für beide Canvas-Typen und lokale Makro-Isolation im Decoder-Service-Header.
- [ ] Automatischen Folge-Compile-Run prüfen; erst danach nächste Menü-Routing-Arbeit beginnen.

Neue technische Leitlinie: experimentelle Symbol-Umbenennungen dürfen keine allgemeinen Arduino-/C++-Bezeichner in Produktions-Headern nach außen leaken.


## Nutzerentscheidung: Best-of-both-Systeme und Logo-RAM-Lebenszyklus (2026-12-21)

**Verbindliches Vergleichsprinzip:** Mini_OS und ATS Mini Dev werden nicht nach dem Prinzip „ATS immer kopieren“ bewertet. Für jede Funktion werden beide aktuellen Quellstände verglichen. Bewährtes Radio-/Layoutverhalten aus ATS Mini Dev wird übernommen, sofern es passt; bessere Speicher-, RAM-/PSRAM-, Lifecycle- oder Stabilitätslösungen aus Mini_OS bleiben erhalten. Die jeweils technisch bessere und im Zielsystem sichere Lösung gewinnt. Unterschiede und Gründe werden in `docs/ATS_MINI_DEV_COMPARISON.md` festgehalten.

- [x] Nutzerentscheidung „das Beste aus beiden Systemen“ dokumentiert.
- [x] StationLogoClient beider Repositories verglichen: beide behalten das letzte Logo im RAM und geben den vorherigen Block erst beim Ersetzen frei.
- [x] Mini_OS-Vorteil dokumentiert: Logoallokation läuft über MemoryManager (PSRAM zuerst, interner RAM als Fallback); ATS nutzt dafür direkte heap_caps-Allokation.
- [x] Kein Freigabepfad beim Verlassen des DAB-Layouts in den verglichenen Client-/Layout-Dateien gefunden.
- [x] Zentrale Mini_OS-Layoutsteuerung lokalisiert: DisplayDriver::setFmLayout() ändert aktuell nur die Layout-ID; der Renderer nutzt das Logo nur bei FM-Standardlayout (fmLayout_ == 0) und FM-Modulation.
- [ ] Logo-RAM beim Verlassen des DAB-/FM-Standardlayouts sicher freigeben, ohne einen laufenden Lookup-Task oder gelockte Renderer-Daten zu invalidieren.
- [ ] Beim erneuten Aktivieren des DAB-Layouts erneuten Lookup zuverlässig ermöglichen.
- [ ] Lookup-/Release-Race, Mutex-Synchronisation und Fehlerpfade prüfen; erst danach gezielte Quelländerung.
- [ ] Hardwaremessung: PSRAM/interner Heap vor DAB, während Logo aktiv, nach Layoutwechsel und nach erneutem Eintritt vergleichen.

**Nutzeranforderung:** Das Senderlogo darf im RAM bleiben, solange das DAB-Layout aktiv ist und es benötigt wird. Beim Wechsel auf ein anderes Layout soll der nicht mehr benötigte RAM-/PSRAM-Block freigegeben werden. Ein ATS-Verhalten ohne Freigabe wird nicht blind übernommen; eine nachweislich bessere Mini_OS-Speicherlösung hat Vorrang.



## MEM-08 Umsetzung – Logo-Speicher an Layoutlebenszyklus gebunden (2026-12-21)

- [x] `StationLogoClient::setLayoutActive()` ergänzt: beim Verlassen des DAB-/FM-Standardlayouts wird der retained Logo-Puffer unter dem bestehenden Logo-Mutex freigegeben.
- [x] Renderer-Schutz: die Freigabe wartet auf einen eventuell laufenden `lockLogo()`-Nutzer; ein gelockter Bildpointer wird nicht vorzeitig invalidiert.
- [x] Lookup-Schutz: jeder Lookup erhält eine Generation. Nach einem Layoutwechsel darf ein älterer Worker sein Ergebnis nicht mehr in den RAM-Cache installieren.
- [x] Re-Entry: beim Deaktivieren werden Request-Key und Retry-Zeit zurückgesetzt; beim erneuten Aktivieren kann das Logo erneut aus LittleFS oder online geladen werden.
- [x] Main-Loop koppelt die Logo-Retention an FM-Standardlayout **und** FM-Modulation; Menüeinblendung allein gibt das Logo nicht frei.
- [ ] Nutzer-Compile-Run nach dem Firmware-Commit auswerten.
- [ ] Hardwaretest: DAB → anderes FM-Layout → DAB; zusätzlich DAB/FM → AM → FM, während ein Logo-Lookup läuft.
- [ ] Heap-/PSRAM-Werte vor Logo, während Logo, nach Layoutwechsel und nach erneutem Eintritt vergleichen.

**Sicherheitsgrenze:** Ein bereits laufender HTTP-Aufruf wird nicht gewaltsam beendet. Sein Ergebnis wird anhand der Generation verworfen; der Worker darf normal auslaufen. Decoder-Worker und AudioCapture bleiben unverändert.


## MEM-09 – Weather-/News-HTTP-Speicherprüfung (2026-12-21)

- [x] Run #109 zum MEM-08-Logo-Lifecycle geprüft: Compile-Workflow abgeschlossen, Conclusion `success` (Commit `bf0a8ee0259a27e4471d9661c92d16f63a779b52`).
- [x] Mini_OS- und ATS-Mini-Dev-`WeatherService::fetchJson()` verglichen.
- [x] Mini_OS-Vorteile festgehalten: getrennte JSON-/HTTP-Phasen, Freigabe der Response-Strings vor Folgeanfragen, gefiltertes Forecast-JSON und phasenweise Heapdiagnostik.
- [x] Gemeinsame Begrenzungslücke identifiziert: `getSize() > kMaxJsonBytes` weist nur bekannte übergroße Längen zurück; unbekannte Länge (typisch -1) passiert die Prüfung. `getString()` materialisiert den Body vollständig, bevor die tatsächliche Bodygröße geprüft wird.
- [x] News-Service separat geprüft: begrenzter RSS-Streamparser, Content-Length-Obergrenze und Ablehnung unbekannter/ungültiger Längen; Stack-HWM wird in mehreren TLS-/HTTP-/Parserphasen aus dem News-Task erfasst.
- [ ] Für Weather eine API-kompatible, strikt begrenzte HTTP-Body-Erfassung entwerfen; Chunked-/Transfer-Encoding-Verhalten der tatsächlich eingesetzten HTTPClient-Version vorher klären.
- [ ] Weather-Task-Stack-HWM nach TLS/HTTP/JSON-Phasen ergänzen, ohne Decoder-/AudioCapture-Pfade zu berühren.
- [ ] ATS-Referenzvergleich nach der geplanten Änderung wiederholen; keine ATS-Timeoutwerte ungeprüft übernehmen.
- [ ] Compile-Run und spätere Hardwaremessungen auswerten.

**Nächster Fokus:** ausschließlich WeatherService-HTTP-Response-Grenzen und Nicht-Decoder-Stackdiagnostik. Noch keine Firmwaredatei geändert; kein zusätzlicher Build/Run gestartet.


## MEM-09 – Weather-HTTP-Body hart begrenzen (2026-12-21)

- [x] ESP32 Arduino Core 3.3.12 `HTTPClient` geprüft: `writeToStream(Stream*)` unterstützt Identity- und Chunked-Responses; `getString()` puffert den vollständigen Body und warnt selbst vor hohem RAM-Bedarf/OOM.
- [x] Weather-Response auf einen eigenen begrenzten Stream umgestellt; maximale String-Kapazität und Body-Länge sind auf 65.535 Byte begrenzt.
- [x] Bekannte Content-Length oberhalb des Limits wird vor dem Lesen abgewiesen.
- [x] Chunked- und unbekannte Content-Length laufen ebenfalls durch dieselbe harte Schreibgrenze; Überschreitung führt zu Short-Write/HTTP-Fehler und verwirft den Teilbody.
- [x] Weather-Phasenmessung erweitert: Stack-High-Water-Mark wird zusammen mit freiem Heap, größtem Block und Minimum-Free-Heap protokolliert.
- [ ] Compile-Ergebnis des automatisch ausgelösten Firmware-Workflows auswerten.
- [ ] Gerätetest mit normalen, unbekannt langen und abgebrochenen Antworten; Heap-/Largest-Block-/Stackwerte prüfen.
- [ ] Wiederholte WLAN-Suspend-/Resume-Zyklen mit Weather-Abruf prüfen.

**Abgrenzung:** Nur `WeatherService.cpp` geändert. News, Decoder, AudioCapture, Partitionierung und DualBoot unverändert. Kein Build manuell gestartet und kein Flash durchgeführt.


### MEM-09 – Compile-Korrektur (2026-12-21)

- [x] Fehler aus Run #111 ausgewertet: `String::capacity()` ist im ESP32 Arduino Core 3.3.12 geschützt und darf vom externen Stream-Sink nicht aufgerufen werden.
- [x] Sink verwaltet seine reservierte Kapazität jetzt selbst (`reservedCapacity_`) und verwendet nur öffentliche `String::reserve()`-/ `concat()`-Methoden.
- [x] Run #112 ausgewertet: `Compile-only / esp32s3-ospi` vollständig abgeschlossen, Conclusion `success` (Run-ID `50854973208`).


## MEM-10 – WLAN-Suspend und Worker-Completion: statischer Lifecycle-Audit (2026-12-21)

- [x] `WifiClient::suspend()`-Reihenfolge geprüft: News-/Weather-Stop wird kooperativ angefordert; WLAN, Webserver und mDNS werden anschließend ohne bestätigtes Worker-Ende abgeschaltet.
- [x] Weather-Worker geprüft: Stop wird im Taskloop erkannt; während `fetchWeather()` erfolgt die nächste Prüfung erst nach Abschluss der synchronen HTTP-/JSON-Phasen. HTTP-Timeout liegt bei 8 Sekunden je Request.
- [x] News-Worker geprüft: Stop wird zwischen Feedabrufen und nach dem Feed-Durchlauf geprüft; ein laufender DNS-/TLS-/HTTP-/Streamvorgang wird nicht aktiv abgebrochen. Connect-/Read-Timeout jeweils 5 Sekunden.
- [x] Resume-Pfad geprüft: Worker-Start wird bei aktiver Datenverbindung erneut versucht; ein noch auslaufender alter Worker kann den Neustart zunächst verzögern.
- [x] ATS-WeatherService-Stop verglichen: Binary-Semaphore signalisiert Worker-Completion; `stop()` wartet vor Rückkehr auf das Ende. ATS besitzt im geprüften Stand keinen entsprechenden NewsService.
- [x] Sichere Completion-/Join-Strategie entwerfen, ohne Tasks während aktiver Netzwerk-/Parserressourcen zu löschen.
- [x] Race-Fälle Suspend während DNS, TLS-Handshake, HTTP-Body und JSON-Parsing spezifizieren.
- [x] Code nach dokumentierter Entscheidung implementiert; Compile- und Hardware-Suspend/Resume-Test bleiben offen.

**Vorläufige Bewertung:** Der aktuelle Stop ist kooperativ, aber `WifiClient::suspend()` wartet nicht auf bestätigte Worker-Completion, bevor WLAN/TCP-Ressourcen abgeschaltet werden. Das ist ein Lifecycle-Prüfpunkt, noch kein belegter Laufzeitfehler. Keine Codeänderung in MEM-10; Decoder, AudioCapture und Partitionierung bleiben unangetastet.


**MEM-10 – ATS-Abgleich (2026-12-21):** ATS `WeatherService` verwendet `workerStopped_` als Completion-Signal. `taskEntry()` gibt das Semaphore nach `taskLoop()` frei; `stop()` wartet mit `portMAX_DELAY`, bevor es den Taskzustand bereinigt und zurückkehrt. `fetchJson()` prüft `stopRequested_` vor dem Request sowie nach GET und Body-Lesen. Vor MEM-10 hatte Mini_OS keine gleichwertige Completion-Barriere. Die neue Mini_OS-Implementierung übernimmt das Completion-Prinzip, behält aber eigene Timeouts und ergänzt News-spezifische Synchronisation.


**Zusätzlicher Aufrufkontext:** `suspendWifiForDecoder()` wird synchron beim Eintritt in eine Decoder-Session aufgerufen und ruft `wifi.suspend()` direkt auf. Die Completion-Wartephase läuft synchron vor dem Decoderstart. Beide Stopwünsche werden deshalb parallel ausgelöst; die verbleibende DNS-Latenz wird auf Hardware geprüft. WLAN wird nicht vor bestätigter Completion abgeschaltet.


### MEM-10 – Completion-Synchronisation implementiert (2026-12-21)

- [x] Weather: Binary-Semaphore pro Worker-Lauf; `taskEntry()` signalisiert erst nach Rückkehr aus `taskLoop()`. Der aufrufende Stop setzt den Wunsch, wartet auf Completion und räumt danach Handle/Semaphore auf.
- [x] Weather: Stop-Prüfungen vor den HTTP-Phasen, nach GET und nach Body-Transfer; nach einem Stopwunsch werden keine weiteren API-Requests gestartet.
- [x] News: persistentes Binary-Semaphore für den singleton Worker; Startzustand/Completion-Token werden vor einem Neustart bereinigt.
- [x] News: Stop-Prüfungen vor/nach DNS, vor HTTP, nach GET und während des Stream-Parsers; laufende HTTP-/Streamressourcen werden regulär geschlossen.
- [x] `WifiClient::stopDataWorkers()` fordert News und Weather zuerst gemeinsam zum Stop auf und wartet danach auf beide Completion-Signale.
- [x] WLAN-Abschaltung erfolgt in `suspend()` erst nach Rückkehr aus `stopDataWorkers()`.
- [x] Decoder-Aufrufstellen geprüft; keine Decoder- oder AudioCapture-Datei geändert.
- [ ] Automatischen Compile-Workflow auswerten.
- [ ] Hardwaretest: Decoderstart während Weather-GET/Body-Transfer und News-DNS/TLS/Streamparser.
- [ ] Hardwaretest: wiederholtes WLAN-Suspend/Resume und prüfen, dass Worker sauber neu starten.

**Timeout-Entscheidung:** Die Completion-Wartephase nutzt wie ATS `portMAX_DELAY`. Ein künstlicher Abbruch der Wartezeit würde riskieren, WLAN abzuschalten, während ein Worker noch darauf zugreift. Weather nutzt im ESP32-Core 3.3.12 5 Sekunden Standard-Connect-Timeout und 8 Sekunden Read-Timeout; News setzt 5 Sekunden für Connect und Read. `WiFi.hostByName()` stellt in der verwendeten Arduino-API keinen eigenen Timeout-Parameter bereit; hier gilt das interne lwIP-DNS-Verhalten. Diese DNS-Latenz bleibt ein gezielter Hardware-Prüfpunkt.

  
## Hardware-Referenz: Dual-Boot-Partitionen und Recovery-Preflight (Nutzerangaben/Fotos, 2026-12-21)

**Verbindliche Hardwaredaten des Geräts:**

| Partition | Start | Größe |
|---|---:|---:|
| nvs | 0x009000 | 20 KB |
| otadata | 0x00E000 | 8 KB |
| app0 | 0x010000 | 3584 KB |
| app1 | 0x390000 | 3584 KB |
| ffat | 0x710000 | 1344 KB |
| recovery | 0x860000 | 1664 KB |
| littlefs | 0xA00000 | 5716 KB |
| rec_settings | 0xF95000 | 32 KB |
| settings | 0xFBD000 | 128 KB |
| coredump | 0xFDF000 | 128 KB |

- [x] Nutzer hat die tatsächliche Partitionstabelle auf dem Gerät fotografisch bestätigt.
- [x] Harte App-Grenze: **3584 KB = 3.670.016 Byte je App-Slot** (app0 und app1).
- [x] Nutzer bestätigt aus Hardwarepraxis: Das Recovery verweigert den Flashvorgang bereits vor dem Schreiben, wenn das Image größer als der App-Slot ist.
- [x] Nutzer bestätigt außerdem: Ein Image mit unpassender 16-MB-FlashSize-Konfiguration wird ebenfalls vor dem Flashen abgewiesen; vorgesehen ist die bestehende 8-MB-Konfiguration.
- [ ] Recovery-Prüfimplementierung bei Gelegenheit separat im Quellcode nachvollziehen; bis dahin ist das Verhalten als bestätigte Nutzer-Hardwarebeobachtung dokumentiert, nicht als Code-Audit.
- [ ] Compile-/Image-Prüfung weiterhin gegen den festen Slotwert ausführen.

**Unveränderliche Schutzregeln:** Partitionstabelle, Startadressen, Slotgrößen, Flash-Offsets, FlashSize=8M, DualBoot, Bootloader und Recovery werden nicht geändert. Wenn ein Image zu groß ist oder eine falsche FlashSize-Konfiguration trägt, wird die Firmware bzw. Build-Konfiguration korrigiert – niemals das Partitionsschema. Die Recovery-Prüfung ist eine zusätzliche letzte Schutzschicht und ersetzt nicht unsere frühzeitige Build-Prüfung.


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
