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
4. Completion non-blockierend pollen und Semaphore/TaskHandle eindeutig verwalten.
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

- [ ] **Paket A – Weather-Aufrufpfade:** alle Aufrufer, Menü-/Overlay-Übergänge, WLAN-Modi, Konfigurations- und Reconnectpfade vollständig erfassen.
- [ ] **Paket B – Zustandsautomat:** Start/Running/StopRequested/CompletionPending/Idle und Besitz von TaskHandle/Semaphore formal festlegen.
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
