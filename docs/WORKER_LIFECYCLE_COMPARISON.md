# Worker- und Memory-Lifecycle-Audit: Mini_OS vs. ATS Mini Dev

**Datum:** 2026-12-21  
**Zielprojekt:** `firetvstick2k2-afk/Mini_OS`  
**Zielbranch:** `dev/first-build-preparation`  
**Vergleichsprojekt:** `firetvstick2k2-afk/ats-mini-dev`  
**Vergleichsbranch:** `development`  
**Status:** Statische Quellcodeanalyse; keine Codeänderung, kein Build, kein Flash.

## Ziel

Prüfen, ob die Worker- und Service-Lebenszyklen in ATS Mini Dev als Stabilitätsvorbild für Mini_OS dienen können. Ausgangshypothese: Nicht benötigte Worker sollen ihre Tasks und dynamischen Ressourcen nach dem Verlassen einer Funktion kontrolliert freigeben, statt dauerhaft Stack-/Heap-Ressourcen zu belegen.

**Wichtig:** Das ist eine plausible Stabilitätshypothese, aber noch kein Nachweis, dass frühere Neustartschleifen durch SRAM-/Heap-Mangel ausgelöst wurden. Dafür brauchen wir Reset-Gründe, Heap-/Largest-Block-Messwerte und reproduzierbare Gerätetests.

## Kurzfazit

ATS Mini Dev enthält bereits einen deutlich weiterentwickelten Lifecycle-Ansatz:

- Audio-Capture-Worker startet erst beim ersten Subscriber und beendet sich selbst, wenn keine Subscriber mehr vorhanden sind.
- FTX-Worker erhält beim Beenden einen Stop-Auftrag, beendet Engine und PSRAM-Puffer, signalisiert sein Ende und löscht anschließend Queue und Mutexes. Bei Stop-Timeout bleiben Ressourcen aus Sicherheitsgründen erhalten.
- NAVTEX- und RTTY-Capture-Tasks erhalten ebenfalls einen Stop-Auftrag, signalisieren ihr Ende und löschen sich selbst.
- WeatherService besitzt einen expliziten Stop-Pfad mit Worker-Abschluss-Semaphor.

Mini_OS weist dagegen in den geprüften Pfaden mehrere dauerhaft laufende Worker auf:

- Audio-Capture läuft endlos weiter, auch ohne Subscriber.
- FTX-Worker wartet endlos auf Queue-Einträge; `exit()` beendet nur die aktive Decoder-Sitzung, nicht den Task oder seine Queue/Mutexes.
- News-Worker läuft in einer Endlosschleife ohne sichtbaren Stop-Pfad.
- Weather-Worker läuft in einer Endlosschleife; in der geprüften Service-Schnittstelle ist kein entsprechender Stop-Pfad vorhanden.
- CW verwendet keinen eigenen FreeRTOS-Task, sondern hängt sich als Subscriber an Audio-Capture.

Das ist ein klarer Architekturunterschied. Die ATS-Mini-Dev-Implementierung ist ein sinnvoller Referenzansatz, sollte aber nicht blind kopiert werden: Stop-Synchronisation, Task-Ownership, Race Conditions und Fehlerpfade müssen jeweils geprüft werden.

## 0. Boot- und Startsequenz: erster Vergleich

**Zusätzlicher Prüfauftrag des Nutzers:** Nicht nur Worker während des Betriebs vergleichen, sondern auch vollständig erfassen, was beim OS-Start initialisiert bzw. gestartet wird und in welcher Reihenfolge. Dieser Abschnitt ist ein erster, noch nicht vollständiger Vergleich der beiden zentralen `setup()`-Funktionen. Die aufgerufenen Unterfunktionen und deren indirekte Task-/Treiberstarts müssen noch bis in die jeweiligen Module verfolgt werden.

### Mini_OS – beobachtete Reihenfolge in `setup()`

Quellstand `firmware/ats-mini-os/ats-mini-os.ino`, Blob `688820a6686f8d09967bdab81a30ea33bad00dbb`, Zeilen 317–427:

1. Serielle Schnittstelle starten, 250 ms warten, PerformanceManager initialisieren.
2. SystemClock initialisieren.
3. StorageDiscovery mountet/prüft LittleFS; SettingsStore initialisiert NVS.
4. BootDiagnostics und MemoryManager initialisieren; erste Speicher-Messmarke schreiben.
5. News-Cache-Verzeichnisse `/Extra/News` bei verfügbarem Storage vorbereiten.
6. Reset-Grund und Heap-/Largest-Block-/Min-Free-Werte protokollieren.
7. EiBi-Service, FileManager und StationLogoClient initialisieren.
8. Encoder initialisieren; Display-/CPU-/Patch-Einstellungen aus Settings lesen.
9. Display initialisieren, Theme/Layout setzen und FM-Audio-FFT als Display-Service verbinden.
10. Memory-Messmarke nach Display-Initialisierung.
11. Memories initialisieren; Radio/Tuner starten und zahlreiche Empfangseinstellungen laden/anwenden.
12. News- und Weather-Service an WifiClient binden; TCP-Remote-Service initialisieren und ebenfalls anbinden.
13. WifiClient initialisieren. Der Code dokumentiert ausdrücklich: WLAN bleibt beim Boot offline; tatsächlicher Start erfolgt bei Layout-/Feature-Bedarf.
14. Setup-Ende mit Heap-, Largest-Block-, Min-Free- und Loop-Stack-Werten protokollieren.

**Wichtig:** Audio-Capture und digitale Decoder werden laut Kommentar nicht in `setup()` gestartet, sondern bedarfsgesteuert. News-/Weather-Worker werden ebenfalls nicht direkt hier gestartet; WifiClient startet sie später über `startDataWorkers()`, wenn Konfiguration und Netzwerkbedingungen passen.

### ATS Mini Dev – beobachtete Reihenfolge in `setup()`

Quellstand `ats-mini/ats-mini.ino`, Blob `7e6080223c60184c54b2e540e22a1ad5b9d3bd80`, Zeilen 196–322:

1. Zeitzone auf UTC setzen und TZ-Daten initialisieren; serielle Schnittstelle starten.
2. Encoder-Pins als Eingänge mit Pull-up konfigurieren.
3. Verstärker zunächst deaktivieren, Audio-Mute setzen, Power-On-Pin aktivieren und 100 ms warten.
4. I²C starten.
5. Backlight-PWM initialisieren und zunächst ausschalten.
6. TFT initialisieren, Rotation setzen, Hintergrund zeichnen und PSRAM-Sprite konfigurieren/erzeugen.
7. Falls Encoder-Taste beim Start gehalten wird: NVS löschen, Storage mit Reset-Pfad initialisieren, Reset-Anzeige ausgeben und auf Loslassen warten.
8. Storage normal initialisieren; Logos migrieren/vorbereiten und DAB-Logo-Service starten.
9. PSRAM prüfen und Memories initialisieren; bei Fehler bleibt das Gerät in einer Fehlerschleife.
10. I²C-Tuner-Geschwindigkeit setzen, SI4732-Adresse erkennen und Tuner initialisieren; bei fehlendem Tuner Fehlerschleife.
11. Preferences, Memories und Banddaten laden bzw. bei ungültigen Daten initialisieren.
12. Verstärker aktivieren, Patches initialisieren, VFO initialisieren, Lautstärke und Seek-Timeout setzen.
13. Splashscreen anzeigen, Bildschirm zeichnen und Backlight aktivieren.
14. Encoder-Interrupts registrieren.
15. Netzwerk initialisieren (`netInit(wifiModeIdx)`) und BLE initialisieren (`bleInit(bleModeIdx)`).

### Erste Unterschiede – noch keine Wertung

| Bereich | Mini_OS | ATS Mini Dev |
|---|---|---|
| Frühe Hardware-Pins | In der sichtbaren `setup()`-Sequenz keine vergleichbare explizite GPIO-/Mute-/Amp-Sequenz; Teile können in Display-/Radio-Treibern stecken und müssen dort geprüft werden. | GPIOs, Amp, Mute, Power-On und I²C explizit früh initialisiert. |
| Display | DisplayDriver wird nach Settings-/Storage-Initialisierung gestartet. | TFT und PSRAM-Sprite werden sehr früh initialisiert, vor Storage und Tuner. |
| Storage | StorageDiscovery, SettingsStore und BootDiagnostics/MemManager vor Radio. | Disk/Logo-Initialisierung vor PSRAM-/Tuner-/Preferences-Schritten. |
| Tuner | Radio wird nach Display und Memories initialisiert. | Tuner-Erkennung und Setup vor Preferences-/Patch-/VFO-Abschluss. |
| Audio/Decoder | Audio-Capture und digitale Decoder ausdrücklich on-demand. | Audio-/Decoder-Initialisierung aus den jeweiligen Modulaufrufen und späteren Betriebsfunktionen noch vollständig nachverfolgen. |
| Netzwerk | WifiClient `begin()` lädt Konfiguration und hält Funk zunächst aus; späterer Start on-demand. | `netInit()` und `bleInit()` werden am Ende von `setup()` aufgerufen; tatsächliche Funkaktivität hängt von den Modi und den Unterfunktionen ab und muss noch geprüft werden. |
| Boot-Diagnostik | Explizite Reset-/Heap-/Largest-Block-/Stack-Messpunkte bereits in Setup/Loop. | In der sichtbaren Setup-Funktion kein vergleichbar granularer Heap-/Stack-Stufenbericht; Web-Diagnose-Log wird gestartet. |

**Vorläufige Beobachtung:** Mini_OS initialisiert bereits früh viele System-/Service-Objekte, hält WLAN aber bewusst aus und startet Audio-/Decoder-Worker bei Bedarf. ATS Mini Dev initialisiert Hardware und Display früh und ruft Netzwerk-/BLE-Initialisierung am Ende des Bootpfads auf. Ob daraus tatsächlich mehr dauerhaft aktive Tasks oder mehr Speicherverbrauch resultiert, lässt sich erst nach Prüfung der aufgerufenen Unterfunktionen und Treiber feststellen.

### Noch zu verfolgen

- [ ] ATS: `diskInit()`, `logosInit()`, `dabLogoBegin()`, `memoriesInit()`, `patchesInit()`, `initVfo()`, `netInit()` und `bleInit()` bis zu allen indirekten Task-/Timer-/Treiberstarts verfolgen.
- [ ] Mini_OS: `StorageDiscovery::begin()`, `SettingsStore::begin()`, `DisplayDriver::begin()`, `RadioCore::begin()`, `WifiClient::begin()`, `TcpRemoteService::begin()`, `StationLogoClient::begin()` und `MemoryManager::begin()` vollständig auf Nebenwirkungen prüfen.
- [ ] Globale Objekte/Konstruktoren auf Arbeit vor `setup()` prüfen.
- [ ] Statische/global reservierte Buffer, PSRAM-Sprites, Queues, Mutexes, Semaphoren, Timer und Treiber-Callbacks in beiden Projekten inventarisieren.
- [ ] Ermitteln, welche Services nach Boot tatsächlich aktiv sind, welche nur bereitstehen und welche erst bei Benutzeraktion starten.

## 1. Task-Inventar Mini_OS

| Modul / Worker | Erzeugung | Verhalten beim Verlassen / Idle | Befund |
|---|---|---|---|
| AudioCaptureService / `audio-capture` | `xTaskCreatePinnedToCore(..., 4096, ..., nullptr, 0)` in `begin()` | Endlosschleife; bei 0 Subscriber nur 25 ms Delay und erneute Prüfung. Kein Task-Handle, kein Stop-Handshake, kein `vTaskDelete`. | **Persistenter Worker** |
| FtxDecoderService / `ftx-decoder` | `xTaskCreatePinnedToCore(..., 8192, ..., &task_, 1)` in `begin()` | `exit()` setzt `active_=false`, unsubscribed Audio, leert Queue und beendet Decoder-Engine. Worker bleibt in `for(;;)` und wartet auf Queue. Queue und Mutexes bleiben angelegt. | **Persistenter Worker + persistente Ressourcen** |
| CwDecoderService | Kein eigener Task | Subscriber von AudioCapture; `exit()` setzt inaktiv und unsubscribed. Der Audio-Worker bleibt aktiv. | Kein eigener Worker |
| NewsService / `NewsFeed` | `xTaskCreatePinnedToCore(newsWorker,...)` | `newsWorker` läuft in `for(;;)`, pollt Status und wartet 250 ms. In der geprüften Schnittstelle kein Stop-/Exit-Pfad. | **Persistenter Worker** |
| WeatherService / `WeatherWorker` | `xTaskCreatePinnedToCore(taskEntry,..., 12288,...,&taskHandle_,0)` | `taskLoop()` läuft in `for(;;)`; in der geprüften Implementierung kein Stop-Flag/Stop-Pfad und kein Task-Ende. | **Persistenter Worker** |
| StationLogoClient / `stationLogo` | Bei neuem Lookup dynamisch per `xTaskCreate(..., 8192, ..., nullptr)` gestartet; `LookupJob` wird dynamisch angelegt. | Task führt Lookup aus, setzt `busy_=false` und löscht sich selbst mit `vTaskDelete(nullptr)`. Kein Task-Handle/Completion-Semaphor; `logoMutex_` und `logoData_` leben über den Lookup hinaus. | **Kurzlebiger zusätzlicher Worker; Lebensdauer des Client-Objekts muss länger als Lookup sein** |
| WifiClient | Kein eigener FreeRTOS-Task in den geprüften Pfaden | `suspend()` stoppt Scanner, TCP-Remote, mDNS, Webserver und WLAN. Startet Datenworker separat lazy; suspend ruft deren Stop nicht auf. | Lifecycle teilweise, Datenworker bleiben |

### Mini_OS-Quellstände geprüft

- `firmware/ats-mini-os/ats-mini-os.ino` — Blob `688820a6686f8d09967bdab81a30ea33bad00dbb`
- `src/audio/AudioCaptureService.cpp` — `a834fcfeb0e4c7f0a52e9f5d1617319279175101`
- `src/audio/AudioCaptureService.h` — `37bf6a709ca096aa341fdc0701c9f34bb4b2cac0`
- `src/cw/CwDecoderService.cpp` — `8a2c29ae72cf38473fe214bd5a26d2fce9093dc9`
- `src/cw/CwDecoderService.h` — `30af4436dc8ef5705db17d9848014885b2886b73`
- `src/digital/ftx/FtxDecoderService.cpp` — `1f49d417fc92ed9fbb00c2fc67a070c0b3f3c1a2`
- `src/digital/ftx/FtxDecoderService.h` — `368de4b23a73c2ff4ec1f1a600b289ff539c5673`
- `src/network/WifiClient.cpp` — `e2e3bba44b000f1eb9375a73bbe1ac5b68642f44`
- `src/news/NewsService.cpp` — `733b7ec1362d3ad5a3b76d96e9924f087db505d3`
- `src/weather/WeatherService.cpp` — `25cf78d2f7ad8b79967958ceb57c4d052bf99d21`
- `src/system/MemoryManager.cpp` — `2cc6df45ed94ddd113f9a390b9a4b7544279d5b9`

## 2. Task-Inventar ATS Mini Dev

| Modul / Worker | Erzeugung | Lifecycle | Befund |
|---|---|---|---|
| AudioCaptureService / `audio-capture` | Task wird beim ersten erfolgreichen `subscribe()` erstellt; Handle wird gespeichert. | Bei 0 Subscriber wartet der Task kurz, nimmt unter Lifecycle-Mutex erneut den Subscriber-Stand auf, setzt Handle/Status zurück und ruft `vTaskDelete(nullptr)`. Ein späterer Subscriber kann einen neuen Task starten. | **Bedarfsgesteuert und selbstbeendend** |
| FtxDecoderService / `ftx-decoder` | Worker mit Handle, Queue, Engine-/Result-Mutex und Completion-Semaphor. | `exit()` deaktiviert, unsubscribed, beendet Engine, gibt Offline-PSRAM-Puffer frei, setzt Stop-Request und weckt Queue. Wartet auf Completion. Worker signalisiert Abschluss und löscht sich selbst. Danach Queue/Mutexes/Semaphor löschen. Bei Timeout Ressourcen bewusst behalten. | **Expliziter Shutdown mit Sicherheits-Timeout** |
| NavtexService / `navtex-6k-capture` | Task mit Handle und Completion-Semaphor. | `exit()` setzt Stop-Request; Worker signalisiert und löscht sich selbst; Service räumt Mutex/Semaphor auf. | **Expliziter Shutdown** |
| RttyService / `rtty-6k-capture` | Task mit Handle und Completion-Semaphor. | Gleiches Muster wie NAVTEX: Stop-Request, Completion, Selbstlöschung, Ressourcenfreigabe. | **Expliziter Shutdown** |
| WeatherService / `WeatherWorker` | Worker wird bei Bedarf gestartet; Handle und Completion-Semaphor vorhanden. | `stop()` setzt Stop-Request, wartet auf Worker-Abschluss, löscht Semaphor und leert Snapshot. Task-Entry signalisiert und löscht Task selbst. | **Expliziter Shutdown** |

### ATS Mini Dev Quellstände geprüft

- `ats-mini/src/audio/AudioCaptureService.cpp` — Blob `50834e0725a46dfd25441eb562fa7dc9f7fc4830`
- `ats-mini/src/ftx/FtxDecoderService.cpp` — `ed1ab162eee3b5f9add395433918ea8caf068851`
- `ats-mini/src/navtex/NavtexService.cpp` — `76f95531ec03be40985648fef78dc423c00fe5bd`
- `ats-mini/src/rtty/RttyService.cpp` — `9bef39f90cd68217168a5b26596ee47c8673f79c`
- `ats-mini/src/weather/WeatherService.cpp` — `7b327b8a5d30e54cd6e0f72dfdae83f18224a685`
- Zentrale Schleife: `ats-mini/ats-mini.ino` — Blob `7e6080223c60184c54b2e540e22a1ad5b9d3bd80`

## 2a. Weitere geprüfte Mini_OS-Module (Inventur-Zwischenstand)

| Modul | Gefundener Ablauf | Task-/Timer-Befund |
|---|---|---|
| `FmAudioFftService` | Subscriber von AudioCapture; `enter()`/`exit()` registrieren bzw. entfernen Callback. FFT wird in `update()` aus dem Hauptloop berechnet. | Kein eigener Task und kein FreeRTOS-Timer im geprüften Quelltext. Callback-Lebensdauer hängt am AudioCapture-Subscriber-Vertrag. |
| `FmPanoramaService` | Nichtblockierende Zustandsmaschine; `tick()` prüft `millis()` und wartet zwischen Tuner-Schritten. | Kein eigener Task/Timer; zeitgesteuerte Arbeit im Hauptloop. |
| `FmLivePanoramaService` | Steuert `FmPanoramaService` über `tick()` und einen `restartAtMs_`-Zeitpunkt; wiederholt Scans mit kurzer Pause. | Kein eigener Task/Timer; wiederholte Zustandsmaschine im Hauptloop. |
| `WifiScanner` | Nutzt `WiFi.scanNetworks(true, ...)` und fragt Ergebnis über `scanComplete()` in `update()` ab. | Asynchroner WLAN-Treiber-Scan, aber kein selbst erstellter FreeRTOS-Task im Modul. `stop()` ruft `scanDelete()`. |
| `TcpRemoteService` | Server/Client werden über `update()` im Hauptloop bedient; `stop()` schließt Client und Server. | Kein eigener Task/Timer im geprüften Quelltext. Zeitsteuerung über `millis()` für Listen-Retry, Statusausgabe und verzögertes Speichern. |
| `FileManager` | Synchrone LittleFS-Dateioperationen; Kopieren in 512-Byte-Blöcken, Verzeichnisiteration. | Kein eigener Task/Timer; Schleifen laufen im Aufruferkontext. |
| `StorageDiscovery` | Synchroner, begrenzter Verzeichnis-/Partitionsscan; Root-Logo-Organisation beim Start. | Kein eigener Task/Timer; rekursive Dateisuche ist auf Tiefe 4 begrenzt, Kandidatenliste auf 64 Einträge. Nutzt dynamische `std::vector<String>` in der Logo-Organisation. |
| `EiBiService` | Download und Lookup werden inkrementell über `update()` bedient; HTTP-Timeout ist gesetzt. | Kein eigener Task/Timer im geprüften Quelltext. HTTP- und Dateiarbeit läuft im Hauptloop-Aufrufkontext; Download-Status wird über Flags geführt. |

**Zwischenbefund:** Zusätzlich zu den bereits bekannten persistenten Audio-/FTX-/News-/Weather-Workern existiert mindestens ein weiterer kurzlebiger FreeRTOS-Worker in `StationLogoClient`. Die genannten FM-, WLAN-Scan-, TCP- und Dateimodule verwenden dagegen im geprüften Stand überwiegend nichtblockierende Zustandsmaschinen bzw. synchrone Aufruferkontexte statt eigener Tasks.

## 3. Besonders relevante Unterschiede

### Audio-Capture

Mini_OS erstellt den Audio-Task in `begin()` und lässt ihn dauerhaft laufen. ATS Mini Dev erstellt ihn erst bei Bedarf durch den ersten Subscriber. Wenn kein Subscriber mehr vorhanden ist, beendet er sich selbst. Das ist der wichtigste und direkteste Lifecycle-Unterschied.

### FTX

Mini_OS trennt Decoder-Aktivität und Worker-Lebensdauer nicht vollständig: `exit()` beendet die Decoder-Sitzung, aber nicht den Worker und nicht dessen Queue/Mutexes.

ATS Mini Dev trennt beides sauberer. Ein Stop-Request weckt den blockierten Worker über die Queue. Der Worker signalisiert den Abschluss, beendet sich selbst, und erst danach löscht der aufrufende Code die gemeinsam genutzten Ressourcen. Ein Timeout führt bewusst dazu, dass Ressourcen nicht freigegeben werden, solange ein Task-Ende nicht bestätigt ist.

### Netzwerk-Datenworker

Mini_OS startet News und Wetter lazy über `WifiClient::startDataWorkers()`, beendet diese aber nicht in `WifiClient::suspend()`. Damit kann WLAN suspendiert sein, während Datenworker weiterlaufen und periodisch prüfen.

ATS WeatherService besitzt einen expliziten Stop-Pfad. Für News wurde in den hier geprüften ATS-Modulen kein entsprechender Vergleichsworker gefunden; keine Aussage über andere/ältere Implementierungen außerhalb des untersuchten Branches.

## 4. Speicher- und Stabilitätsbewertung

FreeRTOS-Tasks benötigen eigenen Stack und Task-Control-Block. Dynamisch erzeugte Queues und Semaphoren belegen zusätzliche Ressourcen. Ein inaktiver Worker ist nicht kostenlos, nur weil er gerade auf eine Queue wartet.

Aus dem Quellcode lässt sich aber nicht ableiten, dass diese Worker tatsächlich den früheren Neustart ausgelöst haben. Es fehlen insbesondere:
- Reset-Grund und zeitlicher Verlauf der Neustarts,
- freier interner Heap und größter zusammenhängender Block,
- freier PSRAM,
- Stack-High-Water-Mark pro Worker,
- Task-/Queue-Zustand vor und nach dem Verlassen der Decoder,
- kontrollierter Vorher/Nachher-Gerätetest.

Mini_OS besitzt bereits einen MemoryManager mit Reset-Grund, Heap-/Max-Block-Berichten und Allokationsstatistiken. Das sollte im Audit genutzt und um Task-Stack- und Lifecycle-Messpunkte ergänzt werden.

## 5. Empfohlener Umbauplan für Mini_OS

Noch **nicht umgesetzt**. Zunächst nur die geplante Reihenfolge:

- [ ] **Phase 1 – AudioCaptureService:** Lifecycle-Mutex, gespeichertes Task-Handle und Subscriber-Count-/Snapshot-Prüfung ergänzen. Worker nur beim ersten Subscriber starten; bei dauerhaft 0 Subscriber kontrolliert selbst beenden. Race zwischen neuem Subscriber und Shutdown absichern.
- [ ] **Phase 2 – FtxDecoderService:** Stop-Request + Queue-Wakeup + Completion-Semaphor wie ATS Mini Dev. Engine und dynamische Decoder-Puffer freigeben; erst nach bestätigtem Worker-Ende Queue und Mutexes löschen. Bei Timeout Ressourcen behalten und Fehler protokollieren.
- [ ] **Phase 3 – CwDecoderService:** Bestehende Subscriber-/Mutex-Synchronisation auf Lebensdauer prüfen. CW benötigt keinen eigenen Task, soll aber Audio-Capture korrekt mitbenutzen und verlassen.
- [ ] **Phase 4 – WeatherService:** Stop-Flag, Completion-Semaphor und kontrollierten Task-Ende-Pfad ergänzen. WifiClient soll den Worker bei WLAN-Suspend nur dann stoppen, wenn fachlich sicher; bei Wiederaufnahme erneut starten.
- [ ] **Phase 5 – NewsService:** Stop-Flag und Completion-Semaphor ergänzen. Feed-Worker bei deaktiviertem Dienst bzw. passendem Netzwerk-Lifecycle sauber stoppen. Worker-Instanz und globale Zustände auf Re-Start-Sicherheit prüfen.
- [ ] **Phase 6 – Messungen:** MemoryManager um Task-Stack-High-Water-Mark, Task-Zahl sowie Lifecycle-Events ergänzen. Vor/nach Worker-Start und -Stop Heap, Max-Block und PSRAM protokollieren.
- [ ] **Phase 7 – Regression:** Radio-Grundbetrieb, CW, FTX, WLAN-Suspend/Resume, Wetter und News einzeln sowie in wechselnder Reihenfolge testen. Mehrfaches Enter/Exit und schnelles Umschalten ausdrücklich prüfen.
- [ ] **Phase 8 – Stabilitätstest:** Längere Laufzeit und wiederholte Funktionswechsel; Reset-Gründe und Speicherwerte vergleichen.

## 6. Sicherheitsregeln für die spätere Implementierung

- Niemals einen Task von außen hart löschen, solange er möglicherweise Mutex/Engine/Ressourcen hält. Bevorzugt kooperativer Stop-Request und Selbstlöschung.
- Queue/Mutex/Semaphor erst freigeben, wenn das Worker-Ende sicher bestätigt wurde.
- Bei Timeout keine gemeinsam genutzten Ressourcen freigeben; Fehler und Speicherzustand protokollieren.
- Handle nach bestätigtem Ende auf `nullptr` setzen.
- Task-Start muss bei Fehlern alle bereits angelegten Ressourcen zurückrollen.
- Wiederholte `begin()`-/ `exit()`-Aufrufe müssen idempotent und race-sicher sein.
- WLAN-Suspend darf keine Funktionalität stilllegen, die weiterhin gebraucht wird. News/Wetter müssen nach Resume wieder startbar sein.
- Keine Funktionen aus dem Hauptloop unnötig in eigene Tasks verlagern. Ziel ist weniger unnötige Parallelität, nicht mehr Tasks.

## 7. Offene Fragen / nächste Arbeit

- [ ] Restliche Quellmodule und Header noch systematisch gegen Task-/Timer-/Callback-Muster prüfen; bisherige Inventur ist ein Zwischenstand, kein vollständiger Abschluss.
- [ ] `StationLogoClient`: Objekt-Lebensdauer während Lookup, parallele Updates, Mutex-/Logo-Puffer-Freigabe und Fehlerpfade genauer prüfen.
- [ ] `StorageDiscovery`: Spitzenbedarf durch `std::vector<String>` und Dateisystem-Operationen bewerten.
- [ ] Prüfen, ob News-/Weather-Worker durch globale Singleton-Instanzen oder WifiClient-Lifecycle mehrfach gestartet werden können.
- [ ] Prüfen, ob die in Mini_OS genutzten Stack-Größen in Bytes der verwendeten ESP-IDF-/Arduino-Core-Version entsprechen und ob High-Water-Mark-Daten verfügbar sind.
- [ ] Reset-Logs des Nutzers mit den MemoryManager-Messungen korrelieren, sobald verfügbar.

## 8. Durchgeführte Arbeiten und Status

- [x] Mini_OS-Start-/Loop-Datei und zentrale Worker-Dateien geprüft.
- [x] Erste zusätzliche Modulgruppe geprüft: FM-FFT, FM-Panorama, Live-Panorama, WiFiScanner, TcpRemoteService, FileManager, StorageDiscovery, EiBiService und StationLogoClient.
- [x] Zusätzlichen kurzlebigen `stationLogo`-FreeRTOS-Worker identifiziert und dokumentiert.
- [x] Mini_OS Audio-, CW-, FTX-, News-, Weather-, WifiClient- und MemoryManager-Lifecycle geprüft.
- [x] ATS Mini Dev Audio-, FTX-, NAVTEX-, RTTY- und Weather-Lifecycle als Referenz geprüft.
- [x] Relevante Blob-SHAs und Branches für die geprüften Dateien festgehalten.
- [x] Architekturunterschiede und priorisierten Umbauplan dokumentiert.
- [ ] Vollständige Inventur aller übrigen Module abgeschlossen.
- [ ] Codeänderungen umgesetzt.
- [ ] Build/Hardwaretest durchgeführt.

**Build-/CI-Status:** Kein Build gestartet, keine GitHub Actions gestartet, kein Flash durchgeführt. Der Nutzer startet Builds selbst.

## Referenzen

- Mini_OS: https://github.com/firetvstick2k2-afk/Mini_OS/tree/dev/first-build-preparation
- ATS Mini Dev: https://github.com/firetvstick2k2-afk/ats-mini-dev/tree/development
- ESP-IDF FreeRTOS Task-Erzeugung und dynamische Stack-/TCB-Allokation: https://docs.espressif.com/projects/esp-idf/en/release-v5.2/esp32/api-reference/system/freertos_idf.html
- ESP-IDF FreeRTOS Task-Löschung und kooperative Lifecycle-Hinweise: https://docs.espressif.com/projects/esp-idf/en/v4.4.4/esp32/api-guides/freertos-smp.html


## 0b. Bluetooth-/BLE-Abgleich (2026-12-21)

**Anlass:** Der Nutzer weist darauf hin, dass Bluetooth praktisch nicht genutzt wird und vermutet, dass Mini_OS Bluetooth möglicherweise gar nicht integriert hat.

### Mini_OS – bisheriger Befund

- In der zentralen Firmware-Datei `firmware/ats-mini-os/ats-mini-os.ino` gibt es keinen Bluetooth- oder BLE-Startaufruf und keinen Bluetooth-Header in der Include-Liste.
- Die rekursive Dateiliste des Branches `dev/first-build-preparation` enthält keine Bluetooth-/BLE-spezifisch benannten Quell- oder Headerdateien.
- Im geprüften `setup()` ist kein Gegenstück zu ATS `bleInit()` erkennbar.
- Das ist ein belastbarer Hinweis darauf, dass Bluetooth derzeit **nicht als eigener Firmware-Dienst in den sichtbaren Mini_OS-Bootpfad integriert ist**. Es ist aber noch keine vollständige Aussage darüber, ob die zugrunde liegende ESP32-/Arduino-Plattform Bluetooth-Funktionen grundsätzlich mitkompiliert oder ob irgendein allgemeiner Framework-Baustein Bluetooth indirekt initialisiert. Dafür müssten Build-Konfiguration und alle Abhängigkeiten abschließend geprüft werden.

### ATS Mini Dev – tatsächlicher BLE-Pfad

Quellstand `ats-mini/BleMode.cpp`, Blob `ebda9d6a0528b7bfa3a599ddf089dda98b5b2bda`:

- `bleInit(bleMode)` ruft zuerst `bleStop()` auf und beendet damit einen zuvor gestarteten BLE-UART- oder BLE-HID-Dienst.
- Bei `BLE_UNPAIR_ALL` wird der BLE-Store bei Bedarf initialisiert, gelöscht, der Controller deaktiviert und der Modus auf `BLE_OFF` gesetzt.
- Bei einem Modus ungleich `BLE_OFF` wird der BLE-Controller aktiviert.
- `BLE_ADHOC` startet `BLESerial.begin(RECEIVER_NAME)` (BLE-UART-Peripherie).
- `BLE_HID` startet `BLEHid.begin(RECEIVER_NAME)` (BLE-HID-Central).
- `BLE_OFF` startet keinen BLE-Dienst; ein bereits initialisierter Controller wird deaktiviert.
- Die tatsächliche Funkaktivität in ATS hängt somit vom übergebenen `bleModeIdx` ab. Der bloße Aufruf von `bleInit()` bedeutet nicht automatisch, dass BLE dauerhaft aktiv sendet.

### Bewertung für den Stabilitätsvergleich

Bluetooth ist aktuell **kein erkennbarer Mini_OS-Worker-Kandidat** und wird deshalb nicht als Umbauaufgabe aufgenommen. Der ATS-BLE-Code ist ein eigener, modusabhängiger Funkpfad; er ist nicht mit den Audio-/Decoder-/News-/Weather-Workern gleichzusetzen. Falls Mini_OS Bluetooth nicht verwendet, gibt es keinen Grund, diesen Funktionsumfang für den Lifecycle-Umbau zu übernehmen.

### Geprüfte Quellstände

- Mini_OS `firmware/ats-mini-os/ats-mini-os.ino` — Blob `688820a6686f8d09967bdab81a30ea33bad00dbb`
- Mini_OS `firmware/ats-mini-os/sketch.yaml` — Blob `75185f748d97ae36c3fb0714b9911ac0e1915e8c`
- ATS Mini Dev `ats-mini/ats-mini.ino` — Blob `7e6080223c60184c54b2e540e22a1ad5b9d3bd80`
- ATS Mini Dev `ats-mini/BleMode.cpp` — Blob `ebda9d6a0528b7bfa3a599ddf089dda98b5b2bda`
- ATS Mini Dev `ats-mini/BleMode.h` — Blob `96d2ba21efa513f742c81d4d341d117c86312f02`

**Status:** Statischer Quellcode-Abgleich. Keine Codeänderung, kein Build, keine Actions, kein Flash.


## 9. Vertiefte Unterfunktionsanalyse – Zwischenstand (2026-12-21)

Diese Prüfung verfolgt die in der Bootsequenz genannten Aufrufe eine Ebene tiefer. Sie ist weiterhin Teil von Phase 1; die Gesamtinventur ist ausdrücklich **nicht abgeschlossen**.

### 9.1 Mini_OS – geprüfte Unterfunktionen

| Funktion | Tatsächlicher Ablauf / Ressourcen | Worker-/Lifecycle-Befund |
|---|---|---|
| `StorageDiscovery::begin()` | Prüft DATA-Partitionen an den erwarteten Adressen, akzeptiert nur eine deklarierte Partition mit Label `littlefs`, mountet ohne Formatierung und sucht rekursiv nach Anchor-Dateien (maximale Tiefe 4). Bei Treffer wird `/RDS` angelegt und `organizeRootLogos()` ausgeführt. | Kein eigener Task/Timer. Mount-/Dateisystemarbeit läuft synchron beim Boot. |
| `organizeRootLogos()` | Legt `/logos` an, sammelt Root-PNG-Kandidaten in `std::vector<String>` (max. 64), kopiert über einen 512-Byte-Stackpuffer in temporäre Dateien, prüft Bytezahl und installiert per Rename/Backup. Sucht anschließend alte PI-Varianten und entfernt sie. | Kein eigener Worker. Temporäre dynamische Strings/Vektoren und Dateisystemobjekte können den Heap-Spitzenbedarf beim Boot erhöhen; tatsächlicher Peak ist noch zu messen. |
| `SettingsStore::begin()` | Öffnet Preferences im Namespace `settings` auf der dedizierten NVS-Partition `settings`. | Kein eigener Task. Der Preferences-Handle bleibt im aktuellen Bootpfad geöffnet; ein Aufruf von `end()` im normalen Ablauf wurde bisher nicht festgestellt. |
| `DisplayDriver::begin()` | Initialisiert Display, Rotation, Helligkeit und Theme; versucht anschließend einen 16-Bit-PSRAM-Sprite über `createSprite()` anzulegen. Bei Fehlschlag wird direkt auf das Display gerendert. | Kein eigener Task. Der erfolgreiche Sprite ist eine dauerhaft gehaltene PSRAM-Reservierung des globalen DisplayDriver-Objekts. |
| `RadioCore::begin()` / `TunerDriver::begin()` | Tunerstart erfolgt synchron: Audio-Mute/Amp-Pins setzen, Radio-LDO aktivieren, I²C-Pins konfigurieren, SI4735-Adresse erkennen, Radio-Setup und FM-Konfiguration durchführen. | In den geprüften Startpfaden kein eigener Task/Timer. Hardware-/Tunerinitialisierung läuft im Setup-Kontext. |
| `WifiClient::begin()` | Deaktiviert Persistenz/Auto-Reconnect, registriert einmalig zwei WiFi-Event-Callbacks, öffnet Preferences und lädt Netzwerke/News-Konfiguration. Setzt danach `started_ = false`; WLAN bleibt beim Boot offline. | Kein eigener Task im Modul. Event-Callbacks sind registriert, Funkstart erfolgt erst über `ensureStarted()`. |
| `WifiClient::ensureStarted()` / `startDataWorkers()` / `suspend()` | `ensureStarted()` aktiviert WLAN-Modus und Webserver bei Bedarf. `startDataWorkers()` startet News und Wetter lazy. `suspend()` stoppt Scanner, TCP-Remote, mDNS, Webserver und WLAN. | **Bestätigt:** Suspend beendet News-/Weather-Worker nicht. Diese bleiben eine offene Lifecycle-Abhängigkeit. |
| `TcpRemoteService::begin()` | Bindet Radio-, Memory-, Display-, Settings- und Encoder-Zeiger; Server-/Client-Verarbeitung erfolgt später über `update()`. | Kein eigener Task/Timer im geprüften Modul. |
| `StationLogoClient::begin()` / `update()` | `begin()` legt einen Mutex an. `update()` reserviert ein `LookupJob` mit `new(std::nothrow)` und startet `stationLogo` über `xTaskCreate(..., 8192, ..., nullptr)`. Der Worker führt Lookup aus, setzt `busy_ = false` und löscht sich selbst. | Kurzlebiger Worker ohne gespeichertes Task-Handle oder Completion-Semaphor. Fehler beim Taskstart räumt das Job-Objekt auf. Die globale Objektinstanz überlebt den Lookup; parallele Starts und Fehler-/Synchronisationspfade bleiben gesondert zu prüfen. |
| `MemoryManager::begin()` | Setzt den Manager einmalig aktiv, protokolliert Reset-Grund und erstellt einen Startbericht. Modul-/Allokations-Tabellen und Snapshot-Puffer sind statisch angelegt; `statsMux` ist ein statischer Port-Mux. Periodische Berichte erfolgen über `update()` aus dem Loop. | Kein eigener Task/Timer. `uxTaskGetStackHighWaterMark(nullptr)` misst in diesem Bericht den jeweils aufrufenden Task (Boot-/Loop-Kontext), nicht automatisch alle Worker-Stacks einzeln. |

### 9.2 ATS Mini Dev – geprüfte Unterfunktionen

| Funktion | Tatsächlicher Ablauf / Ressourcen | Worker-/Lifecycle-Befund |
|---|---|---|
| `diskInit()` | Prüft Storage-Version in Preferences. Bei erzwungenem Reset oder fehlgeschlagenem Mount wird LittleFS beendet/formatiert und erneut gemountet; danach wird die Storage-Version geschrieben. | Kein eigener Task. **Wichtiger Unterschied:** ATS kann beim fehlgeschlagenen Mount formatieren; Mini_OS führt in `StorageDiscovery` ausdrücklich keinen Formatversuch aus. |
| `logosInit()` | Legt `/logos` an, prüft den Verzeichnistyp und sammelt Root-PNGs in einem `std::vector<String>`; `splash.png` bleibt erhalten. Root-Dateien werden verschoben, vorhandene Ziele nicht überschrieben. | Kein eigener Task. Kandidatenvektor ist im Gegensatz zu Mini_OS nicht auf 64 Einträge begrenzt. |
| `dabLogoBegin()` | Ruft `begin()` auf der globalen `globalDabLogoClient`-Instanz auf; dort wird ein Mutex erstellt und der Logo-Storage-Status gelesen. | Noch kein Lookup-Task beim Begin. Spätere Lookups starten jedoch ebenfalls einen kurzlebigen `stationLogo`-Task mit 8192 Stack-Einheiten, dynamischem Job-Objekt, ohne gespeichertes Handle/Completion. **ATS ist hier kein Lifecycle-Vorbild gegenüber Mini_OS.** |
| `memoriesInit()` | Erstellt einen statischen Mutex via `xSemaphoreCreateMutexStatic` und reserviert den Memory-Array dynamisch über `ps_calloc`. | Kein eigener Task. PSRAM-Array bleibt als globale Speicherressource bestehen; Fehler-Rollback bei fehlgeschlagener Array-Allokation ist gesondert zu bewerten. |
| `patchesInit()` | Erstellt einen dynamischen Mutex, entfernt temporäre Patchdateien der Slots 1–3 und setzt eine ungültige Auswahl auf Default zurück (inkl. Settings-Speicherung). | Kein eigener Task. Spätere Patch-Uploads/Anwendung besitzen eigene Heap-/Mutex-Pfade; diese sind noch nicht vollständig inventarisiert. |
| `netInit()` | Führt zuerst `netStop()` aus, registriert WiFi-Event-Callbacks einmalig und aktiviert je nach Modus AP/STA. Bei Verbindungsmodus folgen Verbindung und bis zu zehn NTP-Versuche mit je 500 ms Wartezeit. Außer bei `NET_SYNC` wird `webInit()` aufgerufen und mDNS gestartet. | Netzwerkstart ist teilweise synchron/blockierend. `webInit()` startet einen `AsyncWebServer`; dessen asynchrone Netzwerk-/Callback-Infrastruktur ist zusätzlicher Laufzeitaufwand und nicht mit einem im Anwendungscode explizit erzeugten FreeRTOS-Worker gleichzusetzen. Bei `NET_OFF` wird WiFi nicht aktiviert. |
| `initVfo()` | Aufruf ist in `setup()` vorhanden. Eine lokale Definition konnte in den bisher geprüften ATS-Quellen nicht gefunden werden. | **Offen:** Definition bzw. externe Abhängigkeit lokalisieren, bevor VFO-Initialisierung und mögliche Ressourcen-/Callback-Nebenwirkungen bewertet werden. |

### 9.3 Konsequenzen für die weitere Inventur

- Mini_OS und ATS unterscheiden sich bei Storage-Fehlerpfaden deutlich: Mini_OS entdeckt und mountet ohne Formatierung; ATS kann LittleFS formatieren und erneut mounten.
- Beide StationLogoClient-Implementierungen erzeugen einen kurzlebigen Worker ohne Handle/Completion. Der ATS-Code darf hier nicht als Verbesserung angenommen werden.
- Mini_OS' vorhandene MemoryManager-Berichte liefern derzeit keinen automatischen Stack-High-Water-Mark pro Worker. Für Phase 5 ist eine gezielte Task-Auflistung bzw. workerbezogene Messung erforderlich.
- Die asynchrone Infrastruktur des ATS-Webservers und die WiFi-/mDNS-Initialisierung müssen in der tatsächlichen Aktivitätslandkarte getrennt von expliziten Anwendungs-Tasks geführt werden.
- `initVfo()` bleibt bis zur Lokalisierung der Definition offen.

### 9.4 Status dieser Prüfrunde

- [x] Mini_OS StorageDiscovery und Logo-Organisation bis in die Implementierung verfolgt.
- [x] Mini_OS SettingsStore, DisplayDriver, RadioCore/TunerDriver, WifiClient, TcpRemoteService, StationLogoClient und MemoryManager vertieft geprüft.
- [x] ATS diskInit, logosInit, dabLogoBegin, memoriesInit, patchesInit und netInit vertieft geprüft.
- [x] ATS StationLogoClient mit Mini_OS verglichen; gleicher Grundtyp eines kurzlebigen Tasks ohne Completion festgestellt.
- [x] ATS `initVfo()`-Definition in `Menu_german.cpp.src` lokalisiert; Build-Kopierschritt verifiziert.
- [ ] Weitere globale Konstruktoren, Timer, Callback-Lebensdauern und alle restlichen Module beider Projekte prüfen.
- [ ] Tatsächlich aktive Dienste nach abgeschlossenem Boot vollständig erfassen.

**Unverändert:** Keine Firmware-Codeänderung, kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest.


## 9.5 Weitere Mini_OS-Module – Interrupts, Mutexes und Loop-Verarbeitung (2026-12-21)

| Modul | Tatsächlicher Befund | Lifecycle-/Ressourcenbewertung |
|---|---|---|
| `BootDiagnostics` | `begin()` erstellt bei Bedarf einen dynamischen FreeRTOS-Mutex. Die Logdatei wird synchron geöffnet/geschrieben; Schreibzugriffe nehmen den Mutex mit Timeout. | Kein eigener Task/Timer. Der Mutex ist eine zusätzliche dauerhaft gehaltene Ressource. |
| `EncoderInput` | `begin()` registriert zwei GPIO-Interrupts (A/B). ISR-Handler greifen über einen globalen Zeiger auf die globale Encoder-Instanz zu; Ereignisse werden anschließend in `update()` im Loop verarbeitet. | Zwei Hardware-Interrupt-Callbacks, kein eigener FreeRTOS-Task/Timer. Callback-/Objektlebensdauer ist an die globale Instanz gebunden. |
| `CwDecoderService` | Erstellt beim ersten `begin()` einen Mutex, initialisiert den Decoder und registriert sich beim gemeinsamen AudioCaptureService. `exit()` unsubscribed; kein eigener Task. | Mutex bleibt nach `exit()` bestehen; CW hängt am Audio-Capture-Worker. Subscriber-Kontext und Mutex-Lebensdauer sind relevant. |
| `FmAudioFftService` | Registriert einen AudioCapture-Callback. Sample-Ringbuffer, Waterfall und geglättete Bins sind Service-Member; FFT-Berechnung läuft in `update()`/ `processFrame()` im Hauptloop. | Kein eigener Task/Timer; Callback wird beim Exit entfernt. |
| `WifiScanner` | Verwendet den asynchronen WLAN-Treiberscan und pollt dessen Status über `update()`; `stop()` beendet/entfernt den Scan. | Kein selbst erzeugter Task im Modul; Treiberinterne Asynchronität bleibt als Plattformverhalten zu unterscheiden. |
| `FileManager` | `begin()` übernimmt nur den Storage-Ready-Status. Dateiliste, Kopieren, Verschieben und Löschen erfolgen synchron; Kopieren nutzt einen lokalen 512-Byte-Puffer und temporäre Datei. | Kein eigener Task/Timer. Dateioperationen und dynamische `String`-Pfade laufen im Aufruferkontext. |
| `LittleFsStore` | Kleine Mount-Hilfsfunktion mit `LittleFS.begin(false,...)`; keine Task-/Timer-Erzeugung. | Kein eigener Worker. Aufruf-/Nutzungsstellen werden im weiteren globalen Abhängigkeitscheck noch abgeglichen. |
| `ClockService`, `PerformanceManager`, `PartitionDiagnostics`, `MoonCalendar`, `BandManager`, `ScanService`, `SeekService`, `FrequencyKeypad`, `ThemeManager` | In den geprüften Implementierungen keine Treffer für FreeRTOS-Task-/Software-Timer-Erzeugung, dynamische `new`-/malloc-Allokation oder eigene Callback-Registrierung. | Vorläufig kein eigener Worker-Kandidat; verbleibende indirekte Treiber-/Bibliotheksnebenwirkungen werden im Gesamtcheck berücksichtigt. |

**Hinweis zu Zeitfunktionen:** Die Nutzung von `millis()` oder `esp_timer_get_time()` zur Zeitmessung ist nicht automatisch ein FreeRTOS- oder ESP-Software-Timer. In den geprüften Audio-/Loop-Pfaden wurde dadurch kein zusätzlicher Timer-Callback-Worker angelegt.

### Ergänzte Prüfpunkte

- [x] BootDiagnostics-Mutex und synchronen Dateizugriff geprüft.
- [x] Encoder-GPIO-Interrupts und globalen Callback-Zeiger geprüft.
- [x] CW-Mutex und Subscriber-Lifecycle geprüft.
- [x] FM-FFT-Callback und Loop-basierte Berechnung geprüft.
- [x] WifiScanner-Treiber-Asynchronität von eigenem Task unterschieden.
- [x] FileManager und weitere kleine System-/Radio-Module auf Task-/Timer-Muster geprüft.
- [ ] Alle indirekten Bibliotheks-/Treiber-Tasks und Callback-Registrierungen abschließend erfassen.


## 9.6 Globale Initialisierung vor `setup()` und offene ATS-VFO-Auflösung (2026-12-21)

### ATS Mini Dev – globale Objekte und Netzwerkmodul

Die globale Initialisierung wurde anhand von `ats-mini/ats-mini.ino` und `ats-mini/Network.cpp` weiter eingegrenzt:

| Ort | Globale/statische Objekte oder Zustände | Einordnung |
|---|---|---|
| `ats-mini.ino` | `Rotary encoder`, `ButtonTracker pb1`, `LGFX tft`, `LGFX_Sprite spr(&tft)`, `SI4735_fixed rx` | Hardware-/UI-Objekte werden vor `setup()` konstruiert. Die tatsächlichen Konstruktor-Nebenwirkungen (Heap, Mutex, Treiberstart, Timer) müssen in den jeweiligen Klassen bzw. Bibliotheken noch verifiziert werden. |
| `ats-mini.ino` | Mehrere globale Zeit-/Statuswerte, darunter Initialisierungen mit `millis()` | Das sind zunächst gespeicherte Zeitmarken, keine eigenständigen Software-Timer. Der Wert wird bereits während globaler Initialisierung abgefragt; tatsächliche Laufzeitwirkung ist im Kontext des Plattformstarts zu beurteilen. |
| `Network.cpp` | `WiFiMulti wifiMulti`, `WiFiUDP ntpUDP`, globale `String`-Loginfelder und zahlreiche statische Status-/Request-Variablen | Zusätzliche globale Netzwerkobjekte und globale String-Objekte. Ihre Konstruktoren sowie die Bibliotheks-internen Ressourcen sind noch zu prüfen. |
| `Network.cpp` | WiFi-Event-Callbacks werden in `netInit()` registriert; Registrierung wird über einen einmaligen Status geschützt | Callback-Registrierung erfolgt zur Laufzeit in der Netzwerkinitialisierung, nicht allein durch die globale Deklaration. |

### Mini_OS – globale Service-Instanzen

Die zentrale Datei `firmware/ats-mini-os/ats-mini-os.ino` enthält vor `setup()` globale Instanzen unter anderem von `PerformanceManager`, `ClockService`, `EiBiService`, `RadioCore`, `MemoryService`, `ScanService`, `SeekService`, `DisplayDriver`, `SettingsStore`, `EncoderInput`, `FrequencyKeypad`, `AudioCaptureService`, `CwDecoderService`, `FtxDecoderService`, `FmAudioFftService`, `WifiClient`, `TcpRemoteService`, `NewsService`, `WeatherService` und `StationLogoClient`.

Diese Instanzen bestehen grundsätzlich über die gesamte Firmware-Laufzeit. Die globale Deklaration allein beweist jedoch weder, dass ihre Konstruktoren Ressourcen reservieren, noch dass Worker gestartet werden. Für die endgültige Bewertung sind die jeweiligen Konstruktoren und die von ihnen aufgerufenen Bibliotheks-/Treiberkonstruktoren zu prüfen. Insbesondere ist zu unterscheiden zwischen:
- bloßer Initialisierung von Memberwerten,
- dynamischen Allokationen bzw. Mutex-/Queue-Erzeugung im Konstruktor,
- Hardware-/Treiberinitialisierung,
- Callback-/Timer-Registrierung,
- tatsächlichem Start eines FreeRTOS-Tasks.

### Offener Punkt: ATS `initVfo()`

Der Aufruf `initVfo()` ist in `setup()` von `ats-mini.ino` vorhanden. In der Hauptdatei sowie den zusätzlich geprüften Dateien `Common.h`, `Utils.cpp`, `Storage.cpp`, `Memories.cpp`, `Patches.cpp`, `Rotary.cpp` und `Button.cpp` wurde keine Definition gefunden. Auch die GitHub-Code-Suche für das Repository lieferte keinen Treffer.

Das ist noch kein Beweis für eine fehlende Implementierung: Möglich bleiben eine andere, noch nicht geprüfte Quelldatei, ein generiertes/externes Include oder eine Bibliotheksabhängigkeit. Bis die Definition eindeutig lokalisiert ist, bleiben VFO-Initialisierung und mögliche Nebenwirkungen offen. Keine Änderung am ATS-Repository.

### Status dieser Prüfrunde

- [x] Globale Objektdeklarationen in der ATS-Hauptdatei erfasst.
- [x] Globale Netzwerkobjekte und einmalige WiFi-Callback-Registrierung in `Network.cpp` erfasst.
- [x] Globale Service-Instanzen in der Mini_OS-Hauptdatei erfasst.
- [x] `initVfo()`-Aufruf bestätigt und zusätzliche lokale Suchstellen ohne Definition geprüft.
- [ ] Konstruktor-Nebenwirkungen der globalen ATS- und Mini_OS-Objekte bis zu den Bibliotheks-/Treiberklassen prüfen.
- [x] `initVfo()`-Definition in `Menu_german.cpp.src` gefunden und Build-Einbindung nachvollzogen; nur externe Bibliotheksinternas bleiben offen.
- [ ] Callback-, Timer- und Task-Erzeugung durch globale Konstruktoren bzw. Bibliotheken vollständig ausschließen oder dokumentieren.
- [ ] Tatsächlich aktive Dienste nach abgeschlossenem Boot vollständig erfassen.

**Unverändert:** Keine Firmware-Codeänderung, kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest.


## 9.7 Konstruktor-Nebenwirkungen globaler Objekte – erste Detailrunde (2026-12-21)

### Mini_OS: globale Services und Ressourcen erst bei explizitem Start

Die zentralen Service-Header und Implementierungen wurden auf explizite Konstruktoren sowie Task-/Mutex-/Queue-/Timer-Erzeugung geprüft. Für die folgenden Klassen ist in den geprüften Dateien kein eigener Konstruktor mit sichtbarer Ressourcen- oder Worker-Erzeugung deklariert; die Ressourcen entstehen stattdessen in den expliziten `begin()`-/Aktivierungspfaden:

| Globale Instanz / Klasse | Vor `setup()` bzw. Konstruktorbefund | Tatsächlicher Ressourcenstart |
|---|---|---|
| `PerformanceManager`, `ClockService`, `EiBiService` | Kein expliziter ressourcenbehafteter Konstruktor in den geprüften Headern. | CPU-Policy, Zeit-/Schedule-Verarbeitung und HTTP-Download werden über `begin()`/`update()` bzw. Download-Anforderung aktiviert. `EiBiService::begin()` prüft zunächst nur Storage/Dateiverfügbarkeit. |
| `RadioCore` / `TunerDriver` | `RadioCore` enthält einen normalen `TunerDriver`-Member; keine sichtbare Konstruktor-Hardwareinitialisierung. | Hardware-/I²C-/SI4735-Initialisierung erfolgt erst in `RadioCore::begin()` → `TunerDriver::begin()`. |
| `MemoryService`, `SettingsStore` | Keine explizite Konstruktorinitialisierung von Preferences/Storage in den geprüften Klassen. | NVS-/Preferences-Handles werden in `begin()` geöffnet. `SettingsStore::end()` existiert als expliziter Freigabepfad; die tatsächliche Nutzung ist separat nachzuverfolgen. |
| `ScanService`, `SeekService`, `FrequencyKeypad` | Keine eigene Task-/Timer-/Heap-Erzeugung in den geprüften Klassen; Zustände sind Member. | Scan/Seek laufen als Zustandsmaschinen über Start-/Tick-/Update-Aufrufe, nicht als eigene Worker-Tasks. |
| `EncoderInput` | Kein sichtbarer Konstruktor mit Interruptregistrierung. | GPIO-Interrupts werden erst in `EncoderInput::begin()` registriert; Ereignisse werden anschließend im Loop verarbeitet. |
| `DisplayDriver` | Die globale Instanz enthält ein `Device`-Objekt und ein `LGFX_Sprite`-Objekt, das auf das Device verweist. Der Sprite-Konstruktor allein belegt noch keinen Framebuffer. Der eingebettete benutzerdefinierte `LGFX`-Konstruktor konfiguriert Bus-/Panel-Strukturen, startet aber nicht sichtbar den Displaybus. | Hardware-Init erfolgt in `DisplayDriver::begin()`; dort werden Display initialisiert und der 16-bit-PSRAM-Sprite via `createSprite()` reserviert. Bei Fehlschlag wird direkt gerendert. |
| `AudioCaptureService` | Statische `portMUX_TYPE`-Initialisierung und festes Subscriber-Array; keine dynamische Queue/Mutex-/Task-Erzeugung im Konstruktor/Header. | Audio-Task wird erst über `begin()` erzeugt. Subscriber-Start/Stop-Lifecycle bleibt ein späteres Umbauthema. |
| `CwDecoderService` | Kein sichtbarer ressourcenbehafteter Konstruktor. | Decoder-Mutex und Decoderinitialisierung entstehen in `begin()`; Audio-Subscription erfolgt im Aktivierungspfad. |
| `FtxDecoderService` | Member-Handles starten als null; Decoder-/Result-Puffer sind Member bzw. feste Arrays. | Queue, zwei Mutexes und Task werden in `begin()` erzeugt; Decoderinitialisierung/Subscription folgt im `enter()`-Pfad. |
| `WifiClient` | Kein sichtbarer ressourcenbehafteter Konstruktor; globale Instanz allein startet WLAN nicht. | WiFi-Event-Callbacks werden erst in `WifiClient::begin()` einmalig registriert; Preferences werden dort geöffnet. WLAN bleibt laut Bootpfad zunächst offline. |
| `NewsService` | Keine explizite Worker-Konstruktorlogik; zusätzlich existieren namespaceweite Zustandsvariablen, `portMUX_TYPE`-Muxes und ein `workerInstance`-Zeiger. | Worker wird erst über `NewsService::begin()` erzeugt. Die namespaceweiten Statusvariablen sind jedoch global und nicht an eine einzelne Objektinstanz gebunden – wichtig für Instanz-/Wiederstartanalyse. |
| `WeatherService` | Kein sichtbarer Workerstart im Konstruktor; Einstellungen werden erst bei Bedarf geladen. | `begin()` lädt Einstellungen und startet nur bei gültiger Postleitzahl den Task. Der Preferences-Handle in `loadSettings()` ist lokal und wird nach dem Lesen explizit geschlossen. |

**Wichtige Einordnung:** Die Prüfung deckt die sichtbaren Klassenimplementierungen ab. Implizite Compiler-Konstruktoren, Memberkonstruktoren aus Arduino-/ESP-IDF-/LovyanGFX-Bibliotheken und deren interne Allokationen können ohne Bibliotheksquellcode bzw. Messung nicht vollständig ausgeschlossen werden.

### ATS Mini Dev: tatsächliche globale Konstruktor-Nebenwirkungen

| Globales Objekt | Sichtbarer Konstruktorbefund | Einordnung |
|---|---|---|
| `Rotary encoder` | `Rotary::Rotary(...)` ruft bereits im Konstruktor `pinMode()` für beide Encoderpins auf und initialisiert den Zustand. | **Hardware-GPIO-Konfiguration vor `setup()`**. Kein eigener Task/Timer und keine sichtbare dynamische Allokation im Konstruktor. Plattform-/Arduino-Init-Reihenfolge als gesonderten Prüfpunkt festhalten. |
| `ButtonTracker pb1` | Konstruktor ruft `reset()`; dieses setzt Zustände und liest `millis()`. | Früher Zeitstempel im globalen Konstruktor; kein Task/Timer/Heap-Worker. Bedeutung des frühen `millis()`-Werts ist gering, aber dokumentiert. |
| `LGFX tft` | Benutzerdefinierter Konstruktor konfiguriert Bus- und Panel-Objekte und verbindet sie. Kein sichtbarer Busstart oder Display-Framebuffer im Konstruktor. | Hardwareinitialisierung erfolgt später durch `tft.init()` in `setup()`. Bibliotheksinterne Konstruktor-Allokationen sind nicht abschließend verifiziert. |
| `LGFX_Sprite spr(&tft)` | Sprite-Objekt wird global mit Gerätezeiger konstruiert. | Framebuffer wird erst später über `createSprite()` in `setup()` reserviert (PSRAM angefordert). |
| `SI4735_fixed rx` | Abgeleitete Klasse ohne eigenen Konstruktor in der geprüften Headerdatei. | Hardware-/I²C-Setup erfolgt erst im Setup-Pfad. Konstruktorverhalten der externen SI4735-Basisklasse bleibt bibliotheksabhängig. |
| Netzwerkobjekte | `WiFiMulti wifiMulti`, `AsyncWebServer server(80)`, `WiFiUDP ntpUDP`, `NTPClient ntpClient(ntpUDP,...)` sind globale Objekte in `Network.cpp`. | Sie werden vor `setup()` konstruiert. Sichtbarer eigener Taskstart ist in den Deklarationen nicht vorhanden; interne Allokationen/Registrierungen der externen Bibliotheken sind noch nicht verifiziert. Der AsyncWebServer ist eine wichtige asynchrone Laufzeitkomponente, sobald `webInit()` ihn startet. |
| globale Login-`String`s | `loginUsername` und `loginPassword` werden global leer initialisiert. | Keine sichtbare Nutzdatenallokation im Initialwert; spätere String-Zuweisungen können Heap belegen. |

### Neue Lifecycle-Hinweise

- Die globale Mini_OS-`DisplayDriver`-Instanz hält bereits das Display-/Sprite-Objekt über die gesamte Laufzeit; der große Sprite-Framebuffer wird aber erst im expliziten Display-`begin()` angefordert.
- Mini_OS AudioCapture-/FTX-/CW-/News-/Weather-Ressourcen werden nicht allein durch die globale Deklaration gestartet. Ihre Erzeugung liegt in expliziten Aktivierungspfaden. Das löst nicht die bereits bekannten Probleme mit Worker-Stop/Completion.
- ATS besitzt mindestens zwei klar sichtbare globale Konstruktor-Nebenwirkungen: GPIO-Konfiguration im Rotary-Konstruktor und `millis()`-Abfrage im ButtonTracker-Konstruktor.
- ATS erzeugt außerdem globale Netzwerkobjekte einschließlich `AsyncWebServer`; die tatsächlichen internen Bibliothekskosten bleiben zu verifizieren. Deshalb darf aus dem sichtbaren Quellcode allein kein pauschaler Speicherverbrauch abgeleitet werden.

### Status dieser Prüfrunde

- [x] Mini_OS-Serviceklassen auf explizite Konstruktoren und offensichtliche Task-/Queue-/Mutex-Erzeugung geprüft.
- [x] AudioCapture-, CW- und FTX-Ressourcenpfade zwischen globaler Konstruktion und `begin()` getrennt.
- [x] DisplayDriver-Device-/Sprite-Lebensdauer bis zur PSRAM-Allokation in `begin()` verfolgt.
- [x] WifiClient-Callbackregistrierung und Preferences-Start als Laufzeitaktion identifiziert.
- [x] News-/Weather-Workerstart von globaler Objektkonstruktion getrennt.
- [x] ATS Rotary-Konstruktor: GPIO-Konfiguration vor `setup()` festgestellt.
- [x] ATS ButtonTracker-Konstruktor: `millis()`-Abfrage dokumentiert.
- [x] ATS LGFX-Konstruktor: Bus-/Panel-Konfiguration von späterem `tft.init()` getrennt.
- [x] ATS globale Netzwerkobjekte einschließlich AsyncWebServer/NTPClient erfasst.
- [ ] Externe Bibliothekskonstruktoren (LovyanGFX, AsyncWebServer, WiFiUDP/WiFiMulti/NTPClient, SI4735) auf interne Allokationen/Timer/Tasks prüfen.
- [ ] Restliche Mini_OS- und ATS-Objekte sowie indirekte Memberkonstruktoren vervollständigen.
- [x] `initVfo()`-Definition in `Menu_german.cpp.src` lokalisiert.
- [ ] Aktive Tasks/Dienste nach abgeschlossenem Boot vollständig erfassen.

**Unverändert:** Keine Firmware-Codeänderung, kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest.

## Externe Bibliotheken und Build-Manifest – Fortschritt 2026-12-21

### Manifestvergleich

- Mini_OS `firmware/ats-mini-os/sketch.yaml`, Blob `75185f748d97ae36c3fb0714b9911ac0e1915e8c`: Das Manifest pinnt die ESP32-Plattform auf `esp32:esp32 3.3.12`, enthält aber keinen expliziten `libraries:`-Block.
- ATS Mini Dev `ats-mini/sketch.yaml`, Blob `36ff02e8ff01b07ac52f90b1873ea266eefd0ed1`: Neben derselben ESP32-Plattform sind die Bibliotheken samt Versionen explizit aufgeführt: PU2CLR SI4735 2.1.8, LovyanGFX 1.2.32, Async TCP 3.5.0, ESP Async WebServer 3.12.1, NTPClient 3.2.1 und ArduinoJson 7.4.2.

**Einordnung:** Im Mini_OS-Manifest ist die Bibliotheksauflösung nicht in derselben Weise reproduzierbar festgehalten wie in ATS Mini Dev. Daraus folgt nicht, dass Mini_OS diese Bibliotheken nicht verwendet oder dass zur Laufzeit andere Versionen geladen werden; die tatsächlich verwendete Auflösung muss anhand der Build-Umgebung bzw. eines späteren Nutzer-Builds verifiziert werden. Keine Build-Aktion wurde gestartet.

### Externe Konstruktoren – Quellcodegrenze

- ATS `ats-mini/Network.cpp`, Blob `90a305d8dba225ab33745bb99184b76273b97fb0`: globale Objekte `WiFiMulti wifiMulti`, `AsyncWebServer server(80)`, `WiFiUDP ntpUDP` und `NTPClient ntpClient(ntpUDP, "pool.ntp.org")` sind bestätigt. Ihre Deklarationen allein belegen keine internen Heap-Allokationen, Timer oder Taskstarts.
- ATS `ats-mini/SI4735-fixed.h`, Blob `fa21c926849e76cfe322753c6130c7e391df3a2f`: `SI4735_fixed` erbt von `SI4735`; die Datei enthält keinen eigenen Konstruktor. Das Verhalten der externen Basisklasse bleibt daher ungeprüft.
- Die in ATS `sketch.yaml` genannten Bibliotheken sind nicht als vollständige Bibliotheksquellen in diesem Repository eingebettet. Für LovyanGFX, ESP Async WebServer/Async TCP, WiFiUDP/WiFiMulti, NTPClient und PU2CLR SI4735 können interne Konstruktor-Allokationen und versteckte Laufzeit-Tasks/Timer anhand des Repository-Quellstands daher nicht abschließend beurteilt werden.
- Mini_OS verwendet im Hauptprogramm ebenfalls LovyanGFX und den SI4735-Treiber über seine Integrationsmodule. Sein Manifest enthält keine expliziten Bibliotheksversionen; auch hier ist eine Aussage über konkrete Bibliotheksimplementierungen ohne aufgelöste Dependency-Quellen nicht belastbar.

### Konsequenz für die Inventur

- [x] Manifest beider Projekte verglichen; fehlende explizite Library-Pins im Mini_OS-Manifest dokumentiert.
- [x] Globale ATS-Netzwerkobjekte anhand der vollständigen `Network.cpp`-Datei erneut bestätigt.
- [x] SI4735-Ableitung und fehlenden eigenen Konstruktor in `SI4735_fixed` bestätigt.
- [x] Grenze der statischen Prüfung bei externen Bibliotheksquellen ausdrücklich festgehalten.
- [ ] Tatsächlich aufgelöste Mini_OS-Bibliotheksversionen aus der lokalen Build-Umgebung bzw. einem vom Nutzer ausgeführten Build erfassen, ohne selbst einen Build zu starten.
- [ ] Externe Bibliotheksquellen/Quellarchive in exakt den verwendeten Versionen beschaffen oder einsehen und Konstruktor-/Task-/Timer-Verhalten gezielt prüfen.
- [ ] Restliche globale Objekte und indirekte Memberkonstruktoren in beiden Projekten vervollständigen.
- [x] `initVfo()`-Definition in `Menu_german.cpp.src` lokalisiert; der frühere Zwischenstand „nur Aufruf bekannt“ ist überholt.
- [ ] Tatsächlich aktive Tasks/Dienste nach vollständigem Boot abschließend erfassen.

**Unverändert:** Keine Firmware-Codeänderung, kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest.

## Ergänzende Speicherinventur – Decoder, Radio und statische Daten (2026-12-21)

### FTX-Engine: konkrete Heap-/PSRAM-Pfade

Quellstände:
- `src/digital/ftx/FtxDecoder.cpp` — Blob `08d9375c4a0ae8fec8afcd8e53f80a24cb41ad80`
- `src/digital/ftx/ft8_lib/common/monitor.c` — Blob `521f38b793e08bcadf0573736c76d73c1c270ffc`
- `src/digital/ftx/ft8_lib/common/monitor.h` — Blob `719a9e9d1b7d23bc62f7c21ea0f2aaaad4748265`

Befund:
- `FtxDecoder::begin()` setzt zuerst den Monitor zurück und ruft anschließend `monitor_init()` auf. Die Initialisierung reserviert mehrere große Datenblöcke explizit in PSRAM: FFT-Fenster, letzte Frame-Daten, Zeitdaten, Frequenzdaten, FFT-Arbeitsbereich und Waterfall-Magnituden.
- Der FFT-Arbeitsbereich und die Waterfall-Daten werden ebenfalls explizit mit `heap_caps_malloc(..., MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)` angefordert. Für `last_frame` wird `heap_caps_calloc` verwendet.
- Unter `WATERFALL_USE_PHASE` existiert zusätzlich ein normaler `malloc()`-Pfad für `ifft_work`; ob dieser Build-Schalter im Zielbuild aktiv ist, wurde hier nicht nachgewiesen.
- `FtxDecoder::end()` ruft `monitor_free()` auf. Der Cleanup gibt Waterfall, FFT-Arbeitsbereich, Frame-, Fenster-, Zeit- und Frequenzpuffer frei. Bei fehlgeschlagener Teilinitialisierung ruft `begin()` ebenfalls `monitor_free()` auf und setzt den Monitor zurück.
- `decodeSlot()` legt zusätzlich Kandidaten-, Nachrichten-, Status-, Text- und Tonpuffer lokal auf dem aufrufenden Task-Stack an. Auch `estimateNoisePower()` besitzt ein lokales Histogramm mit 256 `uint32_t`-Einträgen (1 KiB Nutzdaten). Stack-HWM muss deshalb nicht nur den Worker, sondern auch den tatsächlichen Aufrufkontext beim Decode erfassen.

**Lifecycle-Relevanz:** FTX besitzt sowohl große, dynamisch angeforderte PSRAM-Ressourcen als auch temporären Stackbedarf im Decode-Aufruf. Die spätere Shutdown-Phase muss weiterhin sicherstellen, dass `monitor_free()` erst nach bestätigtem Ende aller Zugriffe erfolgt. Die bloße Existenz eines Cleanup-Pfads beweist noch nicht, dass die Service-Task-Synchronisation bereits korrekt ist.

### Weitere statische und globale Speicherbereiche

- `RttyDecoder.cpp`, Blob `42ecfc4bf975f81c074b3f92b665b8c3aa725d53`: Decoderzustand liegt in namespaceweiten festen Variablen. Dazu gehören zwei `Tone`-Instanzen mit festen Ringpuffern sowie ein statischer Textpuffer. Im geprüften Modul keine dynamische Allokation, kein eigener Task und kein Timer. Die Daten belegen dauerhaft statischen Speicher, auch wenn RTTY nicht aktiv decodiert.
- `FmAudioFftService.h`, Blob `5355bedb049f1eab7b808a4afe13ca0fcb3c46db`: feste Memberpuffer für 512 Samples, 64×64 Waterfall-Werte und 64 geglättete Bins. Da `fmAudioFft` global im Hauptprogramm liegt, sind diese Puffer statisch über die Laufzeit vorhanden; sie werden nicht erst beim Eintritt dynamisch angelegt.
- `FmAudioFftService.cpp`, Blob `276df868f2f9696e4011f79cae6b19498eefdf3f`: `processFrame()` reserviert `real[512]` und `imag[512]` lokal auf dem aufrufenden Stack (zusammen 4096 Byte Float-Daten), zusätzlich einen 64-Byte-Zeilenpuffer. Das ist ein relevanter Stack-Spitzenbedarf im Loop-Aufrufkontext, kein Heap-Block.
- Hauptdatei `ats-mini-os.ino`, Blob `688820a6686f8d09967bdab81a30ea33bad00dbb`: globale feste UI-/Dateimanager-Zustände; insbesondere `FileManager::Entry fmEntries[FileManager::MAX_ENTRIES]` mit 24 Einträgen. `FileManager::Entry` enthält feste Namens-/Pfadfelder und Größe; diese Liste ist kein dynamischer Heap-Container.
- `RadioCore.h`, Blob `a1030f88dd861a3f1e48f99acb2c7fb122205d9e`: `RadioCore` besitzt `TunerDriver` und `RadioSnapshot` als direkte Member. `RadioSnapshot.cpp` bestätigt ausdrücklich, dass keine globale Snapshot-Instanz existiert. Die Daten gehören der globalen `RadioCore`-Instanz.
- `TunerDriver.h/.cpp`, Blobs `06604753bcbee34896653ab6c733b58991442f39` / `1753b49c7db593db80ef214ede19fb24c8aa3923`: `TunerDriver::begin()` führt synchron GPIO-, I²C- und SI4735-Hardwareinitialisierung aus; im geprüften Adapter kein eigener Task, Timer oder dynamischer Puffer. Der Member `TunerSI4735` erbt jedoch von der externen `SI4735`-Bibliothek; deren Basisklassenkonstruktor bleibt ohne Dependency-Quellcode ungeprüft.
- `OsStatus`- und `MenuSSB`-Module verwenden einfache Status-/Label-/Änderungstabellen; im geprüften Code keine Tasks, Timer oder dynamischen Allokationen.

### Neue Prüfpunkte / Einordnung

- [x] FTX-PSRAM-Allokationen und Cleanup-Pfad in `monitor.c` konkret verfolgt.
- [x] Zusätzlichen bedingten `malloc()`-Pfad unter `WATERFALL_USE_PHASE` als ungeklärt markiert, nicht als aktiven Leak bewertet.
- [x] Temporären FTX-Decode-Stackbedarf und 1-KiB-Histogramm dokumentiert.
- [x] RTTY-Festpuffer und namespaceweiten Decoderzustand als dauerhaften statischen Speicher eingeordnet.
- [x] FM-FFT-Memberpuffer und lokalen Stack-Spitzenbedarf dokumentiert.
- [x] Globale feste FileManager-Eintragsliste erfasst.
- [x] RadioCore-Memberbesitz und fehlende globale RadioSnapshot-Instanz bestätigt.
- [x] TunerDriver-Hardwarestart als synchronen Pfad eingeordnet; externe SI4735-Basisklasse bleibt offen.
- [x] OsStatus- und MenuSSB-Module auf offensichtliche Task-/Timer-/Allokationspfade geprüft.
- [ ] Prüfen, ob `WATERFALL_USE_PHASE` in der tatsächlichen Zielkonfiguration aktiviert ist; falls ja, den iFFT-Cleanup-Pfad gesondert bewerten.
- [ ] Stack-HWM des Loop-Kontexts bei FM-FFT und FTX-Decode messen.
- [ ] Exakte SI4735-/LovyanGFX-/Netzwerkbibliotheksquellen der Zielversion prüfen.
- [ ] Weitere globale Instanzen und alle indirekten Bibliotheks-/Treiberressourcen vollständig inventarisieren.

**Unverändert:** Keine Firmware-Codeänderung, kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest.



## Verbindliche Präzisierung: Decoder-Inventur nach Migrationsziel (Nutzerentscheidung 2026-12-21)

Die bisherige pauschale Decoder-Speicherinventur wird anhand des bestätigten Migrationsziels eingegrenzt:

- Decoder, die bereits in `firetvstick2k2-afk/ats-mini-dev` (Branch `development`) vorhanden sind und später durch die ATS-Mini-Dev-Version ersetzt werden sollen, erhalten in Mini_OS **keine weitere tiefgehende Altimplementierungs-Analyse**. Die bisher erfassten Befunde bleiben als Bestands-/Migrationsnotizen erhalten, werden aber nicht weiter als Reparaturziel verfolgt.
- Decoder, die Mini_OS besitzt, ATS Mini Dev jedoch nicht, bleiben vollständig im Stabilitätsaudit. Für sie sind Speicherbelegung, Heap-/PSRAM-Allokationen, Stack-Bedarf, Tasks/Worker, Synchronisation, Start-/Stop-Pfade und Ressourcenfreigabe weiterhin zu untersuchen.
- Nach der Übernahme der ATS-Mini-Dev-Decoder wird deren tatsächlicher Mini_OS-Integrationspfad erneut geprüft: AudioCapture-Anbindung, Schnittstellen/Hardwareabhängigkeiten, Task- und Ressourcen-Lifecycle, Stack-/Heap-/PSRAM-Verhalten sowie Fehler- und Shutdown-Pfade.
- Die geplante Übernahme bedeutet keine ungeprüfte Annahme, dass jede Datei ohne Anpassung kompatibel ist. Ziel bleibt eine möglichst vollständige 1:1-Übernahme der Decoderimplementierungen; notwendige Mini_OS-Integrationsanpassungen werden separat dokumentiert.
- Keine parallele alte/neue Decoderimplementierung und kein Fallback auf die alte Decoderlogik.

### Konsequenz für die laufende Phase-1-Inventur

- [x] Analyseumfang für Decoder anhand der ATS-Mini-Dev-Migrationsabdeckung neu festgelegt.
- [ ] Decoder-Matrix Mini_OS vs. ATS Mini Dev vervollständigen und jeden Decoder eindeutig als „wird migriert“ oder „bleibt Mini_OS-exklusiv und wird auditiert“ markieren.
- [ ] Nur Mini_OS-exklusive Decoder weiter tiefgehend analysieren.
- [ ] Bereits untersuchte gemeinsame Decoderbefunde als Migrationshinweise erhalten; keine zusätzliche Altcode-Reparaturanalyse ohne konkreten Integrationsgrund.
- [ ] Nach der späteren Migration die übernommenen Decoder im Mini_OS-Kontext neu verifizieren.

**Wichtig:** Diese Entscheidung ändert den Analyseumfang, nicht die bereits bestätigte Reihenfolge der Stabilitätsarbeit und Migration. Keine Decoder-Codeänderung, kein Build, keine GitHub Actions, kein Flash.


## Decoder-Matrix abgeschlossen – Analyseumfang angepasst (2026-12-21)

Die vollständige Dateibaum-Gegenüberstellung ist in `docs/DECODER_MATRIX.md` dokumentiert.

- [x] Mini_OS-Decoderbestand auf `dev/first-build-preparation` erfasst: CW, FT8/FT4 (FTX), RTTY-DSP-Kern.
- [x] ATS-Mini-Dev-Bestand auf `development` erfasst: CW, FT8/FT4 (FTX), RTTY, NAVTEX und WEFAX.
- [x] Gemeinsame Decoder CW, FTX und RTTY als spätere Migrationskandidaten markiert.
- [x] ATS-only NAVTEX/WEFAX nicht als Mini_OS-exklusive Decoder eingestuft.
- [x] SSTV/PSK31 als nicht aktive Decoder im geprüften Zielbestand eingeordnet; sie stehen nur als mögliche spätere Erweiterungen bzw. Referenzmaterial im Repository.
- [x] Im geprüften Mini_OS-Quellbaum keinen Mini_OS-exklusiven Decoder gefunden.
- [ ] Aktive ATS-CW-Backend-Verknüpfung und RTTY-Service-/Audiointegration beim späteren Datei-Mapping bestätigen.

**Folge:** Die Detailanalyse der alten Mini_OS-CW-/FTX-/RTTY-Decoder wird nicht als Reparaturarbeit fortgeführt. Bereits dokumentierte Befunde bleiben Migrationshinweise. Die Phase-1-Inventur läuft mit den übrigen Mini_OS-Modulen, globalen Ressourcen, Bibliotheks-/Treiber-Nebenwirkungen und Boot-Lifecycle weiter.

**Nicht betroffen:** `FmAudioFftService` ist ein eigener Audio-/Display-Service; dessen Stackbedarf bleibt im Stabilitätsaudit. Keine Firmwareänderung, kein Build, keine Actions, kein Flash.


## Decoder-Matrix – abgeschlossene Bestandsaufnahme (2026-12-21)

Siehe `docs/DECODER_MATRIX.md` für die vollständige Gegenüberstellung. CW, FTX und RTTY sind in beiden Repositories vorhanden und werden später migriert. NAVTEX und WEFAX sind im ATS-Mini-Dev-Bestand vorhanden, wurden im geprüften Mini_OS-Quellbaum aber nicht gefunden. Damit gibt es aktuell keinen Mini_OS-exklusiven Decoder, der eine zusätzliche tiefe Altcode-Stabilitätsanalyse benötigt.

Die alte Mini_OS-Decoderanalyse wird nicht weiter vertieft. Die bereits erfassten Erkenntnisse bleiben als Migrationshinweise bestehen. Der separate `FmAudioFftService` bleibt weiterhin Teil des allgemeinen Mini_OS-Audits.

## ATS `initVfo()` – erneute Repository-Suche (2026-12-21)

- [x] Rekursiven ATS-Mini-Dev-Dateibaum nach Pfadnamen mit `vfo` durchsucht; kein passender Dateipfad gefunden.
- [x] Code-Suche nach `initVfo`, `initVfo()` und `initVfo definition` ohne Treffer abgeschlossen.
- [ ] Funktionsdefinition bzw. externe Einbindung weiterhin lokalisieren.
- [ ] Allgemeine Phase-1-Inventur mit globalen Instanzen, Bibliotheks-/Treiberressourcen und aktiven Boot-Diensten fortsetzen.

**Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.**


## Fortsetzung Phase 1 – globale ATS-Objekte und Netzwerk-Bootpfad (2026-12-21)

### Globale Objekte und Konstruktor-Nebenwirkungen – ATS Mini Dev

Geprüfte Quellstände:
- `ats-mini/ats-mini.ino` — Blob `7e6080223c60184c54b2e540e22a1ad5b9d3bd80`
- `ats-mini/Rotary.cpp` — Blob `cee6b7410f3dc43068996f5d79aaba6121edb21b`
- `ats-mini/Rotary.h` — Blob `050f9b1b15eebacaa21b24d9508fd74d710c27c2`
- `ats-mini/Button.cpp` — Blob `892721e7eb6804c0a32818c8445a0a891f2e785b`
- `ats-mini/Display.h` — Blob `c26f839c645fd073aa461d563d0be41899754e3a`
- `ats-mini/Network.cpp` — Blob `90a305d8dba225ab33745bb99184b76273b97fb0`
- `ats-mini/Storage.cpp` — Blob `65b6f1003602d9381a840d665b98494ab71090b5`

Befunde:
- [x] Globale `Rotary encoder`-Instanz wird vor `setup()` konstruiert. Der Konstruktor ruft `pinMode(pin1, INPUT)` und `pinMode(pin2, INPUT)` auf; mit `ENABLE_PULLUPS` werden außerdem die Pull-ups über `digitalWrite(..., HIGH)` gesetzt. Das ist eine echte GPIO-Nebenwirkung vor `setup()`.
- [x] Globale `ButtonTracker pb1`-Instanz ruft im Konstruktor `reset()` auf und liest dabei `millis()`. Es entsteht kein eigener Task/Timer; die Initialisierung hängt aber vom Arduino-Zeitdienst vor `setup()` ab und sollte als frühe Konstruktor-Nebenwirkung festgehalten werden.
- [x] Globale `LGFX tft`- und `LGFX_Sprite spr(&tft)`-Objekte werden vor `setup()` konstruiert. Der lokale `LGFX`-Konstruktor konfiguriert Bus-/Panelobjekte und deren Verknüpfung. Der eigentliche Displaystart erfolgt erst durch `tft.init()` in `setup()`; der Sprite-Framebuffer wird erst mit `spr.createSprite()` angefordert. Bibliotheksinterne Konstruktor-Allokationen sind damit nicht ausgeschlossen.
- [x] Globale `SI4735_fixed rx`-Instanz ist vorhanden. Die eigene Klasse besitzt keinen nachgewiesenen eigenen Konstruktor; der Konstruktor der externen SI4735-Basisklasse bleibt ungeprüft. Der sichtbare Hardware-/I²C-Start erfolgt später über die Aufrufe in `setup()`.
- [x] `Network.cpp` besitzt globale `WiFiMulti wifiMulti`, `AsyncWebServer server(80)`, `WiFiUDP ntpUDP` und `NTPClient ntpClient(ntpUDP, ...)`. Ihre Bibliothekskonstruktoren laufen vor `setup()`; konkrete Heap-/Task-/Timer-Nebenwirkungen sind ohne die exakten Bibliotheksquellen nicht belegt.
- [x] `Storage.cpp` besitzt global `Preferences prefs`. Das Objekt wird vor `setup()` konstruiert; NVS-Namespaces werden in den jeweiligen Zugriffspfaden explizit mit `begin()` geöffnet und mit `end()` geschlossen. Für den geprüften Netzwerk-Lesepfad ist das Schließen nach dem Laden der Zugangsdaten sichtbar.
- [x] Globale Login-Strings `loginUsername` und `loginPassword` starten leer. Spätere Zuweisungen aus Preferences bzw. Webformularen können dynamischen String-Speicher beanspruchen; die tatsächliche Heap-Auswirkung ist laufzeit- und inhaltsabhängig.

### ATS-Netzwerkstart und asynchrone Laufzeitinfrastruktur

- [x] `netInit()` ruft zu Beginn immer `netStop()` auf und registriert den WiFi-Power-Level-Callback nur einmal über ein statisches `registered`-Flag.
- [x] Bei `NET_OFF` kehrt `netInit()` nach dem Callback-Registrierungspfad zurück; WiFi/AP, Webserver und mDNS werden in diesem Modus nicht gestartet.
- [x] Bei aktiven Netzwerkmodi wird je nach Modus AP/STA konfiguriert. Für Verbindungsmodi lädt `wifiConnect()` Zugangsdaten aus Preferences, schließt den Preferences-Handle danach und versucht synchron bis zum konfigurierten Timeout eine Verbindung.
- [x] Bei erfolgreicher Verbindung erfolgen bis zu zehn NTP-Synchronisationsversuche mit jeweils 500 ms Wartezeit. Das ist blockierende Bootzeit, aber kein im Modul erzeugter FreeRTOS-Worker.
- [x] Für alle Modi außer `NET_SYNC` registriert `webInit()` die HTTP-Routen und ruft am Ende `server.begin()` auf; danach wird mDNS gestartet und der HTTP-Dienst registriert.
- [x] `NET_SYNC` trennt nach dem Zeitabgleich WiFi und kehrt ohne Webserver-/mDNS-Start zurück.
- [x] Der AsyncWebServer ist damit bei entsprechendem Netzwerkmodus eine aktive asynchrone Laufzeitkomponente. Das darf nicht mit einem im Anwendungscode explizit erzeugten FreeRTOS-Task gleichgesetzt werden; interne Tasks/Callbacks der exakten Bibliotheksversion bleiben zu prüfen.

### `initVfo()` – Aufrufkontext präzisiert

- [x] Aufrufposition in `setup()` bestätigt: unmittelbar nach `patchesInit()`, vor 50-ms-Wartezeit, Lautstärke-/Seek-Konfiguration und Splashscreen.
- [x] Im Haupt-Ino ist im geprüften Bereich nur der Aufruf sichtbar; die gezielte Repository-Code-Suche nach `initVfo`, `initVfo()` und `initVfo definition` lieferte keine Treffer.
- [ ] Definition oder externe/indirekte Einbindung weiterhin lokalisieren. Aus dem Aufrufkontext allein wird keine Funktionalität oder Ressourcenwirkung abgeleitet.

### Offene Prüfpunkte nach diesem Schritt

- [ ] Exakte Bibliotheksquellen/Versionen für LovyanGFX, SI4735, WiFiMulti, AsyncTCP/ESPAsyncWebServer, WiFiUDP/NTPClient und Preferences auf Konstruktor-/Task-/Timer-/Callback-Nebenwirkungen prüfen.
- [ ] Verbleibende globale ATS-Objekte in den übrigen Modulen inventarisieren; die oben genannten sind die in diesem Schritt bestätigten Hauptobjekte, keine Vollständigkeitsbehauptung für alle Quelldateien.
- [ ] Mini_OS-globale Instanzen und deren indirekte Memberkonstruktoren abschließend gegen den vollständigen Quellbaum abgleichen.
- [ ] Nach Boot tatsächlich aktive Tasks/Dienste anhand der Modus- und Featurepfade weiter vervollständigen.

**Einordnung:** Die sichtbaren ATS-Befunde zeigen zusätzliche Konstruktoraktivität vor `setup()` und einen modusabhängig gestarteten asynchronen Webserver. Sie beweisen für sich allein weder einen Speicherfehler noch eine Ursache früherer Neustarts. Keine Firmwareänderung, kein Build, keine Actions, kein Flash.


## Ergänzung – BLE-Objekte und tatsächlicher Workerstart nach Boot (2026-12-21)

### ATS Mini Dev – BLE-Objekte und Modusabhängigkeit

Geprüfter Quellstand: `ats-mini/BleMode.cpp`, Blob `ebda9d6a0528b7bfa3a599ddf089dda98b5b2bda`.

- [x] Statische globale Objekte `BLESerial` (BLE-UART-Peripheral), `BLEHid` (BLE-HID-Central) und `remoteBLEState` werden vor `setup()` konstruiert.
- [x] `bleInit()` ruft zuerst `bleStop()` auf. Die BLE-Stacks werden nicht pauschal vollständig deinitialisiert; der Quelltext nennt dafür Crash-Risiken.
- [x] `BLE_OFF` aktiviert den Controller nicht. `BLE_ADHOC` startet das UART-Peripheral, `BLE_HID` startet den HID-Central.
- [x] `BLE_UNPAIR_ALL` initialisiert BLE bei Bedarf ausdrücklich, löscht Bond-Daten und deaktiviert danach den Controller.
- [x] Der eigentliche BLE-Betrieb ist damit vom gespeicherten Modus abhängig. Die statischen Wrapper-Objekte allein beweisen keine aktive BLE-Funkverbindung oder laufenden BLE-Anwendungsworker.
- [ ] Interne Konstruktor-/Stack-/Task-Wirkung der verwendeten BLE-Bibliotheken und Controller-Version anhand der exakt aufgelösten Quellen prüfen.

### Mini_OS – tatsächliche News-/Weather-Worker-Aktivierung

Geprüfter Quellstand: `firmware/ats-mini-os/src/network/WifiClient.cpp`, Blob `e2e3bba44b000f1eb9375a73bbe1ac5b68642f44`.

- [x] `WifiClient::begin()` lädt Einstellungen und registriert WiFi-Events, setzt danach aber `started_ = false`; WLAN wird beim Boot ausdrücklich nicht aktiviert.
- [x] `WifiClient::update()` kehrt bei `!started_` sofort zurück. Solange kein Feature/Layout `ensureStarted()` anfordert, läuft deshalb weder Netzwerkupdate noch der Workerstartpfad.
- [x] News-/Weather-Worker werden erst gestartet, wenn WiFi verbunden ist, Datendienste erlaubt sind und mindestens einer der Worker tatsächlich benötigt wird. Der Startversuch wird zeitlich begrenzt und wiederholt.
- [x] News startet nur bei aktivierter Konfiguration und mindestens einem Feed. Weather startet nur, wenn der Standort-/Konfigurationsstatus noch geprüft werden muss.
- [x] Die Worker werden also nicht allein dadurch erzeugt, dass `newsService.update()` und `weatherService.update()` im Hauptloop aufgerufen werden. Der Start liegt hinter der Netzwerk-/Konfigurationsbedingung.
- [x] `suspend()` stoppt weiterhin WLAN/Webserver/TCP/mDNS/Scanner, ruft aber keinen Stop-Pfad für bereits gestartete News-/Weather-Worker auf. Diese Differenz bleibt ein Lifecycle-Risiko für die spätere Umbauphase.

### Aktualisierte Boot-Aktivitätsbewertung

| System | Nach `setup()` unmittelbar aktiv | Nur bei Modus/Feature-Bedarf |
|---|---|---|
| Mini_OS | Hauptloop, bereits initialisierte synchrone Services; WLAN ist zunächst aus; Audio-/Decoderworker noch nicht gestartet. | WiFi/Webserver/mDNS bei `ensureStarted()`; News/Weather bei verbundenem WLAN und gültiger Konfiguration; Audio-/Decoderworker bei Subscriber/Decoderaktivierung; Logo-Lookup bei passender Anfrage. |
| ATS Mini Dev | Hauptloop; Netzwerkmodus wird am Ende von `setup()` ausgewertet; je nach Modus WiFi/AP, AsyncWebServer und mDNS. | BLE-UART/HID abhängig von BLE-Modus; WiFi-Verbindungs-/NTP-Pfad abhängig vom Netzwerkmodus; weitere Scanner/Decoder/Services durch Benutzeraktionen. |

**Einordnung:** Das ist eine statische Ableitung der Startbedingungen, keine Laufzeitmessung der tatsächlichen Taskliste. Treiber und Frameworks können zusätzliche interne Tasks erzeugen; dafür sind Quellprüfung der exakten Versionen und spätere Gerätediagnostik erforderlich.


## Arduino-ESP32 Framework-Worker – Netzwerk-Event-Dispatch (2026-12-21)

Geprüfte Referenz: Espressif `arduino-esp32`, Tag `3.3.12`, Dateien `libraries/Network/src/NetworkEvents.cpp/.h`, `NetworkManager.cpp/.h` und `libraries/WiFi/src/WiFiGeneric.cpp`. Die Plattformversion entspricht Mini_OS `sketch.yaml`.

- [x] Die einmalige `WiFi.onEvent()`-Registrierung aus `WifiClient::begin()` landet in der Arduino-Network-Eventverwaltung; deren Callback-Liste ist ein `std::vector` und kann bereits vor WLAN-Aktivierung dynamischen Speicher beanspruchen.
- [x] Die erste tatsächliche WLAN-Aktivierung führt über `WiFi.mode(nonzero)` → `wifiLowLevelInit()` → `Network.begin()` → `initNetworkEvents()`.
- [x] `initNetworkEvents()` erzeugt Event Group, Queue (32 Event-Zeiger), Mutex und den Arduino-Event-Dispatch-Task.
- [x] Der Arduino-Event-Dispatch-Task wird mit `xTaskCreateUniversal()` angelegt. Der Default-Stackwert in Core 3.3.12 ist 4096 Byte, sofern die Buildkonfiguration das Makro nicht überschreibt.
- [x] Jedes gepostete Arduino-Event wird dynamisch mit `new(std::nothrow)` angelegt und nach dem Callback-Dispatch wieder freigegeben.
- [x] Der Worker wartet dauerhaft auf der Event-Queue. Im untersuchten Corepfad beendet `WiFi.mode(WIFI_OFF)` den WiFi-Treiber und entfernt den WiFi-Systemcallback, zerstört aber weder das globale `Network`-Objekt noch ruft es den `NetworkEvents`-Destruktor auf.
- [x] Der normale WiFi-Off-Pfad enthält keinen Stop-Sentinel für den Arduino-Event-Dispatch-Task. Die sichtbare Tasklöschung in dieser Klasse erfolgt im Destruktor.
- [x] Lifecycle-Bewertung: Nach der ersten WLAN-Aktivierung kann der Core-Event-Dispatch-Task samt Queue/Group/Mutex auch nach `WifiClient::suspend()` resident bleiben. Das ist eine dauerhafte Framework-Ressource und nicht automatisch ein Leak.
- [ ] ESP-IDF-Default-Eventloop-Task und WiFi-Treiber-Tasks samt Stackgrößen und Shutdown-Verhalten separat prüfen.
- [ ] Mögliche Build-Overrides für `ARDUINO_NETWORK_EVENT_TASK_STACK_SIZE` prüfen.
- [ ] Spätere Messungen müssen Taskzahl/Stack vor WLAN, nach erster Aktivierung und nach Suspend/Resume vergleichen.

**Wichtig:** Dieser Framework-Task ist von den Mini_OS-eigenen News-/Weather-Workern zu unterscheiden. Die Befunde beweisen keine Ursache der früheren Neustarts. Details und Quellpfade stehen in `docs/DEPENDENCY_AUDIT.md`.


### Ergänzung – synchroner HTTP-/Webserverpfad

- [x] Arduino-ESP32 3.3.12 `WebServer` und `NetworkServer` geprüft: `begin()` bindet den Server; `handleClient()` verarbeitet Requests im Aufrufkontext.
- [x] Mini_OS ruft `server_.handleClient()` innerhalb `WifiClient::update()` auf. Die Webserver-Requestverarbeitung ist damit kein zusätzlicher Anwendungstask.
- [x] In den geprüften `WebServer.cpp`-/`NetworkServer.cpp`-Dateien wurde kein eigener `xTaskCreate`-Pfad gefunden.
- [x] `HTTPClient`-Requestmethoden sind im geprüften Core synchron; sie erzeugen in dieser Implementierung keinen separaten HTTP-Worker.
- [x] News-/Weather-HTTP-Aufrufe laufen dennoch im jeweiligen Mini_OS-Serviceworker, wenn dieser die Anfrage ausführt.
- [ ] Socket-/lwIP-/WiFi-Treiberinterne Tasks bleiben separat zu auditieren.

**Einordnung:** WebServer und HTTPClient sind hier keine zusätzlichen unabhängigen Anwendungstasks. Der Arduino Network Event-Dispatch-Task ist davon getrennt und kann nach der ersten WLAN-Aktivierung resident bleiben.

## Fortsetzung Phase 1 – ESP-IDF-/Arduino-Netzwerk-Worker sauber getrennt

Quellenstand: Arduino-ESP32 3.3.12; gebündeltes ESP-IDF-Paket idf-release_v5.5-b774170f-v3; ESP-IDF-Quellen gegen Tag v5.5 geprüft.

Die bisherige Aussage zum persistenten Arduino-Event-Worker wird präzisiert: Beim ersten WLAN-Start entstehen nicht nur ein, sondern mehrere getrennte Framework-Ressourcen.

1. **Arduino arduino_events:** eigener Worker mit 4096 Byte Core-Default-Stack. Er wartet auf die Arduino-Event-Queue und bleibt nach Wi-Fi-OFF bestehen.
2. **ESP-IDF sys_evt:** eigener Default-Eventloop-Worker. Er wird von NetworkEvents::initNetworkEvents() über esp_event_loop_create_default() erzeugt. Der Wi-Fi-Deinit-Pfad löscht den Default-Eventloop nicht. 2304 Byte ist nur der Kconfig-Basiswert; die tatsächliche Stackgröße wird über ESP_TASKD_EVENT_STACK inklusive möglicher Zusatzanteile gebildet und muss aus dem effektiven SDK-Config ermittelt werden.
3. **lwIP TCP/IP core task:** NetworkManager::begin() initialisiert ESP-NETIF einmalig. Dadurch wird der lwIP TCP/IP-Thread initialisiert. ESP-IDF v5.5 dokumentiert esp_netif_deinit() als noch nicht unterstützt; dieser Task bleibt daher nach WLAN-OFF bestehen.
4. **Wi-Fi driver task:** wird beim esp_wifi_init() erzeugt. Beim Arduino-OFF-Pfad werden esp_wifi_stop() und danach esp_wifi_deinit() ausgeführt. Laut ESP-IDF-API stoppt esp_wifi_deinit() den Wi-Fi-Task und gibt die durch esp_wifi_init() angelegten Ressourcen frei. Dieser Task ist also als temporär und nicht als dauerhaft resident einzuordnen.

| Ressource | Lebensdauer nach WLAN-OFF |
|---|---|
| Arduino arduino_events | bleibt bestehen |
| ESP-IDF sys_evt | bleibt bestehen |
| lwIP TCP/IP core task | bleibt bestehen |
| Wi-Fi driver task | wird durch esp_wifi_deinit() beendet |
| STA/AP Default-Netif | werden im Arduino-Deinit-Pfad zerstört |
| Wi-Fi Event-Handler | werden im Arduino-Deinit-Pfad abgemeldet |

**Architekturfolgerung für ATS Mini OS:** Wir übernehmen das ATS-Prinzip für unsere eigenen Worker: bedarfsgerecht starten, geordnet stoppen, Ende bestätigen und erst danach zugehörige Ressourcen freigeben. Die drei persistenten Framework-Tasks werden als Grundlast bilanziert und gemessen. Keine internen Framework-Tasks manuell löschen, keine Framework-Objekte künstlich zerstören und keine nicht unterstützten Deinit-Aufrufe erzwingen.

Die effektive Stack-Konfiguration und Hardwaremessung bleiben offen. Diese Quellbefunde beweisen keinen Leak und keine historische Resetursache.


## Korrektur – konkrete Arduino ESP32-S3 Builder-Stackwerte (2026-12-21)

Die vorherige Zeile mit 2304 Byte als Basiswert war nur der generische ESP-IDF-Default. Der Espressif Arduino-Library-Builder-Snapshot `d523be75f992c131930adeac7580e8d2bab9a825` (15.09.2026), zeitlich direkt vor Veröffentlichung des vom Arduino-ESP32-3.3.12-Manifest ausgewählten Pakets `idf-release_v5.5-b774170f-v3` (16.09.2026), setzt in `configs/defconfig.common` explizit:

- `CONFIG_ESP_SYSTEM_EVENT_TASK_STACK_SIZE=2048`
- `CONFIG_LWIP_TCPIP_TASK_STACK_SIZE=4096`
- `CONFIG_LWIP_TCPIP_TASK_AFFINITY_CPU0=y`
- Wi-Fi statische RX/TX-Puffer: 8/8; Cache-TX-Puffer: 16.
- ESP32-S3-spezifisch: `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y`.

ESP-IDF v5.5 addiert bei Newlib ohne Nano-Format 512 Byte Task-Extra-Stack. `CONFIG_LWIP_TCPIP_CORE_LOCKING` hat im geprüften IDF-Kconfig den Default `n` und wird in den Builder-Defconfigs nicht überschrieben. Daraus ergeben sich als erwartete Task-Stacks 2560 Byte für `sys_evt` und 4608 Byte für lwIP TCP/IP. Der Arduino-eigene `arduino_events` bleibt davon getrennt bei 4096 Byte Core-Default.

Die Werte sind aus dem zum Paketrelease zeitlich passenden Builder-Defconfig abgeleitet. Die generierte `sdkconfig` aus dem exakten Paketarchiv wurde noch nicht extrahiert; deshalb sind 2560/4608 Byte als erwartete, nicht als abschließend paketintern verifizierte Werte markiert. OSPI/QSPI-Varianten unterscheiden sich in den PSRAM-Boot-/Modus-Configs, nicht in den genannten gemeinsamen Stack-Overrides.


## Weitere permanente und bedingte System-Worker – Phase 1

Zusätzlich zu den Netzwerk-Workern wurden die ESP-IDF-/FreeRTOS-Systemtasks geprüft:

| Task | Stack laut Builder-Konfiguration | Lebensdauer / Status |
|---|---:|---|
| Idle Task Core 0 | 1024 B | dauerhaft |
| Passive Idle Task Core 1 | 1024 B | dauerhaft |
| IPC Task `ipc0` | 2048 B | dauerhaft |
| IPC Task `ipc1` | 2048 B | dauerhaft |
| ESP-IDF `sys_evt` | erwartet 2560 B | dauerhaft nach Default-Eventloop-Init |
| lwIP TCP/IP | erwartet 4608 B | dauerhaft nach ESP-NETIF-Init |
| Arduino `arduino_events` | 4096 B | dauerhaft nach Arduino NetworkEvents-Init |
| FreeRTOS `Tmr Svc` | 3120 B | bedingt: wenn Timerimplementierung gelinkt/erstellt |
| ESP Timer `esp_timer` | erwartet 8704 B | bedingt: wenn ESP Timer API referenziert/initialisiert |

**Befunde:**
- ESP-IDF erzeugt auf dem Dual-Core-ESP32-S3 zwei IPC-Tasks über einen statischen Konstruktor. Sie warten auf Inter-Processor-Aufträge und sind nicht WLAN-spezifisch.
- FreeRTOS SMP erzeugt beim Schedulerstart zwei Idle-Tasks.
- Der Xtensa-Port verwendet `StackType_t = uint8_t`; Stacktiefen sind hier Bytewerte.
- Die FreeRTOS-Timer-Konfiguration ist standardmäßig aktiv und der ESP32-S3-Builder setzt 3120 Byte. Ob der Timer-Service-Task tatsächlich im Mini_OS-Link enthalten ist, muss über Linkmap oder Laufzeit-Taskliste bestätigt werden.
- ESP Timer besitzt einen separaten Task. Der Builder setzt 8192 Byte Basisstack; mit dem IDF-Extraanteil sind 8704 Byte zu erwarten. Er wird nur eingebunden, wenn ein gelinkter Bestandteil ESP Timer APIs verwendet.

Diese Tasks gehören zur System-Grundlast bzw. zu bedingten Frameworkdiensten. Sie dürfen nicht mit App-Worker-Lifecycles verwechselt werden. Für die spätere Messung zählen tatsächliche Taskliste und Stack-High-Water-Marks, nicht nur konfigurierte Stackreserven.


## Phase 1 – abschließende Anwendungstask-Inventur und FTX-Ressourcenhinweis (2026-12-21)

Die Anwendungstranslationseinheiten des aktuellen Mini_OS-Branches wurden ergänzend auf direkte Taskstarts, Timer-APIs, GPIO-Interruptregistrierungen und dynamische Speicherreservierungen geprüft. Details und Blob-SHAs stehen in `docs/DEPENDENCY_AUDIT.md`.

### Bestätigte Anwendungstask-Kandidaten

| Task | Startpfad | Stack | Aktueller Lifecycle |
|---|---|---:|---|
| `audio-capture` | `AudioCaptureService::begin()` | 4096 B | Endlosschleife ohne Task-Handle/Stop-Signal; bei null Subscriber nur 25-ms-Wartephase |
| `ftx-decoder` | `FtxDecoderService::begin()` | 8192 B | Queue-Worker bleibt nach `exit()` bestehen und wartet weiter; kein kooperativer Stop/Completion-Nachweis |
| `WeatherWorker` | `WeatherService::begin()` | 12288 B | Endlosschleife mit 1-s-Warteintervall; kein Stop-/Join-Pfad |
| `NewsFeed` | `NewsService::begin()` | 8192 B (`TASK_STACK_WORDS` in `NewsService.cpp`) | statischer Workerstatus; kein regulärer Shutdown |
| `stationLogo` | `StationLogoClient::update()` | 8192 B | Einmaliger Lookup-Task, Jobdaten werden im Einstieg gelöscht, Task beendet sich selbst |

Die Inventur fand keine weiteren direkten Anwendungstaskstarts in den geprüften Mini_OS-Translationseinheiten. Frameworktasks (Arduino Events, ESP-IDF Event Loop/lwIP, IPC, Idle sowie bedingte Timerdienste) bleiben separat und dürfen nicht mit diesen fünf Anwendungspfaden vermischt werden.

### FTX-Decoder – bedingter Speicherfreigabehinweis

`FtxDecoder::begin()` ruft `monitor_init()` auf und prüft anschließend die regulären Monitorpuffer. Bei fehlgeschlagener Initialisierung wird `monitor_free()` aufgerufen; bei regulärem `end()` ebenfalls. Im Monitorcode wird unter dem optionalen Makro `WATERFALL_USE_PHASE` zusätzlich `ifft_work` alloziert, aber im geprüften `monitor_free()` nicht freigegeben. Im aktuellen Repository-Buildprofil wurde weder in `sketch.yaml` noch in den Workflow-Compilerflags ein Define gefunden; die Variante ist daher voraussichtlich inaktiv. Eine tatsächliche Präprozessor-/Buildbestätigung liegt ohne Build nicht vor.

Dieser Befund wird nicht durch eine Sofortreparatur der alten Mini_OS-Decoder verfolgt: Gemeinsame Decoder sollen später gemäß Migrationsplan durch die ATS-Mini-Dev-Version ersetzt werden. Die effektive Compile-Konfiguration und die Ressourcenfreigabe der migrierten Version müssen dann ausdrücklich geprüft werden.

**Keine Firmwareänderung, kein Build, keine GitHub Actions, kein Flash.**


## Phase 1 – Ressourcenbesitz und Speichertracking

Die Taskinventur wird um die tatsächlichen Queue-, Mutex- und RAM-Besitzer ergänzt:

- **AudioCaptureService:** Vier feste Subscriber-Slots im Objekt, keine dynamische Subscriberliste. Der Capture-Worker bleibt dauerhaft aktiv; bei null Subscriber wartet er 25 ms und prüft erneut.
- **FtxDecoderService:** Queue mit Tiefe 160 und zwei Mutexen werden einmalig in `begin()` angelegt. `exit()` deaktiviert den Decoder, entfernt den Subscriber, setzt die Queue zurück und beendet die Decoderpuffer; der Queue-Worker, die Queue und die Mutexobjekte bleiben bestehen. Phase 3 muss deshalb Stop, Wakeup, Completion und Ressourcenfreigabe gemeinsam lösen.
- **StationLogoClient:** Der einmalig angelegte Mutex und der aktuelle Logo-Puffer sind langlebige Objektressourcen. Der Cache ist auf 220000 Byte begrenzt, wird bevorzugt in PSRAM und bei Bedarf in internem RAM abgelegt. Ein vorheriger Cache wird bei erfolgreichem Ersatz freigegeben. Der Lookup-Task selbst ist kurzlebig.
- **News/Weather:** Die Worker sind langlebig; HTTP-/String-/JSON-Puffer entstehen temporär in ihren jeweiligen Ausführungskontexten.

### MemoryManager – was die vorhandene Instrumentierung bereits leistet

`MemoryManager` besitzt 64 feste Allocation-Tracking-Slots und 12 Modul-Slots. Er protokolliert explizit über seinen Wrapper angelegte Puffer, SRAM-/PSRAM-Belegung, größten freien Block, Fragmentierungsindikatoren und Mindestwerte. Die Tracking-Tabelle ist keine vollständige Heap-Aufzeichnung: Arduino-Strings, Parser-/HTTP-Interna, direkte Heap-Caps-Allokationen und FreeRTOS-Queues/Semaphore werden nicht automatisch als Modulallokationen erfasst. Der Stack-HWM-Aufruf erfasst nur den aktuell reportenden Task, nicht alle Worker gleichzeitig.

Der optionale `WATERFALL_USE_PHASE`-Pfad in der alten Mini_OS-FTX-Monitorimplementierung besitzt eine nicht freigegebene `ifft_work`-Allokation. Im aktuellen Repository-Buildprofil ist das Makro weder in `sketch.yaml` noch in den Workflow-Compilerflags definiert; die betroffene Variante erscheint deshalb derzeit inaktiv. Bei abweichenden lokalen Buildflags bleibt die Freigabe ein Pflichtprüfpunkt.

Details und aktuelle Blob-SHAs: `docs/DEPENDENCY_AUDIT.md`.


### Ergänzende FTX-DSP-Abgrenzung

Die eingebetteten KISS-FFT-/FT8-DSP-C-Dateien wurden zusätzlich auf Task-, Timer- und Interrupt-Start-APIs geprüft. In diesen geprüften Algorithmen wurden keine zusätzlichen Worker oder Timerobjekte gefunden. Die DSP-C-Dateien bleiben dennoch relevant für den Speicherbedarf und die Lebensdauer der vom FTX-Service bereitgestellten Puffer.


## ATS Mini Dev – initVfo() und VFO-Bootpfad (2026-12-21)

- [x] Definition in `Menu_german.cpp.src` lokalisiert; der manuelle Workflow erzeugt daraus vor dem Compile `Menu.cpp`.
- [x] `prefsLoad(SAVE_BANDS|SAVE_VERIFY)` vor `initVfo()` und Restore der beiden persistierten VFO-Slots nachvollzogen.
- [x] Fallback bei ungültigen VFO-Slots: aktuelles Band wählen, beide Slots auf den aktuellen Zustand setzen, Save-Request vormerken.
- [x] `selectBand()`-Kette bis zu DSP-Patch, SI4735-Bandkonfiguration, Bandbreite und Mute-/Stationsstatuswechsel nachvollzogen.
- [x] `prefsRequestSave()` ist eine Loop-basierte verzögerte Speicherung, kein separater Speicher-Worker.
- [ ] SI4735-interne Task-/Timer-/Allokationsnebenwirkungen bleiben bis zur Fixierung der tatsächlichen Bibliotheksrevision offen.


## Korrektur des Such-Zwischenstands – initVfo() gefunden (2026-12-21)

Die früheren Notizen „nur Aufruf bekannt“ bzw. „Definition nicht gefunden“ waren Zwischenstände der ersten Dateisuche. Der Funktionskörper ist inzwischen in `ats-mini/Menu_german.cpp.src` lokalisiert. Der ATS-Build-Workflow kopiert diese Datei vor dem Compile nach `Menu.cpp`. Die alten Suchnotizen sind deshalb als historischer, überholter Zwischenstand zu lesen; die aktuelle Analyse samt Seiteneffekten steht im Abschnitt „ATS Mini Dev – VFO-Initialisierung vollständig lokalisiert“ bzw. im jeweiligen VFO-Abschnitt.


## Memorymanagement-Audit – Referenz (2026-12-21)

Die statische Prüfung der Memory-/Task-Lifecycle-Pfade ist in `docs/MEMORY_MANAGEMENT_AUDIT.md` zusammengefasst. Offene Punkte und priorisierte Risiken sind dort nach MEM-01 bis MEM-07 dokumentiert. Partitionierung und DualBoot bleiben unangetastet.

## Korrektur – FTX/AudioCapture-Lifecycle nach ATS-Port (2026-12-21)

Die früheren Bestandsaufnahmen in diesem Dokument beschreiben den Mini_OS-Altstand vor dem vollständigen ATS-Lifecycle-Port. Sie dürfen nicht mehr als Beschreibung des aktuellen Quellstands verwendet werden.

- [x] AudioCaptureService ist inzwischen auf den ATS-Ansatz umgestellt: Subscriber werden unter einem Lifecycle-Mutex verwaltet; bei null Subscriber wartet der Sampler kurz, prüft erneut synchronisiert und beendet anschließend seinen eigenen Task. Ein neuer Subscriber kann den Task race-sicher neu starten.
- [x] FtxDecoderService besitzt inzwischen einen kooperativen Stop-Request, Queue-Wakeup und Worker-Completion-Semaphore. exit() gibt Queue, Mutexes und Semaphore erst nach bestätigtem Workerende frei.
- [x] FtxDecoderService::enter() räumt nun auch Teilstarts auf, wenn Engine-/Offline-Pufferinitialisierung oder Subscriber-Registrierung fehlschlägt.
- [x] Der FTX-UI-Startpfad stellt bei fehlgeschlagenem Start WLAN und – falls bereits erfasst – den vorherigen Audiozustand wieder her.
- [x] Der FTX-UI-Stopp wartet zuerst auf das Ende des Decoder-Workers und stellt anschließend Amplifier/Mute sowie den vorherigen WLAN-Modus wieder her.
- [ ] Laufzeitmessungen der AudioCapture-/FTX-Task-Stacks und Wiederholungs-/Race-Tests bleiben offen.
- [x] News-/Weather-Worker werden bei WifiClient::suspend() jetzt kooperativ beendet; die Task-Stacks werden nach Rückkehr aus laufenden Netzwerkaufrufen freigegeben und beim Resume bedarfsgerecht neu gestartet.

**Aktuelle Quellgrundlage:** AudioCaptureService.cpp, FtxDecoderService.cpp, WifiClient.cpp, ClockService.cpp, TunerDriver.cpp und ats-mini-os.ino auf dev/first-build-preparation. Die älteren Tabellen zu permanentem AudioCapture-/FTX-Worker sind historische Vor-Port-Befunde.

## News-/Weather-Worker – kooperativer WLAN-Suspend (2026-12-21)

- [x] Befund bestätigt: News (8.192-Byte-Taskstack) und Weather (12.288-Byte-Taskstack) liefen vor dieser Änderung bei WLAN-Suspend weiter und pollten lediglich den Verbindungsstatus.
- [x] NewsService um kooperatives Stop-Request-/Running-API ergänzt. Der Worker prüft den Stop vor dem nächsten Refresh und zwischen Feedabrufen, beendet sich selbst und gibt damit seinen Taskstack frei.
- [x] WeatherService um kooperatives Stop-Request-/Running-API ergänzt. Der Worker beendet sich nach Abschluss/Abbruch des aktuellen Wetterabrufs selbst und gibt seinen Taskstack frei; ein gültiger letzter Snapshot bleibt erhalten und wird als veraltet markiert.
- [x] WifiClient::suspend() fordert beide Worker zum Stop auf.
- [x] WifiClient beendet Datenworker ebenfalls beim Wechsel auf OFF, AP_ONLY oder SYNC_ONLY sowie sobald keine Stationsverbindung bzw. keine erlaubten Datendienste mehr bestehen.
- [x] Beim Wiederverbinden werden beendete Worker anhand ihres tatsächlichen Running-Status erkannt und bei Bedarf neu gestartet. Ein noch auslaufender Worker wird nicht parallel dupliziert.
- [x] News-/Weather-Snapshots und News-Cache bleiben beim Workerende erhalten; nur die Task-Stacks werden freigegeben.
- [ ] Runtime prüfen: Taskliste/Heap vor WLAN, nach News+Weather-Start, nach Suspend und nach Wiederverbindung vergleichen.
- [ ] Race-/Stressprüfung für wiederholtes Suspend/Resume während DNS-/HTTPS-Aufrufen; Tasks beenden sich kooperativ erst nach Rückkehr aus dem aktuellen Netzwerkaufruf.
- [ ] DNS-Timeout und tatsächliche maximale Shutdown-Latenz am ESP32-S3 verifizieren; HTTP-Timeouts sind im Quellcode gesetzt, DNS-Verhalten muss praktisch gemessen werden.

**Sicherheitsgrenze:** Keine erzwungene Tasklöschung. Keine Änderung an Feed-Parser, Wetter-Parsing, Refreshintervallen, Cacheformat, Netzwerkzugangsdaten oder Radio-/Decoderpfaden. Kein Build, keine Actions, kein Flash und kein Hardwaretest durch den Assistenten.

**Quelländerungen:** NewsService.h/.cpp, WeatherService.h/.cpp, WifiClient.h/.cpp. Erster Code-Commit 03bea078b2a9e768e69dc1085e4c5087662d3aa1; letzter Korrektur-Commit fb6670aaf5c211da56651f3628aaf5b375b7c839.


## 22.12.2026 – Aktualisierung für Galaxy-OS: FreeRTOS-5.5-Retire statt Self-Delete

Dieses Dokument enthält ältere Mini_OS-/ATS-Vergleiche. Für den aktuellen Branch `firetvstick2k2-afk/Galaxy-OS` / `dev/first-build-preparation` gilt die folgende Plattformverifikation und Architekturkorrektur.

- [x] Arduino-ESP32 3.3.12 aus `firmware/galaxy-os/sketch.yaml` bestätigt; zugehöriger ESP-IDF-Familienstand 5.5.
- [x] ESP-IDF 5.5 `tasks.c` geprüft: `vTaskDelete(nullptr)` bzw. das Löschen eines auf einem anderen Core laufenden Tasks reiht den Task in die Termination-Liste ein; die Idle-Task gibt TCB und Stack später frei.
- [x] Derselbe Kernelpfad löscht einen nicht laufenden Task direkt durch `prvDeleteTCB()`; die Freigabe ist vor Rückkehr aus externem `vTaskDelete(handle)` erfolgt.
- [x] `INCLUDE_vTaskDelete`, `INCLUDE_vTaskSuspend` und `INCLUDE_eTaskGetState` sind in der ESP-IDF-5.5-Konfiguration aktiviert.
- [x] Der bisherige Weather-Pfad (Completion-Semaphore unmittelbar vor Self-Delete) ist kein sicherer Nachweis für bereits freigegebenen Task-Stack.
- [x] Neue Zielsequenz: Worker beendet alle Servicezugriffe → setzt geschützten Zustand `CompletionPending` → `vTaskSuspend(nullptr)` → Koordinator pollt `eTaskGetState()` → nur bei `eSuspended` externes `vTaskDelete(handle)` → Handle/State zurücksetzen.
- [x] Kein fremder Code darf den privaten Worker-Handle resumieren oder löschen.
- [ ] Dieselbe externe Retire-Semantik für StationLogo festlegen; dessen bisheriges `busy_=false` vor Self-Delete lässt ein Restart-Fenster offen.
- [ ] Gemeinsames Netzwerk-Worker-Gate für Weather und StationLogo implementieren.
- [ ] WifiClient-Pending-Suspend/Modewechsel und CW-/FTX-Pending-Start einschließlich Preset-Preview-Transaktion als übergeordneten Koordinator fertig spezifizieren.

**Aktuelle maßgebliche Architektur:** `docs/WEATHER_LIFECYCLE_DESIGN.md`, Abschnitte 11–14. Keine Firmwaredatei wurde geändert; kein Build, keine Action und kein Gerätetest.
