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
- [x] Branch-HEAD zum Zeitpunkt dieses Nachtrags: `0df6ec14264deb5a91d82de42d86305eed944069` (historischer Stand, nicht der aktuelle HEAD).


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


## 14. Vollständiger Ist-Abgleich – Network/Weather/StationLogo/FT8 (22.12.2026)

**Prüfgrundlage:** Quellcode auf `dev/first-build-preparation`, Stand des Audits vor diesem Dokumentations-Commit: `4f0da305cf2c1021001dbe917a49ae5e52c3946f`. Die dortige letzte Änderung war eine reine Dokumentationskorrektur zur FT8-WLAN-Abhängigkeit. Geprüft wurden insbesondere:

| Datei | geprüfter Blob-SHA |
|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | `0d77bee3abcacce321d14a3c6752444620aaa06b` |
| `firmware/galaxy-os/src/network/WifiClient.cpp` | `66ece9d6011b946c429b2f851a37da38077c9795` |
| `firmware/galaxy-os/src/network/NetworkWorkerCoordinator.cpp` | `6948f9b4bd0183020138b632ba5b3477436084c2` |
| `firmware/galaxy-os/src/weather/WeatherService.cpp` | `246eed1f9d0bc1272704322e08b9b14b3b0bef9d` |
| `firmware/galaxy-os/src/logo/StationLogoClient.cpp` | `8d2c9d03dd08e9dbad7b02aacdadd12c580f1caf` |
| `firmware/galaxy-os/src/digital/ftx/FtxDecoderService.cpp` | `7717905834e01f64a300f43a176a662cc0ea2728` |

### A. Im Quellcode umgesetzt – statisch nachvollzogen

- [x] Weather-Worker meldet Completion synchronisiert und suspendiert sich selbst; der Loop-/Coordinator-Kontext löscht den suspendierten Task extern.
- [x] StationLogo besitzt TaskHandle, Completion-Status, kooperativen Stop und externen Retire. `busy_` bleibt bis zum externen Delete gesetzt.
- [x] Der `NetworkWorkerCoordinator` pollt beide Worker zentral und hält das exklusive Worker-Gate bis zum tatsächlichen Retire.
- [x] Weather hat Vorrang vor StationLogo. Ein Logo-Auftrag wird als neuester Snapshot pending gehalten; Deduplizierung und Startabstände sind vorhanden.
- [x] Weather-Demand wird im Hauptsketch nach der Menü-/Eventverarbeitung als sichtbare UI-Lease gesetzt (`menuOpen && menuPage == 18`).
- [x] StationLogo darf Remote-HTTP nur mit expliziter Datenservice-Freigabe verwenden. Lokale LittleFS-Prüfung bleibt offline möglich; bei Verlust der Remote-Berechtigung wird ein aktiver Remote-Lookup zum Stop aufgefordert.
- [x] Weather-Control-State nutzt `controlMux_`; PLZ-Snapshot, Stop-Flag und Konfigurations-/Refresh-Generationen werden geschützt kopiert. `snapshotMux_` bleibt getrennt.
- [x] Ein Weather-Ergebnis wird nach dem Fetch verworfen, wenn sich die PLZ-Konfigurationsgeneration geändert hat.
- [x] `WifiClient` trennt gewünschten Modus (`requestedMode_`) und aktiven Modus (`mode_`). Moduswechsel warten non-blockierend auf `allRetired()`.
- [x] `suspend()` ist ein Pending-Request; Hardware, WebServer und Funk werden erst nach dem Retire aller Netzwerkworker abgeschaltet.
- [x] Workerstarts sind während WLAN-Suspend und Moduswechsel gesperrt. `isOff()` meldet nicht vorzeitig einen nur angeforderten Moduswechsel als abgeschlossen.
- [x] SYNC_ONLY besitzt einen einmaligen Pending-Auftrag: Boot mit gespeichertem SYNC_ONLY setzt ihn; eine explizite Moduswahl setzt ihn erneut; Start und Abschluss/Timeout verbrauchen ihn. Der Loop startet nicht allein aufgrund des gespeicherten Modus erneut.
- [x] Die Hauptloop-Integration ruft den Coordinator zentral auf; direkte doppelte Service-Poll-Aufrufe sind entfernt.

**Einschränkung:** Das sind statische Codebefunde, keine Laufzeit- oder Hardwareabnahme.

### B. Noch offen – verbindliche nächste Arbeitspunkte

#### 1. FT8-Start ohne WLAN-Abschaltung – kritischer Widerspruch

- [ ] `enterFtxDecoderSession()` ruft derzeit `suspendWifiForDecoder()` auf.
- [ ] `suspendWifiForDecoder()` ruft bei aktivem WLAN `wifi.suspendAndWait()` auf und schaltet die Verbindung vor dem Start ab.
- [ ] `FtxDecoderService::enter()` weist einen Start derzeit zusätzlich zurück, wenn `wifiOff == false` ist (`if (!wifiOff || ...)`).
- [ ] Beides widerspricht der verbindlichen FT8-Korrektur: WLAN muss für NTP verfügbar bleiben. FT8 darf weder auf WLAN-OFF warten noch die Verbindung selbst abschalten.
- [ ] Die Startbedingung in der Service-Eintrittsschicht muss deshalb passend korrigiert werden. Das betrifft nur die Start-/Lifecycle-Freigabe, nicht die Decoderalgorithmen oder DSP-Kerne.
- [ ] Zeit-Synchronisationsbedingung je Engine erhalten: Experimental benötigt laut aktuellem Eintrittsvertrag synchronisierte UTC; Original darf nur bei aktivierter und unterstützter Offline-Sync-Option ohne UTC-Sync starten. Keine stillschweigende Lockerung dieser Regeln.

#### 2. FT8-Pending-Anforderung und Transaktion

- [ ] Einen einzelnen Pending-FT8-Auftrag im Hauptsketch definieren: FT8-Modus, Engine (Original/Experimental), Offline-Sync-Option, optionaler Presetindex/Preview-Transaktion und Request-Generation.
- [ ] Bei fehlender erforderlicher Zeitsynchronisation den FT8-Auftrag kontrolliert pending halten bzw. sauber ablehnen; WLAN bleibt dabei aktiv und darf NTP abschließen.
- [ ] Start erst nach erfüllter Zeit-/Ressourcenbedingung ausführen; Startfehler, Ersatzauftrag und Abbruch eindeutig behandeln.
- [ ] FTX-Preset-Preview erst nach tatsächlich erfolgreichem Decoderstart committen. Bei Cancel, Timeout oder Startfehler muss der bestehende Radio-Snapshot-Rollback greifen.
- [ ] FTX-Neustart nach Änderung von Offline-Sync als Replace-/Restart-Transaktion behandeln. Den vorhandenen Audio-Output-Snapshot erhalten; keine doppelte oder verlorene Wiederherstellung.
- [ ] Beim FT8-Exit nur die tatsächlich nötige Session-/Audio-Aufräumlogik ausführen. Kein WLAN-Restore anfordern, wenn FT8 das WLAN nicht pausiert hat.

#### 3. Call-Sites und Scope

- [ ] FT8-Aufrufstellen im Hauptsketch abschließend gegen den Pending-Auftrag verdrahten: Preset-Direktstart, Decoder-Presetstart, FTX-Presetvorschau, Auswahl unter PROGRAMME > DECODER sowie Neustart nach Offline-Sync-Änderung.
- [ ] Back/Cancel in der FTX-Presetvorschau muss einen noch nicht gestarteten Pending-Auftrag verwerfen und die Radio-Preview zurückrollen.
- [ ] Gemeinsame Helfer so aufteilen, dass FT8 nicht versehentlich den bisherigen WLAN-Off-Pfad verwendet.
- [ ] FT4 bleibt ausdrücklich außerhalb dieses Arbeitspakets. Bestehende FT4-Pfade nicht beiläufig refaktorieren.
- [ ] CW und RTTY bleiben unangetastet; keine Portierung, kein Ersatz und keine Decoderänderung.
- [ ] FT8 Original und FT8 Experimental sowie deren DSP-/Decoderkern und Audio-Sampling bleiben unverändert.

#### 4. Legacy-Aufräumen und Abnahme

- [ ] Alle Repository-Call-Sites von `WeatherService::waitForStop()` und `stop()` abschließend prüfen. Die Legacy-Wrapper sind im Service noch vorhanden; erst nach bestätigter Nichtverwendung entfernen.
- [ ] Statischen Gesamt-Review der Worker-Retire-, WLAN-Pending-, NTP-, FT8-Start-, Restart-, Cancel-, Exit- und Fehlerpfade durchführen.
- [ ] Die Akzeptanzfälle aus `WEATHER_LIFECYCLE_DESIGN.md` Abschnitt 9/10/18/19/20 als Laufzeit-Prüfliste behalten: Wetterseite öffnen/schließen, Stop während DNS/TLS/HTTP, Reconnect mit/ohne aktive Lease, PLZ-Änderung während Fetch, fehlende PLZ/Task-Erstellungsfehler, Logo-Priorität/Remote-Entzug, WLAN-Off/Moduswechsel und SYNC_ONLY Erfolg/Timeout.
- [ ] FT8 Original und Experimental mit WLAN/NTP-Verfügbarkeit, bereits synchronisierter Uhr, erforderlicher Offline-Sync-Konfiguration, Preset-Preview-Commit/Rollback, Cancel, Restart und Exit durch den Nutzer testen.
- [ ] Erst nach abgeschlossenem statischem Review den Nutzer-Build abwarten. Keine GitHub Actions, Builds, Flash-Vorgänge oder Gerätetests durch den Assistenten starten.

### C. Verbindliche Grenzen für das nächste Paket

- [x] Ziel bleibt ausschließlich `firetvstick2k2-afk/Galaxy-OS`, Branch `dev/first-build-preparation`.
- [x] `ats-mini-dev` ist nur Referenz und kein Implementierungsziel für diese Galaxy-OS-Arbeit.
- [x] `main` bleibt unangetastet.
- [x] FT8 Original und Experimental erhalten; WLAN/NTP bleibt verfügbar.
- [x] FT4 separat halten; CW/RTTY nicht anfassen.
- [x] Keine Actions/Builds/Flash-/Hardwaretests durch den Assistenten.
- [ ] Nächster Code-Schritt erst nach diesem Audit: FT8-Pending-Orchestrierung samt WLAN-/NTP-kompatiblem Service-Start-Gate implementieren und dokumentieren.


## 15. Repository-Verwechslungsschutz und ATS-Referenzsperre (22.12.2026)

### Umgesetzt

- [x] Repository-Zuordnung verbindlich festgehalten: Ziel `firetvstick2k2-afk/Galaxy-OS`, ausschließlich Branch `dev/first-build-preparation`.
- [x] `firetvstick2k2-afk/ats-mini-dev` als schreibgeschütztes Referenzsystem dokumentiert; sauberer Stand `f018c5181657a5199d897a88bc505a9ba48509d3`, Sicherungsbranch `backup/pre-galaxy-os-cleanup-2026-12-22`, Sicherungs-HEAD `98dc7ed5be8c7d0ef94253e1b8da93182fa1bde3`.
- [x] Versehentliche WLAN-/NTP-Änderungen samt Commit-IDs, betroffenen Dateien und Kurzbeschreibung in [REPO_GUARD.md](REPO_GUARD.md) inventarisiert.
- [x] Maschinenlesbare Zuordnung in [repo-identity.json](../repo-identity.json) angelegt.
- [x] Fail-closed Repo-Guard für Bash und PowerShell erstellt.
- [x] VS-Code-Aufgabe mit `runOn: folderOpen` angelegt: [tasks.json](../.vscode/tasks.json).
- [x] README um den Einstieg zur Sicherheitsdokumentation ergänzt.

### Verbindliche Routine ab jetzt

- [x] Vor jeder GitHub-Sitzung Repository-Metadaten, vollständige URL und erlaubten Branch remote prüfen.
- [x] Vor jedem Schreibzugriff Repository und Branch erneut prüfen.
- [x] Bei jeder Abweichung abbrechen, nicht „best guess“ weiterarbeiten.
- [x] Vor Dateiänderungen weiterhin den frischen Blob-SHA abrufen.
- [ ] VS-Code-Workspace-Vertrauen und automatischen Folder-Open-Task auf dem lokalen Entwicklungsrechner einmal praktisch prüfen.
- [ ] GitHub-seitige Ruleset-/Branchschutz-Einstellung für ATS Mini Dev separat einrichten, sofern über die GitHub-Einstellungen verfügbar.

### Grenzen

Die VS-Code-Aufgabe schützt lokale Workspaces, sofern VS Code dem Workspace vertraut. Sie läuft nicht beim bloßen Öffnen der GitHub-Webseite und nicht innerhalb einer ChatGPT-Connector-Sitzung. Für diese Fälle bleibt die explizite Remote-Prüfung vor dem Lesen und Schreiben verbindlich. ATS Mini Dev wurde in diesem Sicherheitsarbeitspaket nicht verändert.

**Keine Firmwaredateien geändert. Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests gestartet.**


## 16. FT8-WLAN/NTP-Pending-Start – erster Implementierungsschnitt (22.12.2026)

### Repository- und SHA-Prüfung

- Zielrepository vor Arbeitsbeginn erneut verifiziert: `firetvstick2k2-afk/Galaxy-OS`.
- Arbeitsbranch erneut verifiziert: `dev/first-build-preparation`; `main` blieb unangetastet.
- ATS Mini Dev blieb vollständig unangetastet.
- Vor den Firmwareänderungen aktuelle Inhalte und Blob-SHAs abgerufen:
  - `firmware/galaxy-os/galaxy-os.ino`: vorher `0d77bee3abcacce321d14a3c6752444620aaa06b`.
  - `firmware/galaxy-os/src/digital/ftx/FtxDecoderService.cpp`: vorher `7717905834e01f64a300f43a176a662cc0ea2728`.

### Umgesetzt

- [x] FT8 ruft beim Eintritt nicht mehr `suspendWifiForDecoder()` auf. WLAN bleibt während FT8 für NTP verfügbar.
- [x] Das Service-Start-Gate akzeptiert aktives WLAN ausschließlich für FT8. Für FT4 bleibt die bisherige WLAN-Off-Anforderung bestehen.
- [x] FT8-Startanforderung enthält Modus, Engine Original/Experimental, Offline-Sync-Option, optionalen Presetindex, Preview-Commit-Flag, UI-Ziel, Request-Generation und Information über eine zu ersetzende Session.
- [x] Wenn FT8 UTC benötigt und die Systemuhr noch nicht synchronisiert ist, wird der Auftrag pending gehalten. Falls WLAN tatsächlich aus ist, wird die konfigurierte Netzwerkaktivierung angefordert; WLAN wird nicht für FT8 abgeschaltet.
- [x] Pending-Aufträge werden nach `systemClock.update(...)` im Hauptloop geprüft. Erst bei erfüllter Zeitbedingung wird der Decoderstart ausgeführt.
- [x] Original darf weiterhin ohne UTC nur mit der bestehenden Offline-Sync-Option starten. Experimental bleibt an synchronisierte UTC gebunden; die Service-Sperre für Experimental/Offline-Sync bleibt erhalten.
- [x] Ein laufender FT8-Decoder bleibt während eines wartenden Offline-Sync-Neustarts aktiv. Beim späteren Austausch ruft der Service seinen bestehenden geordneten Exit/Start-Pfad auf.
- [x] Der Audio-Output-Snapshot bleibt über den Austausch hinweg gültig; beim erfolgreichen Restart wird er nicht doppelt aufgenommen oder wiederhergestellt.
- [x] FT8-Preset-Preview wird bei pending Start erst nach echtem Start-Erfolg committed. Startfehler oder Abbruch rollen den Radio-Snapshot zurück.
- [x] Wenn während eines pending Presetstarts die Auswahl geändert wird, wird die alte Transaktion abgebrochen/rollbackt und die Vorschau für die neue Auswahl erneut eingeplant.
- [x] Encoder-Long-Press bricht einen pending Auftrag ab. Bei Preview-Aufträgen wird der ursprüngliche Radiozustand wiederhergestellt.
- [x] FT8-Exit verwendet den gemeinsamen Session-Stop, der Decoder, Log und Audio-Ausgabe aufräumt. WLAN wird nur wieder gestartet, wenn es zuvor tatsächlich durch einen anderen Decoderpfad pausiert wurde.
- [x] Aufrufstellen geprüft und umgestellt: direkter Frequenz-Presetstart, Decoder-Kategorien, FTX-Presetvorschau, PROGRAMME > DECODER, Engine-Auswahl sowie Restart nach Offline-Sync-Änderung.
- [x] FT4 bleibt beim bisherigen synchronen Eintrittspfad. CW-/RTTY-Code, FT8-DSP, Decoderalgorithmen und Audio-Sampling wurden nicht geändert.

### Geänderte Firmwaredateien

| Datei | Zweck |
|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | FT8-Pending-Request, NTP-Polling, Preset-Commit/Rollback, Cancel/Restart/Exit |
| `firmware/galaxy-os/src/digital/ftx/FtxDecoderService.cpp` | FT8-Service-Gate erlaubt WLAN aktiv; FT4 verlangt weiterhin WLAN-Off |

### Zugehörige Commits

- `c797a3d954e991baff9928b1078174063e63d9b3` – FT8-Pending-Start und WLAN-Orchestrierung.
- `60c7488d487dfcbfb70266bca1268cf66ebb74ae` – Service-Gate für FT8 bei aktivem WLAN.
- `09abacf84a8da7765dcb2388421a77ac52c3e136` – Presetvorschau nach Auswahlwechsel sauber neu einplanen.
- `54a800464c903404af5c6e7c78baeda2a85acc8f` – Fehlerpfad beim Ersetzen einer pending Preview absichern und den bisherigen FT4-Engine-Parameter ausdrücklich erhalten.
- `5ce572394caf794f0acf4e0936e8b271a7c2c52e` – Bei einem bereits verbrauchten SYNC_ONLY-Einmalauftrag eine erneute NTP-Runde im konfigurierten SYNC_ONLY-Modus anfordern.
- `56189b145e2066521d21404f6bd9315dc04fbfa3` – Den Netzaktivierungsversuch pro pending FT8-Auftrag nur einmal anfordern, damit ein SYNC_ONLY-Timeout keine endlose automatische Retry-Schleife auslöst.

### Noch offen / Abnahme

- [x] Statischer Review der aktualisierten FT8-Aufrufstellen abgeschlossen: direkter Presetstart, Decoder-Kategorien, Preview-Auswahlwechsel, PROGRAMME-/Engine-Start, Offline-Sync-Replace, Cancel, Startfehler und Exit geprüft.
- [x] SYNC_ONLY-Randfall geprüft: Nach einem verbrauchten/abgelaufenen Einmalauftrag fordert ein pending FT8-Start bei weiterhin fehlender UTC-Synchronisation eine neue Runde im selben SYNC_ONLY-Modus an. Nach erfolgreicher Synchronisation darf SYNC_ONLY WLAN gemäß seinem bestehenden Vertrag wieder abschalten; der FT8-Start wird bei gültiger Systemzeit freigegeben. AP_CONNECT/CONNECT bleiben während FT8 aktiv, da FT8 selbst WLAN nicht suspendiert.
- [ ] Nutzer prüft später auf dem Gerät: FT8 Original mit WLAN/NTP, FT8 Experimental mit UTC, Original Offline-Sync, Presetvorschau/Commit/Rollback, Cancel, Offline-Sync-Restart und Exit.
- [ ] FT4 separat und unverändert gegen seinen bisherigen WLAN-Off-Ablauf gegenprüfen.
- [ ] Nutzer-Build abwarten. Der Assistent startet keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests.

**Verifikationsgrenze:** Die Änderungen wurden in GitHub geschrieben und anschließend statisch aus den aktualisierten Dateien geprüft. Es wurde kein Build ausgeführt; die Implementierung ist daher nicht als kompiliert oder hardwaregetestet bestätigt.



## 17. FT8-Pending-Auftrag bei Decoderwechsel sicher abbrechen (22.12.2026)

### Statisch festgestellter Fehler

- Ein FT8-Auftrag kann bei fehlender UTC-Synchronisation pending bleiben.
- Die bisherigen Cancel-Pfade deckten Long-Press, FTX-Exit und Preset-Auswahlwechsel ab.
- Wurde währenddessen stattdessen FT4 oder CW gestartet, konnte der ältere FT8-Auftrag aktiv bleiben und nach späterer NTP-Synchronisation unerwartet starten.
- Betroffen war die Orchestrierung; FT8-DSP, Decoderkern und Audio-Sampling waren nicht beteiligt.

### Umsetzung

- [x] Vor der WLAN-Suspend-Hilfsfunktion eine Vorwärtsdeklaration für `cancelPendingFtxStart()` ergänzt.
- [x] `suspendWifiForDecoder(reason)` prüft jetzt zuerst auf einen wartenden FT8-Auftrag und bricht ihn kontrolliert ab.
- [x] Schlägt bei einer Preview-Transaktion das Radio-Snapshot-Rollback fehl, wird der neue Decoderstart blockiert, statt einen inkonsistenten Zustand zu übernehmen.
- [x] FT4-Einstieg verwendet die abgesicherte Suspend-Hilfsfunktion; FT8 überspringt sie weiterhin und lässt WLAN/NTP aktiv.
- [x] Beide CW-Einstiegspfade (Presetstart und direkter Menüstart) prüfen den Rückgabewert, bevor Audio-Capture gestartet wird.
- [x] Alle Vorkommen von `suspendWifiForDecoder()`, `cwDecoder.enter()` und `enterFtxDecoderSession()` im Hauptsketch erneut geprüft. Es gibt keine ungesicherte CW-/FT4-Aufrufstelle.
- [x] Bestehende FT8-Cancel-Pfade für Long-Press, FTX-Exit und Presetwechsel bleiben erhalten.

### Änderung

- Datei: `firmware/galaxy-os/galaxy-os.ino`
- Commit: `4b87a31ccd9208d6fab6362f4cea3f0e16b02f65`
- Neuer Blob-SHA: `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7`

### Noch offen

- [ ] Weiterer statischer Gesamt-Review der übrigen UI-Wechsel und aller Fehler-/Exitpfade.
- [ ] Nutzer-Build und gestufte Gerätetests FT8 Original/Experimental, FT4 und WLAN/NTP abwarten.
- [ ] Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests durch den Assistenten starten.

**Verifikationsgrenze:** Die Änderung wurde nach dem Commit erneut aus dem Branch gelesen und die betroffenen Call-Sites statisch geprüft. Kein Build und kein Hardwaretest ausgeführt.


## 18. Begrenzte HTTP-Antworten im Station-Logo-Worker (22.12.2026)

### Statisch festgestelltes Stabilitätsrisiko

- Der gemeinsame Logo-/Radio-Browser-HTTP-Helper prüfte bei bekannter Content-Length vor dem Lesen auf das jeweilige Größenlimit.
- Bei unbekannter Content-Length (getSize() < 0, z. B. Chunked Transfer) wurde jedoch trotzdem HTTPClient::getString() verwendet.
- Die Größenprüfung erfolgte erst nach dem vollständigen Puffern. Damit war das Limit für Antworten ohne bekannte Länge kein wirksamer Heap-Schutz.
- Das Risiko betrifft sowohl Bildantworten (bis zum vorgesehenen Logo-Limit) als auch Radio-Browser-Suchergebnisse. Es ist ein plausibler Heap-/Reset-Kandidat, aber kein nachgewiesener Reset-Auslöser.

### Umsetzung

- [x] StationLogoClient.cpp erhält einen BoundedStringStream, analog zum bereits vorhandenen Schutz im Weather-Service.
- [x] Der Logo-HTTP-Helper schreibt die Antwort über HTTPClient::writeToStream() direkt in den begrenzten Stream.
- [x] Bekannte Content-Length oberhalb des Limits wird vor dem Lesen abgelehnt.
- [x] Unbekannte Content-Length und Chunked-Antworten bleiben ebenfalls auf maxBytes begrenzt.
- [x] Fehlgeschlagene, abgeschnittene oder unvollständige Antworten werden verworfen; http.end() bleibt auf dem gemeinsamen Abschlussweg erhalten.
- [x] Bestehende Limits bleiben unverändert: Logo 220.000 Byte, Suche 45.000 Byte.
- [x] URL-Reihenfolge, Suchlogik, lokale LittleFS-Priorität, Task-Lifecycle und Decoder-/Audio-Code wurden nicht geändert.

### Änderung und SHA

- Datei: firmware/galaxy-os/src/logo/StationLogoClient.cpp
- Vorheriger Blob-SHA: 8d2c9d03dd08e9dbad7b02aacdadd12c580f1caf
- Neuer Blob-SHA: 3628c99079548269402959bfadd6d5bac5ec7440
- Code-Commit: 0535c87be34aa0902b9f64192f551fe735625efa

### Noch offen

- [ ] Statisch prüfen, ob alle verwendeten ESP32-HTTPClient-Versionen writeToStream() bei unbekannter Länge/Chunked erwartungsgemäß begrenzen; Build bleibt Nutzeraufgabe.
- [ ] Nutzer-Build und späterer Gerätetest mit gültiger Logoantwort, fehlender Content-Length, übergroßer Antwort und abgebrochener Verbindung.
- [ ] Weitere Heap-/Stack-Pfade und HTTP-Worker-Retire statisch prüfen.
- [ ] Keine Actions, Builds, Flash-Vorgänge oder Hardwaretests durch den Assistenten starten.

**Verifikationsgrenze:** Änderung wurde per GitHub Contents API gespeichert. Noch keine erneute Remote-Rückleseprüfung in diesem Abschnitt; kein Build und kein Hardwaretest ausgeführt.


## 19. Weather/WLAN-Verbindungsaufbau und Stabilitätsaudit (22.12.2026)

### Nutzerbeobachtung und Priorisierung

- Nutzer meldet, dass Station Logo bisher nicht als Reset-Ursache aufgefallen ist.
- Etwa 99 % der beobachteten Neustarts werden vom Nutzer dem Weather-/WLAN-Bereich zugeordnet.
- Das News-Programm wurde vollständig aus Galaxy OS entfernt und gehört nicht mehr zum aktiven Fehler-Suchumfang.
- Ab sofort höchste Priorität: Weather, WLAN, HTTPS/TLS, Worker-Lifecycle sowie Heap-/Stack-Verhalten. Station Logo bleibt nachrangig; ATS Mini Dev bleibt unangetastete Referenz.

### Statisch festgestellter Punkt und Umsetzung

- [x] Weather-HTTP-Client erhielt einen expliziten Connect-Timeout von 5.000 ms.
- [x] Der bestehende Read-/Socket-Timeout von 8.000 ms bleibt unverändert.
- [x] HTTP-Verbindungen bleiben weiterhin nicht persistent (setReuse(false)).
- [x] Kein Umbau an TLS-Zertifikatsbundle, JSON-Verarbeitung, Task-Stack oder Worker-Lifecycle.
- [x] Der Timeout folgt dem bereits im Station-Logo-HTTP-Client verwendeten 5-Sekunden-Connect-Timeout.

### Codeänderung

- Datei: `firmware/galaxy-os/src/weather/WeatherService.cpp`
- Vorheriger Blob-SHA: `246eed1f9d0bc1272704322e08b9b14b3b0bef9d`
- Neuer Blob-SHA: `33808d3508a51dbebe659c71d518f054decf4a8f`
- Code-Commit: `4d40a3e073e57042ddbc0220427c355843697bfd`

### Weitere statische Beobachtungen – noch keine Änderungen

- Weather-Worker wird mit Stack-Tiefe 12.288 auf Core 0 angelegt und führt HTTPS/TLS-Aufrufe aus. Stack-High-Water wird bereits an Workerstart und nach Fetch protokolliert; konkrete Gerätelogwerte müssen ausgewertet werden.
- JSON-Antworten sind auf 65.535 Byte begrenzt. Während des Parsens existieren Antwort-String und ArduinoJson-Dokument gleichzeitig. Der tatsächliche Spitzenbedarf hängt von Providerantwort und ArduinoJson-Allokation ab und muss mit Heap-/Max-Block-Logs bewertet werden.
- Weather führt die Abfragen nacheinander aus: OpenPLZ, Open-Meteo-Geocoding, Bright Sky Current und Bright Sky Forecast. Nach jeder Phase werden nicht mehr benötigte Antwort-Strings aus dem Scope entfernt bzw. zurückgesetzt.
- Coordinator erlaubt nur einen speicherintensiven App-Netzwerkworker gleichzeitig und räumt Worker über den Main-Loop auf.
- Bei WLAN-Verlust wird Weather kooperativ gestoppt; ein bereits laufender synchroner HTTP-/TLS-Aufruf kann erst nach dessen Timeout oder Rückkehr abbrechen.
- Der Nutzer hat bisher keine konkreten Reset-Logs oder Stack-/Heap-Messwerte zugeordnet. Deshalb sind Stack-/Heap-Spitzen Verdachtsbereiche, keine bestätigten Ursachen.

### Offen / nächste Schritte

- [ ] Weather-HTTP-/TLS-Pfad anhand echter Reset-Logs prüfen; insbesondere Status, Dauer, Heap, Max-Block und Stack-High-Water vor/nach jeder Anfrage.
- [ ] Prüfen, ob 12.288 Byte Weather-Task-Stack unter TLS/JSON real ausreichend Reserve lassen; nicht blind vergrößern, erst Messwerte auswerten.
- [ ] Spitzenbedarf von Response-String plus JsonDocument/Filter dokumentieren und mit realen Payloadgrößen abgleichen.
- [ ] WLAN-Verlust während DNS, TCP-Connect, TLS-Handshake, GET und Body-Read getrennt betrachten.
- [ ] Nutzer-Build und gestufte Gerätetests bleiben Nutzeraufgabe. Keine Actions, Builds, Flash-Vorgänge oder Hardwaretests durch den Assistenten.

**Verifikationsgrenze:** Code und Dokumentation wurden über GitHub gespeichert. Keine Builds, Actions oder Gerätetests ausgeführt.


## 20. Historischer Watchdog-Auslöser – Nutzerklärung und korrigierte Einordnung (22.12.2026)

Der Nutzer hat den bereits in einer früheren Sitzung untersuchten Ablauf ausdrücklich präzisiert. Diese Einordnung ist Teil der Arbeitsgrundlage und darf in späteren Übergaben nicht wieder als völlig unbekannte Reset-Ursache dargestellt werden.

### Rekonstruierter Ablauf laut Nutzer und damaliger Log-Auswertung

1. WLAN wurde eingeschaltet und die Verbindung wurde abgewartet.
2. Nach erfolgreicher Verbindung wechselte der Nutzer in PROGRAMME und wählte FT8.
3. Weather und News hatten offenbar beide auf verfügbare WLAN-Verbindung gewartet und starteten in diesem Zeitfenster automatisch, obwohl ihre Ansichten/Funktionen nicht bewusst geöffnet bzw. genutzt wurden.
4. Die frühere Log-Auswertung ordnete den Task-Watchdog dem gleichzeitigen Weather-/News-Netzwerkbetrieb im WLAN-Kontext zu. Der zeitgleich erfolgte FT8-Menüaufruf wurde als zeitliche Koinzidenz und nicht als eigentlicher Auslöser bewertet.
5. Als übergeordneter Architekturfehler wurde erkannt, dass Dienste durch bloße WLAN-Verfügbarkeit anlaufen konnten und dass Speicher-/Task-Ressourcen sowie Startreihenfolge nicht ausreichend zentral kontrolliert waren.

### Konsequenzen für die laufende Inventur

- [x] Der historische Vorfall wird als bereits untersuchter Weather-/News-/WLAN-Watchdog-Kontext geführt; nicht als unbekannter Reset ohne Vorgeschichte.
- [x] News wurde inzwischen vollständig aus dem aktiven Galaxy-OS-Code entfernt.
- [x] Das Architekturziel bleibt eine zentrale, bedarfsbasierte Dienstesteuerung: WLAN-Verbindung allein ist kein Auftrag zum Start optionaler Anwendungen.
- [x] Netzwerkdienste müssen kontrolliert und geordnet anlaufen; pro Loop höchstens ein neuer speicherintensiver Workerstart gemäß dokumentiertem Coordinator-Design.
- [ ] Weiter prüfen, ob Weather/WLAN-Lifecycle allein – ohne News – noch Watchdog-, Blockier- oder Ressourcenrisiken besitzt.
- [ ] Startup-, Netzwerk- und Loop-Reihenfolge weiter mit ATS Mini Dev vergleichen.
- [ ] Den Original-Log nur erneut heranziehen, wenn eine konkrete technische Detailfrage (z. B. exakte Task-Watchdog-Meldung, Tasknamen/CPU-Zuordnung oder Zeitfolge) beantwortet werden muss. Die Rohdatei liegt in dieser Sitzung nicht erneut vor; keine zusätzlichen Logdetails erfinden.

**Wichtige Präzisierung:** Das frühere Log-/Audit-Ergebnis stützt den Zusammenhang mit gleichzeitig gestarteten Weather- und News-Diensten. Die News-Entfernung beseitigt diesen Worker als Mitspieler. Sie beweist für sich allein noch nicht, dass Weather/WLAN unter allen Bedingungen watchdog-sicher sind.

### Aktueller Inventurfortschritt

- [x] Setup-Reihenfolge von Galaxy OS statisch erfasst.
- [x] Setup-Reihenfolge von ATS Mini Dev statisch erfasst.
- [x] Erste Unterschiede und Schutzmechanismen dokumentiert in `docs/BACKGROUND_TASK_AUDIT.md`, Abschnitt 28.
- [ ] Nächster Schritt: ATS `netInit`/BLE und Galaxy `WifiClient::begin()`/`ensureStarted()` sowie erste Loop-Ticks vollständig vergleichen.
- [ ] Danach globale/statische Initialisierung und Fehler-/Abbruchpfade des Bootvorgangs ergänzen.

**Prüfstatus:** Nur statische Quellprüfung und Dokumentation. Keine Firmwareänderung, kein Build, keine Action und kein Gerätetest.


## 21. Inventurfortschritt – Setup und Netzwerkstart im ATS-/Galaxy-Vergleich (22.12.2026)

### Erledigt in dieser Inventurrunde

- [x] Repository-Identität und Branch geprüft: `firetvstick2k2-afk/Galaxy-OS`, `dev/first-build-preparation`.
- [x] ATS Mini Dev Branch `development` als read-only Referenz geprüft.
- [x] Galaxy-`setup()` und ATS-`setup()` statisch nebeneinander erfasst.
- [x] ATS `netRequestConnect()` / `netTickTime()` / `netInit()` / `wifiConnect()` geprüft.
- [x] Galaxy `WifiClient::begin()` / `ensureStarted()` / `update()` und `NetworkWorkerCoordinator::update()` geprüft.
- [x] Befunde in `docs/BACKGROUND_TASK_AUDIT.md`, Abschnitte 28 und 29, dokumentiert.
- [x] Historischen Watchdog-Ablauf gemäß Nutzerklärung in Abschnitt 20 festgehalten.

### Zentrale Befunde

- ATS verschiebt den Verbindungsstart über einen 3-Sekunden-Request-Timer; der anschließende `netInit()`-Pfad wartet synchron auf WiFiMulti-Verbindung (bis 30 Sekunden) und versucht danach NTP in bis zu zehn 500-ms-Schritten.
- Galaxy hält WLAN beim Setup zunächst aus. `WifiClient::begin()` lädt Konfiguration; `ensureStarted()` aktiviert WLAN ausdrücklich und wartet nicht synchron auf die Routerverbindung. Scan, Verbindungsversuche und Reconnect laufen über Loop-Polling.
- Galaxy koordiniert Weather und StationLogo über einen zentralen Worker-Koordinator. Weather-Demand wird aus der sichtbaren Wetteransicht abgeleitet; WLAN-Verfügbarkeit allein ist kein Weather-Auftrag.
- Die ATS-Implementierung ist nicht pauschal als Vorlage zu übernehmen: ihr synchroner Verbindungs-/NTP-Pfad unterscheidet sich deutlich von Galaxys asynchronem Ablauf.

### Offene Inventur – nächste Reihenfolge

1. [ ] Alle Galaxy-`ensureStarted()`-Aufrufstellen nach Anlass klassifizieren: Wetteransicht, EiBi, FT8/NTP, WLAN-Einstellungsseiten und weitere Feature-Einstiege.
2. [ ] ATS `netInit()`-/`netStop()`-Aufrufstellen und WLAN-Moduswechsel vollständig nachverfolgen.
3. [ ] Globale/statische Service-Konstruktoren und Initialisierungsreihenfolge beider Projekte vergleichen.
4. [ ] Fehler-/Abbruchpfade von Storage, PSRAM, Display, Tuner und Netzwerk gegenüberstellen.
5. [ ] Die vollständige erste Loop-Reihenfolge beider Systeme als Ablaufdiagramm dokumentieren.
6. [ ] Erst nach abgeschlossener Inventur entscheiden, ob weitere Codeänderungen erforderlich sind.

**Weiterhin unverändert:** ATS Mini Dev wird nicht bearbeitet. Galaxy OS wird in diesem Arbeitspaket ebenfalls nicht verändert. Keine Builds, Actions, Flash-Vorgänge oder Hardwaretests durch den Assistenten.


## Fortsetzung 22.12.2026 – START-03 WLAN-Aufrufstellen abgeschlossen

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Account/Owner:** `firetvstick2k2-afk`  
**HEAD vor diesem Handoff-Update:** `0b7a40a0910071d74185097a622d2bdac931cbad`

### Erledigt

- [x] Alle `wifi.ensureStarted()`-Aufrufstellen in `firmware/galaxy-os/galaxy-os.ino` vollständig klassifiziert.
- [x] WLAN-Grundverhalten in `WifiClient::begin()` / `ensureStarted()` / `update()` geprüft.
- [x] Weather-Workerstart und UI-Lease gegen `NetworkWorkerCoordinator` und `WeatherService` gegengeprüft.
- [x] Gegenprüfung: WeatherService, StationLogo, ClockService und EiBi-Polling aktivieren WLAN im geprüften Ablauf nicht selbstständig.
- [x] Detaillierte Befunde, Quell-SHAs und offene Designfragen in `docs/BACKGROUND_TASK_AUDIT.md`, Abschnitt 30, dokumentiert.

### Zentrale Erkenntnis

Der Weather-Worker ist bereits an die sichtbare Wetteransicht und verfügbare Datenverbindung gebunden. Es wurde kein spontaner WLAN-Start durch WeatherService oder StationLogo gefunden. Die verbliebenen Fragen liegen an expliziten Startstellen: FT8/NTP bei WLAN-Modus OFF (möglicher AP_CONNECT-Fallback), EiBi-Download (WLAN bleibt nach Abschluss/Timeout aktiv) und Öffnen der WLAN-Einstellungsseiten bei gespeichertem OFF-Modus.

### Offen – vor Codeänderungen entscheiden

- [ ] Prüfen, ob FT8 bei OFF wirklich AP_CONNECT/Webserver statt eines begrenzten SYNC_ONLY-Verhaltens starten soll. Decoder-/FTX-Code bleibt eingefroren.
- [ ] Entscheiden, ob EiBi-WLAN nach dem Download resident bleiben soll oder einen klaren Demand-/Lease-Abschluss benötigt.
- [ ] Entscheiden, ob reine WLAN-Einstellungsansichten bei OFF den AP/Webserver starten müssen.
- [ ] Verhalten von Weather im Modus SYNC_ONLY ausdrücklich festlegen.
- [ ] Danach erst ein zusammenhängendes, risikoarmes Implementierungspaket definieren.

### Nächste Arbeit

1. ATS Mini Dev Netzwerk-/NTP-/Webserver-Start- und Stop-Übergänge sowie Callbacks weiter read-only inventarisieren.
2. Galaxy globale/statische Konstruktoren und Setup-Fehlerpfade erfassen.
3. Vollständige erste Loop-Reihenfolge als Abhängigkeits-/Zeitdiagramm dokumentieren.
4. Erst nach Abschluss dieser statischen Prüfung konkrete Firmwareänderungen festlegen.

**Verifikationsgrenze:** Nur statische Quellcodeprüfung und Dokumentation. Keine Firmwarequelle geändert; keine Actions, Builds, Flash-Vorgänge oder Hardwaretests gestartet. ATS Mini Dev blieb unangetastet.


## Nutzerentscheidung 22.12.2026 – WLAN/Worker-Stabilität (verbindlich)

Der Nutzer schaltet WLAN vor netzwerkabhängigen Funktionen bewusst manuell ein und nach der Nutzung selbst wieder aus. WLAN darf nach EiBi-Download oder NTP-Anfrage eingeschaltet bleiben; das ist ausdrücklich akzeptiert. Der mögliche FT8/NTP-`AP_CONNECT`-Fallback und das Aktivieren über die WLAN-Einstellungsseite sind im normalen Nutzerablauf kein aktueller Änderungsauftrag.

**Das eigentliche Problem:** Nach dem WLAN-Start reagierten zuvor mehrere Worker eigenständig auf die Verfügbarkeit der Verbindung und starteten gleichzeitig/unkontrolliert. Dies führte laut früheren Logs zu Watchdog-/Reset-Problemen.

**Verbindliches Prinzip:** WLAN-Verfügbarkeit ist kein Worker-Startsignal. Der Nutzer entscheidet, wann WLAN an ist. Firmware-Worker starten ausschließlich aufgrund expliziter Feature-Demands und über eine zentrale, gestaffelte Koordination. Kein Worker darf allein wegen „WLAN ist verbunden“ selbstständig starten. Reconnect darf nur aktuell angeforderte Dienste bedienen.

### Neubewertung

- [x] FT8/NTP-OFF-Fallback als aktuell nicht zu behebenden Fehler zurückgestellt (Decoder-/FTX-Code bleibt eingefroren).
- [x] EiBi-WLAN-Nachlauf ist gewollt; Nutzer schaltet WLAN selbst aus.
- [x] WLAN-Start beim bewussten Öffnen der WLAN-Einstellungen ist kein eigenständiger Änderungsauftrag.
- [x] Zentrale Weather/StationLogo-Koordination ist bereits vorhanden; nun alle übrigen WLAN-abhängigen Worker und Connect-/Reconnect-Callbacks auf unkontrollierte Starts prüfen.

### Nächster Arbeitsschritt

1. Vollständiges Inventar aller netzwerkabhängigen Worker/Dienste und ihrer Startauslöser erstellen.
2. Connect-/Reconnect-Callbacks auf direkte Taskstarts oder implizite Startanforderungen prüfen.
3. Startreihenfolge und Worker-Serialisierung gegen den bekannten Watchdog-/Reset-Ablauf bewerten.
4. Erst danach konkrete, möglichst kleine Stabilitätskorrekturen definieren.

Keine Decoderänderungen. ATS Mini Dev bleibt read-only. Keine Actions, Builds, Flash-Vorgänge oder Hardwaretests starten.


## 22. Einstellungsbereinigung und USB-Logging (23.12.2026)

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Arbeitsregel:** `main` bleibt unangetastet; ATS Mini Dev bleibt read-only.

### Nutzerentscheidungen

- [x] SCHLAF und SCHLAFMODUS vollständig aus dem Einstellungsmenü entfernen.
- [x] ZOOM-MENÜ und SCROLLRICHTUNG vollständig entfernen.
- [x] DIAGNOSE-LOG sowie das separate DIAGNOSE-/BOOT-LOG-Menü entfernen.
- [x] LittleFS-Bootdiagnose-Dateilogger entfernen.
- [x] USB-LOGGING ist standardmäßig AUS.
- [x] Ein bewusst aktivierter USB-Logging-Zustand bleibt über Neustart und Ausschalten erhalten, bis er manuell deaktiviert wird.
- [x] USB-/Serial-Ausgabe der BootDiagnostics bleibt erhalten, aber nur bei aktiviertem Schalter.
- [ ] Prüfen, ob weitere unabhängige dateibasierte Anwendungsprotokolle (z. B. FT8-Decodierergebnis-Export) ebenfalls unter „keine persistenten Logdateien“ fallen; diese Funktion ist nicht mit BootDiagnostics gleichzusetzen und wurde in diesem Änderungspaket nicht verändert.

### Umgesetzt

- [x] `BootDiagnostics` von LittleFS-Datei-, Größenlimit-, Mutex- und Flush-Verwaltung auf einen reinen USB/Serial-Ausgabepfad reduziert.
- [x] `SettingsStore` verwendet NVS-Schlüssel `usb_log`; unbekannter/neuer Zustand fällt standardmäßig auf AUS zurück.
- [x] Einstellungsmenü führt nun einen einzelnen Eintrag `USB-LOGGING` mit EIN/AUS-Anzeige.
- [x] Entfernte Einstellungspositionen aus sichtbarer Liste, Modelldefinition und Auswahl-/Routingliste entfernt.
- [x] Separates Diagnose-Untermenü und alter Menüeintrag „Boot-Log“ aus dem Legacy-Einstellungsmenü entfernt.
- [ ] Statische Rückleseprüfung aller geänderten Dateien und verbleibender Referenzen abschließen.
- [ ] Nutzer-Build und Hardwareprüfung nach Abschluss der Menübereinigung; nicht durch den Assistenten starten.

### Geänderte Dateien (Code)

- `firmware/galaxy-os/src/system/BootDiagnostics.cpp`
- `firmware/galaxy-os/src/system/BootDiagnostics.h`
- `firmware/galaxy-os/src/settings/SettingsStore.h`
- `firmware/galaxy-os/src/settings/SettingsStore.cpp`
- `firmware/galaxy-os/src/display/DisplayDriver.cpp`
- `firmware/galaxy-os/src/menus/MenuModelDefinitions.h`
- `firmware/galaxy-os/src/menus/MenuModelIds.h`
- `firmware/galaxy-os/galaxy-os.ino`

### Verifikationsgrenze

Änderungen wurden über die GitHub Contents API auf dem vereinbarten Entwicklungsbranch gespeichert. Die Dateiänderungen sind noch nicht vollständig remote zurückgelesen und statisch gegengeprüft. Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest wurden gestartet.



## 23. FT8/FT4-Decoder – fortlaufende Decode-Historie (23.12.2026)

- [x] FT8-CSV-Export unter `/FTX/FTX_*.log` ist ausdrücklich gewollt und bleibt erhalten.
- [x] Decoder-DSP, Sampling, Slot-Lifecycle und Audio-Capture bleiben unverändert.
- [x] Die UI-Historie sammelt neue Meldungen jetzt unabhängig vom Auto-Scroll-Schalter weiter.
- [x] Auto-Scroll aus dem FTX-Actions-Menü entfernt; die Anzeige folgt dauerhaft den neuesten Einträgen.
- [x] Manuelle Decoder-Viewport-Steuerung entfernt; die vier sichtbaren Zeilen zeigen stets die neuesten Meldungen.
- [ ] Statische Abschlussprüfung der Historie, Ringpuffergrenzen und Menüaktionen.
- [ ] Nutzer-Build und Gerätetest abwarten; durch den Assistenten wurden keine Actions, Builds oder Hardwaretests gestartet.

**Geänderte Dateien in diesem Paket:**
- `firmware/galaxy-os/galaxy-os.ino`
- `firmware/galaxy-os/src/display/DisplayDriver.cpp`

**Review-Grenze:** Die Anzeige verwendet weiterhin den vorhandenen PSRAM-Sprite-Doppelpuffer, sofern dessen Allokation erfolgreich ist. Der Decoder selbst wird nicht zurückgesetzt oder verändert, um die Historie zu pflegen.


### Ergänzung – Auto-Scroll aus Actions entfernt (23.12.2026)

- [x] Nutzerentscheidung: Auto-Scroll soll kein eigener Actions-Menüpunkt mehr sein.
- [x] Actions-Menü von 12 auf 11 Einträge reduziert; Clear Stations, Logging, Next View, Back und Exit FT8 korrekt nachgerückt.
- [x] Die Decode-Anzeige folgt immer den neuesten Meldungen; manueller Scroll-Offset und Auto-Scroll-Zustand aus der UI-Struktur entfernt.
- [x] FT8/FT4-Engine-Umschaltung über Actions/Quick-Menü bleibt unverändert.
- [x] FT8-CSV-Export/Logging bleibt erhalten.
- [ ] Statische Abschlussprüfung und Remote-Rückleseprüfung der geänderten Dateien.
- [ ] Nutzer-Build und Gerätetest; keine Actions/Builds/Flash-Vorgänge durch den Assistenten.

**Noch keine Änderungen an Decoder-DSP, Sampling, Audio-Capture oder Slot-Lifecycle.**

## 24. FT8-Decoder-Menü – kurze Engine-Bezeichnungen (23.12.2026)

### Nutzerentscheidung und Umsetzung

- [x] Die beiden FT8-Auswahlpunkte im Decoder-Untermenü heißen jetzt kurz **FT8 ORIGINAL** und **FT8 FFT**.
- [x] Änderung ausschließlich an den sichtbaren Menülabels; Statuszeile, Quick-Menu-/Actions-Verhalten und übrige Menüs bleiben unverändert.
- [x] Beide Decoder-Engines bleiben vollständig erhalten; interne Enum-/Klassenbezeichnungen und Umschaltlogik bleiben unverändert.
- [x] FT4-Auswahlpunkt bleibt unverändert.
- [ ] Nutzer-Build und Gerätetest; nicht durch den Assistenten starten.

### Geänderte Datei

- `firmware/galaxy-os/src/display/DisplayDriver.cpp`
- Vorheriger Blob-SHA: `e5f0a2f3658d212db2e4a71e953f02493970084c`

**Verifikationsgrenze:** Nur die Menülabel-Änderung wurde vorgenommen. Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest gestartet.

## 25. AUTO-LAUTSTÄRKE / AVC vorläufig deaktiviert (23.12.2026)

### Nutzerentscheidung

- [x] AUTO-LAUTSTÄRKE wird vollständig aus dem Hauptmenü entfernt.
- [x] AVC-Bedienoptionen werden aus dem AGC/SOFT-MUTE-Untermenü ausgeblendet.
- [x] Die AVC-Auswahl- und Aktivierungslogik bleibt als auskommentierter Code erhalten, damit sie später bei Bedarf reaktiviert werden kann.
- [x] Soft-Mute bleibt vollständig verfügbar.
- [x] AGC/DÄMPFUNG bleibt vollständig verfügbar.

### Umsetzung

- [x] Hauptmenüeintrag AUTO-LAUTSTÄRKE entfernt.
- [x] Hauptmenü-Auswahlindex für SOFT-MUTE angepasst, damit weiterhin direkt die Soft-Mute-Auswahl geöffnet wird.
- [x] AVC-Optionen aus der sichtbaren Liste entfernt; Untermenütitel lautet jetzt `AGC / SOFT-MUTE`.
- [x] AVC-Startup-Anwendung auskommentiert; die Radio-API und NVS-Speicherfunktionen bleiben unangetastet.
- [x] Keine Änderung an Soft-Mute, AGC oder Empfangs-DSP.

### Geänderte Dateien

- `firmware/galaxy-os/src/display/DisplayDriver.cpp` – vorheriger Blob-SHA: `115c85a8423b38261f6c2a05dd534373782b63a5`
- `firmware/galaxy-os/src/menus/MenuModelDefinitions.h` – vorheriger Blob-SHA: `ba2662a8bea1d3ffd49aed3dee3608f9b47ae475`
- `firmware/galaxy-os/galaxy-os.ino` – vorheriger Blob-SHA: `596fd0789562d02f3de782bf6f09e4d210741cf0`

### Offen

- [ ] Statische Prüfung der Menüindizes und Remote-Rückleseprüfung.
- [ ] Nutzer-Build und Gerätetest; nicht durch den Assistenten starten.

**Verifikationsgrenze:** Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests gestartet.

### Abschlussprüfung (23.12.2026)

- [x] Geänderte Dateien remote erneut gelesen und Blob-SHAs kontrolliert.
- [x] AUTO-LAUTSTÄRKE ist weder im Hauptmenü-Array noch in der Menüdefinition vorhanden.
- [x] SOFT-MUTE bleibt im Hauptmenü und im gemeinsamen AGC/SOFT-MUTE-Untermenü erreichbar; Auswahlindex wurde angepasst.
- [x] AVC-Menüoptionen sind nicht mehr sichtbar.
- [x] AVC-Auswahlhandler ist zeilenweise mit `//` auskommentiert; die Startup-Wiederherstellung ist ebenfalls auskommentiert. Die Radio-API und gespeicherten Werte bleiben erhalten.
- [x] AGC und Soft-Mute bleiben aktiv.
- [ ] Build und Hardwaretest durch den Nutzer; nicht durch den Assistenten gestartet.

**Remote Blob-SHA nach Abschluss:** `DisplayDriver.cpp` `d4ae75e7b5f659699b5103bdf388df486bcf7be8`; `MenuModelDefinitions.h` `5f2915698e9b6bacbf72ccf40cd669dc20458d5a`; `galaxy-os.ino` `223643e3e75e71b1473440c45d8cba7caf143458`.


## 26. Menü-Routing-Korrektur nach AVC-Entfernung (23.12.2026)

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Basis-HEAD vor Änderung:** `48e4a355d2e412a655cff1ed1faef82a6e06f480`  
**Arbeitsumfang:** ausschließlich Menüanzeige, Auswahlzähler, Legacy-Menü-Routing, Menümodell-Katalog und Dokumentation.

### Erledigt

- [x] Hauptmenü auf 22 sichtbare Einträge und 22 Auswahlpositionen vereinheitlicht.
- [x] Zielseiten-Tabelle auf 22 Einträge korrigiert; DUAL RX, VFO A/B und Spektrum-Platzhalter bleiben nicht routbar.
- [x] Hauptmenü-ZURÜCK auf Auswahlindex 21 gelegt und an den typisierten Back-Eintrag gebunden.
- [x] PROGRAMME-ZURÜCK auf den Hauptmenüeintrag PROGRAMME (Index 19) korrigiert.
- [x] UI-LAYOUTS-Rückweg auf Hauptmenüindex 18 korrigiert.
- [x] Rücksprungpositionen aus THEMEN, UI DESIGNS, UKW STEREO, UKW REGION und DSP PATCHES auf die tatsächlichen Einstellungspositionen 3, 4, 6, 7 und 9 gesetzt.
- [x] AGC/SOFT-MUTE-Auswahlzähler von 14 auf 10 reduziert; die vier AVC-Platzhalter bleiben auskommentiert.
- [x] UKW/FM-Layout-Auswahlzähler von 6 auf 5 korrigiert.
- [x] FT8-Untermenübeschriftung in Anzeige und Modelldefinition auf `FT8 ORIGINAL` und `FT8 FFT` vereinheitlicht; Engine-IDs und Decoderlogik unverändert.
- [x] Verwaisten `SettingsDiagnostics`-Katalogeintrag entfernt, da weder Menü-ID noch Menüdefinition existiert.
- [x] Veraltete Compile-Time-Erwartung des Hauptmenüs von 23 auf 22 angepasst.
- [x] Ehemalige `MainAutoVolume`-ID als reserviert markiert; stabile ID nicht neu vergeben.

### Statische Gegenprüfung

- [x] Sichtbares Hauptmenü und Modelldefinition enthalten jeweils 22 Einträge.
- [x] Zielseiten-Tabelle enthält 22 Werte und stimmt positionsweise mit der sichtbaren Menüfolge überein.
- [x] Hauptmenü-ZURÜCK liegt auf Index 21; PROGRAMME-ZURÜCK führt auf Index 19 zurück.
- [x] AGC/SOFT-MUTE-Zähler entspricht den 10 sichtbaren Einträgen.
- [x] UKW/FM-Layout-Zähler entspricht den 5 sichtbaren Einträgen.
- [x] Einstellungs-Rücksprünge stimmen mit den tatsächlichen Positionen der 22 Einträge überein.
- [x] Katalog enthält keine Referenz mehr auf die nicht definierte Diagnostics-Menüdefinition.
- [x] FT8-Anzeigenamen sind in Display und Modelldefinition konsistent.

### Geänderte Dateien und Blob-SHAs

| Datei | Vorheriger Blob-SHA | Neuer Blob-SHA |
|---|---|---|
| `firmware/galaxy-os/src/display/DisplayDriver.cpp` | `d4ae75e7b5f659699b5103bdf388df486bcf7be8` | `cd77c0a62e52972b57aa9a4857274ff57b2d2c4a` |
| `firmware/galaxy-os/galaxy-os.ino` | `223643e3e75e71b1473440c45d8cba7caf143458` | `24e457e5143a8d08aa89317be58675781679d487` |
| `firmware/galaxy-os/src/menus/MenuModelDefinitions.h` | `5f2915698e9b6bacbf72ccf40cd669dc20458d5a` | `cc86d9cd8af114bf0096b49440224908c414b540` |
| `firmware/galaxy-os/src/menus/MenuModelIds.h` | `54dabb0781f7c0b32a5730562536ee6f246714e3` | `b86763e4efc12c2dd44a03d06a0b2a4de76623ab` |
| `firmware/galaxy-os/src/menus/MenuModelCatalog.h` | `b1cf1d1c5f50f0ca0c3cdd441771a66d7cff11f9` | `894d2f8bc14c72687ad075d369fe07c611793eb6` |

### Schutz- und Testgrenzen

- [x] Keine Änderung an Decoder-DSP, Sampling, Audio-Capture oder Slot-Lifecycle.
- [x] Keine Änderung an AGC-/Soft-Mute-Audioverarbeitung; nur Menüauswahlgrenze geprüft.
- [x] Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests gestartet.
- [ ] Nutzer-Build und Gerätetest nach eigener Freigabe.

**Verifikationsstatus:** Statische Quelltextprüfung und Git-Objekt-/Remote-Rückleseprüfung. Ein erfolgreicher Build oder Hardwaretest wird ausdrücklich nicht behauptet.


## 27. Menü-Audit – Untermenü-Markierungen korrigiert (23.12.2026)

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Ausgangs-Blob DisplayDriver.cpp:** `cd77c0a62e52972b57aa9a4857274ff57b2d2c4a`

### Erledigt

- [x] Hauptmenü: Der Eintrag ZURÜCK erhält keinen irreführenden Untermenü-Pfeil mehr; PROGRAMME und EINSTELLUNGEN behalten den Pfeil.
- [x] PROGRAMME: WETTERBERICHT und MONDKALENDER sind als navigierbare Ansichten markiert; DECODER und RF-MONITOR bleiben markiert.
- [x] EINSTELLUNGEN: Die vier Kategorien SPEICHER, SYSTEM/LEISTUNG, VERBINDUNG und RADIOEMPFANG (Indizes 18–21) zeigen nun korrekt den Untermenü-Pfeil. Die vorherige Bedingung `item >= 22` konnte bei 22 Einträgen nie zutreffen.
- [x] DECODER-Untermenü: Zurück und Frequenzkategorien sowie FT8 ORIGINAL / FT8 FFT geprüft; sichtbare Auswahlindizes und Routing passen zusammen.
- [x] RF-MONITOR: Drei PortPending-Einträge bleiben bewusst inaktiv; ZURÜCK führt auf PROGRAMME > RF-MONITOR zurück.
- [x] PROGRAMME: ZURÜCK führt auf Hauptmenü > PROGRAMME; Wetter und Mondkalender öffnen die vorgesehenen Ansichten.
- [x] Keine Decoder-DSP-, Sampling-, Audio-Capture- oder Slot-Lifecycle-Änderung.

### Geänderte Datei und Blob-SHA

| Datei | Vorheriger Blob-SHA | Neuer Blob-SHA |
|---|---|---|
| `firmware/galaxy-os/src/display/DisplayDriver.cpp` | `cd77c0a62e52972b57aa9a4857274ff57b2d2c4a` | `e6aa27daa139b1e9ee4dc56119730cf5688c844f` |

### Offene Prüfung

- [ ] Noch ausstehend: kompletter UI-Durchlauf am Gerät für alle sichtbaren Menüpfeile, Kurz-/Langdruck und Rücksprünge.
- [ ] Nutzer-Build und Hardwaretest; nicht durch den Assistenten gestartet.

**Verifikationsgrenze:** Statische Quelltextprüfung. Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests gestartet.


## 28. Bedienabläufe – Decoder-Rücksprünge korrigiert (23.12.2026)

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Ausgangs-Blob galaxy-os.ino:** `24e457e5143a8d08aa89317be58675781679d487`

### Erledigt

- [x] CW-Decoder: Kurz- und Langdruck-Beenden führen jetzt zurück zu Hauptmenü > PROGRAMME (Index 19). Der bisherige Index 23 lag außerhalb des Hauptmenüs mit 22 Einträgen.
- [x] FT8-Laufzeitansicht: Langdruck-Beenden führt zurück zu Hauptmenü > PROGRAMME (Index 19), nicht mehr zu EINSTELLUNGEN.
- [x] FT8-Aktionsmenü: Aktion „FTX exit“ führt ebenfalls zu Hauptmenü > PROGRAMME.
- [x] FT8-Modusauswahl: Langdruck-Abbruch ohne aktive Sitzung führt zu Hauptmenü > PROGRAMME.
- [x] FT8-Untermenüs 42–45 behalten ihre bestehenden Rücksprünge in die Laufzeit-/Aktionsansicht.
- [x] Scanner und Suchlauf behalten ihre bereits passenden Hauptmenü-Rücksprungindizes 7 bzw. 6.
- [x] Änderungen beschränken sich auf UI-Menüseiten und Auswahlindizes. Keine Änderungen an Decoder-DSP, Sampling, Audio-Capture oder Slot-Lifecycle.

### Geänderte Datei und Blob-SHA

| Datei | Vorheriger Blob-SHA | Neuer Blob-SHA |
|---|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | `24e457e5143a8d08aa89317be58675781679d487` | `be5551404bbe62bde2348fb893f5354a7d65f81c` |

### Offene Prüfung

- [ ] Gerätetest: CW- und FT8-Sitzung öffnen, per Kurz-/Langdruck beenden und prüfen, dass PROGRAMME markiert ist.
- [ ] Gerätetest: FT8-Aktionsmenü und Modusauswahl jeweils abbrechen; Rücksprung und aktive Decoder-Sitzung prüfen.
- [ ] Vollständiger Test der übrigen Legacy-Menüseiten und Langdruck-Kontextabhängigkeit.

**Verifikationsgrenze:** Statische Quelltextprüfung. Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests gestartet.



## 29. Bedienabläufe – Dateimanager und Namenseditor (23.12.2026)

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Prüfart:** Read-only-Quellcodeaudit; keine Firmwareänderung.

### Geprüfte Abläufe

- [x] Dateimanager-Aktionsmenü: „Zurück“ kehrt zur Dateiliste zurück.
- [x] Löschen: separates JA/NEIN-Bestätigungsmenü; Kurzdruck bestätigt die aktuell angezeigte Auswahl. Langdruck fällt in den Abbruchpfad zurück.
- [x] Kopieren/Verschieben: Zielordnerauswahl; Langdruck ist im Display ausdrücklich als „Zurück“ beschriftet und ruft `fmParent()` auf.
- [x] Dateimanager-Hauptansicht: Langdruck beendet den Dateimanager; die Anzeige benennt diese Funktion.
- [x] Datei- und Ordnernamenseditor: Drehen ändert das Zeichen, Kurzdruck geht zum nächsten Zeichen, Langdruck speichert. Das Display weist ausdrücklich „Lang: Speichern“ aus.
- [x] Speicherplatz-Namenseditor (Memory-Slot): Kurzdruck geht zum nächsten Zeichen, Langdruck speichert den Namen; auch dies ist im Display ausdrücklich beschriftet.

### Offener UX-Punkt – keine Änderung ohne Nutzerentscheidung

- [ ] Die beiden Namenseditoren besitzen im geprüften Ablauf keinen eigenen Abbruchbefehl. Langdruck ist bewusst als Speichern belegt und darf daher nicht stillschweigend in „Abbrechen“ umgedeutet werden.
- [ ] Zu entscheiden ist, ob ein zusätzlicher, klar sichtbarer Abbruchweg benötigt wird (z. B. eigener Menüpunkt oder definierte Zurück-Geste). Bis dahin bleibt das bestehende Verhalten unverändert.
- [ ] Nach einer möglichen Entscheidung sind auch leere Namen, bereits vorhandene Zielnamen und ein fehlgeschlagener Speichervorgang am Gerät zu prüfen.

### Geprüfte Dateien und Blob-SHAs

| Datei | Blob-SHA |
|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | `be5551404bbe62bde2348fb893f5354a7d65f81c` |
| `firmware/galaxy-os/src/display/DisplayDriver.cpp` | `e6aa27daa139b1e9ee4dc56119730cf5688c844f` |
| `firmware/galaxy-os/src/storage/FileManager.h` | `25dac7d14919e0fba809a59b73dc1833df4d23c1` |
| `firmware/galaxy-os/src/storage/FileManager.cpp` | `54059dd1512fe502d04b09b64ba8f80c327bc14b` |

**Verifikationsgrenze:** Statische Quelltextprüfung und Anzeige-/Handler-Abgleich. Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests gestartet.



## 30. Bedienabläufe – Scanner, Sendersuche und Einstellungs-Kategorien (23.12.2026)

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`

### Scanner und Sendersuche

- [x] Spectrum Scan (Seite 23): Kurzdruck startet den Scan bzw. stoppt einen laufenden Scan. Nach vorhandenen Messdaten dient Drehen der Peak-Auswahl und Kurzdruck der Frequenzübernahme.
- [x] Langdruck stoppt den Spectrum Scan und führt zu PROGRAMME > SCANNEN (Hauptmenüindex 7) zurück.
- [x] Die maximale Scan-Punktzahl beträgt 256. Die UI-Auswahl ist `uint8_t` und kann die Indizes 0–255 vollständig abbilden.
- [x] Sendersuche (Seite 24): Kurzdruck startet/stoppt die Suche; Langdruck stoppt sie und führt zu PROGRAMME > SUCHE (Hauptmenüindex 6) zurück.
- [x] Regulär erfolglose Sendersuche stellt die Ausgangsfrequenz wieder her; ein gefundener Sender bleibt eingestellt.
- [ ] UX-Entscheidung offen: Ein Langdruck-Abbruch während einer laufenden Sendersuche setzt den Zustand auf ABORTED, stellt aber – anders als NOT FOUND – die Ausgangsfrequenz nicht wieder her. Dadurch bleibt die zuletzt angefahrene Suchfrequenz aktiv. Das ist dokumentiert und wurde nicht verändert, weil es eine Empfangs-/Bedienentscheidung ist.

### Einstellungs-Kategorien

- [x] SPEICHER (Seite 50): DATEIMANAGER öffnet den Dateimanager; dessen Rückweg führt in die Speicherkategorie. ZURÜCK führt auf EINSTELLUNGEN, Index 18.
- [x] SYSTEM/LEISTUNG (Seite 51): CPU-PROFIL öffnet die Profilauswahl und kehrt in die Kategorie zurück. SYSTEMINFO bleibt ausdrücklich PortPending. ZURÜCK führt auf EINSTELLUNGEN, Index 19.
- [x] VERBINDUNG (Seite 52): WLAN-MODI und NTP öffnen die vorhandene WLAN-Auswahl mit Rückkehr zur jeweiligen Kategorieposition. ZURÜCK führt auf EINSTELLUNGEN, Index 20.
- [x] RADIOEMPFANG (Seite 53): RSSI/SNR, Rauschsperren-Optionen und Dämpfung führen in die vorhandenen Empfänger-Einstellungspositionen zurück. ZURÜCK führt auf EINSTELLUNGEN, Index 21.
- [x] Langdruck in einem verschachtelten Einstellungs-Untermenü beendet das Menü global. Dabei wird der gespeicherte Kategorie-Rücksprung jetzt ebenfalls gelöscht, damit kein veralteter Rücksprungzustand in eine spätere Menüsitzung übernommen wird.

### Korrektur umgesetzt

- [x] Im globalen Langdruck-Schließpfad wird nach dem Schließen des Menüs zusätzlich `atsSettingsReturnActive = false` gesetzt.
- [x] Damit wird ein zuvor gesetzter Rücksprungkontext z. B. aus WLAN-, CPU-Profil- oder Empfänger-Untermenüs verworfen, wenn der Nutzer das Menü per Langdruck vollständig verlässt.
- [x] Änderung ausschließlich am UI-Menüzustand. Keine Änderung an ScanService, SeekService, RadioCore, Empfangs-DSP, Decoder-DSP, Sampling, Audio-Capture oder Slot-Lifecycle.

### Geänderte Datei und Blob-SHAs

| Datei | Vorheriger Blob-SHA | Neuer Blob-SHA |
|---|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | `be5551404bbe62bde2348fb893f5354a7d65f81c` | `253abb044f4202abc80a9b4a8035a97c367bd6c4` |

### Gelesene, unveränderte Dateien

| Datei | Blob-SHA |
|---|---|
| `firmware/galaxy-os/src/display/DisplayDriver.cpp` | `e6aa27daa139b1e9ee4dc56119730cf5688c844f` |
| `firmware/galaxy-os/src/radio/ScanService.h` | `6f67d3f128a49ee7a831f650a4c162c57a40d8be` |
| `firmware/galaxy-os/src/radio/ScanService.cpp` | `98ad5f4df4554211d86b38b19b1529a3212f1184` |
| `firmware/galaxy-os/src/radio/SeekService.h` | `165d0183fe32eb2dcce5c6aa09af084f8b14c076` |
| `firmware/galaxy-os/src/radio/SeekService.cpp` | `4e05a4fd7e5a738c41373173dc1c27a1737282fc` |

### Offene Prüfungen

- [ ] Am Gerät prüfen: Scan starten, stoppen, Peaks auswählen und per Langdruck verlassen.
- [ ] Am Gerät prüfen: Sendersuche erfolgreich, erfolglos und per Langdruck abbrechen; Frequenzverhalten jeweils kontrollieren.
- [ ] Verschachtelte Einstellungs-Untermenüs öffnen, per Langdruck schließen und anschließend eine andere Kategorie öffnen; kein alter Rücksprung darf greifen.
- [ ] Nutzer-Build und Hardwaretest; nicht durch den Assistenten gestartet.

**Verifikationsgrenze:** Statische Quelltextprüfung und Remote-Rückleseprüfung. Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests gestartet.



## 31. Einstellungs-Untermenüs – WLAN, NTP, CPU, DSP-Patches und Empfängeroptionen (23.12.2026)

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Prüfart:** Read-only-Quellcodeaudit; keine Firmwareänderung.

### Geprüfte Abläufe und Speicherverhalten

- [x] WLAN-Modi (Seite 4): Die Auswahl wird unmittelbar in der Netzwerk-NVS gespeichert. Die Hardware-Umschaltung erfolgt erst nach dem geordneten Stoppen der registrierten Netzwerk-Worker; der aktive Modus bleibt bis dahin unverändert.
- [x] NTP: Der Eintrag verwendet `SYNC_ONLY`. Nach erfolgreicher Zeitsynchronisation, Verbindungs-/Zeitlimit oder Verbindungsfehler wird WLAN wieder beendet. Der Modus wird als Einstellung gespeichert; die eigentliche Aktivierung erfolgt weiterhin bedarfsgesteuert.
- [x] CPU-Profil (Seite 17): Die Auswahl wird direkt angewendet und danach gespeichert. Der PerformanceManager kann für Waterfall-Arbeit vorübergehend einen höheren Takt erzwingen; das ist ein temporärer Override und kein Verlust des gewählten Profils.
- [x] DSP-Patchprofil (Seite 27): Die Auswahl ruft `radio.setPatchProfile()` auf und speichert das tatsächlich angewendete Profil. Die Anwendung betrifft die laufende Tuner-/Empfangskonfiguration; deshalb wurde weder ein Rollback-Verhalten ergänzt noch die Patch-/DSP-Implementierung verändert.
- [x] Rauschsperre (Seite 25): RSSI- und SNR-Schwellen werden direkt auf den Empfänger angewendet und beide zugehörigen Werte gespeichert.
- [x] Dämpfung (Seite 25): Die fünf Auswahlstufen werden auf die vorhandenen Tuner-Indizes abgebildet und nach erfolgreicher Anwendung gespeichert.
- [x] UKW-Region und Stereo-Modus bleiben im selben Empfänger-Untermenü erreichbar und speichern nach erfolgreicher Anwendung.
- [x] Helligkeit und Theme verwenden einen Pending-Save-Mechanismus. Beim normalen Beenden und beim globalen Langdruck werden offene Änderungen gespeichert.
- [x] FM- und AM/KW/MW-Layouts werden bei Auswahl direkt angewendet und gespeichert.

### UX-Beobachtung – offen, keine Codeänderung

- [ ] Die Kategorie RADIOEMPFANG öffnet die gemeinsame Empfängeroptionsliste mit festen Startpositionen: RSSI/SNR startet auf RSSI 20, Rauschsperren-Optionen auf Squelch AUS und Dämpfung auf ATT Auto. Diese Startpositionen zeigen nicht automatisch den aktuell gespeicherten Empfängerwert an. Das ist eine Anzeige-/Bedienverbesserung, keine nachgewiesene Fehlfunktion.
- [ ] Bei WLAN/NTP am Gerät prüfen, dass der Moduswechsel nach Worker-Retirement sauber abgeschlossen wird und SYNC_ONLY nach Synchronisation wieder abschaltet.
- [ ] CPU-Profilwechsel einschließlich Waterfall-Override am Gerät prüfen.
- [ ] DSP-Patchprofile nur am Gerät prüfen, wenn ein eigener Testlauf freigegeben ist; keine Änderungen an Patchdaten oder Empfangs-DSP im Rahmen dieses Audits.
- [ ] Empfangsoptionen am Gerät gegen die erwarteten RSSI-/SNR-Schwellen und Dämpfungsstufen prüfen.

### Geprüfte Dateien und Blob-SHAs

| Datei | Blob-SHA |
|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | `253abb044f4202abc80a9b4a8035a97c367bd6c4` |
| `firmware/galaxy-os/src/display/DisplayDriver.cpp` | `e6aa27daa139b1e9ee4dc56119730cf5688c844f` |
| `firmware/galaxy-os/src/menus/MenuModelDefinitions.h` | `cc86d9cd8af114bf0096b49440224908c414b540` |
| `firmware/galaxy-os/src/settings/SettingsStore.h` | `fa464327127720621189c71b6e782951df6b85c8` |
| `firmware/galaxy-os/src/settings/SettingsStore.cpp` | `fc611fcbecb6d7cae89cffb7c1b711d0f8618b6a` |
| `firmware/galaxy-os/src/network/WifiClient.h` | `7a9ac24fd47a3f600e52c0dfa1ef47ba9c00006b` |
| `firmware/galaxy-os/src/network/WifiClient.cpp` | `66ece9d6011b946c429b2f851a37da38077c9795` |
| `firmware/galaxy-os/src/system/PerformanceManager.h` | `42f00a952fbf73ce2154d7d193a8bf6590e8021a` |
| `firmware/galaxy-os/src/system/PerformanceManager.cpp` | `fe7a158b571ab33632991c0dc98aac9bfa5476f0` |
| `firmware/galaxy-os/src/tuner/SsbPatchManager.h` | `a093f3a4f0ffeaa486b041ea9bf2efc60585a18b` |
| `firmware/galaxy-os/src/radio/RadioCore.h` | `869ea1e45fe2102bf806e435cc22144b26e5db7c` |
| `firmware/galaxy-os/src/radio/RadioCore.cpp` | `bc8f5c9ccbd97979573ca034f7e8b189cf02ed76` |

### Schutz- und Testgrenzen

- [x] Keine Codeänderung in diesem Audit.
- [x] Keine Änderung an WLAN-Worker-Lifecycle, NTP-Service, CPU-Profilpolicy, DSP-Patchdaten, RadioCore oder Empfangs-DSP.
- [x] Keine Änderung an Decoder-DSP, Sampling, Audio-Capture oder Slot-Lifecycle.
- [ ] Nutzer-Build und Hardwaretest; nicht durch den Assistenten gestartet.

**Verifikationsgrenze:** Statische Quelltextprüfung und Remote-Leseprüfung der aufgeführten Dateien. Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests gestartet.


## 32. Legacy-Menüs – Auswahlindizes und FM-Layout-Rücksprung (23.12.2026)

**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Branch:** `dev/first-build-preparation`  
**Prüfart:** Statische Quelltextprüfung; zwei eng begrenzte Korrekturen an Menüadapter/-dokumentation.

### Geprüfte Bereiche

- [x] Hauptmenü: sichtbare Liste, Routing-Tabelle und typisiertes Menümodell stimmen mit 22 Einträgen überein; nicht portierte Funktionen bleiben als PortPending markiert.
- [x] Radio-Untermenü: Modulation, Band, Bandbreite, Schrittweite, AGC/Soft-Mute, BFO und DSP-Patch besitzen passende Seiten-/Auswahlzuordnungen.
- [x] Lautstärke-/Helligkeits-Popup: Live-Slider, Bestätigung und Pending-Speicherpfad abgeglichen.
- [x] UI-Layouts: Gruppenmenü, FM- und AM/KW/MW-Unterseiten sowie Rücksprung zum aufrufenden Einstellungsmenü geprüft.
- [x] Legacy-Einstellungsseite: WLAN, CPU-Profil, EiBi-Laden und Layout-Links gegen ihre Auswahlpositionen geprüft.
- [x] BFO: Einstieg in den Einstellmodus und Speichern beim Beenden per Langdruck nachvollzogen.
- [x] Wetter-/Mondseiten und Rücksprung ins PROGRAMME-Menü geprüft.

### Korrektur 1 – FM-Layout-Auswahlindex

- [x] Im Legacy-Pfad `menuPage == 5 && menuSelection == 6` wurde das aktive FM-Layout Live FFT Waterfall fälschlich auf Auswahlindex 5 gesetzt.
- [x] Die FM-Layoutliste auf Seite 14 besitzt fünf Einträge mit gültigen Indizes 0 bis 4; der Eintrag Live FFT Waterfall liegt auf Index 4.
- [x] Die Zuordnung ist jetzt identisch zum bereits korrekten neuen Einstellungsweg: Layout 5 -> Auswahl 4, Layout 4 -> Auswahl 3, Layout 2 -> Auswahl 2, sonst DAB Style -> Auswahl 1.
- [x] Keine Änderung an Layout-IDs, Renderer, Audio-FFT oder Laufzeitumschaltung.

### Korrektur 2 – Menümodell-Kommentar

- [x] Kommentar von „23 entries“ auf „22 entries“ korrigiert.
- [x] Die tatsächliche Arraygröße und der vorhandene Compile-time-Guard bestätigen beide 22 Einträge; Routing-Tabelle und sichtbare Hauptmenüliste haben ebenfalls 22 Positionen.

### Geänderte Dateien und Blob-SHAs

| Datei | Vorheriger Blob-SHA | Neuer Blob-SHA |
|---|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | `253abb044f4202abc80a9b4a8035a97c367bd6c4` | `3b2b6d56018675a12dddcde551a5732bc36ea366` |
| `firmware/galaxy-os/src/menus/MenuModelDefinitions.h` | `cc86d9cd8af114bf0096b49440224908c414b540` | `ed9ea37d37c7525bb81f3792a4fc705a194d1089` |

### Gelesene, unveränderte Datei

| Datei | Blob-SHA |
|---|---|
| `firmware/galaxy-os/src/display/DisplayDriver.cpp` | `e6aa27daa139b1e9ee4dc56119730cf5688c844f` |

### Offene Prüfungen

- [ ] Am Gerät den Legacy-Einstellungsweg öffnen, FM-Layout Live FFT Waterfall kontrollieren und prüfen, dass Index 4 markiert wird.
- [ ] FM- und AM/KW/MW-Layoutwechsel am Gerät prüfen.
- [ ] Übrige Legacy-Untermenüs im vollständigen Hardwaredurchlauf kontrollieren.
- [ ] Nutzer-Build und Hardwaretest; nicht durch den Assistenten gestartet.

**Verifikationsgrenze:** Statische Quelltextprüfung. Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests gestartet.


## 33. PROGRAMME- und Decoder-Menüpfade: Pending-FT8-Abbruch

**Arbeitsbranch:** `dev/first-build-preparation`  
**Status:** Codekorrektur committed und Code sowie Dokumentation remote verifiziert.  

### Geprüfte Bereiche
- PROGRAMME-Menü (Seite 46): 9 sichtbare Einträge; Rücksprung zum Hauptmenü und Wetter-/Mondseiten-Ziele stimmen mit den Auswahlindizes überein.
- DECODER-Menü (Seite 47): 7 sichtbare Einträge; Frequenzkategorien und beide FT8-Engines sind den vorgesehenen Positionen zugeordnet.
- RF-MONITOR (Seite 48): 4 sichtbare Einträge; Rücksprungposition stimmt.
- CW-Decoder: Eintritt und beide Exit-Pfade rufen `cwDecoder.exit()` und `restoreWifiAfterDecoder()` auf.
- FTX: aktiver Exit ruft `stopFtxDecoderSession()` auf; Audioausgabe und WLAN werden erst nach `ftxDecoder.exit()` wiederhergestellt.
- Decoder-Frequenzvorschau: beim Verlassen wird der ursprüngliche Radiozustand über die vorhandene Snapshot-Logik zurückgesetzt.

### Gefundener Fehler und Korrektur
- **Problem:** Ein FT8-Direktstart aus Seite 47 kann wegen fehlender UTC-Synchronisation als `pendingFtxStart` warten. Bei Navigation zu „Zurück“ oder „DECODER-FREQUENZEN“ wurde dieser Auftrag bisher nicht abgebrochen. Dadurch konnte FT8 später starten, obwohl der Nutzer den Decoder-Menüpfad bereits verlassen hatte.
- **Korrektur:** Vor der Navigation auf Seite 47 wird ein aktiver wartender FT8-Start abgebrochen, sobald eine andere Auswahl als die beiden FT8-Startoptionen (Index 4/5) gewählt wird.
- **Schutzumfang:** Keine Änderung an Decoder-DSP, Sampling, Audio-Capture, Worker-Lifecycle oder FTX-Session-Implementierung.

### Änderungen
- [x] Statische Prüfung der Seiten 46–48 und ihrer sichtbaren Einträge.
- [x] Pending-FT8-Abbruch bei Navigation aus dem Decoder-Menü ergänzt.
- [x] Keine Builds, GitHub Actions, Flash-Vorgänge oder Hardwaretests gestartet.
- [ ] Gerätetest: FT8 ohne UTC-Synchronisation starten, danach „Zurück“ wählen; Decoder darf nach späterer Zeitsynchronisation nicht mehr starten.
- [ ] Gerätetest: gleicher Ablauf, aber Wechsel zu „DECODER-FREQUENZEN“.
- [ ] Gerätetest: beide direkten FT8-Startoptionen weiterhin prüfen.

### Offene Beobachtungen
- Die übrigen sichtbaren PortPending-Einträge sind absichtlich noch nicht implementiert und bleiben in diesem Audit unverändert.
- Decoder- und CW-Verhalten muss auf echter Hardware geprüft werden; die Prüfung hier war statische Codeanalyse.

### Commit
- Code: `9b45ccb79ed087872b916c9f5c776def7a8b6cb5`
- Datei: `firmware/galaxy-os/galaxy-os.ino`
- Neuer Blob-SHA: `1c30dd086a97249154019bbb1774c8ea13f00630`
