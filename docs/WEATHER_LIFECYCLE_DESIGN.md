# Weather Lifecycle – Architekturentwurf

**Stand:** 22.12.2026  
**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Ausgangs-HEAD:** `45f9634b27c7926c7abb236fb573672f978d8d94`  
**Status:** Entwurf nach abgeschlossenem Paket-A-Audit; noch keine Firmwareimplementierung.

## 1. Ziel und Schutzgrenzen

Der WeatherWorker darf nur laufen, wenn die Wetteransicht tatsächlich sichtbar ist und WLAN-Datendienste verfügbar sind. Stoppen, Disconnect, Reconnect, Suspend und Moduswechsel dürfen den Hauptloop nicht durch eine unbeschränkte Semaphore-Warteoperation blockieren.

Unverändert bleiben:
- Decoder-, AudioCapture-, DSP-, FFT- und Waterfall-Implementierungen.
- Bootloader, Partitionen, Flash-Offsets, DualBoot und Flash-Konfiguration.
- Das Entfernen des News-Features; es wird nicht wieder eingeführt.
- Die Regel: keine Builds/Actions durch den Assistenten und kein Gerätetest vor Abschluss der statischen Arbeit.

## 2. UI-Demand – einzige Quelle der Wahrheit

Der Weather-Bildschirm wird nur im Menü-Renderpfad angezeigt. `DisplayDriver::render()` rendert die Seite 18 nur bei geöffnetem Menü; `drawMenu()` delegiert Seite 18 an `drawWeatherScreen()`.

Daraus folgt die UI-Lease:

```cpp
const bool weatherDemand = menuOpen && menuPage == 18;
wifi.setWeatherDemand(weatherDemand);
```

Der Abgleich erfolgt im Hauptsketch **nach der Verarbeitung aller Encoder-/Menüereignisse und vor dem Rendern**. Damit wird der finale Zustand des aktuellen Loop-Durchlaufs verwendet.

- Eintritt in Seite 18: Lease wird aktiv.
- ShortPress zurück zu PROGRAMME: Lease wird freigegeben.
- LongPress schließt das Menü: Lease wird freigegeben.
- Ein bloßer Wert `menuPage == 18` ohne geöffnetes Menü reicht nicht.
- Das Schnellmenü ist kein überlagernder Weather-Zustand, da es nur bei geschlossenem Normalmenü geöffnet wird.
- Kein Request pro Loop-Tick; nur Zustandsflanken lösen Aktionen aus.

Der alte sticky Zustand `weatherRequested_` wird durch eine explizite Demand-Lease ersetzt. Reconnect darf ausschließlich eine aktuell aktive Lease fortsetzen.

## 3. Konfiguration und einmaliger Refresh

Web-Konfigurationsspeichern ist kein UI-Demand.

- `setPostalCode()` validiert und persistiert die PLZ.
- Eine erfolgreiche Änderung setzt lediglich `refreshPending` bzw. erhöht eine Konfigurationsgeneration.
- Der Handler `handleWeatherSave()` darf keinen eigenständigen Workerstart mehr auslösen.
- Ist die Wetter-Lease aktiv, übernimmt der aktive oder neu startende Worker die neue Konfiguration.
- Ist die Wetter-Lease nicht aktiv, bleibt der Refresh vorgemerkt und wird erst beim nächsten echten Eintritt ausgeführt.

PLZ-Daten werden nicht während eines Workerzugriffs im gemeinsamen Zeichenpuffer überschrieben. Der Worker erhält einen konsistenten lokalen Konfigurationssnapshot; Änderungen werden über eine Generation/geschützte Kopie signalisiert.

## 4. WeatherService-Zustandsautomat

Vorgesehene Zustände:

| Zustand | Bedeutung | Erlaubte Folge |
|---|---|---|
| `Idle` | Kein Worker aktiv, keine unquittierte Completion | `Starting` bei gültigem Demand |
| `Starting` | Semaphore/Task-Ressourcen werden vorbereitet und Task-Erzeugung läuft | `Running` oder zurück zu `Idle` mit Backoff |
| `Running` | Worker verarbeitet Refresh oder wartet auf Intervall | `StopRequested` oder Completion |
| `StopRequested` | Koordinator hat kooperatives Stop-Flag gesetzt | `CompletionPending` |
| `CompletionPending` | Worker hat das Ende signalisiert; Koordinator muss das Signal konsumieren | `Retiring` |
| `Retiring` | Completion ist konsumiert; kein neuer Workerstart im selben Update-Tick | `Idle` nach Retire-Gate |

Regeln:

1. Nur der Lifecycle-Koordinator verändert TaskHandle, Completion-Objekt und den zentralen Zustand.
2. `requestStop()` ist idempotent und blockiert nicht.
3. Der Worker prüft Stop vor und nach jeder Netzwerkphase sowie in Warte-/Retry-Pfaden.
4. Der Worker signalisiert Completion genau einmal und greift danach auf keine gemeinsam genutzten Service-Daten mehr zu.
5. Der Koordinator konsumiert Completion non-blockierend (Timeout 0); kein `portMAX_DELAY` im Hauptloop.
6. Ein neuer Start ist erst nach Completion-Konsum und Retire-Gate erlaubt.
7. Kann die Task-Erzeugung wegen vorübergehend noch nicht freigegebenem Stack-Speicher nicht erfolgen, wird nicht in jeder Loop-Runde erneut versucht; ein begrenzter Backoff greift.
8. Ein Startversuch ist nur zulässig, wenn Demand aktiv, WLAN verbunden, Datenmodus erlaubt, Konfiguration gültig und Backoff abgelaufen ist.

Die genaue technische Umsetzung des Retire-Gates und der Completion-Synchronisierung wird vor dem Patch gegen die FreeRTOS-/ESP32-Semantik finalisiert. Ein bloßes `volatile bool` gilt nicht als Thread-Synchronisierung.

## 5. Cross-Task-Synchronisierung

Im aktuellen Code sind folgende Risiken bestätigt:

- `stopRequested_`, `wifiConnected_` und `refreshRequested_` werden taskübergreifend verwendet, sind aber nur `volatile bool`.
- `refreshRequested_` wird sowohl aus dem Hauptloop/Webserver als auch aus dem Worker geschrieben.
- `postalCode_` wird vom Webserver-Kontext beschrieben und vom Worker gelesen.
- `snapshot_` ist bereits separat über `snapshotMux_` geschützt.

Vor Implementierung festzulegen:
- Atomare Flags oder ein klar begrenzter Critical-Section-/Mutex-Vertrag für Demand, Stop und Refresh.
- PLZ-Snapshot mit lokaler Worker-Kopie und Konfigurationsgeneration.
- Eindeutiger Besitz von Completion-Signal und TaskHandle.
- Kein Freigeben/Wiederverwenden eines Completion-Objekts, solange der Worker es noch verwenden kann.

## 6. WifiClient-Koordination

Der WifiClient koordiniert WLAN-Verfügbarkeit und Weather-Demand:

1. Completion pollen.
2. WLAN-/Datenmodusstatus bestimmen.
3. Bei fehlendem Demand oder fehlender Datenverfügbarkeit einmalig Stop anfordern.
4. Bei aktiver Lease und verfügbarer Verbindung nur aus `Idle` starten.
5. Höchstens einen neuen speicherintensiven Netzwerkworker je Loop-Update starten.
6. Reconnect startet nur bei weiterhin aktiver Lease.
7. `SYNC_ONLY` bleibt ausschließlich für Zeitsynchronisierung reserviert.

`weatherWorkerStarted_`, `weatherRequested_` und `weatherConfigChecked_` werden auf Redundanz geprüft und durch einen konsistenten Coordinator-Zustand ersetzt.

## 7. Asynchroner Suspend und WLAN-Moduswechsel

Ein bloßes Entfernen von `waitForStop()` aus `suspend()` wäre falsch: WLAN würde abgeschaltet, während der WeatherWorker noch Netzwerkoperationen ausführt.

- Suspend wird als Pending-Operation vorgemerkt.
- WLAN/Webserver/Funkhardware werden erst nach konsumierter Worker-Completion abgeschaltet.
- Ein Moduswechsel hält gewünschten und tatsächlich aktiven Modus auseinander, bis der Worker sicher beendet ist.
- Wiederholte Suspend-/Mode-Anforderungen werden zusammengeführt und idempotent verarbeitet.
- `SYNC_ONLY`-Timeout läuft durch denselben Abschlussmechanismus.

## 8. Decoder-Start-Gate – zwingende Abhängigkeit

CW- und FTX-Startpfade rufen aktuell `suspendWifiForDecoder()` auf und starten den Decoder unmittelbar danach. Ein asynchroner WLAN-Suspend darf diese Reihenfolge nicht brechen.

Deshalb muss der Hauptsketch eine Pending-Decoder-Anforderung halten:
- CW: Start erst, wenn `wifi.isOff()` bestätigt ist.
- FTX: Modus, Engine und Offline-Sync-Option bis zum Start erhalten.
- Presetstart: Preview-Snapshot erst nach erfolgreichem Decoderstart committen; bei Abbruch sauber zurückrollen.
- Ein bereits aktiver FTX-Decoder, der für eine Einstellungsänderung neu gestartet wird, muss seinen bestehenden Sessionpfad korrekt erhalten.
- Die Decoder-/Audio-/DSP-Implementierungen selbst bleiben unverändert.

## 9. Statische Abnahmekriterien vor Build-Gate

- [ ] Eintritt in Wetterseite startet höchstens einen Worker.
- [ ] ShortPress und LongPress geben die Lease frei.
- [ ] Verlassen während DNS/TLS/HTTP fordert Stop an, ohne den Hauptloop zu blockieren.
- [ ] Completion wird genau einmal konsumiert; doppelter Stop ist unschädlich.
- [ ] Reconnect ohne aktive Lease startet Weather nicht.
- [ ] Reconnect mit aktiver Lease startet nach sicherem Lifecycle-Abschluss erneut.
- [ ] Web-PLZ-Speichern ohne sichtbare Wetterseite startet keinen Worker.
- [ ] Web-PLZ-Speichern bei aktiver Wetterseite aktualisiert ohne Datenrennen.
- [ ] Fehlende PLZ und Task-Erstellungsfehler verursachen keinen Loop-Retry-Sturm.
- [ ] WLAN-Off, SYNC_ONLY und Moduswechsel warten asynchron auf den sicheren Abschluss.
- [ ] CW-/FTX-Starts warten auf bestätigtes WLAN-Off; Preset-Preview bleibt konsistent.
- [ ] Weather und StationLogo können keine unkontrollierten gleichzeitigen speicherintensiven Starts auslösen.
- [ ] Alle neuen Zustände, Fehlerpfade und Entscheidungen sind in den Audit-Dokumenten abgehakt bzw. offen dokumentiert.

**Freigabe:** Erst nach abgeschlossenem statischem Review und erfolgreicher Nutzer-Build-Verifikation. Bis dahin kein Gerätetest.


## 10. StationLogo als weiterer Netzwerk-Worker

Zusätzlicher Quellbefund aus `firmware/galaxy-os/src/logo/StationLogoClient.cpp` (Blob-SHA `f5e2b7839c1f8d305629d450a65e4edf27a900d1`):

- `StationLogoClient::update(state, wifiConnected)` verwirft den Parameter `wifiConnected` aktuell ausdrücklich und prüft ihn nicht.
- Bei aktivem Layout und passendem PI kann die Methode einen One-shot-Task `stationLogo` mit Stackparameter 8192 und Priorität 1 erzeugen.
- Der Lookup führt mehrere HTTP-Requests mit 5.000-ms-Connect- und 7.000-ms-Timeouts aus.
- Der Hauptloop ruft `wifi.update()` vor Eingabeverarbeitung und `stationLogoClient.update()` später im Loop auf. Beim Verlassen der Wetterseite kann daher ein Logo-Lookup starten, bevor der nächste WLAN-Update-Tick den Weather-Stop anfordert.
- Der Weather-Worker und der StationLogo-Worker können dadurch zeitlich überlappen. Das ist ein relevanter Ressourcen-/Netzwerk-Lifecycle-Punkt, auch wenn sie nicht im selben UI-Zustand gestartet werden.

Erforderliche Behandlung:
- [ ] StationLogo darf keinen Netzwerk-Task starten, wenn `wifiConnected == false`.
- [ ] StationLogo-Start muss während Weather `Running`, `StopRequested`, `CompletionPending` oder `Retiring` zurückgestellt werden.
- [ ] Die Freigabe für einen neuen speicherintensiven Netzwerk-Worker erfolgt zentral oder über einen eindeutigen Coordinator-Status.
- [ ] Ein zurückgestellter Logo-Lookup muss ohne Retry-Sturm zu einem späteren Loop-Tick erneut geprüft werden; der 60-s-Fehler-/Attempt-Backoff bleibt erhalten.
- [ ] Keine Änderungen an der Logo-Decodierung, dem Logo-RAM-Cache oder Display-Renderer im Weather-Lifecycle-Patch.

**Status:** zusätzlicher statischer Befund; noch keine Quellcodeänderung.
