# ATS-Radio-Menü – Verhaltensmatrix für die Mini_OS-Migration

**Status:** Analyse / Referenzaufnahme abgeschlossen für die unten genannten Radio-Menüpunkte; keine Runtime-Implementierung begonnen.
**ATS-Referenz:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.
**Primärquelle:** `ats-mini/Menu_german.cpp.src`, Blob `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
**Build-Sprachauswahl:** `.github/workflows/build.yml` kopiert vor dem Compile `ats-mini/Menu_german.cpp.src` nach `ats-mini/Menu.cpp`. Die Sprachdatei ist also ein Build-Eingang, keine bloße Übersetzungstabelle.

## 1. Encoder-Verteilung

`doSideBar(cmd, enc, enca)` ignoriert den Vorgang, wenn `enc == 0`. Die Übergabe an den jeweiligen Handler ist aber nicht einheitlich:

| Menü/Zustand | Encoder-Eingang | Belegtes Verhalten |
|---|---|---|
| MODE | `scrollDirection * enc` | Zyklische Moduswahl; FM wird übersprungen. Frequenz wird vor Wechsel im Bandzustand gesichert; Step und Bandbreite werden auf Modus-Defaults gesetzt. |
| STEP | `scrollDirection * enc` | Zyklische Step-Auswahl für aktuellen Modus; SI4735-Step und Seek-Spacing werden aktualisiert. |
| AGC | `enc` | Modusabhängige Bereiche: FM 0–27, SSB 0–1, AM 0–37. Wert 0 = AGC automatisch, darüber manuell. |
| BANDWIDTH | `scrollDirection * enc` | Zyklische Bandbreitenliste für aktuellen Modus; Bandbreite wird direkt angewendet. |
| BAND | `scrollDirection * enc` | Navigation nur durch sichtbare Band-Presets; Bandarray-Indizes bleiben stabil. |
| VOLUME | `enca` | Lautstärke wird auf 0–63 begrenzt und direkt an den Empfänger übergeben. |
| BFO | `enc` | Änderung in 10-Hz-Schritten, begrenzt auf −5000 bis +5000 Hz. |
| SOFTMUTE | `enc` | AM/SSB getrennte Indizes, zyklisch 0–32; im FM-Modus keine Änderung. |
| AVC | `enc` | AM/SSB getrennte Werte in 2-dB-Schritten von 12 bis 90; FM wird ignoriert. |
| MEMORY | `scrollDirection * enca` | Speicherplatz zyklisch durchlaufen; jeder Eintrag wird direkt abgestimmt, leerer/ungültiger Eintrag fällt auf `newMemory` zurück. |
| SQUELCH | `enca` | Wert 0–127, oberstes Bit speichert RSSI/SNR-Auswahl. |
| BRIGHTNESS | `enca` | Helligkeit in 5er-Schritten, begrenzt auf 10–255. |
| CALIBRATION | `enca` | USB-/LSB-Kalibrierung in 10er-Schritten; nur bei SSB relevant. |

**Migrationsregel:** `enc` und `enca` dürfen nicht zu einem einzigen generischen Drehwert zusammengezogen werden. Die ATS-Eingabe trennt mindestens Haupt-Encoder- und zweiten Encoder-/Beschleunigungspfad. Mini_OS muss diese Zuordnung explizit abbilden oder eine bewusste, dokumentierte UI-Entscheidung treffen.

## 2. Klick- und Halteverhalten

| Zustand | Kurzer Druck | Langer Druck |
|---|---|---|
| MODE / STEP / AGC / BANDWIDTH / SOFTMUTE / BFO / BAND | Popup/Zustand schließen (`CMD_NONE`) | In `clickHandler` identisch behandelt: schließen |
| VOLUME | Popup schließen | Popup schließen |
| SEEK | `seekMode(true)` auslösen/umschalten | Menü schließen |
| SCAN | Scanablauf starten; vorher Radio-Layout zurücksetzen, Station-Info und RSSI/SNR leeren, Scan-Overlay anzeigen; danach `CMD_SCAN` setzen und Screen neu zeichnen | Menü schließen |
| SQUELCH | RSSI/SNR-Modusbit umschalten; Schwellenwert bleibt erhalten | Menü schließen |
| AVC | Bei SSB AVC-Hold umschalten und Hardware-AVC passend aktivieren/deaktivieren | Menü schließen; außerhalb SSB ebenfalls schließen |
| MEMORY | Speicherplatz löschen, wenn belegt; sonst aktuelle `newMemory`-Daten in Slot schreiben | Menü schließen |
| VFO | Aktuellen VFO-Zustand in Gegen-Slot kopieren | VFO A/B umschalten und gespeicherten Zustand wiederherstellen |

Hinweis: `clickHandler` bekommt ein `bool shortPress`; die genaue physische Zeitgrenze für kurz/lang ist in dieser Menüdatei nicht festgelegt. Diese Grenze muss aus Button-/Rotary-Eingabecode separat belegt werden.

## 3. Zustandswechsel und Erhalt von Radiozuständen

- `clickMenu()` setzt zunächst `currentCmd = CMD_NONE` und öffnet anschließend den zum Menüeintrag gehörenden `CMD_*`-Zustand.
- `CMD_*`-Werte sind Laufzeitzustände/Commands, keine stabilen Seiten-IDs. Mini_OS darf sie nicht als Seitenindex verwenden.
- MODE sichert Frequenz plus BFO-Anteil in `bands[bandIdx].currentFreq`, setzt Default-Step und Default-Bandbreite des neuen Modus und ruft `selectBand()` auf.
- BAND sichert aktuelle Frequenz plus BFO und aktuellen Modus, wechselt über `nextVisibleBandIndex()` und ruft `selectBand()` auf.
- `selectBand()` übernimmt Band/Modus, DSP-Patch und Bandbreite, löscht Stationsinfos, identifiziert die Frequenz und verwaltet Mute-Zustand. Das ist ein fachlicher Seiteneffekt und darf nicht durch bloßes UI-Wechseln ersetzt werden.
- VFO speichert Band, Frequenz, Modus, Step-Index und Bandbreiten-Index. Beim Wiederherstellen wird der Bandzustand gesetzt und die Frequenz wiederhergestellt.
- MEMORY stimmt beim Drehen unmittelbar ab; die Auswahl ist kein reiner Cursor. Das muss im Mini_OS-UX ausdrücklich berücksichtigt werden.

## 4. Popup-Anzeige

`drawRadioMenuPopup()` stellt mindestens BAND, MODE, STEP, BANDWIDTH, SEEK, SCAN, AGC, SOFTMUTE, AVC, MEMORY, SQUELCH und BFO dar. Die Anzeige liest überwiegend denselben Runtime-Zustand, den die Handler verändern. AGC zeigt `ON` oder `MANUAL nn`; SoftMute und AVC zeigen dB-Werte; Squelch zeigt RSSI/SNR sowie OFF; BFO zeigt vorzeichenbehaftete Hz.

## 5. Quellenbelege

| ATS-Datei | Bereiche | Inhalt |
|---|---:|---|
| `Menu_german.cpp.src` | 607–611 | BFO-Schrittweite und Grenzen |
| `Menu_german.cpp.src` | 658–707 | Volume, Squelch, Seek, Scan-Klickverhalten |
| `Menu_german.cpp.src` | 716–733 | AVC-Bereiche und Hold |
| `Menu_german.cpp.src` | 844–883 | Memory, Step, AGC |
| `Menu_german.cpp.src` | 885–935 | Mode, Squelch, SoftMute, Band, Bandwidth |
| `Menu_german.cpp.src` | 1089–1139 | VFO und Menüeintrag-Dispatch |
| `Menu_german.cpp.src` | 1216–1312 | Encoder-Dispatch und Klick-Dispatch |
| `Menu_german.cpp.src` | 2624–2685 | Radio-Popup-Anzeige |
| `.github/workflows/build.yml` | Prepare German menu | `Menu_german.cpp.src` wird nach `Menu.cpp` kopiert |
| `ats-mini/Makefile` | `SRC` | `Menu.cpp` wird als Compile-Quelle verwendet |

## 6. Offene Arbeit

- [x] Deutsche Menüquelle als maßgebliche Build-Referenz identifiziert.
- [x] Encoder-Zuordnung `enc`/`enca` dokumentiert.
- [x] Kern-Handler und kurz/lang-Verhalten der Radio-Menüpunkte dokumentiert.
- [ ] Physische Erzeugung und Zeitgrenze von Short-/Long-Press in Button-/Rotary-Code nachverfolgen.
- [ ] Exakte Frequenz-/Step-/Bandbreiten-Tabellen und gültige Werte je Modus erfassen.
- [ ] Seek-Implementierung und `seekMode()`-Zustandswechsel im Radio-Core nachvollziehen.
- [ ] Scan-Engine `scanRun()` einschließlich Stop-/Abbruch-/Rückkehrverhalten nachvollziehen.
- [ ] Memory-Speicher-/Löschsemantik und Persistenzpfad prüfen.
- [ ] VFO-Zustandsspeicherung und Persistenzpfad vollständig verifizieren.
- [ ] Erst nach Abschluss dieser Punkte die Mini_OS-Adapterarchitektur festlegen.

## 7. Sicherheits- und Arbeitsstatus

- ATS-Repository nur gelesen.
- Mini_OS geändert wurden ausschließlich Dokumentationsdateien; keine Runtime-Datei.
- Kein Build, keine GitHub Action, kein Test, kein Flash und kein Hardwarezugriff gestartet.
- Arbeitsbranch: `dev/first-build-preparation`.

## 8. Korrektur/Präzisierung: Physische Klickdauer und shortPress

Die Button-Implementierung (ats-mini/Button.h, Button.cpp) und der Main-Loop (ats-mini/ats-mini.ino) zeigen, dass der boolesche Parameter shortPress missverständlich benannt ist. Er wird beim normalen Klick-Dispatch direkt aus pb1st.wasShortPressed gespeist:

- **Unter 500 ms:** wasClicked = true; wasShortPressed = false. Der clickHandler(..., false)-Pfad wird aufgerufen.
- **500 ms bis unter 2000 ms:** wasShortPressed = true; clickHandler(..., true) wird aufgerufen.
- **Ab 2000 ms:** isLongPressed = true, solange die Taste gehalten wird. Das ist ein eigener, laufender Long-Press-Pfad und kein normaler clickHandler-Aufruf nach Loslassen.
- Entprellung: 50 ms.
- Ein Druck unter 500 ms wird bei weniger als 50 ms nicht als wasClicked gemeldet; die Tracker-Logik verlangt mindestens SHORT_PRESS_INTERVAL für die Click-Kategorie.

Damit ist die vorherige Tabelle Kurzer Druck / Langer Druck für die clickHandler-Fälle zu präzisieren: Die true-Aktion ist **mittlerer Druck (0,5–2,0 s)**, die false-Aktion ist **kurzer Klick (<0,5 s)**. Sie darf nicht als >=2-s-Long-Press bezeichnet werden.

### Korrigierte Bedienzuordnung

| Menü/Zustand | Kurzer Klick (<500 ms, false) | Mittlerer Druck (500–<2000 ms, true) |
|---|---|---|
| MODE / STEP / AGC / BANDWIDTH / SOFTMUTE / BFO / BAND | Schließen | Schließen |
| VOLUME | Schließen | Schließen |
| SEEK | Menü schließen | Seek-Funktion auslösen/umschalten |
| SCAN | Menü schließen | Scan starten |
| SQUELCH | Menü schließen | RSSI/SNR-Auswahl umschalten |
| AVC | Menü schließen | Bei SSB AVC-Hold umschalten |
| MEMORY | Menü schließen | Speicherplatz löschen oder mit newMemory beschreiben |
| VFO | A/B wechseln und gespeicherten Zustand wiederherstellen | Aktuellen VFO-Zustand in den anderen Slot kopieren |

### Echter >=2-s-Long-Press

ButtonTracker meldet isLongPressed bereits während des Haltens und wiederholt, bis die Taste losgelassen wird. Der Main-Loop verhindert Mehrfachausführung über decoderMenuLongPressHandled. Auf dem normalen Radio-Bildschirm öffnet ein >=2-s-Halten das Quick Menu; wenn dieses aktiv ist, schließt derselbe Long-Press das Quick Menu. Spezielle Decoder-/Tool-Bildschirme besitzen eigene Long-Press-Exit-Pfade. Das ist von der clickHandler(cmd, bool shortPress)-Semantik getrennt.

**Quellenbelege:**
- ats-mini/Button.h: DEBOUNCE_INTERVAL=50, SHORT_PRESS_INTERVAL=500, LONG_PRESS_INTERVAL=2000.
- ats-mini/Button.cpp: ButtonTracker::update(), insbesondere Release-Auswertung und isLongPressed.
- ats-mini/ats-mini.ino: Sampling/Dispatch und Quick-Menu-Long-Press; Button-State wird über wasClicked, wasShortPressed und isLongPressed getrennt verarbeitet.
- ats-mini/Menu_german.cpp.src: clickVfo, clickSeek, clickScan, clickSquelch, clickAvc, clickMemory.

- [x] Zeitgrenzen und Debounce aus dem tatsächlichen Button-Code belegt.
- [x] VFO-A/B-Zuordnung und alle clickHandler-Aktionen auf die tatsächliche bool-Zuordnung korrigiert.
- [ ] Prüfen, ob ein Mitteldruck (500–2000 ms) in Mini_OS als bewusstes Interaktionsmuster übernommen wird oder ob UI-Änderung samt Dokumentation nötig ist.

## 9. SEEK- und SCAN-Core nachverfolgt

### SEEK
- [x] Der SEEK-Zustand bleibt während der Bedienung aktiv; der Main-Loop routet Encoderbewegungen weiter an doSeek() und nicht an doTune().
- [x] Im Standardmodus und außerhalb SSB wird bei AM/FM die native SI4735-Stationensuche verwendet. Drehrichtung von enc bestimmt aufwärts/abwärts.
- [x] Während der Hardware-Suche wird temporär stummgeschaltet, Station-Info sowie RSSI/SNR werden geleert, Fortschritt kann Frequenzupdates zeichnen. Nach Ende/Abbruch wird die finale Hardwarefrequenz synchronisiert, Stationsinfo neu identifiziert und Mute aufgehoben.
- [x] In SSB ohne Zeitplanmodus wird nicht die Hardware-Stationensuche benutzt: enca verändert den BFO um den aktuellen Step.
- [x] Im SEEK-Zeitplanmodus navigiert enc mit eibiNext()/eibiPrev() durch den EiBi-Sendeplan und stimmt die gefundene Frequenz ab.
- [ ] Die exakte seekMode()-Umschaltstelle und Persistenz des SEEK-Modus noch separat nachweisen.

### SCAN
- [x] Menüauswahl setzt CMD_SCAN und ruft den Scan-Klickpfad auf.
- [x] Der Scan-Klickpfad setzt vor dem Sweep das Default-Radio-Layout, leert Station-Info und RSSI/SNR, zeichnet den Radio-Screen sowie ein temporäres Scanning-Overlay.
- [x] scanRun(currentFrequency, 10) startet einen Center-Scan mit 10-kHz-Schrittweite. Start/Ende werden aus dem Mittelpunkt und SCAN_POINTS berechnet und auf die Grenzen des aktuell gewählten Bandes begrenzt.
- [x] Scan misst pro Frequenz RSSI und SNR; vor jedem neuen Tune wird ein altes Tune-Complete-Flag gelöscht. Nach dem Tune wird auf Completion gewartet, mit maximalem Fallback von 350 ms, und dann die Signalqualität gelesen.
- [x] Der Sweep kann über consumeAbortPending() abgebrochen werden. Dazu zählen Rotary-Bewegung (setzt seekStop), BLE, Serial, TCP sowie der physische Encoder-Button.
- [x] Vor dem Sweep wird die aktuelle Frequenz gesichert; bei SSB wird der BFO temporär auf 0 gesetzt. Nach dem Sweep wird die Frequenz zurückgestimmt, SSB-BFO wiederhergestellt, Mute aufgehoben und die normale Tune-Verzögerung zurückgesetzt.
- [x] Nach Rückkehr setzt clickScan() CMD_SCAN und zeichnet den Screen erneut; CMD_SCAN aktiviert im Default-Layout die Spectrum-Graph-Anzeige.
- [ ] SCAN_POINTS und das konkrete Mess-/Tuning-Timing vollständig in der zentralen Konstantendefinition nachweisen.
- [ ] Verifizieren, ob der bestehende Mini_OS-Scanner denselben Zweck erfüllen soll oder ob ATS-SCAN als separates Feature übernommen wird. Keine bestehende Scanner-Engine ersetzen, bevor die Semantik verglichen ist.

**Quellenbelege:**
- ats-mini/ats-mini.ino: seekStop/Rotary-Interrupt, consumeAbortPending(), seekStation(), doSeek(), Main-Loop-Routing von CMD_SEEK.
- ats-mini/Scan.cpp: scanTickTime(), scanRunRangeInternal(), scanRun().
- ats-mini/Menu_german.cpp.src: clickSeek(), clickScan().
- ats-mini/Button.h / Button.cpp: physische Button- und Abort-Erkennung.

- [x] SEEK- und SCAN-Pfade auf Quellcodeebene analysiert.
- [ ] Seek-Mode-Persistenz und SCAN_POINTS-Konstante noch offen.

## 10. Abschließende SEEK-/SCAN-Konstanten und Zustandsverhalten

- [x] SEEK-Modus wird als lokale static-Variable in seekMode() gehalten und startet mit SEEK_DEFAULT. Ein Toggle wechselt zwischen Standard und Zeitplan. Es gibt in dieser Funktion keinen Persistenzaufruf; die zuvor offene Persistenzfrage ist damit für diesen Codepfad geklärt: nicht persistent.
- [x] SEEK-Zeitplanmodus ist nur verfügbar, wenn aktueller Modus nicht FM ist, EiBi-Daten verfügbar sind und die Uhr verfügbar ist. Andernfalls liefert seekMode() immer SEEK_DEFAULT, selbst wenn der interne Toggle zuvor auf Zeitplan stand.
- [x] SCAN_POINTS = 256; SCAN_POLL_TIME = 10 ms.
- [x] scanRun(centerFreq, 10) plant bis zu 256 Messpunkte in 10-kHz-Schritten, nominell 2,55 MHz zwischen erstem und letztem Punkt, sofern die Grenzen des aktiven Bandes dies zulassen.
- [x] Beim Tuning wartet scanTickTime() auf Tune-Complete; bei ausbleibendem Flag wird nach 350 ms als Fallback gemessen.
- [x] SCAN_POINTS und Polling-Intervall sind in Scan.cpp direkt definiert; keine zusätzliche Header-Konstante erforderlich.

**Quellenbelege:**
- ats-mini/Menu_german.cpp.src: seekMode(bool toggle), ca. Zeilen 555–560.
- ats-mini/Scan.cpp: SCAN_POLL_TIME und SCAN_POINTS, Zeilen 13–14; Tune-Complete-Fallback in scanTickTime().

- [x] SEEK-Modus-Persistenz geklärt: statischer RAM-Zustand, nicht gespeichert.
- [x] SCAN_POINTS und Polling-Konstante belegt.

## 11. VFO- und Memory-Persistenz

### VFO A/B
- [x] VFO-Zustand enthält Frequenz, Band, Modus, Step-Index und Bandbreiten-Index.
- [x] Beim VFO-Klickpfad wird nach Slotwechsel oder Slotkopie prefsRequestSave(SAVE_SETTINGS | SAVE_BANDS) aufgerufen.
- [x] Storage.cpp speichert beide Slots als VFOSlots sowie den aktiven Index als VFOActive im bands-Namespace.
- [x] Beim Laden werden beide Slots validiert; bei ungültigen/fehlenden Slots werden beide neu initialisiert. initVfo() stellt den aktiven Slot wieder her.

### Memory-Slots
- [x] Memory-Slots liegen in einem mutex-geschützten RAM-Array; getMemory() liefert eine Kopie, setMemory() aktualisiert den Slot und markiert den Namensindex als dirty.
- [x] Storage.cpp besitzt getrennte prefsSaveMemory()/prefsLoadMemory()-Funktionen und speichert alle Slots nur bei SAVE_MEMORIES.
- [x] Startup lädt SAVE_MEMORIES; falls Laden/Versionsprüfung scheitert, wird der aktuelle Speicherbestand gespeichert.
- [ ] Im untersuchten clickMemory()-Pfad wird setMemory() aufgerufen, aber kein prefsRequestSave(SAVE_MEMORIES) angefordert. Auch im Main-Loop-Dispatch des Menü-Klicks ist kein expliziter SAVE_MEMORIES-Aufruf sichtbar. Vor einer Mini_OS-Übernahme muss geklärt werden, ob ein anderer Hintergrundpfad diese Änderung speichert oder ob das ein ATS-Referenzfehler ist.
- [ ] Memory-Slot-Lösch-/Schreibsemantik (mittlerer Druck) mit tatsächlicher Speicherpersistenz auf Gerät verifizieren; keine Hardwaretests in dieser Analyse.

**Quellenbelege:**
- ats-mini/Menu_german.cpp.src: clickMemory() und doMemory().
- ats-mini/Memories.cpp: getMemory(), setMemory(), setMemories().
- ats-mini/Storage.cpp: prefsSaveMemory(), prefsLoadMemory(), SAVE_MEMORIES, VFO-Slot-Speicherung und -Laden.
- ats-mini/ats-mini.ino: Startup-Aufruf prefsLoad(SAVE_MEMORIES | SAVE_VERIFY).

- [x] VFO-Persistenzpfad dokumentiert.
- [x] Memory-RAM- und Preferences-Pfade dokumentiert.
- [ ] Mögliche fehlende SAVE_MEMORIES-Anforderung nach Menüänderung auflösen.

## 12. Memory-Persistenz: Menüpfad abschließend eingegrenzt

### ATS-Referenz – tatsächliches Verhalten

- `clickMemory(idx, shortPress)` liest den Slot, setzt bei einem belegten Slot die Frequenz auf 0 (Löschen) oder übernimmt bei einem leeren Slot `newMemory`; anschließend wird ausschließlich `setMemory(idx, memory)` aufgerufen.
- `setMemory()` aktualisiert das mutex-geschützte RAM-Array und markiert den abgeleiteten Namensindex als dirty. Es schreibt nicht selbst in Preferences.
- `Storage.cpp` persistiert Memory-Slots nur, wenn `prefsSave(SAVE_MEMORIES)` ausgeführt wird. Beim Start werden die Slots mit `prefsLoad(SAVE_MEMORIES | SAVE_VERIFY)` geladen; bei ungültiger/fehlender Version wird der aktuelle RAM-Bestand gespeichert.
- Im Main-Loop wird bei Encoderbewegung innerhalb eines normalen Menü-Commands pauschal `prefsRequestSave(SAVE_ALL)` angefordert. Das kann Änderungen an Memory-Slots indirekt mitpersistieren, ist aber kein verlässlicher Ersatz für einen Save-Aufruf im eigentlichen Klick-/Änderungspfad.
- Der normale Menü-Klick-Dispatch ruft `clickHandler(currentCmd, pb1st.wasShortPressed)` auf. Direkt nach diesem Dispatch wird kein `prefsRequestSave(SAVE_MEMORIES)` angefordert. Der untersuchte Remote-Memory-Setter ruft ebenfalls `setMemory()`; ein eigener Save-Aufruf ist dort im Setter nicht sichtbar. Remote-Ereignisse können an anderer Stelle einen allgemeinen `REMOTE_PREFS`-Save anfordern, das ändert aber nichts am fehlenden expliziten Save im lokalen Menüpfad.

**Ergebnis:** Die bisherige offene Frage ist auf Quelltextebene beantwortet: Der lokale ATS-Menüpfad fordert nach dem Speichern/Löschen keinen gezielten Memory-Persistenz-Request an. Ein zuvor oder später ausgelöster allgemeiner `SAVE_ALL` kann die Änderung zufällig mitnehmen; ohne einen solchen Request bleibt die Änderung zunächst nur im RAM. Das ist ein belegter Persistenz-Risikopfad und sollte vor einer 1:1-Übernahme nicht als gewünschtes Verhalten übernommen werden. Ob und wann es auf einem konkreten Gerät zu Datenverlust kommt, wurde nicht hardwareseitig getestet.

### Mini_OS-Abgleich

- `MemoryService::save()`, `rename()` und `erase()` aktualisieren den Slot und rufen anschließend direkt `persist()` auf.
- `persist()` schreibt alle 99 Slots in drei NVS-Chunks; `begin()` lädt diese Chunks beim Start.
- Damit ist der Servicevertrag in Mini_OS bereits eindeutiger: erfolgreiche Slotänderungen werden unmittelbar persistent geschrieben, statt auf einen allgemeinen späteren Save-Request zu warten.
- Die Menü-Anbindung ist im aktuellen Mini_OS-Sketch vorhanden: `memories.begin()` lädt die Slots beim Start; Seite 22 ruft `memories.recall()` bzw. `memories.save()` auf. Der Long-Press öffnet die Namensbearbeitung und bestätigt sie per `memories.rename()`. Alle drei mutierenden Service-Methoden persistieren unmittelbar.
- `MemoryService::erase()` ist als API vorhanden, wird im untersuchten Seiten-22-Menüpfad aber nicht aufgerufen. Eine explizite Löschaktion ist dort derzeit nicht nachgewiesen; das ATS-Löschen belegter Slots durch Mitteldruck ist somit nicht 1:1 abgebildet.

**Quellen und Belege:**
- ATS `Menu_german.cpp.src`, Blob `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`: `clickMemory()` / `doMemory()`, ca. Zeilen 844–855.
- ATS `Memories.cpp`, Blob `c4dc1e0e02cf88c6ec6d7f92d1bebbe2c69f9b47`: `setMemory()` aktualisiert RAM und `indexDirty`.
- ATS `Storage.cpp`, Blob `65b6f1003602d9381a840d665b98494ab71090b5`: `prefsSaveMemory()`, `SAVE_MEMORIES`-Schleife und `prefsLoadMemory()`.
- ATS `ats-mini.ino`, Blob `7e6080223c60184c54b2e540e22a1ad5b9d3bd80`: Menü-Rotationspfad fordert `SAVE_ALL` an; lokaler Klickpfad dispatcht `clickHandler()` ohne expliziten Memory-Save.
- Mini_OS `MemoryService.cpp`, Blob `d51d7b08ed330e0341060cfdf5ced47e71efaa5a`: Laden, `persist()`, `save()`, `rename()`, `erase()`.

- [x] ATS-RAM-Setter und Preferences-Persistenz getrennt nachgewiesen.
- [x] Lokalen Menü-Klickpfad auf fehlenden gezielten SAVE_MEMORIES-Request geprüft.
- [x] Indirekten SAVE_ALL-Pfad als nicht deterministische Absicherung eingeordnet.
- [x] Mini_OS-Servicevertrag für sofortige Persistenz gegengeprüft.
- [x] Adapter-/UI-Anbindung im `ats-mini-os.ino` nachgewiesen: Seite 22, Save/Recall, Long-Press-Umbenennen und Startup-Laden.
- [ ] Löschaktion für belegte Slots bewusst ergänzen oder die Abweichung vom ATS-Verhalten ausdrücklich beibehalten und dokumentieren.
- [ ] Interaktionsentscheidung treffen: ATS-Mitteldruck nicht blind übernehmen; unmittelbare Persistenz beibehalten.
- [ ] Späterer Nutzer-Hardwaretest: Slot schreiben, löschen, umbenennen, Gerät neu starten und alle Zustände kontrollieren.


### Ergänzung: Mini_OS-Memory-UI tatsächlich angebunden

- `memories.begin()` wird im Setup nach Settings-/Display-Initialisierung und vor dem Radio-Start aufgerufen; der Service lädt dort die gespeicherten Slots.
- Die Menüseite 22 bietet 99 Slots. Bei einem belegten Slot ruft der normale Klick `memories.recall()` auf und kehrt bei Erfolg zum Radio zurück. Bei einem leeren Slot ruft derselbe Klick `memories.save()` auf.
- Long-Press startet bei belegtem Slot die Namensbearbeitung; ein weiterer Long-Press bestätigt sie über `memories.rename()`. Ist der Slot leer, kann der Long-Press ebenfalls speichern.
- Im sichtbaren Menüpfad wurde keine Löschaktion für einen belegten Slot gefunden, obwohl `MemoryService::erase()` vorhanden ist.
- Damit ist der Service bereits mit der Menüseite verbunden; offen bleibt nicht die grundsätzliche Anbindung, sondern die gewünschte Löschbedienung und die bewusste Abweichung vom ATS-Mitteldruck-Verhalten.

**Mini_OS-Quelle:** `firmware/ats-mini-os/ats-mini-os.ino`, Blob `7b9408c438c73670bf0f1a3288447396326510a6`, Setup/Memory-Dispatch/Long-Press; `MemoryService.cpp`, Blob `d51d7b08ed330e0341060cfdf5ced47e71efaa5a`.


### Einordnung zur neuen ATS-Menümodell-Schicht

- `MenuModelDefinitions.h` enthält `SPEICHER` in der korrekten ATS-Hauptmenüposition und markiert `OpenMemory` als implementierten Command.
- Die Datei beschreibt ausdrücklich nur Daten: Das Menümodell dispatcht selbst keine Aktionen und rendert keine UI.
- Der aktuell laufende Sketch verwendet weiterhin die Legacy-Seitenvariable `menuPage`; die Memory-Bedienung liegt dort auf Seite 22. Das ist eine vorhandene Funktion, aber noch kein Nachweis, dass die neue typisierte ATS-Menümodell-Schicht bereits den Runtime-Aufruf übernimmt.
- Für die spätere Migration muss `MenuEntryId::MainMemory` / `CommandId::OpenMemory` gezielt auf den bestehenden Memory-Flow geroutet werden. Die Legacy-Funktion darf erst entfernt werden, wenn diese Verbindung vollständig und getestet ist.

**Quellen:** Mini_OS `MenuModelDefinitions.h`, Blob `372c7059ced6aaad97eddb54ac03951211adf865`; `MenuModelIds.h`, Blob `aae5e47b26ce6d8091ff14f81ae5083392632439`; `ats-mini-os.ino`, Blob `7b9408c438c73670bf0f1a3288447396326510a6`.


## 13. Runtime-Routing-Gap: Menümodell ist noch nicht aktiv

### Nachweis

- `MenuModelIds.h` definiert stabile typisierte IDs für Menüeinträge und Commands. Der Header dokumentiert ausdrücklich, dass Runtime-Routing und Legacy-Adapter später separat ergänzt werden.
- `MenuModelDefinitions.h` enthält die ATS-Menülisten und ordnet Einträgen Commands, Views und Availability zu. Der Dateikommentar stellt klar, dass diese Ebene nur deklarativ ist und selbst weder Aktionen dispatcht noch UI rendert.
- `ats-mini-os.ino` enthält im geprüften Stand weiterhin die Legacy-Verarbeitung über `menuPage`, `menuSelection` und direkte Event-Branches. Im gesamten Sketch gibt es keinen Verweis auf `MiniOsMenu`, `MenuModelDefinitions` oder `CommandId`.
- `MenuSSB.cpp/.h` ist ein eigenständiger BFO-Helfer für Seite 12, kein Dispatcher für das ATS-Menümodell.
- Daher sind `AvailabilityId::Implemented`-Einträge als vorhandene Funktion bzw. vorhandenes Ziel im Projektmodell zu verstehen, nicht als Nachweis, dass der neue typisierte Menüeintrag bereits zur Laufzeit geroutet wird.

### Konsequenz für die Migration

**Der nächste technische Meilenstein ist nicht, weitere Menüeinträge als `Implemented` zu markieren, sondern einen kontrollierten Adapter zwischen dem deklarativen Modell und der vorhandenen Legacy-Runtime aufzubauen.**

Vorgeschlagene Reihenfolge:
1. Reine Lookup-/Validierungsfunktionen für MenuId und MenuEntryId bereitstellen; keine UI-Änderung.
2. Einen zentralen Resolver erstellen, der einen Eintrag in `CommandId`, `ViewKind` und Zielmenü auflöst.
3. Zunächst genau einen risikoarmen Menüpfad anbinden und gegen die bisherige Legacy-Seite vergleichen.
4. Erst danach weitere Commands einzeln routen; SEEK/SCAN/VFO und Radio-State-Änderungen bleiben separat zu prüfen.
5. Legacy-Menü erst entfernen, wenn alle ATS-Einträge abgedeckt und auf Hardware getestet sind.

**Wichtig:** Das ist zunächst ein Architektur-/Dokumentationsbefund. Es wurden keine Runtime-Dateien geändert und kein Adapter implementiert.

### Quellstände

- `MenuModelIds.h`, Blob `aae5e47b26ce6d8091ff14f81ae5083392632439`.
- `MenuModelDefinitions.h`, Blob `372c7059ced6aaad97eddb54ac03951211adf865`.
- `ats-mini-os.ino`, Blob `7b9408c438c73670bf0f1a3288447396326510a6`.
- `MenuSSB.cpp`, Blob `18b99378942eb45729357f0894eb76cd1df2eca2`; `MenuSSB.h`, Blob `1e912a86b54e9cc95d01eec7e1f74e728ba0fce9`.

- [x] Deklarative Modellschicht von Runtime-Dispatch unterschieden.
- [x] Aktuellen Sketch auf Verweise zum neuen Modell geprüft.
- [x] BFO-Helfer `MenuSSB` als separaten Baustein eingeordnet.
- [ ] Adapter-API und Lookup-Vertrag entwerfen.
- [ ] Ersten risikoarmen Command auswählen und mit Legacy-Verhalten abgleichen.

## 14.1 Adapter-Vertrag: Datenmodell, Legacy-Brücke und Sicherheitsgrenzen

**Prüfstand:** Mini_OS Branch `dev/first-build-preparation`; Dokumentationsanalyse vom 2026-12-21. Es wurden nur Quelltexte gelesen.

### Befund aus den aktuellen Dateien

- `MenuEntryDefinition` enthält `parent`, stabile `MenuEntryId`, `CommandId`, `MenuEntryKind`, `AvailabilityId`, `targetMenu`, `ViewKind` und `label`.
- `MenuModelDefinitions.h` enthält 14 getrennte Tabellen (u. a. Main, Programmes, Decoder, RF-Monitor, Spectrum, UI-Layouts und Settings-Untermenüs). Die Reihenfolge jeder Tabelle ist ausdrücklich die sichtbare Reihenfolge.
- Es gibt in dieser Datei derzeit keinen zentralen Katalog, der eine `MenuId` auf Tabellenzeiger und Eintragsanzahl auflöst. `menuEntryCount()` liefert nur die Anzahl einer bereits bekannten Tabelle.
- `ats-mini-os.ino` bindet `MenuModelDefinitions.h` nicht ein. Der Klickpfad arbeitet weiterhin mit `menuPage`, `menuSelection` und einer lokalen `targetPages[24]`-Tabelle.
- **Wichtige Index-Abweichung:** Der Legacy-Hauptmenüindex 0 bedeutet „Zurück“ und wird in `targetPages` mit 255 behandelt. Der Index 0 der neuen `kMainMenuEntries` ist dagegen `MainVolume`. Ein positionsbasierter Adapter wäre daher falsch und könnte falsche Aktionen auslösen.
- Die Legacy-Menüauswahl wird an `display.render(..., menuPage, menuSelection, ...)` übergeben. Klicks lösen im Sketch eine lange, explizite Verzweigung nach Seite und Auswahl aus.
- `AvailabilityId::Implemented` ist eine Deklaration im Modell, aber kein Beleg dafür, dass ein passender Runtime-Handler registriert oder erreichbar ist.

### Vorgeschlagener Adaptervertrag (noch nicht implementiert)

1. **Menükatalog:** Eine zentrale, explizite Funktion ordnet jede unterstützte `MenuId` genau einer Tabelle und deren Anzahl zu. Unbekannte IDs liefern „nicht gefunden“ statt eines Default-Menüs.
2. **Entry-Lookup:** Eintrag anhand von `MenuId + MenuEntryId` suchen und `parent` gegen die angeforderte Menü-ID validieren. Niemals eine ATS-Entry-Position ungeprüft als Legacy-`menuSelection` verwenden.
3. **Auflösungsprüfung:** `MenuEntryKind`, `AvailabilityId`, `targetMenu` und `ViewKind` gemeinsam validieren. `PortPending` darf keine Aktion auslösen. `Conditional` braucht eine explizite Laufzeitbedingung.
4. **Command-Registry:** `CommandId` explizit auf einen vorhandenen Mini_OS-Handler bzw. eine klar definierte Legacy-Aktion abbilden. Keine implizite Umrechnung von Command-ID in Seitenzahl.
5. **Navigation:** Submenu- und Back-Einträge verwenden ausschließlich ein validiertes `targetMenu`. Die spätere Übersetzung in Legacy-Seite und Rücksprungauswahl erfolgt über eine eigene, explizite Zuordnung.
6. **Ergebnis:** Dispatcher liefert einen typisierten Status (z. B. handled, unsupported, unavailable, invalid menu/entry, missing route), damit ein fehlender Handler nicht stillschweigend als Erfolg gilt.
7. **Nebenwirkungen:** Radio-, Memory-, SEEK-, SCAN- und VFO-Aktionen bleiben zunächst in ihren vorhandenen Services/Legacy-Handlern. Der Adapter übergibt nur die Aktion; er dupliziert keine Persistenz- oder Radio-Logik.

### Migrationsreihenfolge

- [x] Struktur und Tabellen der deklarativen Menüdefinitionen geprüft.
- [x] Fehlenden zentralen Menü-Katalog / Lookup festgestellt.
- [x] Legacy-Klickpfad und positionsbezogene Hauptmenü-Zuordnung geprüft.
- [x] Kritische Index-Abweichung zwischen ATS-Modell und Legacy-Hauptmenü dokumentiert.
- [ ] Legacy-Seiten-zu-MenuId-Mapping vollständig erstellen.
- [ ] Für jede `CommandId` den vorhandenen Mini_OS-Handler bzw. den Portierungsstatus nachweisen.
- [ ] Erst danach einen risikoarmen Submenu-/Back-Pfad als Pilot auswählen.
- [ ] Adapter isoliert implementieren; Legacy-Rendering und Legacy-Handler zunächst beibehalten.
- [ ] Build-/Hardwareprüfung durch den Nutzer nach eigenem Build; bis dahin keine Erfolgsaussage.

### Quellstände

- `MenuModelDefinitions.h`: Blob `372c7059ced6aaad97eddb54ac03951211adf865`, 14 Tabellen.
- `MenuModelIds.h`: Blob `aae5e47b26ce6d8091ff14f81ae5083392632439`.
- `ats-mini-os.ino`: Blob `7b9408c438c73670bf0f1a3288447396326510a6`.

**Sicherheitsentscheidung:** Keine Runtime-Datei geändert. ATS-Referenzrepository nicht verändert. Keine Builds, Actions, Tests oder Hardwarezugriffe gestartet.

## 14.2 DisplayDriver-Abgleich: sichtbares Legacy-Menü ist eigenständig

**Quellstand:** `DisplayDriver.cpp`, Blob `df6db75597b6a41ae61ca6e2e5d32104ecc298d4`; `DisplayDriver.h`, Blob `e7e6bd7852b2a2cf207ea06d0138b4cbbd8aa926`.

- [x] `DisplayDriver::render()` erhält weiterhin numerische `menuPage`- und `menuSelection`-Werte.
- [x] `drawMenu()` enthält eine eigene Legacy-Hauptmenüliste mit 24 Positionen und zahlreiche Seitenlisten (u. a. Audio, Anzeige, Layoutgruppen, Radio, WLAN, Einstellungen, Decoder-Kategorien, Bandbreite, Bandwahl, Empfang, BFO, DSP-Patch und Modulation).
- [x] Die Legacy-Hauptmenüliste beginnt mit „Zurück“ und enthält u. a. Decoder-Frequenzen, FT8/FT4, CW-Decoder, Wetterbericht und Mondkalender.
- [x] Die neue ATS-Hauptmenüdefinition beginnt dagegen mit Lautstärke und enthält eigene ATS-Punkte wie PROGRAMME und UI LAYOUTS. Es handelt sich nicht um dieselbe Liste mit verschobenen Indizes.
- [x] Einige Legacy-Seiten sind dynamisch: Bandbreite und Schrittweite hängen von der Modulation ab; Bandwahl baut Einträge aus `BandManager`; Modulationsoptionen hängen von Bandtyp/Frequenz ab.
- [x] Sonderseiten wie Memory, SEEK, SCAN, Decoder-Frequenzen, CW und FT8 werden in `DisplayDriver::render()` separat gerendert und fallen nicht in die allgemeine `drawMenu()`-Liste.
- [ ] Legacy-Menüseiten inklusive dynamischer Listen und Sonderseiten einzeln klassifizieren: ATS-Entsprechung, Mini_OS-Erweiterung oder bewusst getrennte Spezialansicht.
- [ ] Für jede übernommene ATS-Entry-ID festlegen, ob vorhandene Anzeige wiederverwendet wird oder eine neue Darstellung nötig ist.
- [ ] Rücksprungziele und Auswahlpositionen als expliziten Navigationskontext abbilden; keine numerischen Defaults aus benachbarten Seiten ableiten.

**Konsequenz:** Der erste Adapter-Pilot darf nicht allein aufgrund gleicher Beschriftung gewählt werden. Vorher müssen sichtbare Semantik, Eingabeverhalten, dynamische Auswahl und Rücksprungverhalten für den konkreten Eintrag abgeglichen sein.

## 14.3 Vollständige Command-/Legacy-Zuordnung und Pilotentscheidung

**Prüfstand 2026-12-21:** Modell-IDs und tatsächliche Legacy-Klickpfade erneut verglichen. Dies ist ein statischer Quelltextabgleich, kein Hardwaretest.

### A. Hauptmenü-Befehle

| ATS Entry / Command | Bestehender Mini_OS-Pfad | Bewertung |
|---|---|---|
| `MainVolume / OpenVolume` | Seite 1, Auswahl 1 | Vorhandener Lautstärke-Slider; passend |
| `MainKeypad / OpenKeypad` | Seite 19 | Frequenz-Keypad vorhanden; ATS-Keypad-Semantik noch nicht einzeln verglichen |
| `MainBand / OpenBand` | Seite 8 | BandManager-Auswahl vorhanden; passend |
| `MainModulation / OpenModulation` | Seite 16 | Modulationsauswahl vorhanden; band-/frequenzabhängig |
| `MainBfo / OpenBfo` | Seite 12, Auswahl 1; ergänzend `MenuSSB::kPage` | BFO-Einstellung vorhanden; zwei bestehende Bedienpfade |
| `MainSteps / OpenSteps` | Seite 9 | Schrittweiten-Auswahl vorhanden |
| `MainSeek / StartSeek` | Seite 24 | SeekService vorhanden; eigener Start/Stop-Pfad |
| `MainScan / OpenScanner` | Seite 23 | ScanService vorhanden; eigener Start/Stop-/Ergebnis-Pfad |
| `MainMemory / OpenMemory` | Seite 22 | MemoryService vorhanden; 99 Slots, Recall/Save/Rename |
| `MainSquelch / OpenSquelch` | Seite 25 | Squelch-Auswahl vorhanden; gemeinsam mit weiteren RX-Optionen |
| `MainBandwidth / OpenBandwidth` | Seite 7 | Modulationsabhängige Bandbreite vorhanden |
| `MainFrequencyLine / OpenFrequencyLine` | Kein gleichwertiger Pfad | `PortPending`; nicht mit Frequenz-Keypad gleichsetzen |
| `MainAgcAttenuation / OpenAgcAttenuation` | Seite 11 (AGC/Soft-Mute/AVC) und Seite 25 (ATT) | Verwandte Funktionen vorhanden, aber kein einzelner gleichwertiger Dialog; Entry-ID muss Unterbereich bestimmen |
| `MainAutoVolume / OpenAutoVolume` | Kein nachgewiesener Auto-Volume-Pfad | Nicht mit AVC auf Seite 11 gleichsetzen; Port-/Semantikprüfung offen |
| `MainSoftMute / OpenSoftMute` | Seite 11, Auswahl 6–9 | Soft-Mute-Stufen vorhanden |
| `MainDualRx / OpenDualRx` | Kein aktiver gleichwertiger Pfad | `PortPending`; Platzhalter nicht als Implementierung werten |
| `MainVfoAB / OpenVfoAB` | Kein aktiver gleichwertiger Pfad im aktuellen Sketch-Menü | `PortPending`; VFO-Platzhalter nicht als Implementierung werten |
| `MainVhfSpectrum / OpenVhfSpectrum` | Kein gleichwertiger Pfad | `PortPending`; Scanner/Seek nicht als Spektrum-Ersatz werten |
| `MainAllBandSpectrum / OpenAllBandSpectrum` | Kein gleichwertiger Pfad | `PortPending` |
| `MainUiLayouts / OpenUiLayouts` | Seiten 13 → 14/15 | Vorhandene Layout-Gruppenlogik; Seite 13 hat einen Handler, wird im aktuellen Hauptmenü aber nicht über `targetPages` aufgerufen |
| `MainProgrammes / OpenProgrammes` | Kein gemeinsames Programme-Menü | ATS-Parent-Menü neu zu routen; einzelne Mini_OS-Programme liegen derzeit direkt im Hauptmenü |
| `MainSettings / OpenSettings` | Seite 5 | Vorhandenes Mini_OS-Einstellungsmenü, aber nicht deckungsgleich mit den 22 ATS-Einstellungen |
| `MainBack / Back` | Seite 0, Auswahl 0 → `closeMenuToRadio()` | Eindeutiger, risikoarmer Pilotkandidat |

### B. PROGRAMME, DECODER und RF-MONITOR

| ATS Command | Bestehender Mini_OS-Pfad | Bewertung |
|---|---|---|
| `OpenDecoderMenu` | Seite 26 und dynamische Kategorie-Seiten 30+ | Decoder-Kategorien vorhanden; Struktur nicht identisch mit ATS-Decoder-Untermenü |
| `OpenRfMonitorMenu` | Kein nachgewiesener RF-Monitor-Unterbau | FM-Panorama ist kein belegter Ersatz |
| `OpenCwTrainer` | Kein CW-Trainer-Pfad | PortPending |
| `OpenHfBandMonitor` | Kein gleichwertiger Bandmonitor | EiBi-Download ist kein Ersatz |
| `OpenFmDx` | Kein gleichwertiger FM-DX-Pfad | PortPending |
| `OpenEibiOnAir` | Seite 5, Auswahl 8 lädt EiBi-Datei | Kein Stationsbrowser; nicht gleichsetzen |
| `OpenWeather` | Seite 18 | Wetteransicht vorhanden |
| `OpenMoonCalendar` | Seite 20 | Mondkalender vorhanden |
| `OpenDecoderFrequencies` | Decoder-Kategorien / Preset-Start | Kein separater direkter Entry-Handler nachgewiesen; genaue Zuordnung offen |
| `OpenCwDecoder` | Seite 21 | CW-Decoder vorhanden |
| `OpenRttyDecoder` | Kein RTTY-Decoder nachgewiesen | PortPending |
| `OpenFt8Original` | Seite 28 (Modus/Engine), danach Seite 41 (Decoderansicht) | FT8/FT4-Pfad vorhanden; ATS-Entry muss Modus/Engine-Kontext beachten |
| `OpenFt8Amberwave` | Kein gleichwertiger Amberwave-View nachgewiesen | Nicht mit vorhandenem FT8-Original-View gleichsetzen |
| `OpenNavtexDecoder` | Kein NAVTEX/SITOR-B-Pfad | PortPending |
| `OpenRfWaterfall`, `OpenRfSignalHistory`, `OpenRfBandMonitor` | Kein gleichwertiger RF-Monitor-Handler | PortPending |

### C. UI-Layouts und Einstellungen

| ATS Command / Entry | Bestehender Mini_OS-Pfad | Bewertung |
|---|---|---|
| `OpenUiDesigns` | Seite 13 (Gruppe), Seite 14 (FM), Seite 15 (AM/KW/MW/LW) | Layout-Funktionen vorhanden; Kontext und Rücksprung müssen explizit abgebildet werden |
| `SelectUiLayout` | Seite 14 Auswahl 1–5; Seite 15 Auswahl 1–4 | Vorhandene Auswahl- und Persistenzpfade |
| `SetBrightness` | Seite 2, Auswahl 1 | Vorhandener Slider |
| `OpenDateTime` | Kein manueller Editor nachgewiesen | NTP-Synchronisation ist kein gleichwertiger Datum-/Zeit-Editor |
| `SetUtcOffset` | Seite 5, Auswahl 5 ist nur statischer UTC-Hinweis | Kein konfigurierbarer Offset nachgewiesen |
| `SetSleep`, `SetSleepMode` | Kein Pfad nachgewiesen | PortPending |
| `OpenThemes` | Seite 2, Auswahl 3 → Seite 10 | Vorhanden |
| `SetMenuZoom`, `SetScrollDirection`, `SetRdsText` | Kein Pfad nachgewiesen | PortPending |
| `SetFmStereo`, `SetFmRegion` | Seite 25, Auswahl 16–18 bzw. 13–15 | Vorhandene Auswahl- und Persistenzpfade |
| `Calibrate` | Kein gleichwertiger Pfad nachgewiesen | PortPending |
| `OpenDspPatches` | Seite 3, Auswahl 7 → Seite 27 | Vorhandene DSP-Patch-Profile |
| `LoadEibiSchedule` | Seite 5, Auswahl 8 | EiBi-Download vorhanden; nicht mit EiBi ON AIR gleichsetzen |
| `UpdateFirmware`, `ConfigureUsbPort`, `ConfigureTcpPort`, `ConfigureBluetooth` | Kein passender Handler nachgewiesen | PortPending |
| `OpenWifiSettings` | Seite 5, Auswahl 9 → Seite 4 | WLAN-Modi vorhanden |
| `OpenAbout` | Kein ATS-About-Handler nachgewiesen | PortPending |
| `ToggleDiagnosticLog` | Kein sicher gleichwertiger ATS-Diagnose-Log-Handler | Boot-Log auf Seite 5 Auswahl 10 ist separat zu bewerten |
| `OpenFileManager` | Seite 5, Auswahl 4 → Seite 6 | Dateimanager vorhanden |
| `OpenCpuProfile` | Seite 5, Auswahl 2 → Seite 17 | CPU-Profil vorhanden |
| `OpenSystemInfo` | Seite 5, Auswahl 3 | Aktuell als „später“ beschrifteter Platzhalter |
| `OpenWifiModes` | Seite 5, Auswahl 9 → Seite 4 | WLAN-Modus-Auswahl vorhanden |
| `OpenNtpSettings` | Seite 4 enthält NTP-Synchronisationsoption | Teilpfad vorhanden; NTP-Einzelkonfiguration noch nicht nachgewiesen |
| `OpenRadioReceptionExtras` | Seite 25 | Mehrere RX-Optionen vorhanden; Entry-ID muss den jeweiligen Unterbereich unterscheiden |
| `ToggleBootLog` | Seite 5, Auswahl 10 | Boot-Log-Toggle mit Persistenz vorhanden |

### D. Navigations- und Seitenmapping

| Legacy-Seite | Bedeutung | ATS-Bezug / Einschränkung |
|---:|---|---|
| 0 | Legacy-Hauptmenü | `MenuId::Main`; sichtbare Reihenfolge ist nicht ATS-Reihenfolge |
| 1 | Lautstärke | `MainVolume` |
| 2 | Anzeige / Helligkeit / Theme-Einstieg | Helligkeit und Theme-Pfad |
| 3 | Radio-Untermenü | Sammelmenü für Modulation, Band, Bandbreite, Steps, Empfang, BFO, DSP-Patch |
| 4 | WLAN-Modi | Mini_OS-Erweiterung |
| 5 | Mini_OS-Einstellungen | Nicht positionsgleich mit ATS `Settings` |
| 6 | Dateimanager | Mini_OS-Spezialansicht |
| 7 | Bandbreite | `MainBandwidth` |
| 8 | Bandwahl | `MainBand` |
| 9 | Schrittweite | `MainSteps` |
| 10 | Themes | `OpenThemes` |
| 11 | AGC / Soft-Mute / AVC | mehrere getrennte ATS-Befehle; nicht als ein Command routen |
| 12 | BFO-Menü | `MainBfo` |
| 13 | Layout-Gruppe | Kandidat für `UiLayouts`; im aktuellen Sketch nicht über den Hauptmenü-`targetPages`-Array erreichbar |
| 14 | FM-Layouts | `UiLayoutsFm` |
| 15 | AM/KW/MW/LW-Layouts | `UiLayoutsAmKwMwLw` |
| 16 | Modulation | `MainModulation` |
| 17 | CPU-Profil | Mini_OS-Erweiterung |
| 18 | Wetter | `ProgrammeWeather` |
| 19 | Frequenz-Keypad | Nicht gleich `MainFrequencyLine` |
| 20 | Mondkalender | `ProgrammeMoonCalendar` |
| 21 | CW-Decoder | `DecoderCw` |
| 22 | Memory | `MainMemory` |
| 23 | Scanner | `MainScan` |
| 24 | Seek | `MainSeek` |
| 25 | RX-/Squelch-Optionen | mehrere ATS-Settings-/Main-Commands |
| 26 | Decoder-Kategorien | Einstieg in Mini_OS-Decoderhierarchie |
| 27 | DSP-Patch-Profile | `OpenDspPatches` |
| 28 | FT8/FT4-Modus-/Engine-Auswahl | Teil des FT8-Pfads |
| 30+ | Decoder-Preset-Kategorien | dynamische Spezialhierarchie |
| 41–45 | FT8-Ansichten, Aktionen und Dialoge | Spezialflow; keine einfache Listenseite |

### E. Pilotfreigabe und Grenzen

**Ausgewählter Pilot:** `MenuId::Main + MenuEntryId::MainBack` → `CommandId::Back` → bestehende Aktion `closeMenuToRadio("main menu back")`.

Warum dieser Pilot:
- keine Änderung an Radiozustand, Frequenz, Band, DSP oder Persistenz;
- eindeutige vorhandene Legacy-Aktion;
- ATS-Entry ist explizit als `Back` und `AvailabilityId::Always` markiert;
- demonstriert ID-basiertes Routing ohne Arraypositionsannahme.

**Noch nicht implementiert:** Der Pilot ist eine dokumentierte Auswahl, keine Freigabe zur Runtime-Änderung. Vor Implementierung muss der Adapter den Parent-Menü-Kontext validieren und `MainBack` anhand seiner stabilen ID auflösen. Das Legacy-Menü bleibt parallel bestehen.

### F. Erledigt / offen

- [x] Hauptmenü-Commands gegen tatsächliche Seiten/Handler abgeglichen.
- [x] Programme-/Decoder-/RF-Monitor-Commands abgeglichen.
- [x] Layout- und Settings-Commands abgeglichen.
- [x] Mini_OS-Spezialseiten und dynamische Seiten dokumentiert.
- [x] Nicht gleichwertige Funktionen ausdrücklich als offen markiert.
- [x] Risikoärmsten Pilotkandidaten ausgewählt.
- [x] Adapter-Katalog und Lookup-API implementieren.
- [x] Pilot-Routing für `MainBack` nach Freigabe implementiert; weitere Commands bleiben gesperrt.
- [ ] Nutzer führt Build und Hardwaretest selbst aus.

**Quellen:** `MenuModelIds.h` Blob `aae5e47b26ce6d8091ff14f81ae5083392632439`; `MenuModelDefinitions.h` Blob `372c7059ced6aaad97eddb54ac03951211adf865`; `ats-mini-os.ino` Blob `7b9408c438c73670bf0f1a3288447396326510a6`; `DisplayDriver.cpp` Blob `df6db75597b6a41ae61ca6e2e5d32104ecc298d4`.

**Sicherheitsgrenze:** Nur Dokumentation geändert. Keine Runtime-Datei, ATS-Referenzdatei oder Build-/Workflow-Datei geändert. Keine Actions, Builds, Tests oder Hardwarezugriffe gestartet.

 

## 14.4 Erste Runtime-Integration: zentraler ID-Katalog und MainBack-Pilot

**Branch:** `dev/first-build-preparation`  
**Implementierungsstand:** 2026-12-21

- [x] Neue Datei `firmware/ats-mini-os/src/menus/MenuModelCatalog.h` angelegt.
- [x] Alle 14 deklarativen Menütabellen in einem zentralen `MenuId`-Katalog registriert.
- [x] `findMenuDefinition()` löst einen Menübereich über `MenuId` auf.
- [x] `findMenuEntry()` löst einen Eintrag über Parent-`MenuId` plus stabile `MenuEntryId` auf.
- [x] `isMenuEntryAvailable()` und `isMenuEntryRoutable()` sperren `PortPending` und noch nicht ausgewertete `Conditional`-Einträge.
- [x] `MainBack` im bestehenden Legacy-Klickpfad über `MenuId::Main` + `MenuEntryId::MainBack` aufgelöst und auf `CommandId::Back` / `MenuEntryKind::Back` geprüft.
- [x] Bestehender Handler `closeMenuToRadio()` bleibt die einzige Aktion des Piloten.
- [x] Bei fehlgeschlagener Suche/Validierung wird kein Rücksprung ausgelöst; der aktuelle Menüstatus bleibt unverändert.
- [ ] Weitere Commands erst nach eigener semantischer Prüfung und dokumentierter Zuordnung anbinden.
- [ ] Menüanzeige und Legacy-Seiten schrittweise migrieren; keine positionsbasierte Übersetzung einführen.
- [ ] Nutzer-Build und Hardwaretest stehen aus.

**Wichtige Grenze:** Der Pilot beweist nur die ID-Auflösung und sichere Weitergabe des Back-Commands. Er ist kein Nachweis für die Runtime-Integration der übrigen ATS-Menüeinträge. Legacy-Renderer, Legacy-Menüstruktur und alle anderen Command-Zweige bleiben unverändert.

**Geänderte Runtime-Dateien:** `MenuModelCatalog.h` (neu), `ats-mini-os.ino` (Include und MainBack-Pilot).  
**Build-/Testregel:** Keine GitHub Actions, Builds, Tests, Flash- oder Hardwareaktionen gestartet. Nutzer führt den Build selbst aus.
