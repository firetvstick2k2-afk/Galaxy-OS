# FT8 UI-Integration – ATS Mini Dev nach Mini_OS

**Arbeitsbranch:** `dev/first-build-preparation`  
**UI-Referenz:** `firetvstick2k2-afk/ats-mini-dev` – `development`  
**Mini_OS-Stand bei Analyse:** `c0fe6c35ee58d8fed821ed565540d11ccae682b1`  
**ATS-Referenzstand:** `f018c5181657a5199d897a88bc505a9ba48509d3`

## Korrektur zum bisherigen Dateistatus

Die zehn UI-Dateien fehlen nicht im Repository insgesamt: Sie liegen bereits als unveränderte Referenzkopien unter `firmware/ats-mini-os/reference/ats-mini-dev/ftx/`. Sie fehlen aber noch im aktiven `src/digital/ftx/`-Ziel und sind dort nicht in den Firmware-Build eingebunden. Die Formulierung „fehlen“ in der bisherigen Inventur bedeutet daher **nicht aktiv integriert**, nicht „nirgendwo vorhanden“.

## ATS UI-Bestand

| ATS-Datei | Aufgabe | Mini_OS-Integration |
|---|---|---|
| `FtxUi.cpp/.h` | Haupt-FT8/FT4-UI, Meldungen, Flaggen, Distanz, Aktionen, Frequenz-Presets, Logging, Offline-Sync | Auf DisplayDriver-/Input-/Settings-API adaptieren |
| `AmberwaveFtxUi.cpp/.h` | Zweite vollständige Oberfläche, QTH-Locator, Aktionen, Presets, View-Wechsel | Als eigenständige UI-Variante integrieren |
| `AmberwaveFtxLayout.cpp/.h` | Split-, Waterfall-, Log- und Map-Ansichten | Canvas-Adapter statt globalem `spr` |
| `AmberwaveFtxPresentation.h` | UI-Snapshot aus dem Decoder-Service | Kann weitgehend übernommen werden; Stackbedarf der Snapshot-Kopie prüfen |
| `AmberwaveFtxFlags.cpp/.h` | DXCC-Flaggen und Callsign-Länderzuordnung | Zeichenfunktionen auf Canvas-Parameter umstellen |
| `Ft8MapBits.h` | Bitmapdaten der Weltkarte | Byte-identische Daten übernehmen |
| `DecoderMenuUi.h` | Gemeinsames kompaktes Menü | ATS-Geometrie/Farben erhalten, Canvas-Parameter einführen |

## Bereits vorhandene Mini_OS-Anknüpfungspunkte

- `src/display/DisplayDriver.h/.cpp`: LovyanGFX-Canvas, Sprite/Device-Rendering, vorhandene FT8-Auswahlseite und Statusansicht.
- `src/input/EncoderInput.h/.cpp`: Encoder-Events mit Drehung, Kurz- und Langdruck.
- `src/radio/RadioSnapshot.h`: Frequenz und Modulation als UI-Datenquelle.
- `src/settings/SettingsStore.h/.cpp`: persistente Einstellungen; keine neue globale Preferences-Instanz für FTX einführen.
- `src/radio/DecoderFrequencyList.h`: Presets bereits im Mini_OS vorhanden.
- `src/audio/AudioCaptureService.h/.cpp`: gemeinsamer Audioeingang.
- `src/digital/ftx/FtxDecoderService.h/.cpp`: Service unterstützt Original- und Experimental-Engine.

## Harte Integrationsunterschiede

Die ATS-UI ist nicht nur ein Renderer. Sie greift direkt auf ATS-globale Objekte und APIs zu, u. a. `spr`, `currentFrequency`, `radio`, `rx`, `prefs`, `bands`, `currentBFO`, `currentMode`, `volume`, `wifiModeIdx`, `netStop/netInit`, `AUDIO_MUTE`, `PIN_AMP_EN`, `STORAGE_PARTITION`, `FONT_SMALL`, `FONT_DEFAULT`, `Menu.h`, `Common.h`, `Storage.h`, `Utils.h` und `MultiSpectrumCapture.h`.

Diese globalen Abhängigkeiten dürfen nicht durch gleichnamige Dummy-Globals nachgebaut werden. Die Mini_OS-Integration erhält stattdessen einen expliziten Kontext mit:
- Referenz auf `FtxDecoderService` und `AudioCaptureService`,
- aktuellem `RadioSnapshot`,
- LovyanGFX-Canvas-Referenz,
- Encoder-Ereignissen,
- SettingsStore und Audio-/Lautstärke-Steuerung,
- Netzwerk-Suspend/Restore-Callbacks,
- Audio-Mute-/Amp-Steuerung nur über die bereits vorhandenen Mini_OS-Treiber.

## Vorhandene Menü-/Display-Architektur

Mini_OS verwendet Menüseite 28 aktuell für die Auswahl Original FT8, Experimental FT8 und FT4. Die laufende Decoderanzeige wird ebenfalls über Seite 28 gerendert. Seite 29 ist bereits einer Radio-Utility-Ansicht zugeordnet; sie darf nicht ungeprüft wiederverwendet werden. Die Kategorien belegen Seiten 30 bis 40.

Vor der Runtime-UI-Integration ist eine eigene, freie Seiten-/Zustands-ID zu wählen und in Renderer, Encoder-Event-Handler, Tick-/Loop-Pfad und Exit/Restore konsistent einzutragen. Beide ATS-UI-Varianten müssen als auswählbare Ansichten erreichbar sein, ohne die Engine-Auswahl oder den Decoder-Service doppelt zu starten.

## Geplante Umsetzung in kleinen, prüfbaren Paketen

1. **UI-Grundlage:** ATS DecoderMenuUi als Canvas-Template adaptieren; Farben, Maße, Zeilenfenster, Auswahlrahmen und Footer exakt erhalten.
2. **Amberwave-Layout:** Presentation-Snapshot, Waterfall, Log und Map auf Canvas-Referenz umstellen; Bitmapdaten byte-identisch übernehmen. Große lokale Snapshot-Objekte nicht unbesehen auf dem UI-Task-Stack anlegen.
3. **Amberwave-Aktionen:** QTH-Locator, Preset-Vorschau, Lautstärke und Exit auf Mini_OS-Services abbilden.
4. **Haupt-FTX-UI:** Nachrichtenzeilen, DXCC-Flaggen, Locator-/Distanzberechnung, Progressmeter, Preset-Menü, Logging und Offline-Sync portieren.
5. **Navigation:** UI-Auswahl, Encoder-Events, regelmäßiges Tick/Refresh, Netzwerk- und Audiozustand sicher integrieren.
6. **Altbestand:** alte Mini_OS-FTX-Renderer/-Steuerpfade erst löschen, wenn beide ATS-Ansichten integriert und die Abhängigkeiten geprüft sind.

## Memory-Balance während des UI-Ports

- UI-Snapshots und Decoder-Ergebnisarrays nicht unnötig mehrfach auf dem Stack kopieren.
- Waterfall- und Map-Bitmaps nicht in temporäre Heapkopien umwandeln.
- Keine zweite Decoder-Service-Instanz je UI starten; die UI-Variante ist Präsentation, keine Engine.
- Preset-Vorschau muss beim Verlassen Frequenz/Band/BFO/Lautstärke/Audiozustand sicher restaurieren.
- Offline-Sync und Logging müssen über den vorhandenen MemoryManager und die Mini_OS-Storage-API laufen.
- Jede Heap-/Stack-Abweichung wird dokumentiert; reale HWM-Werte bleiben bis zum Nutzer-Hardwaretest offen.

## Status

- [x] ATS-UI-Dateien als Referenzbestand im Mini_OS-Repository vorhanden.
- [x] Aktive Mini_OS-Display-, Input-, Settings-, Radio- und FTX-Service-Anknüpfungspunkte lokalisiert.
- [x] Fehlende ATS-Globale/Subsysteme und Integrationsgrenzen identifiziert.
- [x] Canvas-basierte DecoderMenuUi-Adaptierung unter `src/digital/ftx/DecoderMenuUi.h`; ATS-Geometrie, 3-Zeilen-Fenster, Farben und Fontzuordnung erhalten, globales `spr` entfernt.
- [x] Amberwave-Layout mit Split-, Waterfall-, Log- und Map-Ansicht als Canvas-Port im aktiven Mini_OS-Tree vorhanden und über Menüseite 41 aufrufbar; Runtime-Hardwaretest offen.
- [ ] Amberwave-Aktionen und QTH-Persistenz integrieren.
- [ ] ATS-Haupt-FTX-UI vollständig integrieren.
- [ ] UI-Auswahl und Runtime-Navigation integrieren.
- [x] Statischer Referenzvergleich: Waterfall-Zeichenfunktion und Flaggen-Zeichenlogik exakt (nach Canvas-Parameter-Normalisierung); Map-Bitmap byte-identisch.
- [ ] Referenzvergleich und Nutzer-Hardwaretest auf Hardware.

**Arbeitsgrenzen:** Nur Branch `dev/first-build-preparation`; keine Partition-/DualBoot-/FlashSize-Änderung; kein Build, keine GitHub Actions und kein Flash durch den Assistenten.


### Erster UI-Code-Schritt (2026-12-21)

- [x] `DecoderMenuUi.h` als aktive Mini_OS-Datei angelegt.
- [x] ATS-Referenz-SHA: `f5879ba3410d2d8492d8d8584cab1be8d25c58e0`.
- [x] Mini_OS-SHA: `0589b57e96f24a99e9c99c4b6cdb49cf73174474`.
- [x] Zeichnen erfolgt über `Canvas&`; kein globales `spr`-Objekt mehr erforderlich.
- [x] ATS-Menügeometrie (x=20, y=8, 280×154), Farben, Scrollfenster und Schriftrollen übernommen.
- [ ] Renderer im aktiven FTX-Aktionsoverlay verwenden; danach Amberwave-Layout adaptieren.
- [ ] Kein Build ausgeführt; Kompatibilität bleibt bis zum Nutzer-Build unbestätigt.


## Amberwave-Layout – Performance-Invariante und Portstatus (2026-12-21)

**Verbindliche Nutzervorgabe:** Der Amberwave-Wasserfall läuft auf ATS Mini Dev bereits außergewöhnlich flüssig und schnell. Diese Laufzeitqualität ist ein Abnahmekriterium und darf durch den Port nicht verschlechtert werden.

### Unveränderliche Echtzeitpfade

- [x] ATS-Wasserfall-Zeichenfunktion byte-/logikgleich übernommen; nur der Zeichenempfänger wurde von globalem `spr` auf den expliziten Canvas-Parameter umgestellt.
- [x] Pixel-Schleifen, Zeilen-/Bin-Abbildung, Farbkurve, Pixel-Reihenfolge und Highlight-Pixel unverändert.
- [x] ATS-Map-Bitmap `Ft8MapBits.h` byte-identisch übernommen (identischer Blob-SHA).
- [x] Flaggen-Zeichenlogik und Geometrie unverändert; nur der Canvas-Empfänger wurde angepasst.
- [x] ATS-Fontrollen korrekt abgebildet: `FONT_DEFAULT = Font0`, `FONT_SMALL = Font2`.
- [x] Originaler Footer-Text und ATS-Ansichtsgeometrie beibehalten.
- [ ] Waterfall-Refresh-/Tick-Frequenz und Sprite-Push-Pfad bei Runtime-Integration exakt übernehmen.
- [ ] Auf identischer Hardware Framerate/Refresh-Intervall und subjektive Flüssigkeit gegen ATS Mini Dev vergleichen.

### Harte Performance-Regeln

1. Keine Änderung an FFT-Auflösung, Waterfall-Datenformat, Farbkurve, Pixel-Schleifen, Bildgröße oder Update-Frequenz.
2. Keine zusätzliche Skalierung, Filterung, Glättung oder Zwischenbildberechnung.
3. Keine Heap-Allokation, Speicherreservierung, Snapshot-Kopie oder Diagnoseausgabe innerhalb der Waterfall-Pixel-Schleife oder pro Pixel.
4. Lang lebende Snapshot-/Datenpuffer außerhalb des Render-Loops halten; keine großen lokalen Snapshot-Objekte auf dem UI-Task-Stack.
5. Speicherverwaltung darf die Darstellung nicht ausbremsen. Falls eine Änderung messbar Frames kostet, wird sie verworfen.
6. Erst ATS-Verhalten 1:1 wiederherstellen, dann auf dem Gerät messen. Nicht auf Verdacht „optimieren“.

### Aktiver Codebestand

- `AmberwaveFtxLayout.cpp/.h`: Canvas-Port liegt im aktiven Mini_OS-Verzeichnis.
- `AmberwaveFtxFlags.cpp/.h`: Callsign-Länderzuordnung und Flaggenzeichnung liegen aktiv vor.
- `AmberwaveFtxPresentation.h`: Service-Snapshot-Adapter liegt aktiv vor; die temporäre Decoder-Ergebnisliste ist statisch statt lokal auf dem Stack.
- `Ft8MapBits.h`: unveränderte ATS-Bitmapdaten.
- Noch offen: UI-Controller, Runtime-Refresh, Ansichtswechsel, Aktionen und Einbindung in DisplayDriver.

**Vergleichsergebnis (statischer Quellvergleich):** Wasserfall-Zeichenalgorithmus nach Normalisierung des Canvas-Parameters exakt gleich; Flaggen-Zeichenlogik exakt gleich; Karten-Bitmap byte-identisch. Das bestätigt keine Laufzeit-Framerate – diese bleibt bis zum Hardwarevergleich offen.


### DisplayDriver-Verknüpfung (2026-12-21)

- [x] Amberwave-Layout in `DisplayDriver.cpp` eingebunden.
- [x] Menüseite 41 zeichnet das bestehende Original-FTX-Panel oder eine der vier Amberwave-Ansichten.
- [x] Snapshot liegt als langlebiges globales Objekt im `EXT_RAM_BSS_ATTR`-Bereich, sofern die Plattform das Attribut bereitstellt; kein großes lokales Snapshot-Objekt auf dem Render-Stack.
- [x] `FtxDecodedMessage`-Zwischenpuffer in `AmberwaveFtxPresentation` ist statisch statt lokal auf dem Stack.
- [x] Canvas-Templates für Auswahl-/Aktivseite korrigiert.
- [ ] ATS-Amberwave-Actions-Overlay (QTH, Presets, Lautstärke, Aktionen) auf Mini_OS-Services portieren.
- [ ] ATS-Refresh-/Tick-Verhalten gegen Mini_OS-Redraw-Intervall abgleichen; keine langsamere Waterfall-Aktualisierung zulassen.


## ATS-Amberwave-Aktionslogik – Mapping (2026-12-21)

Die ATS-Referenz `reference/ats-mini-dev/ftx/AmberwaveFtxUi.cpp` wurde vollständig geprüft (391 Zeilen, SHA `582f174e69da6b84aa8f114cb56020f90dda18c1`). Die Bedienlogik umfasst:

- [ ] Start-/Stop-Sequenz: Wi-Fi/AP sicher pausieren, UTC prüfen, FTX-Service mit Experimental-Engine starten, Speaker-/Amp-Zustand sichern und später wiederherstellen.
- [ ] QTH-Locator: sechsstellige Maidenhead-Validierung, Zeicheneditor und persistente Speicherung.
- [ ] FT8-/FT4-Presets: Decoder-spezifische Liste, 11-m-Erweiterungen CH24/CH25 für FT8, Vorschau nach 2 s und Rückkehr zum ursprünglichen VFO/BFO bei Abbruch.
- [ ] Lautstärke: 0–63 mit Receiver-API und verzögerter Persistenz.
- [ ] Ansichtswechsel und Actions-Overlay ohne Eingriff in den Waterfall-Renderpfad.
- [ ] Snapshot-Erfassung im ATS-Takt von 180 ms als separater UI-Tick; auf Mini_OS-Takt und Draw-Invalidierung abbilden.

### Mini_OS-Bestand / Integrationslücken

- [x] Mini_OS besitzt bereits `FtxUiState` und Display-Renderseiten für Actions (42), Presets (43), Volume (44) und QTH (45).
- [x] `DecoderFrequencyList.h` enthält FT8- und FT4-Grundfrequenzen.
- [ ] Diese vier Renderseiten sind noch nicht durch einen vollständigen `FtxUiState`-Controller mit Encoder-Ereignissen verdrahtet; die aktuelle Hauptschleife enthält dafür keine aktiven `FtxUiState`-Referenzen.
- [ ] ATS-Preview-/Restore-Logik ist nicht gleichbedeutend mit der vorhandenen Mini_OS-Preset-Vorschau. VFO/BFO- und Bandzustand müssen über `RadioCore`-APIs gesichert/wiederhergestellt werden, nicht durch ATS-Globals.
- [ ] Mini_OS-Netzwerkpause, UTC-Quelle und Audio-Mute-/Amp-Pins müssen anhand vorhandener Services/Boarddefinitionen gemappt werden; keine ATS-Pinnummern ungeprüft übernehmen.
- [ ] QTH-Speicherung in `SettingsStore` integrieren, nicht ATS-`prefs`/Partitionsnamen übernehmen.

**Nächster Code-Schritt:** Ein eigener Mini_OS-`FtxUiController` mit klarer Zustandsmaschine für Action-/Preset-/QTH-/Volume-Navigation. Danach die bestehenden Displayseiten 42–45 an diesen Controller binden. Keine zusätzlichen Snapshot-Kopien im Waterfall-Pfad.


## Update – Actions-Menü und QTH-Steuerung verdrahtet (21.12.2026)

Aktueller Referenzstand: Branch `dev/first-build-preparation`, Commit `1bd93ae064c0df12f23f380fb856cad78cbe8acf`.

- [x] Actions-Seite 42 in `ats-mini-os.ino` mit Encoder-Rotation und Auswahlaktionen verbunden.
- [x] Preset-Seite 43 mit FT8-/FT4-Auswahl verdrahtet.
- [x] Volume-Seite 44 mit Radio-Lautstärke 0–63 verbunden.
- [x] QTH-Seite 45 mit sechsstelliger Maidenhead-Eingabe und SettingsStore-Persistenz verbunden.
- [x] Offline-Sync-Schalter und Persistenz über SettingsStore integriert.
- [x] Logging Start/Stop und periodisches `FtxLogService::update()` angebunden.
- [x] Ergebnis-Clear, Auto-Scroll, Log/View-Wechsel und Decoder-Verlassen angebunden.
- [ ] Preset-Preview einschließlich VFO/BFO-Restore gegen ATS-Verhalten abgleichen.
- [ ] Start-/Stop-Sequenz, UTC-/Wi-Fi- und Audio-/Speaker-Restore prüfen.
- [ ] Encoder-/Tastenpfade am Gerät testen.

**Korrektur älterer Zwischenstände:** Actions-Menü und QTH sind nicht mehr unverdrahtet. Die aktuelle Steuerlogik liegt im Sketch-Loop; ein eigenständiger `FtxUiController` ist nicht als separater Baustein nachgewiesen.

### Waterfall-Performance – weiterhin unverändert

- [x] Statischer Quellvergleich der Pixelroutine gegen ATS nach Canvas-Normalisierung.
- [ ] Hardware-Framezeit und subjektive Flüssigkeit vergleichen.
- [ ] Keine Heap-Allokation, Diagnose, zusätzliche Kopie oder Rechenarbeit im Pixel-Loop.
- [ ] Keine Reduzierung von FFT-/Waterfall-Auflösung, Pixelzahl, Datenformat, Refresh-Frequenz oder Farbkurve.


## Nutzer-Rückmeldung und letzte optische Korrekturen – 22.12.2026

Der Nutzer hat den laufenden FT8-Original-Decoder und den FT8-FFT-/Amberwave-Decoder am Gerät bereits praktisch erprobt und berichtet, dass beide sehr gut laufen. Die früheren offenen Statuspunkte zur vollständigen Portierung dürfen deshalb nicht pauschal als noch ausstehende Grundportierung interpretiert werden. Der aktuelle Restumfang ist laut dieser Rückmeldung auf gezielte UI-Korrekturen begrenzt; die betroffenen Quellstellen müssen vor Änderungen noch konkret lokalisiert und statisch geprüft werden.

### FT8 ORIGINAL

- [ ] Callsign-/DXCC-Flaggen werden in der aktuellen Anzeige nicht mehr dargestellt; Ursache und Darstellung korrigieren.
- [ ] Signalwert (z. B. `-6.0`) auf exakt dieselbe Schriftgröße wie die dekodierte CQ-Nachricht bringen.
- [ ] KM-/Distanzwert auf exakt dieselbe Schriftgröße wie die dekodierte CQ-Nachricht bringen.

### FT8-FFT / Amberwave

- [ ] Länderkennung/-beschriftung ist falsch positioniert. Laut Nutzerfoto erscheint ein einzelnes `D` links unterhalb der Frequenzanzeige statt an der vorgesehenen Stelle in der Kopf-/Spaltenzeile. Layout-Zuordnung und Koordinaten gezielt prüfen.
- [x] Nutzer bestätigt, dass der übrige Decoder und insbesondere der Waterfall sehr gut laufen. Keine Änderungen am Waterfall-Pixelpfad, an FFT-Auflösung, Farbkurve oder Refresh-Verhalten im Rahmen dieser optischen Korrektur.

### Verifikationsgrenze

Die obigen Beobachtungen stammen aus der Rückmeldung des Nutzers zum Gerätelauf. Die genannten optischen Korrekturen sind noch nicht umgesetzt oder erneut geprüft. Vor Codeänderungen aktuelle Quelltexte und Blob-SHAs abrufen. Keine Builds, Actions oder Flash-Vorgänge durch den Assistenten starten.


### FT8 ORIGINAL – Flaggen, SNR und DX-Schriftgröße (22.12.2026)

Die aktive Mini_OS-Originalansicht wurde gezielt an die ATS-Referenz angepasst:

- Callsign-Länderzuordnung nutzt die bestehende `amberwaveCountryForCall()`-Funktion.
- Locator-Distanz unterstützt Maidenhead 4-/6-Zeichen-Locator; ohne Locator wird bei erkanntem Land die ATS-Länderzentrum-Schätzung mit `~` dargestellt.
- Flaggen werden pro Nachrichtenzeile über `amberwaveDrawFlag()` gezeichnet. Bei unbekannter Zuordnung erscheint damit die bereits in Amberwave bewährte Piratenflagge.
- SNR (z. B. `-6.0`) wird direkt hinter der dekodierten Nachricht mit derselben Schriftgröße dargestellt.
- KM-/Distanzwert verwendet dieselbe `FreeSansBold9pt7b`-Schriftgröße wie CQ-Nachricht und SNR.
- Amberwave-Renderer, Piratenflaggenlogik und Waterfall-Pixelpfad wurden nicht verändert.

**Offen:** Nutzer-Build und gemeinsame Live-Prüfung am Gerät nach Abschluss von Memory Management und Menü-Audit. Kein Build/Action/Flash/Hardwaretest durch den Assistenten gestartet.
