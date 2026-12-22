# Galaxy OS – Übergabe: Stabilität, Weather-Lifecycle und Memorymanagement

**Stand:** 22.12.2026  
**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Arbeitsbranch:** `dev/first-build-preparation`  
**Verbindlich:** Ausschließlich auf diesem Branch arbeiten. `main` bleibt unangetastet, bis der Nutzer ausdrücklich „Please Main überschreiben“ sagt.

## 1. Arbeitsvereinbarung und Qualitätsmaßstab

Der Nutzer hat ausdrücklich festgelegt: keine halben Sachen und kein vorschneller Gerätetest, nur weil ein schneller Live-Test gewünscht ist. Die technische Reihenfolge wird stabilitätsorientiert geführt. Bei unvollständiger Prüfung lautet die Entscheidung ausdrücklich **Nein – noch kein Test**.

- [x] Stabilität hat Vorrang vor Geschwindigkeit und UI-Politur.
- [x] Gerätelogs erst anfordern, wenn eine konkrete, nach statischer Prüfung verbleibende Runtime-Frage beantwortet werden muss.
- [x] Keine Builds, Flash-Vorgänge oder GitHub Actions durch den Assistenten starten.
- [ ] Vor einer späteren Testfreigabe alle relevanten statischen Lifecycle-, Race-, Ressourcen- und Fehlerpfade prüfen.
- [ ] Nutzer-Buildstatus abwarten und verifizieren; Compile-Erfolg allein ist keine Stabilitätsfreigabe.
- [ ] Erst danach gestufte Gerätetests mit klarer Fragestellung und gezielten Logs anfordern.

## 2. Bisheriger Stand

### News – vollständig aus dem aktiven Produkt entfernt

- [x] NewsService-Worker und Service-Dateien gelöscht.
- [x] News aus WLAN-Client, Hauptsketch, Display-Renderer, FM-Menü und Weboberfläche entfernt.
- [x] Newsfeed-Layout entfernt; DAB Style, TEF FM, Decoder und Live FFT bleiben erhalten.
- [x] Alte NVS-Schlüssel `newson`, `nmin`, `nurl1`–`nurl4` werden beim WLAN-Start bereinigt.
- [x] Änderungen und historische Einordnung in den Audit-Dokumenten festgehalten.
- [ ] Vollständige Repository-weite Restreferenzsuche nach dem Entfernen ist noch nicht als abgeschlossen dokumentiert.

**Wichtig:** News ist kein aktiver Worker mehr. Das beseitigt einen möglichen Last-/WLAN-Auslöser, beweist aber nicht, dass News allein den früheren Watchdog-Reset verursacht hat.

### Memorymanagement – bereits umgesetzt

- [x] Weather-HTTP-/JSON-Lebensdauern wurden in getrennte Phasen eingegrenzt, damit große Antwortkörper nicht unnötig gleichzeitig gehalten werden.
- [x] Wetter-Phasen-Heapdiagnostik ist im Quellstand vorhanden.
- [x] Die früheren ATS-Port-Korrekturen an AudioCapture und FTX sind dokumentiert; diese zeitkritischen Bereiche bleiben für den aktuellen Netzwerk-/Stabilitätsblock eingefroren.
- [ ] Runtime-Wirkung dieser Speicheränderungen ist nicht gemessen.

## 3. Aktuell bestätigter Weather-Lifecycle-Befund

Quellstand am 22.12.2026 erneut direkt auf `dev/first-build-preparation` geprüft:

| Datei | Aktueller Blob-SHA |
|---|---|
| `firmware/galaxy-os/src/network/WifiClient.cpp` | `dba0e6631e66f969b10f8f80f53e15819736db79` |
| `firmware/galaxy-os/src/network/WifiClient.h` | `b4c0064086ef6a7a3eddea6bbf6d0138c4523697` |
| `firmware/galaxy-os/src/weather/WeatherService.cpp` | `c5b98b9e656edb3034bad274390d9cbef81bd386` |
| `firmware/galaxy-os/src/weather/WeatherService.h` | `95c7acbf13ed213e84d1ee1ec97ea29f02415535` |
| `firmware/galaxy-os/galaxy-os.ino` | `ad535253006a4826378733e228f84c636b0fd281` |

Diese SHAs sind **Audit-Referenzen**, keine Freigabe zum Editieren. Vor jedem Patch Dateien erneut abrufen und deren dann aktuellen Blob-SHA verwenden.

### Bestätigte Befunde

- [x] `WifiClient::requestWeather()` setzt `weatherRequested_ = true`; die Anforderung ist sticky.
- [x] `WifiClient::stopDataWorkers()` ruft `requestStop()` und danach `waitForStop()` auf.
- [x] `WeatherService::waitForStop()` wartet mit `xSemaphoreTake(..., portMAX_DELAY)`; der Stop-Pfad kann daher synchron und unbeschränkt warten.
- [x] WeatherWorker wird mit Stackparameter 12288, Priorität 1, Core 0 erzeugt.
- [x] Wetter-HTTP-Client und HTTPClient sind mit 8.000-ms-Timeouts konfiguriert.
- [x] `handleWeatherSave()` ruft `requestWeather()` auf und kann damit einen Hintergrund-Demand unabhängig von der sichtbaren Wetteransicht erzeugen.
- [x] Hauptsketch fordert Weather beim Eintritt in Menüseite 18 an.
- [x] `weatherService.update(...)` läuft im Hauptloop; ein expliziter zentraler Demand-/Release-Abgleich nach der Eingabeverarbeitung ist noch nicht implementiert.
- [ ] UI-Übergänge und tatsächliche Sichtbarkeit/Overlay-Zustände vollständig abbilden.
- [ ] Reconnect-, Disconnect-, Suspend- und Modewechselpfade einschließlich Race Conditions vollständig formal prüfen.

### Noch offene Architekturarbeit

Ziel ist eine Weather-Anforderung, die ausschließlich aus dem tatsächlich aktiven UI-Zustand entsteht:

1. Demand-Quelle zentral im Hauptloop nach Verarbeitung aller Eingabe-/Menüereignisse bestimmen.
2. Weather nur anfordern, solange die Wetteransicht tatsächlich aktiv und sichtbar ist.
3. Beim Verlassen nur kooperativ Stop anfordern; der Hauptloop darf nicht auf den HTTP-Worker warten.
4. Worker-Ende non-blockierend über geschützten Zustand und TaskHandle verwalten; kein Completion-Semaphor ist für den festgelegten Suspend-/External-Delete-Pfad nötig.
5. Keinen Neustart zulassen, bevor die vorherige Completion sicher konsumiert und der alte Task-Lifecycle abgeschlossen ist.
6. Reconnect darf nur einen aktuell aktiven Demand wieder aufnehmen.
7. Web-Konfigurationsspeichern darf keinen dauerhaften Hintergrund-Demand erzeugen; bei aktiver Wetteransicht darf ein Refresh vorgemerkt werden.
8. Pro Loop höchstens einen neuen speicherintensiven Netzwerkworker starten, ohne zeitkritische Audio-/FTX-Pfade zu verzögern.
9. Fehlende Konfiguration oder Speichermangel mit begrenztem Backoff behandeln, nicht mit Retry in jeder Loop-Runde.

**Noch nicht implementiert:** Der Weather-Lifecycle-Refactor ist ein Plan aus bestätigten Quellbefunden. Es wurden in diesem Übergabeschritt keine Firmwaredateien geändert.

## 4. Übergeordnete Memory-/Task-Audit-Punkte

- [ ] Nicht-Decoder-Task- und Ressourceninventur abschließen.
- [ ] Framework-/Bibliotheks-Tasks von eigenen Projekt-Tasks unterscheiden; Quellcode-Inventur allein ist keine vollständige Runtime-Taskliste.
- [ ] Stack-High-Water-Messung für relevante Nicht-Echtzeit-Worker vorsehen; keine Stackgrößen ohne reale HWM-Daten reduzieren.
- [ ] MemoryManager-Ausgaben klar als Teilmessung kennzeichnen, wenn Bibliotheks-/Framework-Allokationen nicht erfasst werden.
- [ ] FTX-/Audio-/DSP-/FFT-/Waterfall-Code im aktuellen Stabilitätsblock unangetastet lassen.
- [ ] StationLogo- und weitere One-shot-/Hintergrundpfade auf saubere Freigabe und Fehlerbehandlung prüfen.
- [ ] Große Speicherstarts, Reconnects, Suspend/Resume und Fehlkonfigurationen auf kontrollierte Zustandsübergänge prüfen.
- [ ] ATS Mini Dev als Referenz weiter vergleichen, aber keine Änderungen am Referenzrepo durchführen.

## 5. Reset-/Watchdog-Einordnung

- Der ursprüngliche Log zeigte einen Task-Watchdog mit WeatherWorker auf CPU 0 und loopTask auf CPU 1.
- Ein späterer Boot zeigte zusätzlich einen Brownout-Eintrag. Das ist ein separater Befund und darf nicht mit dem Task-Watchdog gleichgesetzt werden.
- News wurde inzwischen vollständig entfernt.
- Weather-Lifecycle, blockierendes Stoppen, HTTP-Abbruchlatenz, Speicherpeaks und mögliche Race Conditions bleiben zu prüfen.
- Weder die News-Entfernung noch die bisherige Speicheroptimierung beweisen bereits, dass die Resetursache behoben ist.

## 6. Nächste konkrete Arbeitspakete

- [x] **Paket A – Weather-Aufrufpfade:** aktive Aufrufer, Wetterseiten-Renderbedingung, Encoder-Exitpfade, WLAN-Suspend-/Modewechsel- und Reconnectpfade statisch erfasst; offene Race-/Lifecycle-Entscheidungen gehen in Paket B.
- [x] **Paket B – Completion-/Retire-Semantik:** ESP-IDF-5.5-Tasklöschung geprüft; Weather-Worker suspendiert sich am Ende und wird vom Koordinator extern gelöscht. Der vollständige Demand-/WLAN-/Decoder-Zustandsautomat bleibt noch zu finalisieren.
- [ ] **Paket C – Implementierung:** Weather-Demand zentral und Stop/Completion nicht-blockierend umsetzen; nur nach frischem SHA-Abruf.
- [ ] **Paket D – Review:** Race-/Fehlerpfade und alle Call-Sites gegenprüfen; Dokumentation aktualisieren.
- [ ] **Paket E – Gesamtprüfung:** News-Restreferenzen repo-weit prüfen, Nicht-Decoder-Taskinventur vervollständigen und Speicher-/Stack-Risiken bewerten.
- [ ] **Paket F – Build-Gate:** Nutzer startet seinen Build selbst; Ergebnis abwarten und dokumentieren.
- [ ] **Paket G – Log-Gate:** erst wenn statischer Review und Buildstatus es rechtfertigen, gezielte Logs für eine konkrete Runtime-Frage anfordern.

## 7. Verbindliche GitHub-Arbeitsregeln

- Nur `dev/first-build-preparation`.
- `main` niemals verändern, außer nach ausdrücklicher Freigabe „Please Main überschreiben“.
- Vor jeder Dateiänderung den aktuellen Inhalt und Blob-SHA direkt aus GitHub holen.
- Änderungen in sinnvollen Paketen committen.
- Alle Entscheidungen, erledigten Schritte `[x]`, offenen Schritte `[ ]`, Befunde und neue Ideen in den passenden `.md`-Dateien dokumentieren.
- Keine Actions/Builds durch den Assistenten starten.
- Niemals einen grünen Build oder bestandene Tests behaupten, ohne den tatsächlichen Run geprüft zu haben.

## 8. Startpunkt für die nächste Sitzung

**Nicht** sofort einen Gerätetest anfordern. Zuerst Paket A durchführen: die aktuellen Weather-Aufrufpfade und UI-Zustandsübergänge vollständig und direkt aus dem Branch lesen. Danach den Zustandsautomaten entwerfen, bevor irgendein Firmware-Patch erfolgt.

Weiterführende Dokumente:
- `docs/CURRENT_HANDOFF.md`
- `docs/MEMORY_MANAGEMENT_AUDIT.md`
- `docs/BACKGROUND_TASK_AUDIT.md`


## 9. Paket A – zusätzlicher UI-/Weather-Aufrufpfad-Audit (22.12.2026)

Direkt gegen den aktuellen Branch-HEAD `e903c056e095c5621a565ba703c608874b0ad40c` geprüft. Die folgenden Quell-SHAs sind Audit-Referenzen; vor jedem Firmware-Patch erneut abrufen.

| Datei | Blob-SHA |
|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | `ad535253006a4826378733e228f84c636b0fd281` |
| `firmware/galaxy-os/src/network/WifiClient.cpp` | `dba0e6631e66f969b10f8f80f53e15819736db79` |
| `firmware/galaxy-os/src/network/WifiClient.h` | `b4c0064086ef6a7a3eddea6bbf6d0138c4523697` |
| `firmware/galaxy-os/src/weather/WeatherService.cpp` | `c5b98b9e656edb3034bad274390d9cbef81bd386` |
| `firmware/galaxy-os/src/weather/WeatherService.h` | `95c7acbf13ed213e84d1ee1ec97ea29f02415535` |

### Korrigierte Aufrufpfade

- [x] Aktiver Einstieg: PROGRAMME-Seite 46, Auswahl 6 setzt `menuPage = 18`, ruft `wifi.ensureStarted()` und `wifi.requestWeather()` auf.
- [x] Wetterseite 18 wird beim Encoder-ShortPress zurück zu PROGRAMME (Seite 46, Auswahl 6) verlassen.
- [x] Beim LongPress greift der allgemeine Menü-Schließpfad und setzt `menuOpen = false`, `menuPage = 0`.
- [x] Für beide Exit-Pfade fehlt eine Freigabe des Weather-Demands.
- [x] Der Hauptloop ruft `wifi.update()` vor der Verarbeitung der Encoder-Ereignisse auf; ein zentraler Demand-Abgleich muss deshalb nach der Eingabeverarbeitung erfolgen und darf den bereits gelaufenen WLAN-Update-Tick nicht rückwirkend voraussetzen.
- [x] Die zusätzliche Bedingung `if (menuPage == 18)` im Adapter für `menuPage == 0` ist nach dem aktuell definierten `targetPages[23]`-Array nicht über diesen Einstieg erreichbar: Das Array enthält keinen Zielwert 18. Als mutmaßlichen Alt-/Dead-Code-Pfad behandeln und vor Entfernung separat verifizieren.
- [x] Die frühere Audit-Aussage, `requestWeather()` werde in jeder Loop-Runde wiederholt, ist **nicht korrekt für den geprüften HEAD**. Im Hauptsketch liegen zwei syntaktische Aufrufstellen: der aktive Programme-Einstieg und die oben genannte, nach aktuellem Mapping unerreichbare Adapter-Bedingung. Zusätzlich ruft `WifiClient::handleWeatherSave()` die Methode nach erfolgreichem Web-Konfigurationsspeichern auf. Im Hauptloop selbst wurde kein wiederholter Request gefunden.

### WLAN-/Worker-Lifecycle – präzisiert

- [x] `weatherRequested_` bleibt nach dem Request sticky und wird in den geprüften Pfaden nicht beim Verlassen der Wetterseite zurückgesetzt.
- [x] `WifiClient::update()` startet bei bestehender Verbindung einen angeforderten Weather-Worker erneut; damit kann ein späterer Reconnect einen nicht mehr sichtbaren Wetter-Demand reaktivieren.
- [x] Bei fehlender Verbindung oder nicht erlaubtem Datenmodus ruft `WifiClient::update()` `stopDataWorkers()` auf.
- [x] `stopDataWorkers()` ruft `requestStop()` und unmittelbar danach `waitForStop()`; derselbe synchrone Stop-Pfad wird aus `suspend()` und aus `setMode()` für Modi außerhalb AP_CONNECT/CONNECT verwendet.
- [x] `WeatherService::waitForStop()` wartet mit `xSemaphoreTake(workerStopped_, portMAX_DELAY)`.
- [x] Weather-HTTP verwendet 8.000-ms-Timeouts für `WiFiClientSecure` und `HTTPClient`; Stop-Flags können einen bereits blockierenden `GET()`-Aufruf nicht unmittelbar unterbrechen.
- [x] Historischer Befund: `taskEntry()` signalisierte Completion unmittelbar vor `vTaskDelete(nullptr)`; der Koordinator konnte vor der tatsächlichen Idle-Task-Freigabe geweckt werden. Dieser alte Self-Delete-Pfad wird im neuen Entwurf ersetzt.
- [x] `setPostalCode()` setzt `refreshRequested_`; `handleWeatherSave()` ruft zusätzlich `requestWeather()` auf und kann damit auch ohne sichtbare Wetterseite einen Worker starten.

### Nächste Schritte – Paket A bleibt offen

- [ ] Alle übrigen UI- und Overlay-Übergänge sowie WLAN-Suspend-/Modewechsel vollständig gegen den finalen UI-Zustand prüfen.
- [ ] Entscheidung treffen, wie `suspend()` und `setMode()` asynchron auf den Worker-Abschluss warten, ohne WLAN-Ressourcen vorzeitig abzuschalten.
- [ ] Danach Paket B: expliziten Zustandsautomaten samt Handle-/Semaphore-Besitz und Restart-Gate entwerfen.
- [ ] Keine Firmwareänderung, kein Build, keine Action und kein Gerätetest in diesem Audit-Schritt.

### Zusätzliche UI-Aufgaben aus der vorherigen Sitzung

- [ ] FFT-Seite 3: vollständiges Wort „Land“ zwischen horizontalen Linien und auf Höhe von Distanz/Details ausrichten.
- [ ] Original FT8: Signalwert (z. B. −6,0) und Kilometerdistanz auf CQ-Textgröße vergrößern.
- [ ] Danach die bereits vorgemerkten Menükorrekturen bearbeiten; Decoder-/Audio-/FFT-Echtzeitpfade bleiben bis zur Freigabe geschützt.


### Ergänzung zu Paket A – Decoder-Suspend und WLAN-Moduswechsel

Die Aufrufstellen von `wifi.suspend()`, `wifi.setMode()` und `suspendWifiForDecoder()` wurden zusätzlich vollständig im Hauptsketch nachverfolgt.

- [x] `wifi.suspend()` wird zentral über `suspendWifiForDecoder()` und zusätzlich aus dem SYNC_ONLY-Abschlusspfad in `WifiClient::update()` erreicht.
- [x] `suspendWifiForDecoder()` wird vor CW- und FTX-Starts aufgerufen.
- [x] FTX-Starts erfolgen nicht nur aus einem Menüpfad: betroffen sind direkte Programmeinträge, Decoder-Presetstarts und ein erneuter Sessionstart nach Änderung der Offline-Sync-Einstellung.
- [x] CW-Presetstarts und der direkte CW-Menüpfad rufen ebenfalls unmittelbar nach `suspendWifiForDecoder()` den Decoderstart auf.
- [x] Die aktuellen Decoder-Aufrufer erwarten, dass WLAN bereits ausgeschaltet ist, bevor `cwDecoder.enter(..., wifi.isOff())` bzw. `ftxDecoder.enter(..., wifi.isOff(), ...)` ausgeführt wird.
- [x] `WifiClient::setMode()` wird aus dem WLAN-Einstellungsmenü aufgerufen. Der aktuelle Code setzt den Modus und führt danach bei nicht datenfähigen Modi den synchronen Worker-Stop aus.
- [x] Eine rein nicht-blockierende Änderung von `suspend()` oder `setMode()` wäre daher nicht ausreichend: Decoder könnten starten, während WLAN/Weather noch aktiv ist, oder ein neuer WLAN-Modus könnte vor dem Workerabschluss angewendet werden.
- [ ] Für Decoderstarts ist ein expliziter Pending-Start-Zustand erforderlich. Der Decoder darf erst gestartet werden, wenn der WLAN-Suspend vollständig abgeschlossen und `wifi.isOff()` bestätigt ist. CW-/FTX-Parameter und Preset-Preview-Zustand müssen bis dahin erhalten bleiben.
- [ ] WLAN-Moduswechsel benötigen getrennte gewünschte und tatsächlich angewendete Zustände oder einen gleichwertigen Pending-Mode-Mechanismus.
- [ ] SYNC_ONLY-Abschluss und wiederholte Suspend-Anforderungen müssen idempotent durch denselben Koordinator laufen.

**Architekturgrenze:** Audio-/Decoder-/DSP-/FFT-Implementierungen bleiben unangetastet. Erforderliche Änderungen betreffen ausschließlich die Orchestrierung im Hauptsketch und den WLAN-/Weather-Lifecycle. Kein Firmware-Patch in diesem Schritt.


### Abschluss Paket A – Renderbedingung und Cross-Task-Konfiguration

Zusätzlich wurde `DisplayDriver::render()` / `drawMenu()` geprüft:

- [x] Weather wird nur im Menü-Renderpfad gezeichnet (`menuOpen == true`); Seite 18 ruft `drawWeatherScreen()` auf.
- [x] Die belastbare UI-Lease-Bedingung ist damit `menuOpen && menuPage == 18`. Ein bloßer Seitenwert ohne geöffnetes Menü reicht nicht.
- [x] Das Schnellmenü ist kein Weather-Overlay-Pfad: Es wird im Hauptsketch nur geöffnet, wenn das normale Menü nicht geöffnet ist.
- [x] Weather-Einstieg, ShortPress-Exit und LongPress-Exit sind im Hauptsketch vollständig lokalisiert.
- [x] Alle direkten `suspendWifiForDecoder()`-/`wifi.suspend()`- und `wifi.setMode()`-Aufrufpfade sind lokalisiert; asynchrone Umsetzung benötigt Pending-Decoder-/Pending-Mode-Orchestrierung.
- [x] Weather-Cross-Task-Zustand geprüft: `stopRequested_`, `wifiConnected_` und `refreshRequested_` werden taskübergreifend als `volatile bool` verwendet; `refreshRequested_` wird von Hauptloop/Webhandler und Worker geschrieben. `volatile` ist kein Synchronisationsmechanismus.
- [x] `postalCode_` wird durch `setPostalCode()` im Webserver-Kontext beschrieben und vom Worker während des Abrufs gelesen. Bei laufendem Worker besteht ohne Snapshot/Lock eine mögliche Datenrennen-/Inkonsistenzstelle.
- [x] Der Snapshot selbst ist bereits durch `snapshotMux_` geschützt; diese Sicherung deckt die übrigen Felder nicht ab.

**Paket A abgeschlossen.** Der Weather-Aufruf- und UI-Pfad ist statisch erfasst. Paket B muss vor jedem Firmware-Patch den Zustandsautomaten, die Synchronisation der gemeinsam genutzten Konfiguration/Flags und die asynchronen Suspend-/Modewechsel festlegen.


### Zusätzlicher Netzwerk-Worker – StationLogo (22.12.2026)

- [x] `StationLogoClient::update()` wurde geprüft: Der übergebene Parameter `wifiConnected` wird aktuell ignoriert.
- [x] Bei aktivem Logo-Layout kann ein One-shot-Task (`stationLogo`, Stackparameter 8192, Priorität 1) starten und mehrere HTTP-Requests ausführen.
- [x] Nach dem Verlassen der Wetterseite kann StationLogo im selben Loop starten, bevor der nächste `wifi.update()`-Tick den Weather-Stop anfordert.
- [ ] StationLogo muss WLAN-Verfügbarkeit respektieren und während Weather-Stop/Completion/Retire zurückgestellt werden.
- [ ] Netzwerk-Worker-Startbudget zentral koordinieren; kein gleichzeitiger speicherintensiver Start aus Weather und StationLogo.
- [ ] Logo-Decoder, Cache und Renderer bleiben unangetastet.


### Übergang zu Paket B – Zustandsautomat

- [x] Paket A (Weather-Aufrufpfade, Renderbedingung, Ein-/Ausstiege, WLAN-Suspend-/Modewechsel und Cross-Task-Zugriffe) ist statisch erfasst.
- [x] Architekturentwurf angelegt: [WEATHER_LIFECYCLE_DESIGN.md](WEATHER_LIFECYCLE_DESIGN.md).
- [x] Completion-/Retire-Semantik gegen ESP-IDF 5.5 aufgelöst: `CompletionPending` → `vTaskSuspend(nullptr)` → Koordinator prüft `eTaskGetState()==eSuspended` → externer `vTaskDelete(handle)` → synchroner TCB-/Stack-Freigabepfad.
- [ ] Prüfen, dass kein fremder Code den privaten Weather-TaskHandle resumed oder löscht; danach Lock-/State-Vertrag vor dem Firmware-Patch finalisieren.
- [ ] Pending-Decoder-Start und Pending-WLAN-Moduswechsel vollständig spezifizieren.
- [ ] Danach Paket B abschließen und den zusammenhängenden Firmware-Patch vorbereiten.
- [ ] Vor dem Patch alle betroffenen Dateien erneut vollständig abrufen und die frischen Blob-SHAs verwenden.

**Aktueller Stand:** Es wurden ausschließlich Dokumentationsdateien geändert. WeatherService, WifiClient, Hauptsketch und StationLogo-Quellen sind unverändert. Kein Build, keine Action und kein Gerätetest.


## 9. Paket B – Plattformverifizierter Weather-Worker-Retire-Mechanismus (22.12.2026)

- [x] Arduino-ESP32 3.3.12 und ESP-IDF-5.5-Basis anhand des aktiven `firmware/galaxy-os/sketch.yaml` abgeglichen.
- [x] `INCLUDE_vTaskDelete`, `INCLUDE_vTaskSuspend` und `INCLUDE_eTaskGetState` in ESP-IDF-5.5-FreeRTOSConfig bestätigt.
- [x] Kernelverhalten verifiziert: Self-Delete/noch laufender Task → Termination-Liste und spätere Idle-Task-Freigabe; nicht laufender Task → direkter TCB-/Stack-Freigabepfad in externem `vTaskDelete()`.
- [x] Für Weather festgelegt: Worker beendet sämtliche Servicezugriffe, setzt `CompletionPending`, suspendiert sich selbst; Koordinator pollt `eTaskGetState()` und löscht ausschließlich bei `eSuspended` extern.
- [x] Der externe Delete ist der Freigabepunkt; kein unbeschränktes Warten und keine Completion-Semaphore erforderlich.
- [ ] Cross-Task-State-/Konfigurations-Lockvertrag und Konfigurationsgeneration vollständig festlegen.
- [ ] WLAN-Suspend-/Modewechsel und CW-/FTX-Pending-Start als vollständigen übergeordneten Zustandsautomaten modellieren.
- [ ] StationLogo in die Netzwerk-Worker-Arbitrierung integrieren, ohne Logo-Decoder/Cache/Renderer anzufassen.
- [ ] Danach Paket B als Gesamtarchitektur abschließen; Firmware-Patch erst nach erneutem SHA-Abruf und vollständigem Call-Site-Review.

Quellcode unverändert. Kein Build, keine Actions, kein Flash und kein Gerätetest.


## 10. Paket B – WifiClient-/Decoder-/StationLogo-Orchestrierung (22.12.2026)

Die Retire-Semantik für einen einzelnen WeatherWorker ist geklärt; der Gesamtkoordinator ist noch nicht implementiert.

### Neu bestätigte Abhängigkeiten

- [x] `WifiClient::setMode()` ändert heute den Moduswunsch und stoppt Worker synchron, bevor `applyMode()` die Hardware umstellt.
- [x] `WifiClient::isOff()` leitet den Status heute teilweise aus `mode_ == OFF` ab. Bei asynchronen Anforderungen muss es den tatsächlich abgeschlossenen Hardwarezustand melden.
- [x] `WifiClient::update()` läuft vor Encoder-/Menüverarbeitung. Der finale Weather-UI-Demand kann erst nach dem Eventloop als Wunsch gesetzt und im nächsten Koordinator-Tick angewendet werden.
- [x] `SYNC_ONLY` nutzt ebenfalls `suspend()` und muss in denselben Pending-Abschluss.
- [x] CW- und FTX-Starts erfolgen heute unmittelbar nach `suspendWifiForDecoder()`; diese Aufrufer benötigen Pending-Start-Objekte, bis WLAN wirklich aus ist.
- [x] FTX-Preset-Preview wird heute nach dem synchronen Start committed; bei asynchronem Start muss der Commit bis zum tatsächlichen Start verschoben werden.
- [x] StationLogo besitzt aktuell kein TaskHandle/Completion-Protokoll und setzt `busy_ = false` vor Self-Delete. Der alte Worker kann dadurch noch existieren, wenn ein neuer Start zugelassen wird.

### Verbindliche nächste Architekturarbeit

- [ ] Ein übergeordneter Loop-Koordinator verwaltet Worker-Retire, WLAN-Suspend/Modewechsel und Pending-Decoderstarts.
- [ ] Gewünschten WLAN-Modus vom tatsächlich angewendeten Modus trennen; `isOff()` darf keinen vorzeitigen Erfolg melden.
- [ ] Weather und StationLogo auf externen Retire-Pfad umstellen; beide teilen ein Netzwerk-Worker-Gate, das erst nach externem `vTaskDelete()` freigegeben wird.
- [ ] WLAN-Hardware erst abschalten, wenn alle Netzwerk-Worker retired sind.
- [ ] CW-/FTX-Pending-Start einschließlich FTX-Restart und Preset-Preview-Commit/Rollback fertig spezifizieren.
- [ ] Danach Paket B als Gesamtarchitektur abschließen; erst dann zusammenhängender Firmware-Patch.

**Aktuelle Architekturdatei:** [WEATHER_LIFECYCLE_DESIGN.md](WEATHER_LIFECYCLE_DESIGN.md), Abschnitte 11–14.

**Quellcode unverändert.** Nur Dokumentation wurde erweitert; kein Build, keine Actions, kein Flash und kein Gerätetest.


### Paket B – gemeinsamer Koordinator festgelegt (22.12.2026)

- [x] Eigenständiges Modul `NetworkWorkerCoordinator.h/.cpp` als Architekturentscheidung vorgesehen.
- [x] Koordinator verwaltet Weather- und StationLogo-Retire, ein gemeinsames Worker-Gate, Weather-Priorität und den jeweils neuesten ausstehenden Logo-Auftrag.
- [x] WifiClient bleibt Besitzer von WLAN-Hardware sowie requested-/active-Mode und Pending-Suspend-/Modewechsel.
- [x] Hauptsketch meldet UI-Leases und aktuelle Logo-Anforderungen; er startet keine Netzwerkworker direkt.
- [x] WLAN-Off/Modewechsel erst nach `allRetired()`; `isOff()` zeigt nur den real angewendeten Hardwarezustand.
- [ ] Schnittstellen-/Lock-Vertrag und Service-Lifetime final prüfen.
- [ ] Vollständige Decoder-Pending-Start- und FTX-Restart-/Preset-Transaktion spezifizieren.
- [ ] Danach Paket B als Gesamtarchitektur abschließen und den zusammenhängenden Firmware-Patch planen.

Details: [WEATHER_LIFECYCLE_DESIGN.md](WEATHER_LIFECYCLE_DESIGN.md), Abschnitt 15.


### Zusätzliche Kontrollflussprüfung – Decoder-Pending und SYNC_ONLY (22.12.2026)

- [x] Decoder-Startaufrufe bis zu allen Menü-/Direktstartstellen lokalisiert: CW direkt, CW-Preset, FTX direkt aus PROGRAMME, FTX-Modusauswahl, FTX-Presetvorschau und FTX-Neustart nach Offline-Sync-Änderung.
- [x] FTX-Presetvorschau wird derzeit vom Aufrufer unmittelbar nach erfolgreichem synchronem Start committed. Bei Pending-Start muss Commit bis zum tatsächlichen `enter()`-Erfolg warten; Fehler/Abbruch müssen Preview zurückrollen.
- [x] CW-Preset öffnet bisher auch bei fehlgeschlagenem Decoderstart die Diagnose-Seite; dieses Verhalten muss erhalten bleiben.
- [x] FTX-Neustart nutzt bereits aktiven Audio-Output-Snapshot; Pending-Start darf ihn nicht verwerfen.
- [x] SYNC_ONLY-Kontrollfluss geprüft: Hauptloop startet bei `mode()==SYNC_ONLY && isOff()` erneut; Suspend lässt den Modus unverändert und setzt `started_=false`. Damit kann derselbe Sync-Auftrag im nächsten Loop erneut starten.
- [ ] Pending-Decoder-Datensatz und UI-/Cancel-Verhalten implementieren, einschließlich Preview-Commit/Rollback.
- [ ] SYNC_ONLY einmaligen Abschlusszustand spezifizieren und im WLAN-Koordinator berücksichtigen.


### Paket B – Cross-Task-Lockvertrag und SYNC_ONLY (22.12.2026)

- [x] Weather-Control-State wird über einen kurzen gemeinsamen Critical-Section-Lock geschützt; keine `volatile`-Flags als Thread-Synchronisierung.
- [x] PLZ-Konfiguration wird als lokaler Snapshot plus Generation an den Worker übergeben; keine globale PLZ-Leseoperation während HTTP.
- [x] NVS, String-Aufbau, Logging, Heap, HTTP und Snapshot-Publishing bleiben außerhalb des Control-Locks.
- [x] `snapshotMux_` bleibt getrennt; Control- und Snapshot-Lock dürfen nie gleichzeitig gehalten werden.
- [x] StationLogo nutzt seinen vorhandenen Mutex für kurze State-/Pointer-Updates; TaskHandle-Retire bleibt Koordinatorbesitz.
- [x] SYNC_ONLY benötigt einen einmaligen Pending-Auftrag pro Boot bzw. expliziter Nutzerauswahl, damit nach Suspend nicht automatisch erneut gestartet wird.
- [x] Konkrete API-/Header-Schnittstellen für NetworkWorkerCoordinator, WeatherService und StationLogoClient festgelegt.
- [ ] Danach Firmware-Patch auf frischen Blob-SHAs; ausschließlich Weather-/Logo-/WLAN-/Main-Sketch-Orchestrierung, keine Decoder-/Audio-/DSP-/FFT-Änderungen.


### Paket B – Implementierungsvertrag abgeschlossen (22.12.2026)

- [x] Öffentliche APIs für WeatherService, StationLogoClient, NetworkWorkerCoordinator und WifiClient festgelegt.
- [x] Zustandsbesitz, Worker-Gate, Startpriorität, Logo-Pending-Auftrag und WLAN-Abschaltbedingung definiert.
- [x] Hauptsketch-Einbindung und Demand-/Logo-Meldung nach Eventverarbeitung festgelegt.
- [x] Decoder-Pending-Start einschließlich FTX-Preset-Preview-Commit/Rollback und SYNC_ONLY-Gate dokumentiert.
- [ ] Erster Firmware-Patch: WeatherService und StationLogo auf externen Retire-Pfad umstellen.
- [ ] NetworkWorkerCoordinator implementieren und Services verdrahten.
- [ ] WifiClient auf Pending-Suspend/Modewechsel umbauen; tatsächlichen WLAN-Off-Zustand korrekt melden.
- [ ] Hauptsketch auf Weather-Lease/Logo-Auftrag/Pending-Decoder-Start umstellen.
- [ ] Statischer Gesamt-Review aller betroffenen Call-Sites und Fehlerpfade.

**Maßgeblich:** [WEATHER_LIFECYCLE_DESIGN.md](WEATHER_LIFECYCLE_DESIGN.md), Abschnitte 11–20. Paket B ist als Architekturentwurf abgeschlossen; Implementierung beginnt erst nach frischem SHA-Abruf.


## 11. Firmware-Implementierung – Worker-Retire erster Schnitt (22.12.2026)

### Erledigt

- [x] WeatherService-Completion-Semaphore entfernt; Worker setzt Completion synchronisiert und suspendiert sich selbst.
- [x] WeatherService besitzt `pollLifecycle()`; der Loop löscht einen bestätigten suspendierten Worker extern.
- [x] Legacy-`waitForStop()` bleibt vorläufig erhalten und pollt denselben externen Retire-Pfad. Er ist weiterhin blockierend und wird erst mit dem WifiClient-/Coordinator-Patch entfernt.
- [x] StationLogo speichert TaskHandle und Completion; `busy_` bleibt bis zum externen Delete aktiv.
- [x] StationLogo besitzt kooperatives `requestStop()`, Generation-Invalidierung, Stop-Prüfungen zwischen Lookup-/HTTP-Phasen und `pollLifecycle()`.
- [x] Hauptloop ruft `weatherService.pollLifecycle()` und `stationLogoClient.pollLifecycle()` auf.
- [x] Dokumentation in `WEATHER_LIFECYCLE_DESIGN.md` Abschnitt 21 aktualisiert.

### Geänderte Dateien

- `firmware/galaxy-os/src/weather/WeatherService.h`
- `firmware/galaxy-os/src/weather/WeatherService.cpp`
- `firmware/galaxy-os/src/logo/StationLogoClient.h`
- `firmware/galaxy-os/src/logo/StationLogoClient.cpp`
- `firmware/galaxy-os/galaxy-os.ino`
- `docs/WEATHER_LIFECYCLE_DESIGN.md`
- `docs/NEXT_SESSION_HANDOFF.md` (dieser Eintrag)

### Nächste Schritte

- [ ] Weather-Control-State mit kurzem Critical Section Lock schützen; PLZ-Snapshot und Konfigurationsgeneration vollständig umsetzen.
- [ ] Gemeinsames NetworkWorkerCoordinator-Modul implementieren und exklusives Weather-/StationLogo-Worker-Gate verdrahten.
- [ ] WifiClient von synchronem `waitForStop()` auf Pending-Suspend-/Modewechsel mit tatsächlichem `activeMode_` umstellen.
- [ ] Hauptsketch meldet Weather-Lease erst nach Menü-/Eventverarbeitung; StationLogo-Auftrag nur über den Coordinator.
- [ ] Decoder-Pending-Start einschließlich FTX-Preset-Preview-Commit/Rollback und SYNC_ONLY-Einmalzustand integrieren.
- [ ] Vollständiger statischer Review; erst danach kann ein lokaler Build durch den Nutzer erfolgen.

**Sicherheitsstatus:** Der Zwischenstand behält absichtlich den synchronen WifiClient-Wartepfad, bis der Coordinator bereit ist. Kein Build/Action/Flash/Gerätetest wurde gestartet.


## 12. Fortsetzung Firmware-Paket B – Coordinator und asynchrone WLAN-Übergänge (22.12.2026)

### Umgesetzt und auf `dev/first-build-preparation` gespeichert

- [x] WeatherService: Semaphore-freier Completion-/Suspend-/External-Delete-Pfad.
- [x] StationLogoClient: TaskHandle, kooperativer Stop, Generation-Invalidierung, Completion-/External-Delete-Pfad.
- [x] Neues `NetworkWorkerCoordinator.h/.cpp`: exklusives Worker-Gate, Weather-Priorität, neuester Logo-Snapshot und zentraler Lifecycle-Poll.
- [x] Hauptsketch nutzt den Coordinator; Weather-Demand ist an die tatsächlich sichtbare Wetterseite gebunden.
- [x] StationLogo Remote-HTTP wird nur bei explizit erlaubtem Datenservicezugriff gestartet; lokale LittleFS-Suche bleibt offline möglich.
- [x] Weather-Control-State mit `controlMux_` abgesichert; PLZ-Snapshot und Config-/Refresh-Generationen eingeführt.
- [x] Veraltete Weather-Ergebnisse werden verworfen, wenn die PLZ-Konfiguration während des Fetches geändert wurde.
- [x] WifiClient: `requestedMode_` von aktivem `mode_` getrennt; Moduswechsel wird erst nach `allRetired()` angewendet.
- [x] WifiClient: `suspend()` ist nicht-blockierend; Hardware-Off erfolgt in `finishSuspend()` nach Worker-Retire.
- [x] SYNC_ONLY-Einmalzustand eingebaut; kein automatischer Neustart nach abgeschlossenem Sync.
- [x] Logmeldung im WLAN-Menü unterscheidet jetzt angeforderten und aktiven Modus.
- [x] Dokumentation in `WEATHER_LIFECYCLE_DESIGN.md` Abschnitt 22 ergänzt.

### Noch offen – nächster Implementierungsschritt

- [ ] `suspendAndWait()` im Decoder-Einstieg durch einen echten Pending-Decoder-Start ersetzen.
- [ ] Pending-Datensatz für CW/FTX einschließlich Engine, Modus, Offline-Sync, Presetindex und Request-Generation umsetzen.
- [ ] Decoder erst starten, wenn `wifi.isOff()` den abgeschlossenen Hardware-Off-Zustand bestätigt.
- [ ] FTX-Preset-Preview erst nach erfolgreichem Decoderstart committen; bei Cancel/Fehler Rollback ausführen.
- [ ] FTX-Restart nach Offline-Sync-Änderung und Audio-Output-Snapshot-Verhalten erhalten.
- [ ] Alle Decoder-Start-/Exit-/Cancel-Aufrufstellen statisch prüfen.
- [ ] Legacy-`WeatherService::waitForStop()` nach Call-Site-Prüfung entfernen.
- [ ] Danach vollständiger statischer Gesamt-Review; keine Actions/Builds durch den Assistenten.

**Wichtig:** `suspendAndWait()` ist bewusst noch als sichere Kompatibilitätsbrücke vorhanden. Der neue normale WifiClient-Moduswechsel und `suspend()` sind dagegen bereits non-blockierend. Kein Build, keine Action, kein Flash und kein Gerätetest.


### Nachtrag – Coordinator-Polling zentralisiert (22.12.2026)

- [x] Hauptsketch ruft die beiden Service-Pollfunktionen nicht mehr direkt auf; ausschließlich der Coordinator besitzt den Lifecycle-Poll.
- [x] Workerstarts sind während WLAN-Moduswechsel **und** WLAN-Suspend gesperrt.
- [x] StationLogo speichert die Remote-Berechtigung pro aktivem Job; bei Verbindungsverlust fordert der Coordinator den Remote-Lookup zum Stop auf.
- [x] Aktueller Branch-HEAD zum Nachtrag: `0df6ec14264deb5a91d82de42d86305eed944069`.


### 13. Verbindliche Decoder-Abgrenzung – FT8 zuerst (22.12.2026)

Korrektur der vorherigen offenen Punkte: **CW-/FTX-Pending-Start** war als Beschreibung zu breit.

- [x] Nutzer bestätigt: Beide vorhandenen FT8-Versionen laufen gut und müssen erhalten bleiben.
- [x] Der aktuelle CW-Decoder ist nicht brauchbar; CW-Portierung/Ersatz ist ein späteres eigenes Arbeitspaket.
- [x] RTTY und weitere nicht brauchbare/nicht portierte Decoder werden jetzt nicht angefasst.
- [ ] Nächster Decoder-Lifecycle-Schritt: Pending-Start ausschließlich für FT8 Original und FT8 Experimental.
- [ ] Nur die Orchestrierung rund um WLAN-Off, Startbestätigung, Abbruch, Session-Ende und Preset-Preview betrachten.
- [ ] FT8 DSP-/Decoderkern, Audioverarbeitung und beide funktionierenden Engines unverändert lassen.
- [ ] FT4 nicht in diesen Schritt hineinziehen, bevor es separat geklärt ist.
- [ ] Vor Umsetzung alle tatsächlichen FT8-Aufrufstellen und gemeinsamen FTX-Hilfsfunktionen statisch prüfen.

**Arbeitsregel:** CW und RTTY nicht portieren, nicht refaktorieren und nicht als Anlass für Decoderänderungen verwenden. main bleibt unangetastet; keine Actions/Builds durch den Assistenten.
