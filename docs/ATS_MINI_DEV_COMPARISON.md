# ATS Mini Dev ↔ Mini_OS – Best-of-both Vergleich

**Repositories**
- Mini_OS: `firetvstick2k2-afk/Mini_OS`, Branch `dev/first-build-preparation`
- Referenz: `firetvstick2k2-afk/ats-mini-dev`, Branch `development`

## Verbindliche Entscheidungsregel

Nicht pauschal ATS Mini Dev kopieren. Für jeden Bereich beide Implementierungen und ihre Zielumgebung vergleichen:
1. Bewährtes Radio-, Decoder- und Layoutverhalten aus ATS Mini Dev als Referenz nutzen.
2. Nachweislich bessere Mini_OS-Lösungen für Speicherverwaltung, RAM/PSRAM, Synchronisation, Ressourcenfreigabe und Stabilität behalten.
3. Die technisch bessere, sichere und messbare Lösung wählen – unabhängig vom Ursprung.
4. Abweichungen, Gründe, Risiken und offene Messungen dokumentieren.
5. Decoder-Worker und AudioCapture bleiben im aktuellen allgemeinen Memory-Optimierungsschritt unangetastet.

## StationLogoClient – Quellvergleich

### Gemeinsames Verhalten
- Beide Implementierungen halten einen geladenen Senderlogo-Block im RAM.
- Allokation bevorzugt PSRAM; bei Fehlschlag wird interner RAM versucht.
- Ein alter Logo-Block wird beim erfolgreichen Ersetzen durch einen neuen Block freigegeben.
- Der Lookup läuft als kurzlebiger Task; die Logo-Daten und der Mutex bleiben unabhängig davon erhalten.
- In den geprüften Client-/Layout-Dateien gibt es keinen expliziten Freigabepfad beim Verlassen des DAB-Layouts.

### Mini_OS-Vorteil
- Die retained Logo-Kopie wird über `MemoryManager::allocate/deallocate` verwaltet und ist damit in die vorhandene Modul-/Region-Bilanzierung eingebunden.
- ATS verwendet an dieser Stelle direkte `heap_caps_malloc/heap_caps_free`-Aufrufe.
- Diese Mini_OS-Speicherintegration bleibt erhalten; ein Rückbau auf rohe Heap-Aufrufe wäre kein Fortschritt.

### Layout-Lebenszyklus in Mini_OS
- `DisplayDriver::setFmLayout()` setzt aktuell nur die Layout-ID und invalidiert das Redraw-Generation-Flag.
- Der Renderer sperrt/verwendet das Logo nur bei `fmLayout_ == 0` und FM-Modulation.
- Die Logo-Allokation wird beim Verlassen des Layouts derzeit nicht ausdrücklich freigegeben.
- Ein laufender Lookup kann nach einer Freigabe noch fertig werden und erneut ein Logo installieren. Eine sichere Lösung muss diesen Race-Fall berücksichtigen.

## Zielverhalten (Nutzerentscheidung 2026-12-21)

- Logo bleibt im RAM, solange das DAB-/FM-Standardlayout aktiv ist und es benötigt wird.
- Beim Wechsel auf ein anderes Layout wird der nicht mehr benötigte Logo-Block freigegeben.
- Beim erneuten Wechsel zurück muss der Lookup wieder möglich sein.
- Freigabe, Renderer-Lock und spätere Installation werden race-sicher über den bestehenden Mutex koordiniert.
- Keine Änderungen an Decoder-Workern oder AudioCaptureService.

## Offene Arbeit

- [ ] Freigabe-/Retention-API für StationLogoClient entwerfen.
- [ ] Laufenden Lookup gegen spätere Installation nach Layoutwechsel absichern.
- [ ] Retry-/Request-Gating beim Wiedereintritt ins DAB-Layout zurücksetzen bzw. korrekt neu bewerten.
- [ ] Zentrale Layoutwechselpfade vollständig erfassen und Freigabe dort zuverlässig auslösen.
- [ ] Heap-/PSRAM-Messwerte vor, während und nach Layoutwechsel auf Hardware vergleichen.
- [ ] Quellvergleich nach Umsetzung wiederholen; ATS-Verhalten nicht ungeprüft überschreiben.

## Prüfstand

Statische Quellprüfung am 2026-12-21. Keine Firmware-Datei geändert, kein Build/Actions/Flash gestartet und keine Hardwaremessung durchgeführt.


## MEM-08 – Umsetzung im Mini_OS (2026-12-21)

- [x] Mini_OS MemoryManager-Allokation beibehalten; kein Wechsel zu rohen Heap-Aufrufen aus ATS.
- [x] Layoutwechsel-Freigabe in Mini_OS ergänzt, da sie im geprüften ATS-Logo-Client nicht vorhanden war.
- [x] Laufende Lookups über Generationstoken gegen verspätete Installation nach Layoutwechsel abgesichert.
- [x] Renderer-/Freigabe-Synchronisation über den vorhandenen Logo-Mutex beibehalten.
- [x] DAB-Logo bleibt bei bloßem Öffnen eines Menüs erhalten; Freigabe bei anderem FM-Layout bzw. Wegwechsel von FM.
- [ ] Build- und Hardwareverifikation.


## WeatherService / NewsService – HTTP- und Speichervergleich (2026-12-21)

### WeatherService

- ATS und Mini_OS verwenden in `fetchJson()` dieselbe grundlegende Body-Erfassung über `HTTPClient::getString()`.
- Beide prüfen vor `getString()` nur, ob eine bekannte Content-Length oberhalb des Limits liegt. Ein unbekannter Längenwert wird nicht als Fehler behandelt.
- Beide prüfen die tatsächliche Stringgröße erst nach dem vollständigen Einlesen. Bei unbekannter/Chunked-Länge ist das konfigurierte Limit deshalb keine garantierte Peak-Obergrenze.
- Mini_OS ist bei der Lebensdauer der Folgeobjekte besser: Response-String und JSON-Dokument werden phasenweise getrennt, Body-Strings vor Folgeanfragen freigegeben und Forecast-Felder per JSON-Filter reduziert.
- Mini_OS behält außerdem die ergänzte Heapdiagnostik pro Verarbeitungsphase.
- ATS setzt kürzere HTTP-Timeouts (3 s); Mini_OS verwendet 8 s. Keine pauschale Übernahme: Timeout-/Verfügbarkeitsverhalten muss separat gemessen werden.

**Entscheidung:** Mini_OS-Phasenmodell, JSON-Filter und Diagnostik beibehalten. Die gemeinsame Body-Grenzenlücke gezielt beheben, sobald das Verhalten der tatsächlich eingesetzten HTTPClient-Version bei Chunked-/unbekannter Content-Length geklärt ist.

### NewsService

- Mini_OS verwendet einen begrenzten Streamparser und puffert nicht die vollständige RSS/XML-Antwort.
- Die Response-Länge ist auf 98.304 Byte begrenzt; ungültige bzw. unbekannte Längen werden abgewiesen.
- Stack-HWM wird im Worker über mehrere TLS-/HTTP-/Parserphasen erfasst.
- Dieser Ansatz ist bereits klar begrenzter als das Weather-`getString()`-Muster. Kein Umbau ohne konkreten Messbefund.

### Offene Verifikation

- [ ] HTTPClient-/Transfer-Encoding-Verhalten der tatsächlich verwendeten Arduino-ESP32-Version prüfen.
- [ ] Weather-Response-Erfassung mit harter Grenze für bekannte und unbekannte Länge planen und implementieren.
- [ ] Weather-Task-Stack-HWM nach TLS/HTTP/JSON-Phasen ergänzen.
- [ ] Compile- und Hardwaremessungen nach Umsetzung.


## MEM-09 – Weather HTTP-Body-Grenze: Mini_OS gezielt verbessert (2026-12-21)

- ATS und der vorherige Mini_OS-Stand nutzten `HTTPClient::getString()`; damit wurde die vollständige Antwort vor der tatsächlichen Bodygrößenprüfung gepuffert.
- Der ESP32 Arduino Core 3.3.12 stellt `HTTPClient::writeToStream(Stream*)` bereit. Die geprüfte Implementierung verarbeitet Identity- und Chunked-Transfer-Encoding.
- Mini_OS verwendet nun einen eigenen `BoundedStringStream`, der keine Daten annimmt, sobald die resultierende Body-Länge 65.535 Byte überschreiten würde.
- Die String-Kapazität wird innerhalb desselben Limits gehalten. Bekannte zu große Content-Length wird vorab abgelehnt; unbekannte und Chunked-Längen werden beim Stream-Schreiben begrenzt.
- Bei Überschreitung wird der Transfer als Short-Write abgebrochen und der Teilbody verworfen.
- Mini_OS behält weiterhin sein phasenweises HTTP-/JSON-Lebensdauermodell und die JSON-Filter. Weather-Stack-HWM wird nun an den vorhandenen Heap-Messpunkten im Worker-Kontext mit erfasst.

**Entscheidung:** Diese Verbesserung ist eine gezielte Mini_OS-Erweiterung gegenüber dem geprüften ATS-Pfad. Keine ATS-Änderung und keine Decoder-/AudioCapture-Änderung.
- [x] Core-API 3.3.12 und Implementierung geprüft.
- [x] Begrenzten Response-Sink integriert.
- [x] Weather-Stack-HWM zu Phasenlogs ergänzt.
- [ ] Compile- und Hardwareverifikation.


### MEM-09 – Compilerkorrektur nach Core-3.3.12-Prüfung

- Run #111 deckte auf, dass `String::capacity()` im verwendeten ESP32-Core geschützt ist.
- Mini_OS fragt diese interne Methode nicht mehr ab. Der Stream-Sink verwaltet die eigene Reservegröße und nutzt öffentliche String-Methoden.
- Das Design der harten Body-Grenze bleibt unverändert; die Korrektur betrifft nur die Kapazitätsbuchführung.
- [x] Compilerdiagnose dokumentiert und korrigiert.
- [x] Run #112 erfolgreich: `Compile-only / esp32s3-ospi` abgeschlossen (`success`, Run-ID `50854973208`).


### MEM-09 – Compile-Nachweis und Hardwarestatus

- [x] Korrigierter `BoundedStringStream` kompiliert erfolgreich im festgelegten ESP32 Arduino Core 3.3.12.
- [ ] Hardwaremessung der Body-Obergrenze und Weather-Stack-/Heapwerte bleibt offen.


## MEM-10 – Weather-/News-Worker-Completion bei WLAN-Suspend (2026-12-21)

### ATS WeatherService

- ATS hält ein `SemaphoreHandle_t workerStopped_`.
- `taskEntry()` signalisiert die Completion nach Rückkehr aus `taskLoop()`.
- `stop()` setzt `stopRequested_` und wartet mit `xSemaphoreTake(workerStopped_, portMAX_DELAY)` auf das tatsächliche Worker-Ende, bevor es den Completion-Mechanismus freigibt.
- `fetchJson()` prüft den Stopwunsch vor HTTP-Aufbau, nach `GET()` und nach dem Body-Lesen. Ein laufender synchroner Request wird nicht gewaltsam abgebrochen; `stop()` wartet auf die Rückkehr.
- ATS verwendet 3-Sekunden-Timeouts, Mini_OS 8 Sekunden. Den Timeout nicht ungeprüft kopieren.

### Mini_OS-Abweichung

- Vor MEM-10 setzte Mini_OS `WeatherService::stop()` nur `stopRequested_` und kehrte sofort zurück. Diese Abweichung ist inzwischen behoben.
- Weather besitzt nun wie ATS ein Binary-Semaphore als Completion-Signal; `taskEntry()` signalisiert nach Rückkehr aus `taskLoop()`, und der Aufrufer wartet vor dem WLAN-Abschalten.
- NewsService hat im geprüften ATS-Repository kein direktes Gegenstück. Mini_OS verwendet dafür eine eigene Completion-Synchronisation und kooperative Stop-Prüfungen im DNS-/HTTP-/Streamparser-Pfad.
- `WifiClient::stopDataWorkers()` fordert beide Worker gleichzeitig zum Stop auf und wartet erst danach auf beide Completion-Signale.

### Entscheidung

- [x] ATS-Completion-Muster identifiziert und dokumentiert.
- [x] Unterschiede zwischen Weather und News abgegrenzt.
- [x] Completion-Semaphore für Weather und News in Mini_OS integrieren.
- [x] WLAN-Suspend so ordnen, dass Netzwerkressourcen erst nach bestätigter Completion abgeschaltet werden.
- [x] Stop-Race beim Decoder-Aufrufkontext prüfen; beide Stopwünsche werden vor dem Warten ausgelöst.
- [ ] Compile-Workflow und Hardware-Resume-Races verifizieren.

**Leitlinie:** Kein `vTaskDelete()` von außen und kein gewaltsames Abbrechen laufender TLS-/HTTP-/Parserpfade. Der WLAN-Suspend wartet auf kooperatives Ende. Decoder und AudioCapture bleiben vollständig unangetastet.


### MEM-10 – Umsetzungsdetails Mini_OS (2026-12-21)

- Weather übernimmt das ATS-Prinzip des Completion-Semaphores, behält aber Mini_OS' 8-Sekunden-Read-Timeout, phasenweise JSON-Verarbeitung und begrenzten Response-Stream.
- News erhält eine eigene Completion-Synchronisation, da im geprüften ATS-Stand kein NewsService existiert.
- Stop-Prüfungen brechen nicht gewaltsam in TLS-/HTTP-/DNS-Aufrufen ab. Sie verhindern aber Folge-Requests und verlassen den Streamparser kooperativ, sobald der aktuelle blockierende Lesevorgang zurückkehrt.
- Beide Worker erhalten den Stopwunsch parallel; erst nach beiden Completion-Signalen wird WLAN heruntergefahren.
- Kein Decoder-, AudioCapture-, Flash-Layout- oder Partitionierungs-Code geändert.

**Noch offen:** Compile-Ergebnis der MEM-10-Änderungen, Hardwaretest während DNS/TLS/HTTP/Parser und wiederholter Suspend-/Resume-Zyklen. Die Arduino-API für `WiFi.hostByName()` hat keinen expliziten Timeout-Parameter; tatsächliche DNS-Latenz bleibt Hardware-Prüfpunkt.

  
## Hardware-Randbedingung: Mini_OS Dual-Boot-Layout und Recovery-Preflight (2026-12-21)

Die tatsächliche Gerätetabelle (vom Nutzer per Displayfotos bestätigt) weist `app0` bei `0x010000` und `app1` bei `0x390000` mit jeweils **3584 KB** aus. Das entspricht **3.670.016 Byte je App-Slot**. Das Gerät ist auf die vorhandene 8-MB-Flash-Konfiguration ausgelegt.

Der Nutzer bestätigt aus eigener Hardwarepraxis, dass das Recovery vor dem Schreiben ablehnt:
- Images, die größer als der verfügbare App-Slot sind;
- Images mit unpassender 16-MB-FlashSize-Konfiguration.

Diese Prüfung wird als zusätzliche Recovery-Schutzschicht betrachtet. Die genaue Recovery-Implementierung ist damit noch nicht quellcode-seitig auditiert.

- [x] Slotgröße und Startadressen als feste Hardware-Randbedingung aufgenommen.
- [x] Nutzerbestätigtes Preflight-Verhalten dokumentiert.
- [ ] Recovery-Prüfcode separat untersuchen, falls im Repository verfügbar.

**Entscheidung:** Das bestehende Partitionsschema bleibt unverändert. Keine Änderung an FlashSize=8M, Slotgrößen, Offsets, Bootloader, DualBoot oder Recovery. Build-Prüfungen müssen weiterhin vor dem Flashen gegen 3584 KB pro App-Slot prüfen. Ein zu großes Image wird optimiert, nicht durch Vergrößern eines Slots passend gemacht.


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
