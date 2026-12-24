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
| `CompletionPending` | Worker hat seine Arbeit beendet und markiert den Zustand; er läuft noch bis zur Selbst-Suspendierung | `Retiring` sobald `eTaskGetState()` `eSuspended` meldet |
| `Retiring` | Koordinator löscht den nachweislich suspendierten Worker extern; FreeRTOS gibt TCB und Stack synchron frei | `Idle` nach erfolgreichem `vTaskDelete()` und optionalem Ein-Update-Gate |

Regeln:

1. Nur der Lifecycle-Koordinator verändert TaskHandle, Completion-Objekt und den zentralen Zustand.
2. `requestStop()` ist idempotent und blockiert nicht.
3. Der Worker prüft Stop vor und nach jeder Netzwerkphase sowie in Warte-/Retry-Pfaden.
4. Nach Ende der Arbeit setzt der Worker unter dem Zustands-Lock `CompletionPending`, greift danach auf keine Service-Daten mehr zu und ruft `vTaskSuspend(nullptr)` auf. Er löscht sich ausdrücklich **nicht selbst**.
5. Der Koordinator pollt `eTaskGetState(taskHandle_)` non-blockierend. Solange der Worker noch `eRunning`/`eReady` ist, wird nichts gelöscht. Erst bei `eSuspended` darf der Koordinator fortfahren.
6. Der Koordinator ruft dann `vTaskDelete(taskHandle_)` von außen auf. Da der Worker suspendiert und auf keinem Core mehr aktiv ist, nimmt ESP-IDF 5.5 den Nicht-Running-Pfad und ruft `prvDeleteTCB()` direkt auf; TCB und Stack sind beim Rücksprung aus `vTaskDelete()` freigegeben. Kein Warten auf die Idle-Task und kein Completion-Semaphor nötig.
7. `taskHandle_` wird ausschließlich vom Koordinator verwaltet. Nach erfolgreichem externem Delete setzt er den Handle auf `nullptr`; anschließend folgt `Retiring` und erst im nächsten Update-Tick `Idle` (konservatives Start-Gate, nicht mehr als Speicherfreigabe-Mechanismus).
8. Die Verfügbarkeit von `eTaskGetState`, `vTaskSuspend` und `vTaskDelete` wurde im ESP-IDF-5.5-FreeRTOSConfig geprüft: `INCLUDE_eTaskGetState=1`, `INCLUDE_vTaskSuspend=1`, `INCLUDE_vTaskDelete=1`.
9. Kann Task-Erzeugung wegen Speichermangel fehlschlagen, wird nicht in jeder Loop-Runde erneut versucht; ein begrenzter Backoff greift.
10. Ein Startversuch ist nur zulässig, wenn Demand aktiv, WLAN verbunden, Datenmodus erlaubt, Konfiguration gültig und Backoff abgelaufen ist.

**Warum kein Self-Delete:** ESP-IDF v5.5 legt selbstgelöschte oder auf dem anderen Core noch laufende Tasks auf `xTasksWaitingTermination`; die Idle-Task räumt TCB und Stack später frei. Das Completion-Signal unmittelbar vor `vTaskDelete(nullptr)` beweist deshalb keine bereits erfolgte Speicherfreigabe. Der externe Delete eines nachweislich suspendierten Tasks vermeidet dieses Fenster. Die Implementierung muss sicherstellen, dass kein anderer Code den privaten Worker-Handle resumiert oder löscht.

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


## 11. Verifizierte FreeRTOS-5.5-Completion-/Retire-Semantik (22.12.2026)

Die Plattformangaben aus `firmware/galaxy-os/sketch.yaml` pinnen Arduino-ESP32 3.3.12. Dessen Paketmanifest ordnet die Plattform dem ESP-IDF-5.5-Paket zu; der Repository-Dependency-Audit nennt den gebündelten Build `idf-release_v5.5-b774170f-v3`.

Geprüfte Upstream-Dateien:
- `espressif/esp-idf`, Tag `v5.5`, `components/freertos/FreeRTOS-Kernel/tasks.c`
- `espressif/esp-idf`, Tag `v5.5`, `components/freertos/config/include/freertos/FreeRTOSConfig.h`
- `espressif/arduino-esp32`, Tag `3.3.12`, `cores/esp32/main.cpp`

Exakte Kernelbefunde:
- [x] `vTaskDelete()` prüft, ob der Zieltask auf einem der beiden Kerne gerade läuft.
- [x] Ist der Task aktuell laufend (einschließlich Ausführung auf dem jeweils anderen Core), kommt er auf `xTasksWaitingTermination`; die Idle-Task ruft später `prvDeleteTCB()` auf und gibt TCB/Stack frei.
- [x] Ist der Zieltask nicht laufend, ruft `vTaskDelete()` `prvDeleteTCB()` direkt auf. Die Freigabe ist dann vor der Rückkehr aus dem API-Aufruf abgeschlossen.
- [x] Die Idle-Task ruft `prvCheckTasksWaitingTermination()` am Anfang ihres Loops auf; das ist die verzögerte Self-Delete-Bereinigung.
- [x] `INCLUDE_vTaskDelete=1`, `INCLUDE_vTaskSuspend=1` und `INCLUDE_eTaskGetState=1` sind im ESP-IDF-5.5-FreeRTOSConfig definiert.
- [x] `eTaskGetState()` unterscheidet `eRunning`, `eReady`, `eBlocked`, `eSuspended`, `eDeleted` und `eInvalid`. Der API-Kommentar weist auf mögliche Zustandsänderung zwischen Abfrage und Auswertung hin; für den geplanten Worker-Retire-Pfad bleibt der Task nach `vTaskSuspend(nullptr)` jedoch suspendiert, da ausschließlich der Koordinator den privaten Handle besitzt und ihn nicht resumed.
- [x] Arduino `loopTask` wird über `xTaskCreateUniversal(..., ARDUINO_RUNNING_CORE)` gestartet. Die sichere externe Löschung hängt nicht von einer Annahme über den Loop-Core ab: ein nachweislich suspendierter Task läuft auf keinem Core.

### Festgelegter Weather-Worker-Abschluss

1. Worker beendet alle HTTP-/JSON-/Snapshot-Arbeiten und schreibt die finale Snapshot-/Statusänderung.
2. Worker setzt `CompletionPending` unter dem State-Lock.
3. Worker ruft `vTaskSuspend(nullptr)` auf und greift danach nie wieder auf Service-/Semaphore-/Snapshot-Daten zu.
4. Der Loop-Koordinator prüft `eTaskGetState(taskHandle_)` ohne zu warten.
5. Nur bei `eSuspended` ruft der Koordinator `vTaskDelete(taskHandle_)` auf.
6. Da der Task nicht mehr läuft, gibt ESP-IDF TCB und dynamischen Stack im externen Delete-Pfad synchron frei.
7. Erst nach Rückkehr aus `vTaskDelete()` setzt der Koordinator `taskHandle_ = nullptr` und geht in `Retiring`; danach wird `Idle` freigegeben.

Ein Completion-Semaphor ist für diese konkrete Zustandsfolge nicht erforderlich; der geschützte Servicezustand plus der FreeRTOS-Taskzustand bilden die Zwei-Phasen-Übergabe. Falls die Implementierung später einen Semaphore-/Notification-Pfad benötigt, muss dessen zusätzlicher Besitz-/Cleanup-Vertrag separat begründet werden.

**Noch zu prüfen vor Implementierung:** Alle Pfade, die einen Worker vor normalem Abschluss beenden könnten; die genaue State-Lock-Semantik; Task-Erstellungsfehler; Shutdown während aktiver HTTP-Phase; und die Vermeidung jeglicher Resume-/Delete-Aufrufe außerhalb des Koordinators.


## 12. WifiClient – gewünschter Modus, aktiver Modus und Suspend-Pending

Zusätzlicher Abgleich von `WifiClient::suspend()`, `setMode()`, `applyMode()`, `isOff()` und `update()`:

- [x] `suspend()` stoppt heute Worker synchron, bevor Scanner, TCP-Remote, mDNS, WebServer und Funkhardware abgeschaltet werden.
- [x] `setMode()` schreibt heute `mode_` und Preferences vor dem synchronen Worker-Stop; `applyMode()` führt anschließend den eigentlichen Funkmoduswechsel aus.
- [x] `isOff()` prüft heute `!started_ || mode_ == OFF`. Weil `mode_` schon vor dem tatsächlichen Hardwarewechsel geändert wird, kann die Abfrage bei einem zukünftigen asynchronen Moduswechsel zu früh `true` melden.
- [x] Der Hauptloop ruft `wifi.update()` vor Encoder-/Menüereignissen auf. Weather-Demand muss deshalb nach der Eingabeverarbeitung als gewünschter Zustand gespeichert und im nächsten Koordinator-Tick verarbeitet werden.
- [x] `SYNC_ONLY` ruft `suspend()` aus dem WifiClient-Update selbst auf; auch dieser Pfad muss durch denselben Pending-Abschluss laufen.

Erforderliche Trennung:
- `requestedMode_`: zuletzt vom Nutzer gewünschter/gespeicherter Modus.
- `activeMode_`: tatsächlich auf Hardware angewendeter Modus.
- `suspendPending_`: Hardwareabschaltung angefordert, aber noch nicht abgeschlossen.
- `isOff()`: ausschließlich tatsächlichen Hardware-/Startzustand melden; nie allein aus einem bereits gesetzten Wunschmodus ableiten.
- `setMode()`: validiert und speichert die Anforderung, startet aber keinen Moduswechsel, solange ein Netzwerkworker noch nicht sicher retired ist.
- `update()`: stoppt betroffene Worker kooperativ, pollt deren Retire-Zustand und führt erst nach vollständiger Freigabe `applyMode()`/Hardware-Off aus. Wiederholte Anforderungen überschreiben oder vereinigen den Pending-Wunsch deterministisch.
- `dataServicesAllowed()`, `connected()`, Scanner und WebServer verwenden den tatsächlich aktiven Zustand, nicht einen noch ausstehenden Wunschmodus.

## 13. CW-/FTX-Start – Pending-Start statt synchronem Decoderstart

Die aktuellen Aufrufstellen wurden erneut gezählt:

- `suspendWifiForDecoder()` → `wifi.suspend()`.
- FTX wird über `enterFtxDecoderSession()` aus mehreren Menüpunkten, Direktstarts und dem Offline-Sync-Neustart gestartet.
- CW wird sowohl direkt aus dem Menü als auch über `startDecoderPreset()` gestartet.
- `startDecoderPreset()` wird an mindestens drei Menü-/Direktstartstellen verwendet; beim FTX-Preset wird aktuell nach erfolgreichem synchronem Start `commitFtxPresetPreview()` ausgeführt.
- CW-/FTX-Exitpfade rufen `restoreWifiAfterDecoder()` auf.

Daraus folgt:
- [ ] `suspendWifiForDecoder()` darf nur einen Suspend anfordern und nicht mehr so tun, als wäre WLAN unmittelbar aus.
- [ ] Jeder CW-/FTX-Start wird als Pending-Start gespeichert; Decoder `enter()` darf erst ausgeführt werden, wenn `wifi.isOff()` den tatsächlichen abgeschlossenen Hardwarezustand bestätigt.
- [ ] Pending-Daten umfassen Decoderart, FTX-Modus, Engine, Offline-Sync-Option und ggf. Presetindex/-Preview-Transaktion.
- [ ] Preset-Preview wird erst nach tatsächlichem Decoderstart committed; bei Abbruch/Startfehler wird der bisherige Rollback-Pfad ausgeführt.
- [ ] Ein bereits aktiver FTX-Decoder, der bei Änderung von Offline-Sync neu gestartet wird, benötigt einen expliziten Replace-/Restart-Zustand; alte Session und Audio-Snapshot dürfen nicht versehentlich verloren gehen.
- [ ] Decoder-Exit stellt den zuvor gewünschten WLAN-Modus erst nach Decoderende wieder her; zwischen Restore-Anforderung und echter WLAN-Verfügbarkeit darf kein Worker starten.
- [ ] Audio-/Decoder-/DSP-/FFT-Implementierungen bleiben unangetastet; nur die Start-/Stop-Orchestrierung im Hauptsketch wird angepasst.

## 14. StationLogo – zweiter kurzlebiger Task und gemeinsamer Netzwerk-Worker-Gate

Der StationLogo-Worker wird über `StationLogoClient::update()` im Hauptloop angefordert. Er führt lokale LittleFS-Suche und ggf. mehrere Remote-HTTP-Anfragen aus. Der übergebene `wifiConnected`-Parameter wird derzeit verworfen; `runLookup()` prüft WLAN erst vor Remote-Requests.

- [x] `busy_ = false` wird im TaskEntry vor `vTaskDelete(nullptr)` gesetzt. Ein neuer Lookup kann dadurch vor der tatsächlichen Idle-Task-Freigabe des alten Task-Stacks zugelassen werden.
- [x] StationLogo besitzt aktuell kein TaskHandle und kein Completion-/Retire-Protokoll.
- [x] Ein laufender Logo-Lookup kann beim Wechsel in Wetter oder beim WLAN-Suspend noch aktiv sein.
- [ ] StationLogo auf denselben externen Retire-Grundsatz umstellen: Task beendet Arbeit, setzt CompletionPending, suspendiert sich; Loop-Koordinator löscht nur bei `eSuspended` extern.
- [ ] Stop-Request zwischen lokalen/Remote-Phasen prüfen; ein bereits blockierendes HTTP-GET endet über die konfigurierten Timeouts, danach darf keine weitere Remote-Phase beginnen.
- [ ] `busy_` erst nach erfolgreichem externem Delete zurücksetzen.
- [ ] Weather und StationLogo teilen sich einen zentralen Netzwerk-Worker-Gate: höchstens ein speicherintensiver Anwendungstask zur gleichen Zeit; Gate bleibt bis nach externem Task-Delete belegt.
- [ ] WLAN-Suspend/Modewechsel wartet auf Retire sowohl von Weather als auch StationLogo, bevor WebServer/Funkhardware abgeschaltet werden.
- [ ] Lokale Logo-Lookups offline bleiben fachlich möglich, müssen aber denselben Task-/RAM-Gate respektieren.
- [ ] Logo-Parsing, LittleFS-Cacheformat, Bilddaten, Renderer und UI bleiben unverändert.

**Paket-B-Status:** FreeRTOS-Retire-Semantik ist geklärt. Der übergeordnete Coordinator für Weather + StationLogo + WifiClient-Pending-Operationen + Decoder-Pending-Starts ist noch zu spezifizieren. Kein Firmware-Patch, bis dieser Ablauf und alle Fehler-/Rollback-Pfade vollständig feststehen.


## 15. Gemeinsamer NetworkWorkerCoordinator – verbindliches Orchestrierungsmodell

Die geprüften Abhängigkeiten lassen sich nicht sicher nur in `WifiClient` oder nur in `WeatherService` lösen. Weather, StationLogo und WLAN-Suspend/Modewechsel teilen denselben knappen Netzwerk-/Heap-Ressourcenbereich. Der Hauptsketch ist außerdem der einzige Ort, an dem UI-Demand und aktuelle Station-/Decoder-Aktionen zusammenlaufen.

Daher wird ein eigener, loop-basierter Koordinator vorgesehen:

- `firmware/galaxy-os/src/network/NetworkWorkerCoordinator.h`
- `firmware/galaxy-os/src/network/NetworkWorkerCoordinator.cpp`

### Verantwortlichkeiten

1. Einziger Scheduler für Weather- und StationLogo-Anwendungsworker.
2. Pollt beide Service-Lifecycle-Zustände non-blockierend.
3. Erteilt höchstens einem speicherintensiven Netzwerkworker gleichzeitig die Startfreigabe.
4. Priorisiert sichtbares Weather gegenüber einem noch nicht gestarteten Logo-Lookup.
5. Hält das Worker-Gate bis zum erfolgreichen externen `vTaskDelete()` belegt.
6. Stoppt alle Worker bei WLAN-Suspend oder Moduswechsel und meldet erst dann `allRetired()`.
7. Hält einen neuesten ausstehenden Logo-Lookup statt eine unbeschränkte Warteschlange aufzubauen.
8. Übernimmt Weather-Demand als Lease; Web-Konfigurationsspeichern darf keinen Demand erzeugen.

### Vorgesehene Schnittstelle (Entwurf, noch nicht implementiert)

```cpp
class NetworkWorkerCoordinator {
public:
  void setWeatherService(WeatherService* service);
  void setStationLogoClient(StationLogoClient* client);

  void setWeatherDemand(bool active);
  void requestStationLogo(const RadioSnapshot& snapshot, bool remoteAllowed);

  void requestStopAll();
  void update(bool dataServicesAvailable);
  bool allRetired() const;
  bool anyWorkerActiveOrRetiring() const;
};
```

Die Schnittstelle ist ein Architekturvorschlag. Vor dem Patch werden const-/Lock-Vertrag, Snapshot-Kopie, Startfehler und Service-Lifetime anhand der konkreten Klassen finalisiert.

### Deterministische Update-Reihenfolge

1. Service-Retire-Zustände pollen; suspendierte Tasks extern löschen.
2. Falls WLAN-Suspend/Modewechsel ansteht: Stop für alle Services halten; keine neuen Starts.
3. Bei fehlendem Weather-Demand: Weather-Stop anfordern.
4. Bei aktivem Weather-Demand und verfügbarer Verbindung: StationLogo ggf. stoppen; Weather erhält Startpriorität.
5. Nur wenn Weather vollständig `Idle` und kein Stop/Retire offen ist, darf ein ausstehender StationLogo-Auftrag starten.
6. Vor jedem neuen Start wird das Worker-Gate atomar erworben; nach Taskstart bleibt es bis zum externen Delete belegt.
7. WLAN darf erst abgeschaltet bzw. umgeschaltet werden, wenn `allRetired()` wahr ist.
8. Nach WLAN-Restore werden nur aktuell gültige Leases/Anforderungen fortgesetzt.

### Einbindung

- `WifiClient` besitzt den gewünschten/aktiven WLAN-Modus und Pending-Suspend-/Modewechselzustand.
- `NetworkWorkerCoordinator` besitzt den Worker-Scheduler und beide Service-Retire-Zustände.
- Der Hauptsketch meldet nach der Eingabeverarbeitung `setWeatherDemand(menuOpen && menuPage == 18)`.
- Der Hauptsketch meldet den jeweils aktuellen Logo-Auftrag über `requestStationLogo(...)`; der Koordinator entscheidet über den tatsächlichen Start.
- `WifiClient::update()` lässt den Koordinator pollen und führt Hardware-Off/Modewechsel erst nach `allRetired()` aus.
- `isOff()` meldet nur den tatsächlichen, abgeschlossenen Funk-Off-Zustand.

### Fehler-/Prioritätsregeln

- Weather-Demand hat Vorrang vor einem noch nicht gestarteten Logo-Lookup.
- Ein laufender Logo-Lookup erhält einen kooperativen Stop-Request; der aktive HTTP-Aufruf darf über seine konfigurierten Timeouts auslaufen, bevor der Task suspendiert und extern gelöscht wird.
- Ein fehlgeschlagener Taskstart gibt das Gate frei und setzt einen begrenzten Retry-Backoff.
- Wiederholte UI-/Mode-/Suspend-Anforderungen sind idempotent; der letzte gewünschte WLAN-Modus gewinnt.
- Keine Warteschlange mit mehreren alten PI/Frequenz-Aufträgen; nur der neueste gültige Logo-Auftrag bleibt pending.
- Bei unklarem Taskzustand bleibt das Gate geschlossen. Lieber verzögerter Start als parallele Worker oder vorzeitiges WLAN-Off.

**Status:** Architekturvorschlag für den Gesamtkoordinator; noch kein Code. Vor Firmwareänderungen sind alle Aufrufer, Rollback-Pfade und Service-Lifetime-Verträge abschließend zu prüfen.


## 16. Decoder-Pending-Start – konkrete Transaktionsregeln

Die Decoder-Call-Sites und die FTX-Preset-Preview-Transaktion wurden bis in die aufrufenden Menüpfade verfolgt.

### Pending-Start-Datensatz

Ein einzelner ausstehender Start wird im Hauptsketch gehalten; keine Queue mehrerer Decoderstarts:

- Art: CW oder FTX.
- FTX-Modus (FT8/FT4), Engine und Offline-Sync-Option.
- Optionaler Presetindex und Kennzeichnung, ob eine FTX-Preset-Preview-Transaktion offen ist.
- Ziel-Menüseite und gewünschter UI-Übergang.
- Request-Generation, damit Abbruch/Ersetzung einer alten Anforderung eindeutig ist.

### Ablauf

1. Menü-/Direktstart validiert Preset und stimmt die Frequenz wie bisher ab.
2. Startanforderung wird gespeichert; WLAN-Suspend wird angefordert.
3. Solange `wifi.isOff()` noch false ist, startet kein Decoder. UI bleibt im bisherigen Menü oder zeigt einen eindeutigen Pending-Zustand.
4. Sobald der WifiClient den tatsächlichen Hardware-Off-Zustand meldet, wird genau eine Pending-Anforderung ausgeführt.
5. FTX: bestehende `enterFtxDecoderSession()`-Rollback- und Audio-Snapshot-Logik wird in eine reine `...Now()`-Startfunktion aufgeteilt, die kein WLAN mehr suspendiert.
6. CW: `cwDecoder.enter()` wird erst im bestätigten WLAN-Off-Zustand aufgerufen. Das bisherige Verhalten, bei fehlgeschlagenem CW-Start die Diagnose-Seite trotzdem zu öffnen, bleibt erhalten.
7. Bei erfolgreichem FTX-Presetstart wird `commitFtxPresetPreview()` **erst jetzt** ausgeführt. Bei fehlgeschlagenem Start wird `cancelFtxPresetPreview()`/Rollback ausgeführt.
8. Bei Startfehler oder Abbruch wird der WLAN-Restore angefordert; `wifiPausedForDecoder` bleibt bis zum bestätigten Restore-Request konsistent.
9. Ein neuer Decoderstart wird abgewiesen, solange bereits eine Pending-Anforderung besteht. Back/Cancel darf die Pending-Anforderung gezielt verwerfen und die Preset-Preview zurückrollen.
10. FTX-Neustart nach Offline-Sync-Änderung behält den bisherigen Audio-Output-Snapshot und übergibt Modus/Engine/Offline-Sync als neue Pending-Anforderung. Der alte FTX-Service wird erst beim eigentlichen Start über dessen vorhandenes `enter()`-/`exit()`-Verhalten ersetzt.

### Erfasste Call-Sites

- [x] Direktstart per Encoder-Klick auf einer Decoder-Presetfrequenz.
- [x] Decoder-Presetstart aus den Decoder-Kategorien.
- [x] FTX-Presetstart aus der Preset-Vorschau einschließlich Commit/Rollback.
- [x] FTX-Start aus PROGRAMME > DECODER (beide Engines).
- [x] FTX-Neustart nach Änderung von Offline-Sync.
- [x] CW-Direktstart über Main-Menu-Adapter.
- [x] CW-Presetstart.
- [x] CW-/FTX-Exit und WLAN-Restore-Aufrufstellen.

## 17. SYNC_ONLY – erneuter Start nach abgeschlossenem Suspend

Zusätzlicher Befund im aktuellen Hauptloop:

- [x] Der Hauptloop ruft `wifi.ensureStarted()` auf, wenn `wifi.mode() == SYNC_ONLY && wifi.isOff()`.
- [x] Der SYNC_ONLY-Abschluss ruft `suspend()`; diese setzt `started_ = false`, lässt den konfigurierten Modus aber auf `SYNC_ONLY`.
- [x] Damit erfüllt der nächste Hauptloop-Durchlauf dieselbe Startbedingung erneut. Ein bereits erfolgreich abgeschlossener Sync kann so erneut gestartet werden.
- [ ] Ein einmaliger `syncOnlyCompletedForBoot_`-/Attempt-State oder eine gleichwertige explizite Transition muss verhindern, dass derselbe SYNC_ONLY-Auftrag nach erfolgreichem Abschluss automatisch wieder startet.
- [ ] Ein neuer expliziter SYNC_ONLY-Auftrag muss den Attempt-State zurücksetzen.
- [ ] Bei Timeout und bei Erfolg muss die gewünschte Folge (aus bleiben oder definierter Retry) getrennt und dokumentiert werden.

**Wichtig:** Das ist ein statisch aus dem Loop-/Suspend-Pfad abgeleiteter Kontrollflussbefund; kein Runtime-Test wurde durchgeführt.


## 18. Cross-Task-Lockvertrag und Konfigurationsgeneration

### WeatherService

Ein einzelner kurzer `controlMux_` schützt ausschließlich kleine POD-/Flag-/Arrayzustände:

- WorkerState.
- Stop-Request.
- Refresh-Pending.
- Konfigurationsgeneration.
- PLZ-Puffer (12 Bytes).
- ggf. Netzwerkverfügbarkeits-Snapshot, falls nach dem Koordinatorvertrag noch erforderlich.

Regeln:
- [ ] `volatile`-Flags entfernen; jeder taskübergreifende Lese-/Schreibzugriff läuft über atomare Operation oder denselben Lock.
- [ ] Kein `String`-Bauen, NVS-/Preferences-Zugriff, HTTP, JSON, Logging, Heap-Allokation oder Semaphore-Aufruf innerhalb des Critical Sections.
- [ ] `setPostalCode()`: validieren und NVS schreiben außerhalb des Locks; danach PLZ-Puffer kopieren, Generation erhöhen und Refresh vormerken innerhalb eines kurzen Locks.
- [ ] `postalCode()`/ `hasConfiguredLocation()`: unter Lock in lokalen Stackpuffer kopieren; erst danach String-/Validierungsarbeit.
- [ ] Worker nimmt zu Beginn jeder Fetch-Phase einen konsistenten lokalen PLZ-Snapshot plus Generation. Während des gesamten Requests wird der globale PLZ-Puffer nicht gelesen.
- [ ] Nach Fetch prüft der Worker die Generation erneut. Bei Änderung wird das Ergebnis verworfen und ein Refresh bleibt pending; veraltete Ortsdaten dürfen nicht publiziert werden.
- [ ] `refreshPending` wird unter demselben Lock gelesen/gelöscht/gesetzt, damit ein zeitgleiches Web-Update nicht verloren geht.
- [ ] `stopRequested` wird über eine kurze Helper-Abfrage unter demselben Lock gelesen; Netzwerk- und JSON-Arbeit bleibt außerhalb des Locks.
- [ ] `snapshotMux_` bleibt getrennt. Nie `controlMux_` und `snapshotMux_` gleichzeitig halten.

### StationLogoClient

- [ ] `logoMutex_` schützt Layout-/Generation-/Stop-/State-/Logo-Pointer-Zustand; TaskHandle wird ausschließlich durch den Loop-Koordinator verwaltet.
- [ ] Kein `volatile busy_` als Synchronisationsersatz.
- [ ] Kein Mutex-Lock über HTTP-/LittleFS-Gesamtoperationen; nur kurze Pointer-/State-Updates.
- [ ] Generation und Stop-Flag werden zwischen HTTP-Phasen geprüft; ein bereits laufendes GET wird nicht von außen abgebrochen.
- [ ] `busy_` bleibt bis nach erfolgreichem externem Delete gesetzt.

### Lock-Reihenfolge

1. `controlMux_` bzw. `logoMutex_` nur für kurze Zustands-/Snapshotkopien halten.
2. Locks freigeben, bevor Service-/Snapshot-Locks, NVS, HTTP, LittleFS, Heap oder Logging betreten werden.
3. Nie einen Service-Lock halten, während auf Worker-Completion oder Taskzustand gewartet wird.
4. Nur der Hauptloop-Koordinator darf TaskHandle löschen und Worker-Gate freigeben.

## 19. SYNC_ONLY – einmaliger Auftrag pro expliziter Anforderung

- [ ] `syncOnlyStartPending_` wird beim Boot genau dann gesetzt, wenn der gespeicherte Modus SYNC_ONLY ist.
- [ ] Eine explizite Nutzerauswahl von SYNC_ONLY setzt den Pending-Start erneut.
- [ ] Nach erfolgreicher Synchronisierung oder definiertem Timeout wird der Auftrag als abgeschlossen markiert, bevor WLAN abgeschaltet wird.
- [ ] Der Hauptloop darf nicht allein aus `mode()==SYNC_ONLY && isOff()` immer wieder starten; er muss zusätzlich `syncOnlyStartPending_` prüfen.
- [ ] Decoder-Suspend/Restore darf einen bereits abgeschlossenen SYNC_ONLY-Auftrag nicht unbeabsichtigt erneut auslösen.


## 20. Implementierungsvertrag – öffentliche Service-APIs

Die folgenden Namen bilden den verbindlichen Schnittstellenentwurf für den ersten zusammenhängenden Patch. Anpassungen sind nur zulässig, wenn sie in diesem Dokument und den Übergaben begründet werden.

### WeatherService

- `bool startWorker()`: nur aus `Idle`, mit gültiger PLZ und vom Koordinator erteilter Startfreigabe.
- `void requestStop()`: idempotent, setzt nur den geschützten Stop-Request.
- `void pollLifecycle()`: non-blockierend; führt den externen Delete nur bei `CompletionPending` plus `eSuspended` aus.
- `bool isIdle() const` und `bool isActiveOrRetiring() const`: lesen den geschützten Zustand.
- `void requestRefresh()`, `bool setPostalCode(...)`, `String postalCode() const`, `bool hasConfiguredLocation() const`, `Snapshot snapshot() const`.
- Kein öffentliches `waitForStop()`; keine Service-API darf den Loop auf HTTP/TLS-Ende warten lassen.

### StationLogoClient

- `bool startLookup(const RadioSnapshot&, bool remoteAllowed)`: ausschließlich vom Koordinator nach Gate-Freigabe.
- `void requestStop()`: kooperativ, ohne HTTP-Aufruf von außen zu unterbrechen.
- `void pollLifecycle()`: non-blockierender externer Retire-Pfad.
- `bool isIdle() const` und `bool isActiveOrRetiring() const`.
- `bool setLayoutActive(bool)`, `bool hasLocalLogo(...)`, `lockLogo()/unlockLogo()` bleiben für UI/Renderer erhalten.
- Der bisherige autonome `update(...)`-Startpfad wird entfernt; Hauptsketch fordert nur noch einen Lookup beim Koordinator an.

### NetworkWorkerCoordinator

- `void attach(WeatherService&, StationLogoClient&)`.
- `void setWeatherDemand(bool)`.
- `void requestStationLogo(const RadioSnapshot&, bool remoteAllowed)`: speichert höchstens den neuesten Auftrag.
- `void update(bool dataServicesAvailable, bool allowStarts)`: pollt beide Services, stoppt bei Bedarf und startet maximal einen Worker.
- `bool allRetired() const`: true nur, wenn beide Services Idle und ohne TaskHandle sind.
- `bool anyWorkerActiveOrRetiring() const`.
- `void clearPendingLogoRequest()`.

### WifiClient

- `void setNetworkWorkerCoordinator(NetworkWorkerCoordinator*)`.
- `suspend()` wird zum nicht-blockierenden Request und verändert Hardwarezustand erst nach `allRetired()`.
- `setMode()` speichert den letzten gewünschten Modus als Pending; `activeMode` bleibt bis zum sicheren Apply unverändert.
- `update()` pollt den Koordinator und führt Suspend/Modewechsel erst bei `allRetired()` aus.
- `isOff()` meldet nur den tatsächlichen abgeschlossenen Funk-Off-Zustand.
- `requestWeather()`, `startDataWorkers()`, `stopDataWorkers()` und die redundanten Weather-Worker-Flags entfallen zugunsten der UI-Lease und des Koordinators.

### Hauptsketch

- Globale Instanz `NetworkWorkerCoordinator networkWorkers`; Services werden in `setup()` verdrahtet.
- Nach vollständiger Encoder-/Menüverarbeitung wird `networkWorkers.setWeatherDemand(menuOpen && menuPage == 18)` gesetzt.
- Der StationLogo-Pfad meldet nur den aktuellen Snapshot/Remote-Erlaubnisstatus an `requestStationLogo()`; er startet keinen Task selbst.
- `weatherService.update()` entfällt, da Lifecycle-Polling zentral über WifiClient/Coordinator erfolgt.
- Pending-Decoder-Start wird unmittelbar nach `wifi.update()` geprüft, damit WLAN-Off im selben Loop-Durchlauf als abgeschlossener Zustand genutzt werden kann.

**Implementierungsreihenfolge:** 1) WeatherService + StationLogo Retire, 2) NetworkWorkerCoordinator, 3) WifiClient Pending-Suspend/Mode, 4) Hauptsketch Demand-/Logo-Wiring, 5) Decoder-Pending-Start und SYNC_ONLY-Gate, 6) statischer Gesamt-Review. Kein Build/Action/Gerätetest durch den Assistenten.


## 21. Implementierungsstand – erster Firmware-Schnitt (22.12.2026)

### Umgesetzte Änderungen

- [x] `WeatherService`: Completion-Semaphore für den Worker-Ende-Pfad entfernt.
- [x] `WeatherService::taskEntry()` markiert Completion unter `lifecycleMux_` und suspendiert sich anschließend selbst.
- [x] `WeatherService::pollLifecycle()` prüft Completion und `eTaskGetState()==eSuspended`; nur der Loop löscht den Task extern und gibt damit TCB/Stack frei.
- [x] `WeatherService::waitForStop()` ist vorerst als Legacy-Kompatibilität erhalten, wartet aber nicht mehr auf eine Semaphore; es pollt den externen Retire-Pfad. Der Aufrufer blockiert damit weiterhin bis zum Worker-Ende und wird in einem folgenden WLAN-Coordinator-Schritt entfernt.
- [x] `StationLogoClient`: TaskHandle wird jetzt gespeichert; `busy_` bleibt bis zum externen Delete gesetzt.
- [x] StationLogo-Worker setzt Completion unter `logoMutex_`, suspendiert sich und wird durch `pollLifecycle()` extern gelöscht.
- [x] `requestStop()` invalidiert die laufende Lookup-Generation; `shouldStop()` prüft den Stop-/Layout-/Generation-Zustand zwischen den Netzwerkphasen.
- [x] Hauptloop pollt beide Lifecycle-Endpunkte. So werden One-shot-Logo-Tasks auch nach normalem Ende tatsächlich freigegeben.
- [x] Vor jeder Quelländerung wurden die aktuellen Dateien samt Blob-SHA vom Branch abgerufen.

### Geänderte Firmwaredateien

| Datei | Änderung |
|---|---|
| `src/weather/WeatherService.h/.cpp` | Weather-Retire und Completion-Synchronisierung |
| `src/logo/StationLogoClient.h/.cpp` | Logo-TaskHandle, kooperativer Stop und externer Retire |
| `galaxy-os.ino` | Lifecycle-Polling im Hauptloop |

### Bewusst noch offen

- [ ] `WifiClient::stopDataWorkers()` ruft weiterhin den Legacy-Blocking-Wait auf. WLAN-Suspend/Modewechsel ist deshalb noch nicht nicht-blockierend.
- [ ] Der gemeinsame `NetworkWorkerCoordinator` und das exklusive Weather-/Logo-Worker-Gate sind noch nicht implementiert.
- [ ] Weather-Control-State und PLZ-Snapshot/Generation sind noch nicht vollständig auf den zuvor festgelegten Lockvertrag umgestellt.
- [ ] Pending-WLAN-Moduswechsel, Decoder-Pending-Start und SYNC_ONLY-Einmalzustand sind noch nicht implementiert.
- [ ] Vollständige statische Prüfung aller Call-Sites und Fehlerpfade steht aus.

**Zwischenstand:** Die beiden Worker besitzen nun einen externen Retire-Pfad; der übergeordnete Coordinator ist noch nicht verdrahtet. Bis dahin bleibt der alte synchrone WifiClient-Aufruf bestehen, damit WLAN nicht vorzeitig abgeschaltet wird. Kein Build, keine Actions, kein Flash und kein Gerätetest.


## 22. Implementierungsstand – Coordinator, WLAN-Pending und Weather-Control-State (22.12.2026)

### Implementiert

- [x] Neues Modul `src/network/NetworkWorkerCoordinator.h/.cpp` angelegt und im Hauptsketch verdrahtet.
- [x] Coordinator pollt beide Lifecycle-Endpunkte und startet maximal einen der beiden speicherintensiven Worker.
- [x] Weather-Demand ist eine UI-Lease: `menuOpen && menuPage == 18`; der Demand wird nach der Eventverarbeitung gesetzt.
- [x] Weather hat Vorrang. Ein aktiver StationLogo-Lookup erhält einen kooperativen Stop-Request; sein Gate bleibt bis zum externen Delete belegt.
- [x] StationLogo-Aufträge werden auf den neuesten PI-/Frequenz-Snapshot zusammengeführt und innerhalb des Retryfensters dedupliziert.
- [x] StationLogo erhält `remoteAllowed` explizit. Offline-Lookups dürfen lokale LittleFS-Logos prüfen, aber keine Remote-HTTP-Anfragen starten.
- [x] Weather- und Logo-Worker werden ausschließlich vom Loop-Kontext extern gelöscht; das Gate wird erst danach frei.
- [x] WifiClient besitzt nun `requestedMode_` und `mode_` als getrennte Werte. `mode()`, `isOff()` und `dataServicesAllowed()` melden den aktiven Zustand, bis die Worker retired sind.
- [x] WLAN-Moduswechsel laufen über `modeChangePending_`; der Hauptloop pollt Worker non-blockierend und wendet den neuen Modus erst nach `allRetired()` an.
- [x] `WifiClient::suspend()` ist jetzt ein nicht-blockierender Request. `finishSuspend()` schaltet Hardware/WebServer erst nach vollständigem Worker-Retire ab.
- [x] SYNC_ONLY besitzt einen einmaligen Start-Pending-Zustand. Nach Erfolg oder Timeout wird WLAN suspendiert, ohne dass derselbe Auftrag im nächsten Loop automatisch erneut startet.
- [x] Weather-Cross-Task-Zustand verwendet jetzt `controlMux_` statt `volatile`: PLZ, WLAN-Status, Stop-Request und Refresh-/Konfigurationsgeneration werden konsistent kopiert.
- [x] NVS-/String-Arbeit bleibt außerhalb des Control-Critical-Sections.
- [x] Weather-Fetch verwendet einen lokalen PLZ-Snapshot. Ändert sich die Konfigurationsgeneration während des Abrufs, wird das Ergebnis verworfen und mit der neuen Konfiguration erneut gearbeitet.
- [x] Die Hauptloop-Integration unterdrückt neue Workerstarts, solange ein WLAN-Moduswechsel pending ist.

### Noch vorhandene Kompatibilitätsgrenze

- [ ] `suspendAndWait()` wird aktuell noch vom Decoder-Einstieg verwendet. Es pollt den neuen asynchronen Suspend, wartet aber synchron, bis WLAN wirklich aus ist. Das erhält die bisherige CW-/FTX-Semantik und verhindert, dass Decoder mit noch aktivem WLAN starten.
- [ ] CW-/FTX-Pending-Startobjekt im Hauptsketch implementieren; danach kann auch diese letzte synchrone Decoder-Brücke entfernt werden.
- [ ] FTX-Restart nach Offline-Sync-Änderung sowie Preset-Preview-Commit/Rollback in die Pending-Transaktion übernehmen.
- [ ] Alle Decoder-Aufrufstellen und Cancel-/Fehlerpfade statisch gegenprüfen.
- [ ] Den nicht mehr vom WifiClient verwendeten Weather-Legacy-`waitForStop()`-Wrapper nach vollständigem Call-Site-Review entfernen.
- [ ] Vollständiger statischer Gesamt-Review; Build/Flash/Test erfolgen anschließend durch den Nutzer.

### Sicherheitsgrenzen

- Decoder-/Audio-/DSP-/FFT-Implementierungen wurden nicht geändert.
- Keine Arduino-/ESP-IDF-Abhängigkeit oder Buildkonfiguration geändert.
- Kein Build, keine GitHub Actions, kein Flash und kein Gerätetest gestartet.
- Alle Quelländerungen erfolgten auf `dev/first-build-preparation`; `main` blieb unangetastet.

**Nächster konkreter Schritt:** Pending-Decoder-Start im Hauptsketch, damit `suspendAndWait()` vollständig entfallen kann.


### Nachtrag – zentraler Poll und Remote-Logo-Entzug (22.12.2026)

- [x] Lifecycle-Polling liegt jetzt ausschließlich beim `NetworkWorkerCoordinator`; doppelte direkte Poll-Aufrufe aus dem Hauptsketch wurden entfernt.
- [x] Hauptsketch blockiert Workerstarts sowohl bei `modeChangePending_` als auch bei `suspendPending_`.
- [x] StationLogo hält die Remote-Berechtigung des aktiven Jobs fest. Bei Verlust der Datenservice-Verbindung fordert der Coordinator den Remote-Job kooperativ zum Stop auf.
- [x] WLAN-Moduswechsel und Suspend bleiben bis zum tatsächlichen externen Delete gesperrt; der aktive WLAN-Zustand wird vorher nicht als OFF gemeldet.

**Offene Grenze bleibt unverändert:** Decoder-Aufrufer verwenden `suspendAndWait()` als synchrone Übergangsbrücke, bis Pending-CW-/FTX-Start umgesetzt ist.


### Korrektur der Decoder-Scope-Entscheidung (22.12.2026)

Die vorherige Formulierung „Pending-CW-/FTX-Start“ ist zu breit und wird durch diese Festlegung korrigiert:

- [x] CW wird in diesem Arbeitspaket **nicht** angefasst. Der vorhandene CW-Decoder ist nicht verwendbar und soll später sauber portiert/ersetzt werden.
- [x] RTTY und weitere noch nicht portierte bzw. nicht brauchbare Decoder bleiben ebenfalls unangetastet.
- [x] Die beiden vorhandenen FT8-Engines (Original und Experimental) funktionieren und sind zu erhalten.
- [ ] Die Pending-Start-Transaktion wird zunächst ausschließlich für die beiden FT8-Varianten geplant und umgesetzt.
- [ ] Vor Codeänderungen alle FT8-Aufrufstellen, Session-Start/-Stop, Offline-Sync und Preset-Preview-Commit/Rollback prüfen.
- [ ] Keine Änderungen an Decoder-DSP, Audio-Sampling oder den funktionierenden FT8-Algorithmen; nur Start-/Lifecycle-Orchestrierung.
- [ ] FT4 bleibt außerhalb dieses eng begrenzten Arbeitspakets, bis sein Status und gewünschter Umfang separat geklärt sind.

**Verbindliche Grenze:** Keine CW-/RTTY-Portierung in diesem Schritt. Bestehende FT8-Original- und Experimental-Implementierungen dürfen durch die Lifecycle-Änderung nicht regressieren.


### Korrektur der FT8-WLAN-Annahme (22.12.2026)

Die vorherige Pending-Decoder-Planung enthielt eine falsche pauschale Annahme: FT8 darf nicht auf WLAN-Off warten. Beide vorhandenen FT8-Varianten funktionieren und benötigen die WLAN-Verbindung für die Zeitsynchronisation (NTP).

Verbindliche Architekturkorrektur:
- [x] FT8 Original und FT8 Experimental bleiben unverändert und werden nicht wegen des Decoderstarts vom WLAN getrennt.
- [x] WLAN bleibt für NTP-Zeitsynchronisation verfügbar; ein bereits synchronisierter Zeitstatus ist zusätzlich sauber zu erhalten.
- [ ] FT8-Start darf nicht von `wifi.isOff()` abhängen.
- [ ] Pending-Start muss die aktuelle WLAN-/NTP-Verfügbarkeit berücksichtigen und darf die Netzwerkverbindung nicht selbst abschalten.
- [ ] WLAN-Suspend/Off bleibt ausschließlich für Decoder-/Betriebsfälle vorgesehen, die es tatsächlich benötigen; CW/RTTY sind derzeit nicht Teil dieser FT8-Arbeit.
- [ ] Vor Änderungen an FT8-Aufrufstellen tatsächliche Zeit-Sync-Aufrufe und beide Engine-Pfade im Code prüfen.

**Korrektur:** Die vorherige Formulierung „Decoder erst nach bestätigtem WLAN-Off starten“ gilt ausdrücklich nicht für FT8 und wird für die FT8-Integration verworfen.


## 23. Konsolidierter Ist-Abgleich und offene Abnahme (22.12.2026)

**Geltungsbereich:** Dieser Abschnitt konsolidiert die historischen Entwurfs-Checklisten aus Abschnitt 9 bis 20 mit dem tatsächlich vorhandenen Quellcode. Für den aktuellen Aufgabenstand ist Abschnitt 23 zusammen mit `docs/NEXT_SESSION_HANDOFF.md` Abschnitt 14 maßgeblich. Die früheren offenen Checkboxen in den Entwurfsabschnitten sind historische Zwischenstände und dürfen nicht isoliert als aktueller Implementierungsstatus gelesen werden.

### 23.1 Im Quellcode umgesetzt (statisch geprüft)

- [x] Weather-Worker: Completion markieren, selbst suspendieren, extern im Loop-Kontext löschen.
- [x] StationLogo-Worker: TaskHandle/Completion verwalten, kooperativ stoppen, zwischen lokalen/Remote-Phasen auf Stop prüfen und extern löschen.
- [x] NetworkWorkerCoordinator: zentraler Lifecycle-Poll, exklusives Weather-/Logo-Worker-Gate, Weather-Priorität und neuester pending Logo-Snapshot.
- [x] Weather-Demand als sichtbare UI-Lease; Setzen nach Menü-/Eventverarbeitung.
- [x] Remote-Logo-Lookup nur bei expliziter Datenservice-Freigabe; kooperativer Stop bei Verlust der Remote-Berechtigung; lokale LittleFS-Prüfung offline möglich.
- [x] Weather-Control-State über `controlMux_`; PLZ-Snapshot und Konfigurations-/Refresh-Generationen; veraltete Fetch-Ergebnisse werden verworfen.
- [x] Getrennter `snapshotMux_`; keine gemeinsame Haltezeit mit dem Control-Lock vorgesehen.
- [x] WifiClient: gewünschter und aktiver Modus getrennt; Moduswechsel und Suspend warten non-blockierend auf den externen Worker-Retire.
- [x] Workerstarts während WLAN-Suspend/Moduswechsel gesperrt; Hardware-Off erst nach `allRetired()`.
- [x] SYNC_ONLY-Einmalauftrag: Start-Pending beim Boot/bei expliziter Moduswahl und Verbrauch beim Start/Abschluss, damit Erfolg oder Timeout nicht automatisch denselben Auftrag erneut starten.
- [x] Hauptsketch übergibt Weather-Demand, Logo-Auftrag und Startfreigabe an den Coordinator; direkte doppelte Lifecycle-Polls sind entfernt.

### 23.2 Noch offen – FT8 und NTP (kritischer nächster Schritt)

Die FT8-WLAN-Korrektur aus dem vorangehenden Nachtrag ist eine verbindliche Architekturentscheidung. Der Quellcode erfüllt sie derzeit **noch nicht**:

- [ ] `enterFtxDecoderSession()` ruft weiterhin `suspendWifiForDecoder()` auf.
- [ ] Bei aktivem WLAN führt dieser Pfad `wifi.suspendAndWait()` aus und schaltet die Verbindung vor dem Decoderstart ab.
- [ ] `FtxDecoderService::enter()` verlangt derzeit zusätzlich `wifiOff == true` und weist einen Start bei aktivem WLAN zurück.
- [ ] Das Service-Start-Gate so ändern, dass FT8 bei aktivem WLAN starten kann und WLAN/NTP nicht selbst abschaltet. Die Änderung bleibt auf Start-/Lifecycle-Freigabe beschränkt; FT8-Decoderkerne, DSP und Audio-Sampling bleiben unangetastet.
- [ ] Pending-FT8-Anforderung im Hauptsketch ergänzen: FT8-Modus, Engine Original/Experimental, Offline-Sync-Option, optionaler Presetindex/Preview-Transaktion und Request-Generation.
- [ ] Zeitbedingung erhalten: Experimental benötigt laut bestehendem Servicevertrag synchronisierte UTC; Original darf ohne UTC nur mit der bereits vorgesehenen Offline-Sync-Option starten. Keine stillschweigende Änderung dieser fachlichen Regeln.
- [ ] FT8-Auftrag bei fehlender erforderlicher Zeitsynchronisation kontrolliert pending halten oder sauber ablehnen; WLAN bleibt für NTP aktiv.
- [ ] FT8-Preset-Preview erst nach tatsächlichem Start-Erfolg committen. Cancel, Timeout und Startfehler müssen den bestehenden Radio-Snapshot-Rollback ausführen.
- [ ] Neustart nach Offline-Sync-Änderung als Replace-/Restart-Transaktion erhalten; Audio-Output-Snapshot weder verlieren noch doppelt wiederherstellen.
- [ ] FT8-Exit darf keinen WLAN-Restore auslösen, wenn die FT8-Session das WLAN nicht pausiert hat.
- [ ] Alle FT8-Aufrufstellen einschließlich Preset-Direktstart, Presetvorschau, PROGRAMME > DECODER und Offline-Sync-Neustart auf den neuen Ablauf umstellen.

**Scope-Schutz:**
- [x] FT8 Original und FT8 Experimental bleiben erhalten.
- [x] FT4 bleibt außerhalb dieses Arbeitspakets, bis separat geklärt.
- [x] CW und RTTY bleiben unangetastet; keine Portierung oder Refaktorierung.
- [x] Keine Änderungen an FT8-DSP, Decoderalgorithmen oder Audio-Sampling.

### 23.3 Weitere offene Punkte und Abnahme

- [ ] `WeatherService::waitForStop()` und `stop()` sind als Legacy-Blocking-Wrapper noch vorhanden. Alle Repository-Call-Sites abschließend prüfen und erst danach entfernen, falls ungenutzt.
- [ ] Vollständiger statischer Review der Worker-Retire-, WLAN-Pending-, NTP-, FT8-Start-, Restart-, Cancel-, Exit- und Fehlerpfade.
- [ ] Laufzeitabnahme aller Akzeptanzfälle aus Abschnitt 9 und 10: Wetter-Lease, Stop während DNS/TLS/HTTP, Reconnect mit/ohne Demand, PLZ-Änderung während Fetch, fehlende PLZ/Task-Erstellungsfehler, Logo-Priorität/Remote-Entzug, WLAN-Off/Moduswechsel und SYNC_ONLY bei Erfolg/Timeout.
- [ ] FT8 Original/Experimental mit WLAN/NTP, bereits synchronisierter Uhr, erforderlicher Offline-Sync-Konfiguration, Preset-Preview-Commit/Rollback, Cancel, Restart und Exit durch den Nutzer testen.
- [ ] Erst nach statischem Review den Nutzer-Build abwarten. Der Assistent startet keine Actions, Builds, Flash-Vorgänge oder Gerätetests.

**Audit-Hinweis:** Der Abgleich erfolgte anhand der aktuellen Quelltexte auf `dev/first-build-preparation`; er ist keine Build- oder Hardwareabnahme. Die vollständige Datei-/SHA-Liste und die detaillierte Aufgabenübergabe stehen in `docs/NEXT_SESSION_HANDOFF.md`, Abschnitt 14.


## 24. FT8-WLAN/NTP-Pending-Start – Implementierungsstand (22.12.2026)

Dieser Abschnitt ergänzt den Audit in Abschnitt 23.2. Er ersetzt nicht die dort aufgeführten Laufzeit-Abnahmepunkte.

### Im Quellcode umgesetzt

- [x] FT8-Einstieg suspendiert WLAN nicht mehr; NTP bleibt verfügbar.
- [x] `FtxDecoderService::enter()` akzeptiert WLAN aktiv nur für FT8. FT4 behält die bisherige WLAN-Off-Voraussetzung.
- [x] Pending-FT8-Anforderung hält Engine, Offline-Sync-Option, optionalen Presetindex/Preview-Commit, UI-Ziel, Request-Generation und Replace-Status.
- [x] Fehlt UTC und ist Offline-Sync nicht erlaubt, bleibt der Auftrag pending. Der Hauptloop prüft nach dem NTP-/Clock-Update erneut.
- [x] Original darf nur mit der bestehenden Offline-Sync-Option ohne UTC starten. Experimental benötigt weiterhin synchronisierte UTC.
- [x] Ein aktiver FT8-Lauf bleibt während eines wartenden Restart-Auftrags aktiv; der Austausch erfolgt erst, wenn die Zeitbedingung erfüllt ist.
- [x] Audio-Output-Snapshot bleibt über den Session-Austausch erhalten und wird bei Exit/Fehler kontrolliert wiederhergestellt.
- [x] Preset-Preview wird erst nach erfolgreichem Decoderstart committed; Cancel/Fehler rollen den Radio-Snapshot zurück.
- [x] Long-Press bricht pending Starts ab; Auswahlwechsel im Presetmenü beendet die alte Preview-Transaktion und plant die neue Vorschau erneut ein.
- [x] SYNC_ONLY-Randfall: Wenn ein vorheriger One-shot abgelaufen ist und UTC weiter fehlt, fordert FT8 genau eine neue Synchronisationsrunde im gleichen SYNC_ONLY-Modus an. Ein Timeout erzeugt keine automatische Endlosschleife; der Auftrag bleibt pending und kann vom Nutzer abgebrochen werden. Nach erfolgreichem NTP darf SYNC_ONLY WLAN gemäß bestehendem Vertrag wieder abschalten; AP_CONNECT/CONNECT bleiben während FT8 aktiv.
- [x] Gemeinsamer FT8-Exit räumt Decoder, Log und Audio-Ausgabe auf. WLAN-Restore erfolgt nur, wenn der Decoderpfad WLAN tatsächlich pausiert hatte.

### Bewusst unverändert

- [x] FT4 behält den bisherigen WLAN-Off-Eintrittspfad.
- [x] CW und RTTY bleiben unangetastet.
- [x] FT8 Original/Experimental DSP, Decoderalgorithmen und Audio-Sampling bleiben unangetastet.
- [x] Keine Änderung an `WifiClient` oder dem NetworkWorkerCoordinator in diesem Implementierungsschritt.

### Noch offen

- [x] Statischer Review aller betroffenen Start-/Fehler-/Cancel-/Restart-/Exit-Aufrufstellen abgeschlossen.
- [x] SYNC_ONLY-Randfall statisch geprüft und Retry im konfigurierten Modus implementiert.
- [ ] Nutzer-Laufzeitabnahme FT8 Original/Experimental, WLAN/NTP, Offline-Sync, Preset-Preview, Cancel, Restart und Exit.
- [ ] FT4-Regressionsprüfung mit seinem bisherigen WLAN-Off-Ablauf.
- [ ] Nutzer-Build und Hardwaretest abwarten; keine Builds/Actions/Flash-Vorgänge durch den Assistenten.

**Stand:** Firmwareänderungen sind in GitHub gespeichert und statisch nachgeprüft, aber nicht gebaut oder auf Hardware getestet. Detaillierte Commits und Blob-SHAs: `docs/NEXT_SESSION_HANDOFF.md`, Abschnitt 16.



## 25. Decoderwechsel während eines wartenden FT8-Starts

### Risiko

Ein FT8-Start kann bei fehlender UTC-Synchronisation pending bleiben. Vor diesem Nachtrag konnten FT4 oder CW gestartet werden, ohne den wartenden FT8-Auftrag in jedem Fall zu verwerfen. Nach späterer NTP-Synchronisation hätte dadurch ein alter FT8-Auftrag unerwartet starten können.

### Lifecycle-Regel

Ein Wechsel auf einen anderen Decoder ist ein expliziter Supersede des wartenden FT8-Auftrags:

1. Vor dem WLAN-Suspend eines Nicht-FT8-Decoders den pending FT8-Auftrag abbrechen.
2. Bei einer Preset-Preview zuerst den ursprünglichen Radio-Snapshot zurückrollen.
3. Nur wenn der Rollback erfolgreich ist, den neuen Decoderpfad fortsetzen.
4. Bei fehlgeschlagenem Rollback den neuen Decoderstart blockieren.
5. FT8 selbst darf diese WLAN-Suspend-Hilfsfunktion weiterhin nicht aufrufen.

### Umsetzung auf `dev/first-build-preparation`

- [x] `suspendWifiForDecoder(reason)` bricht einen vorhandenen pending FT8-Auftrag ab.
- [x] FT4 nutzt den abgesicherten WLAN-Suspend-Einstieg; FT8 behält den NTP-kompatiblen WLAN-Pfad.
- [x] CW-Presetstart und direkter CW-Menüstart prüfen die Suspend-/Cancel-Freigabe, bevor Audio-Capture gestartet wird.
- [x] Call-Site-Inventur im Hauptsketch nach der Änderung erneut durchgeführt.
- [x] Fehlerpfad: misslingt der Radio-Snapshot-Rollback, wird der neue Decoderstart abgelehnt.

**Code-Commit:** `4b87a31ccd9208d6fab6362f4cea3f0e16b02f65`  
**Datei:** `firmware/galaxy-os/galaxy-os.ino`  
**Blob-SHA:** `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7`

### Abnahmegrenze

- [ ] Statischer Gesamt-Review der verbleibenden Menü-/Sessionwechsel abschließen.
- [ ] FT8 Original/Experimental und FT4 später am Gerät prüfen; insbesondere pending NTP, Decoderwechsel, Cancel und Audio-Restore.
- [ ] Kein Build, Flash oder Gerätetest durch den Assistenten.


## 26. Begrenzung der HTTP-Antworten im Station-Logo-Worker

Der HTTP-Helper für Station-Logo- und Radio-Browser-Abfragen darf die Antwortgröße nicht erst nach dem vollständigen Einlesen prüfen.

- [x] Bekannte Content-Length oberhalb des jeweiligen Limits wird vor dem Einlesen abgelehnt.
- [x] Antworten ohne bekannte Content-Length werden mit BoundedStringStream und HTTPClient::writeToStream() auf dasselbe harte Limit begrenzt.
- [x] Fehlerhafte/unvollständige Antworten werden verworfen.
- [x] Die bestehenden Grenzwerte (220.000 Byte für Logos, 45.000 Byte für Suchantworten) bleiben unverändert.
- [x] Keine Änderung an Task-Lifecycle, Suchreihenfolge, Decoder oder Audio.

**Code-Commit:** 0535c87be34aa0902b9f64192f551fe735625efa  
**Datei:** firmware/galaxy-os/src/logo/StationLogoClient.cpp  
**Blob-SHA:** 3628c99079548269402959bfadd6d5bac5ec7440

**Abnahme:** Statische Änderung dokumentiert. Kompatibilität mit der konkreten ESP32-Core-Version, Build und Gerätetest bleiben offen.


## 27. Weather-HTTP-Connect-Timeout und Reset-Schwerpunkt

### Priorisierung aus Nutzerbeobachtung

Station Logo hat bislang keine beobachteten Resets ausgelöst. Der Nutzer ordnet etwa 99 % der Neustarts Weather und WLAN zu. Das News-Programm wurde vollständig entfernt und ist kein aktiver Fehler-Suchbereich. Daher liegt der Schwerpunkt auf Weather/WLAN/HTTPS/TLS und Worker-Lifecycle; ATS Mini Dev bleibt unverändert die Stabilitätsreferenz.

### Umsetzung

- [x] Weather-HTTPClient erhält `setConnectTimeout(5000)`.
- [x] Der bestehende 8-Sekunden-Read-Timeout bleibt bestehen.
- [x] `setReuse(false)` bleibt bestehen.
- [x] Kein Eingriff in JSON-Schema, TLS-Zertifikatsbundle, Task-Stack oder Worker-Lifecycle.

**Datei:** `firmware/galaxy-os/src/weather/WeatherService.cpp`  
**Vorheriger Blob-SHA:** `246eed1f9d0bc1272704322e08b9b14b3b0bef9d`  
**Neuer Blob-SHA:** `33808d3508a51dbebe659c71d518f054decf4a8f`  
**Code-Commit:** `4d40a3e073e57042ddbc0220427c355843697bfd`

### Statische Audit-Hinweise / offene Messpunkte

- Weather-Worker-Stack: 12.288 Byte auf Core 0; HTTPS/TLS wird aus diesem Task ausgeführt. Vor einer Stackänderung zunächst Stack-High-Water aus realen Logs auswerten.
- JSON-Limit: 65.535 Byte. Antwort-String und JsonDocument können während des Parsens gleichzeitig Heap belegen; Forecast-Filter erzeugt zusätzlich ein Filter-Dokument.
- HTTP-Anfragen laufen seriell (OpenPLZ, Geocoding, Current, Forecast). Bei Stop/WLAN-Verlust kann ein synchroner Request erst nach Rückkehr bzw. Timeout sauber abbrechen.
- [ ] Reale Heap-/Max-Block-/Stack-High-Water-Werte aus dem Gerät auswerten.
- [ ] WLAN-Abbruch in Connect, TLS, GET und Body-Read getrennt bewerten.
- [ ] Tatsächliche Payloadgrößen und ArduinoJson-Spitzenbedarf messen bzw. aus Logs ableiten.
- [ ] Keine Build-/Hardwareprüfung durch den Assistenten.

**Abnahme:** Nur statisch geprüft und dokumentiert; kein Build und kein Gerätetest.
