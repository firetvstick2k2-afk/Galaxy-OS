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

## 1. Task-Inventar Mini_OS

| Modul / Worker | Erzeugung | Verhalten beim Verlassen / Idle | Befund |
|---|---|---|---|
| AudioCaptureService / `audio-capture` | `xTaskCreatePinnedToCore(..., 4096, ..., nullptr, 0)` in `begin()` | Endlosschleife; bei 0 Subscriber nur 25 ms Delay und erneute Prüfung. Kein Task-Handle, kein Stop-Handshake, kein `vTaskDelete`. | **Persistenter Worker** |
| FtxDecoderService / `ftx-decoder` | `xTaskCreatePinnedToCore(..., 8192, ..., &task_, 1)` in `begin()` | `exit()` setzt `active_=false`, unsubscribed Audio, leert Queue und beendet Decoder-Engine. Worker bleibt in `for(;;)` und wartet auf Queue. Queue und Mutexes bleiben angelegt. | **Persistenter Worker + persistente Ressourcen** |
| CwDecoderService | Kein eigener Task | Subscriber von AudioCapture; `exit()` setzt inaktiv und unsubscribed. Der Audio-Worker bleibt aktiv. | Kein eigener Worker |
| NewsService / `NewsFeed` | `xTaskCreatePinnedToCore(newsWorker,...)` | `newsWorker` läuft in `for(;;)`, pollt Status und wartet 250 ms. In der geprüften Schnittstelle kein Stop-/Exit-Pfad. | **Persistenter Worker** |
| WeatherService / `WeatherWorker` | `xTaskCreatePinnedToCore(taskEntry,..., 12288,...,&taskHandle_,0)` | `taskLoop()` läuft in `for(;;)`; in der geprüften Implementierung kein Stop-Flag/Stop-Pfad und kein Task-Ende. | **Persistenter Worker** |
| StationLogoClient / `stationLogo` | Bei neuem Lookup dynamisch per `xTaskCreate(..., 8192, ..., nullptr)` gestartet; `LookupJob` wird dynamisch angelegt. | Task führt Lookup aus, setzt `busy_=false` und löscht sich selbst mit `vTaskDelete(nullptr)`. Kein Task-Handle/Completion-Semaphor; `logoMutex_` und `logoData_` leben über den Lookup hinaus. | **Kurzlebiger zusätzlicher Worker; Lebensdauer des Client-Objekts muss länger als Lookup sein** |\n| WifiClient | Kein eigener FreeRTOS-Task in den geprüften Pfaden | `suspend()` stoppt Scanner, TCP-Remote, mDNS, Webserver und WLAN. Startet Datenworker separat lazy; suspend ruft deren Stop nicht auf. | Lifecycle teilweise, Datenworker bleiben |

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

## 2a. Weitere geprüfte Mini_OS-Module (Inventur-Zwischenstand)\n\n| Modul | Gefundener Ablauf | Task-/Timer-Befund |\n|---|---|---|\n| `FmAudioFftService` | Subscriber von AudioCapture; `enter()`/`exit()` registrieren bzw. entfernen Callback. FFT wird in `update()` aus dem Hauptloop berechnet. | Kein eigener Task und kein FreeRTOS-Timer im geprüften Quelltext. Callback-Lebensdauer hängt am AudioCapture-Subscriber-Vertrag. |\n| `FmPanoramaService` | Nichtblockierende Zustandsmaschine; `tick()` prüft `millis()` und wartet zwischen Tuner-Schritten. | Kein eigener Task/Timer; zeitgesteuerte Arbeit im Hauptloop. |\n| `FmLivePanoramaService` | Steuert `FmPanoramaService` über `tick()` und einen `restartAtMs_`-Zeitpunkt; wiederholt Scans mit kurzer Pause. | Kein eigener Task/Timer; wiederholte Zustandsmaschine im Hauptloop. |\n| `WifiScanner` | Nutzt `WiFi.scanNetworks(true, ...)` und fragt Ergebnis über `scanComplete()` in `update()` ab. | Asynchroner WLAN-Treiber-Scan, aber kein selbst erstellter FreeRTOS-Task im Modul. `stop()` ruft `scanDelete()`. |\n| `TcpRemoteService` | Server/Client werden über `update()` im Hauptloop bedient; `stop()` schließt Client und Server. | Kein eigener Task/Timer im geprüften Quelltext. Zeitsteuerung über `millis()` für Listen-Retry, Statusausgabe und verzögertes Speichern. |\n| `FileManager` | Synchrone LittleFS-Dateioperationen; Kopieren in 512-Byte-Blöcken, Verzeichnisiteration. | Kein eigener Task/Timer; Schleifen laufen im Aufruferkontext. |\n| `StorageDiscovery` | Synchroner, begrenzter Verzeichnis-/Partitionsscan; Root-Logo-Organisation beim Start. | Kein eigener Task/Timer; rekursive Dateisuche ist auf Tiefe 4 begrenzt, Kandidatenliste auf 64 Einträge. Nutzt dynamische `std::vector<String>` in der Logo-Organisation. |\n| `EiBiService` | Download und Lookup werden inkrementell über `update()` bedient; HTTP-Timeout ist gesetzt. | Kein eigener Task/Timer im geprüften Quelltext. HTTP- und Dateiarbeit läuft im Hauptloop-Aufrufkontext; Download-Status wird über Flags geführt. |\n\n**Zwischenbefund:** Zusätzlich zu den bereits bekannten persistenten Audio-/FTX-/News-/Weather-Workern existiert mindestens ein weiterer kurzlebiger FreeRTOS-Worker in `StationLogoClient`. Die genannten FM-, WLAN-Scan-, TCP- und Dateimodule verwenden dagegen im geprüften Stand überwiegend nichtblockierende Zustandsmaschinen bzw. synchrone Aufruferkontexte statt eigener Tasks.\n\n## 3. Besonders relevante Unterschiede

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

- [ ] Restliche Quellmodule und Header noch systematisch gegen Task-/Timer-/Callback-Muster prüfen; bisherige Inventur ist ein Zwischenstand, kein vollständiger Abschluss.\n- [ ] `StationLogoClient`: Objekt-Lebensdauer während Lookup, parallele Updates, Mutex-/Logo-Puffer-Freigabe und Fehlerpfade genauer prüfen.\n- [ ] `StorageDiscovery`: Spitzenbedarf durch `std::vector<String>` und Dateisystem-Operationen bewerten.
- [ ] Prüfen, ob News-/Weather-Worker durch globale Singleton-Instanzen oder WifiClient-Lifecycle mehrfach gestartet werden können.
- [ ] Prüfen, ob die in Mini_OS genutzten Stack-Größen in Bytes der verwendeten ESP-IDF-/Arduino-Core-Version entsprechen und ob High-Water-Mark-Daten verfügbar sind.
- [ ] Reset-Logs des Nutzers mit den MemoryManager-Messungen korrelieren, sobald verfügbar.

## 8. Durchgeführte Arbeiten und Status

- [x] Mini_OS-Start-/Loop-Datei und zentrale Worker-Dateien geprüft.\n- [x] Erste zusätzliche Modulgruppe geprüft: FM-FFT, FM-Panorama, Live-Panorama, WiFiScanner, TcpRemoteService, FileManager, StorageDiscovery, EiBiService und StationLogoClient.\n- [x] Zusätzlichen kurzlebigen `stationLogo`-FreeRTOS-Worker identifiziert und dokumentiert.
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
