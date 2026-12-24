# ATS Mini Dev ↔ Mini_OS – Menü-Migrationsmatrix

**Zielbranch:** `dev/first-build-preparation`  
**ATS-Referenz:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development` (read-only)  
**ATS-Referenz-HEAD:** `f018c5181657a5199d897a88bc505a9ba48509d3`  
**Mini_OS-HEAD bei Auditbeginn:** `fcc93608a98b3c3c96ae89198489abe3efa59c8e`  
**Auditdatum:** 2026-12-21

> Diese Matrix ist die lebende Arbeitsgrundlage. Ein Status „vorhanden“ bedeutet nur, dass ein entsprechender Mini_OS-Bestandteil im Quellcode gefunden wurde – nicht, dass er bereits ATS-paritätisch ist oder auf Hardware getestet wurde.

## 1. Referenzdateien und geprüfte Quellstände

| Projekt | Datei | Blob-SHA | Rolle |
|---|---|---|---|
| ATS | `ats-mini/Menu.h` | `2f96e589f4d90e98795c3f3f4bd938650ef6e00b` | Command-IDs, Seitenmodi, UI- und Menü-API |
| ATS | `ats-mini/Menu_german.cpp.src` | `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb` | Menütexte, Reihenfolgen, Zustände, Navigation und Draw-Funktionen |
| ATS | `ats-mini/Display.h` | `c26f839c645fd073aa461d563d0be41899754e3a` | Display-/Canvas-Grundlage |
| ATS | `ats-mini/XXLMenuIcons.h` | `05faec25d8e249e1530c50eac2ba49e9310340b7` | Icon-Bitmapdaten und Zuordnung |
| ATS | `ats-mini/ats-mini.ino` | `7e6080223c60184c54b2e540e22a1ad5b9d3bd80` | Encoder- und Hauptloop-Anbindung |
| Mini_OS | `firmware/ats-mini-os/ats-mini-os.ino` | `09cd742f8b0793b518810ac32caf7943b8c424fb` | Menüstatus, Bedienereignisse und Aktionen |
| Mini_OS | `firmware/ats-mini-os/src/display/DisplayDriver.cpp` | `df6db75597b6a41ae61ca6e2e5d32104ecc298d4` | Menü-Rendering und Displayausgabe |
| Mini_OS | `firmware/ats-mini-os/src/display/DisplayDriver.h` | `e7e6bd7852b2a2cf207ea06d0138b4cbbd8aa926` | Render-Schnittstelle und Displayzustand |
| Mini_OS | `firmware/ats-mini-os/src/input/EncoderInput.cpp` | `432d2de58adcda1528d4bec1dd45eba18b50f322` | Encoder-Events |
| Mini_OS | `firmware/ats-mini-os/src/input/EncoderInput.h` | `973cc010968a9d03143c31d46e99507336a80475` | Encoder-Eventtypen |
| Mini_OS | `firmware/ats-mini-os/src/menus/MenuSSB.cpp` | `18b99378942eb45729357f0894eb76cd1df2eca2` | Bestehendes separates SSB-Menü |

## 2. Zentrale Erkenntnis: ATS hat mehrere Menü-/Ansichtstypen

ATS verwendet nicht ein einziges Vollbildmenü für alles:

1. **Vollbild-Listenmenüs:** Hauptmenü, Einstellungen, Spektrum-Untermenü, Decoder-Untermenü, Programme-Untermenü und RF-Monitor-Untermenü. Diese werden über `drawFullScreenMenu(uint16_t cmd)` dargestellt. Es werden drei Listeneinträge gleichzeitig angezeigt, mit Scrollfenster, Positionszähler und hervorgehobener Auswahl.
2. **Radio-/Einstellungs-Popups bzw. Seitenleistenansichten:** normale Radiofunktionen wie Band, Modulation, Step, Seek, Scan, Bandbreite, Lautstärke und BFO werden über eigene Draw-Funktionen und die kompakte Seitenleisten-/Popupdarstellung ausgegeben. Die kompakte Darstellung zeigt fünf Zeilen um die Auswahl und vergrößert den aktiven Eintrag.
3. **Spezialisierte Programmoberflächen:** Decoder, RF-Monitor, Wetter, Mondkalender, EiBi usw. haben eigene Ansichten und Bedienlogik. Sie sind keine gewöhnlichen Menülisteinträge im Renderer.

Mini_OS verwendet aktuell für die meisten Menülisten denselben Full-Screen-Renderer in `drawMenu(...)`; Wetter und Mondkalender besitzen Sonderseiten. Die ATS-Unterscheidung zwischen Vollbildliste, Popup/Sidebar und eigenständiger Programmoberfläche muss deshalb ausdrücklich nachgebildet werden. **Nicht alle ATS-Seiten dürfen in ein einheitliches Vollbildmenü gepresst werden.**

## 3. ATS-Hauptmenü – Originalreihenfolge

Quelle: `Menu_german.cpp.src`, Array `menu[]`, Zeilenbereich um 300.

| ATS-Pos. | ATS-Bezeichnung | Mini_OS-Bestand / erster Abgleich | Status |
|---:|---|---|---|
| 1 | LAUTSTÄRKE | Vorhanden, eigene Audio-Unterseite | abweichend |
| 2 | KEYPAD | Vorhanden, FrequencyKeypad | vorhanden, Einbindung abweichend |
| 3 | BAND | Vorhanden, BandManager-Auswahl | abweichend |
| 4 | MODULATION | Vorhanden, Radio-Untermenü | abweichend |
| 5 | BFO | Vorhanden, SSB/BFO-Unterseite | abweichend |
| 6 | STEPS | Vorhanden, Schrittweiten-Untermenü | abweichend |
| 7 | SUCHE | Vorhanden, SeekService | abweichend |
| 8 | SCANNEN | Vorhanden, ScanService | abweichend |
| 9 | SPEICHER | Vorhanden, MemoryService | abweichend |
| 10 | RAUSCHSPERRE | Vorhandene Receiver-/Squelch-Funktionen, Menüposition prüfen | abweichend |
| 11 | BANDBREITE | Vorhanden, Bandbreiten-Untermenü | abweichend |
| 12 | FREQUENZ-LINE | Frequenz-Keypad/Radiofunktionen vorhanden; exakte ATS-Aktion prüfen | offen |
| 13 | AGC/DÄMPFUNG | Vorhanden, Empfangseinstellungen | abweichend |
| 14 | AUTO-LAUTSTÄRKE | Vorhanden, AVC/Auto-Lautstärke in Empfangseinstellungen | abweichend |
| 15 | SOFT-MUTE | Vorhanden, Empfangseinstellungen | abweichend |
| 16 | DUAL RX | Im Mini_OS-Hauptmenü nur als `DUAL RX*` markiert; vollständige Funktion/Portstatus prüfen | offen |
| 17 | VFO A/B | Im Mini_OS-Hauptmenü nur als `VFO A/B*` markiert; vollständige Funktion/Portstatus prüfen | offen |
| 18 | VHF SPEKTRUM | ATS-Spektrumscanner | offen |
| 19 | ALL BAND SPEKTRUM | ATS-All-Band-Spektrum | offen |
| 20 | UI LAYOUTS | Mini_OS hat Display-/FM-/AM-Layoutgruppen in Einstellungen | abweichend |
| 21 | PROGRAMME | Vorhanden als Decoder-/CW-/Wetter-/Mondfunktionen, aber nicht als ATS-Programme-Untermenü | abweichend |
| 22 | EINSTELLUNGEN | Vorhanden, aber andere Struktur und Inhalte | abweichend |
| 23 | ZURÜCK | Vorhanden | vorhanden, Verhalten abzugleichen |

### Mini_OS-Hauptmenü – aktueller Quellstand

`DisplayDriver.cpp`, `mainItems[]`, Seite 0:

1. Zurück
2. Decoder-Frequenzen
3. FT8 / FT4 Decoder
4. CW DECODER
5. Modulation
6. Bänder
7. Lautstärke
8. Keypad
9. DUAL RX*
10. VFO A/B*
11. Frequenz*
12. BFO
13. STEP
14. Suche
15. Scannen
16. Speicher
17. Rauschsperre
18. Bandbreite
19. AGC/Dämpfung
20. Auto-Lautstärke
21. Soft-Mute
22. Einstellungen
23. Wetterbericht
24. Mondkalender

**Abweichung:** Decoder-Frequenzen, FT8/FT4 und CW stehen derzeit direkt im Mini_OS-Hauptmenü. ATS führt die Decoder über Programme → Decoder. UI Layouts, Spektrum und das Programme-Menü fehlen als entsprechende Hauptmenüeinträge in der aktuellen Mini_OS-Liste. Wetter und Mondkalender sind dagegen Mini_OS-Haupteinträge, während ATS sie unter Programme anbietet.

## 4. ATS-Untermenüs

### 4.1 Programme

ATS-Reihenfolge aus `programmesMenu[]`:

1. DECODER
2. RF-MONITOR
3. CW TRAINER
4. HF BANDMONITOR
5. FM-DX
6. EiBi ON AIR
7. WETTERBERICHT
8. MONDKALENDER
9. ZURÜCK

Mini_OS besitzt bereits Teile davon (FT8/FT4, CW, Wetter, Mondkalender, EiBi-Service und verschiedene Radio-/Panoramaansichten). Die Zuordnung zu einem gemeinsamen Programme-Menü fehlt bzw. ist abweichend. CW Trainer, HF Bandmonitor, FM-DX und RF-Monitor müssen jeweils mit konkreten Mini_OS-Funktionen abgeglichen werden; nicht aus ähnlich klingenden Namen auf Gleichheit schließen.

### 4.2 Decoder

ATS-Reihenfolge aus `decoderMenu[]`:

1. ZURÜCK
2. DECODER-FREQUENZEN
3. CW-DECODER
4. RTTY-DECODER
5. FT8 ORIGINAL
6. FT8 WATERFALL (Amberwave)
7. NAVTEX

Mini_OS: FT8/FT4 ist laut Nutzer bereits fertig; CW und RTTY besitzen Quellmodule; weitere Decoder-/Kategorie-Seiten sind teilweise vorhanden. Decoder sollen erst nach dem Menüfundament weiter portiert werden. FT8/FT4 nicht erneut portieren.

### 4.3 Decoder-Frequenzkategorien

ATS-Reihenfolge aus `decoderCategoryLabels[]`:

1. CW
2. FT8
3. FT4
4. RTTY
5. DWD / Pinneberg
6. NCDXF-Baken
7. Zeitzeichen
8. Kurzwellen-Rundfunk
9. SSB-QSO
10. Signal / Datenfunk
11. CB-Funk
12. NAVTEX

Mini_OS `decoderCategoryItems[]` enthält aktuell Zurück plus CW, FT8, FT4, RTTY, DWD / Pinneberg, NCDXF Beacons, Zeitzeichen, Kurzwellen-Rundfunk, SSB QSO, Signal-/Datenfunk und CB-Funk. **NAVTEX fehlt in dieser sichtbaren Mini_OS-Kategorienliste.** Reihenfolge, Label-Schreibweise und Rücksprungverhalten müssen vollständig angeglichen werden.

### 4.4 RF-Monitor

ATS-Reihenfolge aus `rfMonitorMenu[]`:

1. RF-WATERFALL
2. SIGNALHISTORIE
3. BANDMONITOR
4. ZURÜCK

Mini_OS besitzt FM-Panorama-/Live-Panorama- und FFT-Komponenten. Diese sind nicht automatisch gleichbedeutend mit den drei ATS-RF-Monitor-Funktionen. Funktion und Darstellung einzeln prüfen.

### 4.5 Spektrum

ATS `spectrumMenu[]`:

1. VHF SPEKTRUM
2. Gesamtes Bandspektrum

Mini_OS hat Scan-/Seek-/Panorama-Funktionen. Ob und in welchem Umfang sie ATS VHF Spectrum Scanner bzw. All Band Spectrum entsprechen, ist noch offen.

### 4.6 Einstellungen

ATS-Reihenfolge aus `settings[]`:

1. HELLIGKEIT
2. DATUM-ZEIT
3. UTC OFFSET
4. SCHLAF
5. SCHLAFMODUS
6. THEMEN
7. UI DESIGNS
8. ZOOM-MENUE
9. SCROLLRICHTUNG
10. RDS-RADIO TEXT
11. UKW STEREO
12. UKW REGION
13. KALIBRIEREN
14. DSP Patches
15. LADE EiBi
16. Update Firnware
17. USB PORT
18. TCP PORT
19. BLUETOOTH
20. WLAN-VERBINDUNG
21. ÜBER
22. DIAGNOSE-LOG

Mini_OS besitzt eine eigene Einstellungsstruktur mit Anzeige, Layoutgruppen, Farbschema, WLAN, CPU-Profil, Dateimanager, EiBi-Download, Boot-Log und Radioempfangseinstellungen. Ein vollständiger Eintrag-für-Eintrag-Abgleich und eine bewusste Entscheidung für Mini_OS-spezifische Zusatzfunktionen sind noch erforderlich. ATS-Funktionen wie USB/TCP/BLE, Schlaf, RDS, Firmwareupdate, Diagnose-Log und Datum/Uhrzeit nicht ohne Prüfung als vorhanden markieren.

### 4.7 UI-Layouts

ATS `uiLayoutDesc[]` in der aktuellen Referenzreihenfolge:

1. Original
2. S-Meter
3. NewUI
4. Waterfall
5. Clean
6. TEF6686
7. TinyRadio
8. HJB
9. DAB
10. Neon Bars
11. phys1cs

Mini_OS besitzt mehrere Display-Layouts und Layoutgruppen, aber diese Liste ist noch nicht gegen die ATS-Renderer und deren tatsächliche Funktionen abgeglichen. Der ausführliche UI-Layout-Port ist ausdrücklich eine spätere Phase nach dem Menüsystem.

## 5. Erste Mini_OS-Seiten- und Navigationsbeobachtungen

- Menüstatus ist derzeit global über `menuOpen`, `menuPage` und `menuSelection` in `ats-mini-os.ino` geführt.
- Mini_OS verwendet numerische Seiten-IDs und zahlreiche fest codierte Verzweigungen in Encoder- und Auswahlhandlern.
- `EncoderInput` liefert RotateClockwise, RotateCounterClockwise, ShortPress und LongPress; ATS verwendet `doSideBar()` und `clickHandler()` mit Command-IDs.
- Mini_OS `drawMenu()` zeichnet eine generische Full-Screen-Menüansicht. ATS besitzt getrennte Vollbildlisten, Popup-/Sidebar-Ansichten und Spezialseiten.
- Mini_OS hat bereits Spezialseiten für Wetter, Mondkalender, Decoder und Dateimanager. Diese bleiben erhalten und müssen korrekt an die ATS-Menüstruktur angebunden werden.
- `MenuSSB` ist eine separate kleine BFO-Auswahlliste; prüfen, ob sie in die ATS-äquivalente Radio-/BFO-Navigation integriert werden kann, ohne die bestehende BFO-Funktion zu verlieren.

## 6. Noch offene Detailinventur

- [ ] Vollständige Command-ID-zu-Renderer- und Command-ID-zu-Handler-Matrix für alle ATS-`CMD_*` erstellen.
- [ ] Alle Popup-/Sidebar-Draw-Funktionen und ihre Größen-/Zeilen-/Auswahlparameter erfassen.
- [ ] Alle ATS-Vollbildlisten inklusive Rücksprung- und Long-Press-Verhalten erfassen.
- [ ] Alle ATS-Spezialseiten und ihre Eintritts-/Austrittspunkte erfassen.
- [ ] Icon-Mapping aus `XXLMenuIcons.h` den Menüeinträgen zuordnen und Mini_OS-Entsprechung prüfen.
- [ ] ATS-Fontdateien, Größen, Farben, Abstände und Scrollfenster systematisch erfassen.
- [ ] Mini_OS-Seiten-IDs, Eventhandler und Displayseiten vollständig auf die ATS-Matrix abbilden.
- [ ] Bestehende Mini_OS-Zusatzfunktionen in eine sinnvolle Kategorie einsortieren.
- [ ] Pro Eintrag Integrationsentscheidung und Schutz-/Abhängigkeitsprüfung dokumentieren.

## 7. Fortschritt

- [x] Beide Repository-Branches und vollständige rekursive Git-Trees geprüft (`truncated=false`).
- [x] ATS-Menü-Header, deutsche Menüdefinitionen, Displaygrundlage und Hauptsketch mit Blob-SHAs gelesen.
- [x] Mini_OS-Hauptsketch, Displayrenderer, Displayheader, Encoderinput und bestehendes SSB-Menü mit Blob-SHAs gelesen.
- [x] Erste Gegenüberstellung von ATS-Hauptmenü und Mini_OS-Hauptmenü erstellt.
- [x] Erste Menütypen-Unterscheidung Vollbild / Popup / Spezialseite dokumentiert.
- [ ] Vollständige ATS-Menü- und Command-Matrix fertigstellen.
- [ ] Vollständige Mini_OS-Seiten-/Handler-Zuordnung fertigstellen.
- [ ] Erst nach abgeschlossenem Audit Menüarchitektur und Implementierungsreihenfolge festlegen.

**Arbeitsstatus:** Erste Inventur und Matrix angelegt; Menü-Code noch nicht geändert. Keine Builds, keine GitHub Actions, kein Flash und keine Hardwaretests gestartet.


## 8. Darstellung im ATS – bestätigte technische Details

### 8.1 Vollbild-Menülisten

Quelle: `drawFullScreenMenu(uint16_t cmd)` in `Menu_german.cpp.src`.

- Schwarzer Hintergrund.
- Doppelte Rahmenlinie: cyan und blau; zusätzlicher cyanfarbener Seitenmarker.
- Titel links oben, Produktname „ATS MINI“, Zähler rechts oben.
- Drei sichtbare Zeilen; Auswahlfenster wird um die aktuelle Auswahl zentriert und bei Listenanfang/-ende begrenzt.
- Auswahl wird mit zwei abgerundeten Rahmen und seitlichen cyanfarbenen Markern hervorgehoben; kein vollflächiger farbiger Balken.
- Nummerierte Listeneinträge und horizontale Trennlinien.
- Vertikale Scrollanzeige rechts.
- Footer links „DREHEN: WÄHLEN“, rechts „KLICK: OK“.
- Menütexte werden über XXL-Textfunktionen ausgegeben; die konkrete Schriftdefinition und Größenkonstanten müssen noch bis zu ihren Definitionen verfolgt werden.

### 8.2 Kompakte Radio-/Sidebar-Menüs

Quellen: `drawCommon()`, `drawMenu()`, `drawSettings()` und die spezialisierten `draw...`-Funktionen.

- Kompakte abgerundete Karte im Radio-Layout, Grundmaß 76 × 110 Pixel plus dynamischer Breitenzuschlag.
- Kopfzeile und Trennlinie; Auswahlhintergrund in der mittleren Zeile.
- Fünf sichtbare Einträge (zwei oberhalb, aktiver Eintrag, zwei darunter), vertikaler Abstand 16 Pixel.
- Aktiver Text wird über `drawZoomedMenu()` vergrößert; normale Einträge nutzen die kleine Standardschrift.
- Theme-Farben für Hintergrund, Rahmen, Text, Hervorhebung und Parameter; nicht pauschal die Vollbild-Cyanpalette übernehmen.
- Radio-Popups wie Lautstärke, Band, Modulation, Step, Bandbreite, Seek, Scan, AGC, Soft-Mute, AVC, Memory, Squelch und BFO haben jeweils eigene Parameter-/Grafikdarstellungen.
- `drawRadioMenuPopup(cmd)` ist eine separate, größere Popupdarstellung mit Abschnittspfad, Parameterkarte, optionalem Balken und Bedienhinweisen. Sie ist nicht mit der kompakten Sidebar-Karte identisch.

### 8.3 Icon-System

Quelle: `XXLMenuIcons.h`.

- 17 Bitmap-/Icon-Slots und getrennte Zuordnungstabellen für Hauptmenü (18 Einträge) und Einstellungen (22 Einträge).
- Die Icon-Grafiken sind 1-Bit-Bitmapdaten; die aktuelle Zeichenfunktion rendert die Symbole als Vektor-/Liniengrafik in einem cyanfarbenen Neonstil.
- Icon-Kategorien umfassen u. a. Gear, Modulation, Band, Lautstärke, Keypad, Dual RX, Signalwelle, Scan, Speicher, Squelch, Slider/Bandbreite, WLAN, Bluetooth, Uhr, Display, Radio-Text und Update.
- Die Zuordnungstabellen referenzieren Icon-Indizes, sind nicht identisch mit Menü-Command-IDs.
- Mini_OS besitzt derzeit in der geprüften Menü-Renderfunktion keine entsprechende ATS-Menü-Icon-Zuordnung. Icon-Übernahme wird separat geprüft; sie darf die Lesbarkeit und die vorhandene Darstellung nicht verschlechtern.

## 9. Erste Command-/Ansichtsklassifizierung

Die ATS-`CMD_*`-Werte sind Aktions-/Ansichtszustände, nicht einfach fortlaufende Menüpositionen. Die Werte werden deshalb nicht ungeprüft als Mini_OS-`menuPage`-IDs übernommen.

| ATS-Command-Gruppe | ATS-Verwendung | Mini_OS-Erstbefund |
|---|---|---|
| `CMD_MENU`, `CMD_SETTINGS` | Vollbild-Hauptmenü und Einstellungen | Seiten 0/5 und weitere Menüseiten vorhanden, Struktur abweichend |
| `CMD_PROGRAMMES`, `CMD_DECODER_MENU`, `CMD_RF_MONITOR_MENU`, `CMD_SPECTRUM_MENU` | Vollbild-Untermenüs | Keine deckungsgleiche zentrale Untermenüstruktur |
| `CMD_VOLUME`, `CMD_BAND`, `CMD_MODE`, `CMD_STEP`, `CMD_BANDWIDTH`, `CMD_SEEK`, `CMD_SCAN`, `CMD_AGC`, `CMD_SOFTMUTE`, `CMD_AVC`, `CMD_SQUELCH`, `CMD_BFO`, `CMD_MEMORY` | Radio-/Einstellungsaktionen mit Popup-/Sidebar-Renderern | Funktionen/Services teilweise vorhanden; Menüeinbindung und Popup-Typ abweichend |
| `CMD_BRT`, `CMD_THEME`, `CMD_UI`, `CMD_DATETIME`, `CMD_UTCOFFSET`, `CMD_SLEEP`, `CMD_SLEEPMODE`, `CMD_RDS`, `CMD_FM_REGION`, `CMD_FM_STEREO`, `CMD_CAL`, `CMD_DSP_PATCHES`, `CMD_USBMODE`, `CMD_TCPMODE`, `CMD_BLEMODE`, `CMD_WIFIMODE`, `CMD_UPDATEFW`, `CMD_ABOUT` | Einstellungsaktionen und jeweilige Popups/Seiten | Einzelne Entsprechungen vorhanden, andere fehlen oder sind Mini_OS-spezifisch; vollständiger Abgleich offen |
| `CMD_FREQ_KEYPAD`, `CMD_FREQ`, `CMD_DUAL_RX`, `CMD_SPECTRUM`, `CMD_ALL_SPECTRUM`, `CMD_DECODER_FREQUENCIES` | Spezielle Radio-/Eingabeansichten | Teilweise vorhanden; Verhalten und ATS-Äquivalenz offen |
| `CMD_FTX_DECODER`, `CMD_RTTY_DECODER`, `CMD_CW_DECODER`, `CMD_AMBERWAVE_FTX`, `CMD_WEFAX_DECODER`, `CMD_NAVTEX_DECODER`, `CMD_EIBI_ON_AIR`, `CMD_WEATHER`, `CMD_MOON_CALENDAR`, `CMD_FM_DX`, `CMD_BAND_OPENING`, `CMD_RF_MONITOR`, `CMD_MORSE_REMOTE` | Eigenständige Programm-/Decoderansichten | Teilweise implementiert; Zuordnung, Reifegrad und spätere Portierung getrennt dokumentieren |

## 10. Aktualisierter Auditfortschritt

- [x] ATS-Vollbildlistenrenderer mit Zeilenfenster, Auswahlrahmen, Zähler und Footer untersucht.
- [x] Kompakte Sidebar-/Popup-Renderer und die unterschiedlichen Darstellungsformen identifiziert.
- [x] Icon-Datenstruktur und getrennte Menü-/Einstellungszuordnung untersucht.
- [x] ATS-Command-IDs als Zustands-/Aktions-IDs von Menülistenpositionen unterschieden.
- [ ] Alle `CMD_*`-Werte vollständig auf konkreten Handler, Renderer und Exit-Pfad abbilden.
- [ ] Alle spezialisierten Popup-/Sidebar-Draw-Funktionen und ihre zugehörigen Bedienpfade vervollständigen.
- [ ] Icon-Mapping für jeden sichtbaren Eintrag abschließend dokumentieren.
- [ ] Schriftkonstanten, tatsächliche Fontdateien und Displaymaße vollständig belegen.


## 11. Verbindliche Nutzerklarstellung: ATS-Menübaum vollständig übernehmen (2026-12-21)

**Diese Vorgabe ist verbindlich und ersetzt jede missverständliche Interpretation der bisherigen Mini_OS-Menüstruktur:** Mini_OS soll die ATS-Menühierarchie und Reihenfolge übernehmen. Es ist ausdrücklich nicht gewünscht, Decoder, Wetterbericht, Mondkalender oder andere ATS-Programme weiterhin als direkte Hauptmenüeinträge zu führen, nur weil sie dort aktuell in Mini_OS stehen.

- [x] Nutzer bestätigt: ATS Mini Dev ist die maßgebliche Vorlage für Menüstruktur, Positionen und Reihenfolge.
- [ ] Mini_OS-Hauptmenü auf die ATS-Hauptmenüliste und deren Originalreihenfolge umstellen.
- [ ] Programme ausschließlich über den Hauptmenüpunkt **PROGRAMME** erreichbar machen; dort exakt die ATS-Reihenfolge verwenden.
- [ ] Decoder ausschließlich über **PROGRAMME → DECODER** erreichbar machen; darunter die ATS-Decoder-Reihenfolge abbilden.
- [ ] Wetterbericht und Mondkalender aus dem Mini_OS-Hauptmenü herausnehmen und unter **PROGRAMME** an die ATS-Positionen verschieben.
- [ ] RF-Monitor, CW-Trainer, HF-Bandmonitor, FM-DX und EiBi On Air an ihren ATS-Programmpositionen einordnen; vorhandene Funktionen wiederverwenden, fehlende separat als Portierungsaufgaben dokumentieren.
- [ ] Spektrum, UI-Layouts und Einstellungen an den entsprechenden ATS-Menüpositionen und in ATS-Reihenfolge abbilden.
- [ ] Mini_OS-spezifische Zusatzfunktionen nicht als zusätzliche Hauptmenüeinträge anhängen. Vorhandene Funktionen erhalten, aber nach fachlicher Prüfung in passende Untermenüs/Kategorien einordnen.
- [ ] Nach der Umstrukturierung prüfen, dass keine alten direkten Hauptmenüpfade oder doppelten Einträge die ATS-Hierarchie umgehen.

**Wichtig für die Umsetzung:** Erst Menübaum, Einordnung, Reihenfolge und Navigation herstellen; danach die bereits vorhandenen Mini_OS-Funktionen an die korrekten ATS-Menüpunkte anbinden. Keine Funktion stillschweigend löschen. Ein Eintrag, dessen Funktion noch nicht portiert/verfügbar ist, wird als offene Aufgabe dokumentiert und nicht durch einen falschen Menüpfad ersetzt.


## 12. Zweite technische Inventur: ATS-Auswahl- und Dispatchpfade (2026-12-21)

**Geprüfte Quellstände:** ATS `Menu_german.cpp.src` SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`; ATS `Menu.h` SHA `2f96e589f4d90e98795c3f3f4bd938650ef6e00b`; ATS `ats-mini.ino` SHA `7e6080223c60184c54b2e540e22a1ad5b9d3bd80`; Mini_OS `DisplayDriver.cpp` SHA `df6db75597b6a41ae61ca6e2e5d32104ecc298d4`; Mini_OS `ats-mini-os.ino` SHA `09cd742f8b0793b518810ac32caf7943b8c424fb`.

### 12.1 ATS-Menüauswahl und Untermenü-Aktionen

| Menüebene / Auswahl | ATS-Verhalten beim Klick | Zielansicht / Rückweg |
|---|---|---|
| Hauptmenü → PROGRAMME | `clickMenu(MENU_PROGRAMMES)` setzt Programme-Index auf 0 und `currentCmd = CMD_PROGRAMMES` | Programme-Vollbildliste |
| PROGRAMME → DECODER | `clickProgrammesMenu(0)` setzt Decoder-Index auf 0 und `CMD_DECODER_MENU` | Decoder-Vollbildliste |
| PROGRAMME → RF-MONITOR | `clickProgrammesMenu(1)` setzt RF-Index auf 0 und `CMD_RF_MONITOR_MENU` | RF-Monitor-Vollbildliste |
| PROGRAMME → CW TRAINER | `morseRemoteOpen()` | eigenständige Trainer-/Remoteansicht |
| PROGRAMME → HF BANDMONITOR | `bandOpeningUiOpen()` | eigenständige Bandmonitoransicht |
| PROGRAMME → FM-DX | `fmDxUiOpen()` | eigenständige FM-DX-Ansicht |
| PROGRAMME → EiBi ON AIR | `eibiOnAirUiOpen()`; bei Erfolg `CMD_EIBI_ON_AIR` | eigenständige EiBi-Ansicht |
| PROGRAMME → WETTERBERICHT | `weatherUiOpen()`; bei Erfolg `CMD_WEATHER` | eigenständige Wetteransicht |
| PROGRAMME → MONDKALENDER | `moonUiOpen()`; bei Erfolg `CMD_MOON_CALENDAR` | eigenständige Mondansicht |
| DECODER → DECODER-FREQUENZEN | `decoderFrequencyOpen()` | Frequenz-/Preset-Auswahl |
| DECODER → CW-DECODER | `cwUiOpen()`; bei Erfolg `CMD_CW_DECODER` | CW-Decoderansicht |
| DECODER → RTTY-DECODER | `rttyUiOpen(45.45f)`; bei Erfolg `CMD_RTTY_DECODER` | RTTY-Decoderansicht |
| DECODER → FT8 ORIGINAL | `ftxUiOpen(FtxMode::FT8, FtxEngine::Original)` | bestehende FT8-Ansicht |
| DECODER → FT8 WATERFALL | `amberwaveFtxUiOpen()` | separate Amberwave-FT8-Ansicht |
| DECODER → NAVTEX | `navtexUiOpen()` | NAVTEX-Ansicht |
| RF-MONITOR → RF-WATERFALL / SIGNALHISTORIE / BANDMONITOR | `rfMonitorOpen(...)` mit `RF_MONITOR_WATERFALL/HISTORY/BAND` | jeweilige RF-Monitoransicht |
| Untermenü → ZURÜCK | Standard-/Default-Zweig setzt übergeordneten Command | Decoder → Programme; RF-Monitor → Programme; Programme → Hauptmenü |

### 12.2 ATS-Eingabe- und Renderpfade

- `doSideBar(cmd, enc, enca)` behandelt Encoder-Drehung. Die Listenindizes für Hauptmenü, Programme, RF-Monitor, Decoder und Spektrum werden separat mit `wrap_range(...)` aktualisiert.
- `clickHandler(cmd, shortPress)` verteilt Klicks an die jeweils passende Menü-/Programmaktion. Das bestätigt: Menü-Command, ausgewählter Index und Zielprogramm sind getrennte Zustände.
- `drawFullScreenMenu(cmd)` zeichnet Hauptmenü, Einstellungen, Programme, Decoder, RF-Monitor und Spektrum als getrennte Vollbildlisten mit eigenem Index und Titel.
- `drawSideBar(cmd, ...)` zeichnet die Radio-/Einstellungsseitenleiste; die einzelnen Radio- und Settings-Commands haben spezialisierte Renderer.
- `drawRadioMenuPopup(cmd)` ist eine weitere, eigenständige Popup-Ansicht für Radio-Parameter.
- ATS-Hauptloop routet Encoder-Ereignisse abhängig von `currentCmd`; nicht jeder Command läuft durch dieselbe generische Menüaktion.

### 12.3 Mini_OS-Gegenbefund

Die aktuelle Mini_OS-Renderdatei verwendet `drawMenu(page, selection, ...)` mit numerischen Seiten-IDs. In der geprüften Version sind unter anderem folgende Seiten erkennbar: 0 Hauptmenü, 1 Audio/Lautstärke, 2 Anzeige, 3 Radio, 4 WLAN, 5 Einstellungen, 6 Dateimanager, 7 Bandbreite, 8 Bandwahl, 9 Schrittweite, 10 Themen, 11 Empfang, 12 BFO, 13 Layoutgruppe, 14 FM-Layouts, 15 AM-Layouts, 16 Modulation, 17 CPU-Profil, 18 Wetter-Spezialseite, 19 Frequenz-Keypad, 20 Mond-Spezialseite, 21 CW-Decoder, 22 Speicher, 23 Scanner, 24 Suche/Seeker, 25 RX/FM-Optionen, 26 Decoder-Kategorien und 27 DSP-Patch.

- Mini_OS-Hauptmenü in `mainItems[]` hat aktuell 24 Einträge, beginnend mit Zurück und Decoder-Frequenzen; Wetterbericht und Mondkalender stehen direkt darin.
- ATS-Hauptmenü hat 23 Einträge, beginnend mit LAUTSTÄRKE; PROGRAMME, UI LAYOUTS, VHF SPEKTRUM, ALL BAND SPEKTRUM und EINSTELLUNGEN haben die ATS-Positionen.
- Mini_OS hat derzeit Decoder-Kategorien als Seite 26, aber keine entsprechende ATS-Programme→Decoder-Menüebene in der sichtbaren `drawMenu`-Struktur.
- Wetter und Mond sind in Mini_OS derzeit direkte Spezialseiten (18/20); sie müssen künftig über PROGRAMME geöffnet werden, ohne ihre spezialisierten Renderer/Funktionen zu verlieren.
- Die vorhandenen Mini_OS-Radio-Untermenüs sind funktional bereits differenziert. Sie sollen nicht gelöscht, sondern nach dem ATS-Menübaum an die passenden Radio-/Einstellungsaktionen angebunden werden.

### 12.4 Konsequenzen für die Migration

- [x] ATS-Programme-Menüaktionen und eigenständige Zielansichten anhand der konkreten Handler verifiziert.
- [x] Decoder-Menüaktionen und die Reihenfolge der sieben Einträge anhand `clickDecoderMenu()` verifiziert.
- [x] RF-Monitor-Untermenüaktionen anhand `clickHandler()` verifiziert.
- [x] Mini_OS-Sonderseiten für Wetter und Mond als wiederverwendbare Ansichten identifiziert.
- [ ] Gemeinsames Mini_OS-Menümodell für ATS-Listen, Popup-/Sidebar-Aktionen und Spezialseiten entwerfen.
- [ ] Vollständige Settings-Command-zu-Handler-Matrix erstellen, einschließlich aller nicht verfügbaren Mini_OS-Entsprechungen.
- [ ] Alle übrigen Radio-Commands und Popup-Renderer vollständig den Mini_OS-Services zuordnen.
- [ ] Encoder-ShortPress-/LongPress- und Zurückverhalten für jeden Menütyp einzeln abgleichen.
- [ ] Erst nach abgeschlossener Matrix mit dem eigentlichen Menü-Codeumbau beginnen.

**Status:** Zweite statische Quellinventur; keine Firmwaredatei geändert. Keine Builds, Actions, Flash- oder Hardwaretests.


## 13. Dritte technische Inventur: Quell- und Zustandsdetails (2026-12-21)

**Erneut gelesene Quellstände (Blob-SHAs unverändert bestätigt):**
- ATS `Menu_german.cpp.src`: `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb` (2.745 Zeilen).
- ATS `Menu.h`: `2f96e589f4d90e98795c3f3f4bd938650ef6e00b`.
- Mini_OS `ats-mini-os.ino`: `09cd742f8b0793b518810ac32caf7943b8c424fb` (1.610 Zeilen).
- Mini_OS `DisplayDriver.cpp`: `df6db75597b6a41ae61ca6e2e5d32104ecc298d4` (1.672 Zeilen).

### 13.1 ATS-Hauptmenü: tatsächliche Indizes und Einstieg

Die ATS-Hauptmenüpositionen sind über `MENU_*`-Konstanten fest definiert (Index 0–22). Die Liste beginnt bei LAUTSTÄRKE; die Reihenfolge ist nicht die aktuelle Mini_OS-Reihenfolge. `menuIdx` startet im ATS-Quellstand auf `MENU_KEYPAD` (Index 1), nicht auf Index 0. Das ist ein eigener Startauswahlzustand und darf nicht versehentlich als neue Menülistenreihenfolge interpretiert werden.

| Index | ATS-Eintrag | Auswahl-/Dispatchziel |
|---:|---|---|
| 0 | LAUTSTÄRKE | `CMD_VOLUME` |
| 1 | KEYPAD | `CMD_FREQ_KEYPAD` |
| 2 | BAND | `CMD_BAND` |
| 3 | MODULATION | `CMD_MODE` |
| 4 | BFO | `CMD_BFO` |
| 5 | STEPS | `CMD_STEP` |
| 6 | SUCHE | `CMD_SEEK` |
| 7 | SCANNEN | `CMD_SCAN` |
| 8 | SPEICHER | `CMD_MEMORY` |
| 9 | RAUSCHSPERRE | `CMD_SQUELCH` |
| 10 | BANDBREITE | `CMD_BANDWIDTH` |
| 11 | FREQUENZ-LINE | `CMD_FREQ` |
| 12 | AGC/DÄMPFUNG | `CMD_AGC` |
| 13 | AUTO-LAUTSTÄRKE | `CMD_AVC` |
| 14 | SOFT-MUTE | `CMD_SOFTMUTE` |
| 15 | DUAL RX | `dualRxStart()` |
| 16 | VFO A/B | `clickVfo(shortPress)` |
| 17 | VHF SPEKTRUM | `spectrumScannerStart()` |
| 18 | ALL BAND SPEKTRUM | `allBandSpectrumStart()` |
| 19 | UI LAYOUTS | `CMD_UI` |
| 20 | PROGRAMME | `CMD_PROGRAMMES`, Programme-Index wird auf 0 gesetzt |
| 21 | EINSTELLUNGEN | `CMD_SETTINGS` |
| 22 | ZURÜCK | `CMD_NONE` |

### 13.2 ATS-Programme, Decoder und RF-Monitor: Listen und Navigation bestätigt

- Programme: `DECODER`, `RF-MONITOR`, `CW TRAINER`, `HF BANDMONITOR`, `FM-DX`, `EiBi ON AIR`, `WETTERBERICHT`, `MONDKALENDER`, `ZURÜCK`.
- Decoder: `ZURÜCK`, `DECODER-FREQUENZEN`, `CW-DECODER`, `RTTY-DECODER`, `FT8 ORIGINAL`, `FT8 WATERFALL`, `NAVTEX`.
- RF-Monitor: `RF-WATERFALL`, `SIGNALHISTORIE`, `BANDMONITOR`, `ZURÜCK`.
- Spectrum: `VHF SPEKTRUM`, `Gesamtes Bandspektrum`. Im geprüften ATS-Handler startet der erste Eintrag den Scanner; beim zweiten ist ausdrücklich ein späterer Ausbau kommentiert. Nicht als bereits fertige Funktion deklarieren.
- Die Zurück-Pfade sind kontextabhängig: Decoder → Programme, RF-Monitor → Programme, Programme → Hauptmenü. Die Auswahlindizes der Listen sind getrennte Zustände.

### 13.3 Settings-Dispatch: wichtige Indexbesonderheit

Die ATS-Einstellungsliste hat 22 Einträge. Beim Klick wird der sichtbare Index für fast alle Einträge über `settingsIdx <= MENU_ZOOM ? settingsIdx - 1 : settingsIdx` auf die interne `MENU_*`-Konstante abgebildet; Index 0 ist ZURÜCK und führt zu `CMD_MENU`. Der Diagnose-Log-Eintrag schaltet den Status direkt um und speichert die Einstellung, statt eine normale Popup-Ansicht zu öffnen. EiBi-Laden löst direkt `eibiLoadSchedule()` aus. Diese Sonderfälle müssen im künftigen Menümodell als Aktionen, nicht als gewöhnliche Unterseiten abgebildet werden.

Die geprüfte Settings-Dispatchfunktion deckt unter anderem Datum/Uhrzeit, UTC-Offset, Schlaf/Schlafmodus, Theme, UI, Zoom, Scrollrichtung, RDS, UKW-Stereo/Region, Kalibrierung, DSP-Patches, EiBi-Laden, Firmwareupdate, USB, TCP, Bluetooth, WLAN, About und Diagnose-Log ab.

### 13.4 Mini_OS: bestätigte aktuelle Kopplung

- `menuOpen`, `menuPage` und `menuSelection` sind globale Zustände im Hauptsketch.
- Die Encoder-Verarbeitung enthält seitenabhängige Sonderzweige für Decoder-Kategorien, CW, Scanner, Seek, Dateimanager, Layouts, WLAN, DSP-Patch, Wetter und Mond. Auswahl- und Rücksprungziele sind an vielen Stellen direkt als numerische Seitenwerte bzw. Hauptmenüindizes codiert.
- Der aktuelle Hauptmenüarray hat 24 Einträge und beginnt mit `Zurück`; Decoder-Frequenzen, FT8/FT4, CW, Wetter und Mond sind dort direkt erreichbar.
- Wetter (Seite 18) und Mond (Seite 20) werden im Renderer als eigene Spezialansichten behandelt. Diese Renderer sollen erhalten bleiben; nur ihre Einstiegspfade ändern sich.
- Decoder-Kategorien (Seite 26) existieren bereits, jedoch ohne die ATS-konforme Ebene PROGRAMME → DECODER. Die sichtbare Mini_OS-Kategorienliste hat 11 Kategorien plus Zurück; ATS hat zusätzlich NAVTEX als zwölfte Kategorie.
- Die Radio-Unterseiten und Systemfunktionen sind über viele Seiten-IDs verteilt. Ein bloßes Austauschen von `mainItems[]` wäre daher nicht ausreichend und würde falsche Auswahlindizes/Rücksprünge riskieren.

### 13.5 Architekturfolgerung – vor dem ersten Firmware-Patch

Das neue Menüfundament muss mindestens vier getrennte Ebenen modellieren:
1. **Menüdefinition:** stabile Einträge, Reihenfolge, Label und Eltern-/Kindbeziehung.
2. **Aktion/Command:** eindeutige Aktion oder Zielansicht; keine Gleichsetzung mit Listenindex.
3. **Ansichtstyp:** ATS-Vollbildliste, kompakte Radio-/Settings-Sidebar, Parameter-Popup oder eigenständige Programmoberfläche.
4. **Navigation/Exit:** definierter Elternpfad und Rückkehrzustand einschließlich nötiger Session-/Service-Aufräumarbeiten.

Vor der Implementierung müssen die vorhandenen Mini_OS-Sonderpfade in diese Ebenen eingeordnet werden. Keine geschützten Radio-/DSP-/Waterfall-/Boot-/Lizenzbereiche ändern. Bestehende Services werden über Adapter angebunden; fehlende ATS-Programme bleiben sichtbar dokumentierte Portierungsaufgaben und dürfen nicht mit funktionslosen Platzhaltern als fertig ausgegeben werden.

### 13.6 Fortschritt dieser Inventur

- [x] ATS-Hauptmenüindizes und konkrete `clickMenu()`-Dispatchziele abgeglichen.
- [x] ATS-Startauswahl `menuIdx = MENU_KEYPAD` erkannt und dokumentiert.
- [x] ATS-Programme-/Decoder-/RF-Monitorlisten und Rücksprungverhalten erneut am Quelltext geprüft.
- [x] Spectrum-Unterpunkt „Gesamtes Bandspektrum“ als im geprüften Handler noch nicht fertig gekennzeichnet.
- [x] Settings-Indexabbildung und direkte Sonderaktionen (Diagnose-Log, EiBi-Laden) erkannt.
- [x] Mini_OS-Hauptmenü, Spezialseiten und globale Menüzustände erneut gegen vollständige Quellstände abgeglichen.
- [ ] Vollständige Mini_OS-Seiten-zu-Handler-Matrix inkl. aller Seiten oberhalb 27 abschließen.
- [ ] Alle Mini_OS-spezifischen Zusatzfunktionen fachlich einer ATS-Kategorie zuordnen.
- [ ] Vollständige Command-/Renderer-/Exit-Matrix für alle ATS-Radio- und Settings-Commands abschließen.
- [ ] Menümodell mit konkreten Datentypen und Übergangsregeln dokumentieren.
- [ ] Erst danach Firmware-Menücode ändern.

**Arbeitsgrenze:** Statische Quellprüfung und Markdown-Dokumentation. Keine Firmwaredatei geändert. Keine GitHub Actions, kein Build, kein Flash und keine Hardwaretests.


## 14. Mini_OS-Sonderseiten oberhalb des bisherigen Basisinventars und Long-Press-Pfade

**Quellstand:** `ats-mini-os.ino` SHA `09cd742f8b0793b518810ac32caf7943b8c424fb`; `MenuSSB.cpp` SHA `18b99378942eb45729357f0894eb76cd1df2eca2`.

### 14.1 Weitere numerische Seitenzustände

Die vollständige Prüfung des Hauptsketches zeigt zusätzliche Zustände, die in der ersten Seitenliste noch nicht enthalten waren:

| Seiten-ID | Bedeutung / Funktion | Navigation / Bemerkung |
|---:|---|---|
| 28 | FT8/FT4 Engine-/Decoder-Auswahl bzw. Übergang in die Decoder-Session | Rückweg abhängig davon, ob der Decoder bereits aktiv ist |
| 30–40 | Decoder-Frequenzkategorien (11 Kategorien) | Berechnung über `decoderCategoryForPage(page)`; Rückweg zu Seite 26 |
| 41 | FT8-Decoder-Hauptansicht | Long-Press beendet Session und kehrt aktuell zum Hauptmenü zurück |
| 42 | FT8-Aktions-/Ansichtsauswahl | Long-Press zurück zu Seite 41 |
| 43 | FT8-Preset-Auswahl mit Radio-Preview | Long-Press versucht Preview-Rollback; bei Fehler bleibt der Zustand erhalten |
| 44 | FT8-Unteransicht | Long-Press zurück zu Seite 42 |
| 45 | FT8-QTH-/Locator-Eingabe | Long-Press speichert Locator-Zustand und kehrt zu Seite 42 zurück |
| `MenuSSB::kPage` | separates SSB/BFO-Menü | Symbolische Seiten-ID; nicht als feste Zahl duplizieren |

Seite 28 wird an anderer Stelle als FT8-Einstieg/Übergang verwendet. Die genaue interne Unterauswahl muss beim späteren Adapterdesign erhalten bleiben. Die Seiten 30–40 sind keine elf eigenständigen Menüseiten im Sinne des ATS-Menübaums, sondern dynamisch abgeleitete Kategorie-IDs.

### 14.2 Long-Press ist nicht pauschal „Menü schließen“

Der Mini_OS-Long-Press-Handler besitzt seitenabhängige Exit- und Aufräumlogik:
- Scanner (23) stoppt den Scanner und springt in die Radioansicht zurück.
- Seek (24) stoppt den Seeker und springt in die Radioansicht zurück.
- CW-Decoder (21) beendet den Decoder, stellt WLAN wieder her und kehrt zurück.
- FT8-Seiten 41–45 führen Session-Ende, Preset-Rollback, Unterseitenwechsel oder Locator-Speicherung aus.
- Decoder-Kategorien (30–40) gehen zurück zur Kategorienliste (26).
- Dateimanager (6) unterscheidet Bearbeitungsmodus, Unterordnernavigation und vollständiges Beenden.
- Nur der allgemeine Fallback schließt das Menü vollständig und setzt Seite/Auswahl zurück.

**Folgerung:** Die künftige Navigation braucht typisierte Exit-Aktionen bzw. Rückkehr-Callbacks. Ein generisches `closeMenuToRadio()` darf die Spezial-Aufräumarbeiten nicht ersetzen.

### 14.3 Separates SSB-Menü

`MenuSSB` ist ein eigenständiges, kleines BFO-Schrittmenü mit Zurück, ±500 Hz, ±100 Hz, ±10 Hz und Nullstellung. Es ist funktional ein gezieltes BFO-Feinabstimmungsmenü und nicht mit dem ATS-Hauptmenüeintrag BFO oder einem allgemeinen Settings-Untermenü gleichzusetzen. Bei der Integration muss seine bestehende Funktion erhalten bleiben; die endgültige ATS-konforme Position ist im Radio-/BFO-Kontext zu entscheiden.

### 14.4 Fortschritt

- [x] Seitenzustände 28, 30–40 und 41–45 im Hauptsketch nachgewiesen.
- [x] FT8-Unterseiten und deren Long-Press-Rückwege dokumentiert.
- [x] Scanner-, Seek-, CW- und Dateimanager-Long-Press-Sonderbehandlung dokumentiert.
- [x] Separates SSB/BFO-Menü als eigenständige Funktion abgegrenzt.
- [ ] Alle Seiten 0–45 samt Eintritt, Auswahl, Short-Press, Long-Press und Renderer in einer vollständigen Mini_OS-Matrix konsolidieren.
- [ ] Alle Rückkehrpfade auf ATS-Elternpfade abbilden, ohne Decoder-/Dateimanager-/Radio-Sessions aufzubrechen.
- [ ] Erst danach zentrale Menü-/Navigationsarchitektur implementieren.

**Arbeitsgrenze:** Statische Quellprüfung und Dokumentation; keine Firmwaredatei geändert. Keine Builds, Actions, Flash- oder Hardwaretests.


## 15. Konsolidierte Mini_OS-Seitenmatrix und Funktionszuordnung (2026-12-21)

Die vollständige Seiteninventur 0–45 sowie die Zielzuordnung ist jetzt zusätzlich in `docs/MENU_MODEL_SPEC.md` festgehalten. Wesentliche Ergebnisse:

### 15.1 Bestandsseiten (keine Ziel-IDs)

- 0 Hauptmenü.
- 1 Lautstärke; 2 Anzeige; 3 Radio; 4 WLAN; 5 Systemeinstellungen; 6 Dateimanager.
- 7 Bandbreite; 8 Bandwahl; 9 Schrittweite; 10 Theme; 11 Empfangseinstellungen; 12 BFO/SSB.
- 13 Layoutgruppe; 14 FM-Layouts; 15 AM/KW/MW/LW-Layouts; 16 Modulation; 17 CPU-Profil.
- 18 Weather-Spezialansicht; 19 Frequenz-Keypad; 20 Moon-Spezialansicht; 21 CW-Decoder.
- 22 Speicher; 23 Scanner; 24 Seek; 25 RX/FM-Optionen; 26 Decoder-Kategorien; 27 DSP-Patch-Profil.
- 28 FT8/FT4-Auswahl-/Session-Einstieg; 29 besitzt weiterhin einen FM-Panorama-Renderer in `drawRadioUtilityPage`, aber im geprüften Hauptsketch keinen aktiven Menüeinstieg/Handler und kein aktuelles Main-Menü-Ziel.
- 30–40 dynamische Decoder-Preset-Kategorie-IDs.
- 41 FT8-Hauptansicht; 42 FT8-Aktions-/Ansichtsauswahl; 43 FT8-Preset-Preview/Rollback; 44 FT8-Unteransicht; 45 FT8-QTH-/Locator-Eingabe.
- `MenuSSB::kPage` ist symbolisch und hat den Wert 12; es überlagert damit die BFO-Seite und darf nicht als neue Seiten-ID interpretiert werden.

### 15.2 Funktionserhalt und ATS-Zielkategorien

- Decoder-Frequenzen, FT8/FT4, CW, Speicher, Scanner, Seek, Weather, Moon, Dateimanager, CPU-Profile, Layoutgruppen, WLAN/NTP, Boot-Log, RX/FM-Optionen und SSB-BFO sind als vorhandene Mini_OS-Funktionen mit Zielkategorien dokumentiert.
- Dateimanager, CPU-Profil, WLAN/NTP und Boot-Log werden als Mini_OS-Erweiterungen unter EINSTELLUNGEN eingeordnet.
- Wetterbericht und Mondkalender wechseln ausschließlich ihren Einstiegspfad nach PROGRAMME; ihre Spezialrenderer bleiben bestehen.
- Scanner und Seek bleiben eigene Funktionen unter SCANNEN bzw. SUCHE und werden nicht als RF-Monitor ausgegeben.

### 15.3 Nicht als fertig bestätigte ATS-Ports

RF-Monitor (Waterfall/Signalhistorie/Bandmonitor), CW Trainer, HF Bandmonitor, FM-DX, EiBi On Air, RTTY, NAVTEX, Amberwave-FT8-Waterfall, VHF-/All-Band-Spektrum sowie vollständige DUAL-RX-/VFO-A/B-Parität bleiben einzeln dokumentierte Prüf-/Portierungsaufgaben. Das vorhandene Mini_OS-FFT/Panorama und EiBi-Fahrplanladen gelten nicht automatisch als gleichwertig.

### 15.4 Architekturvorschlag

Die Spezifikation trennt Menüdefinition, Command/Aktion, ViewKind/Renderer und Navigation/Exit. Sie beschreibt außerdem MenuController, CommandDispatcher, ViewRouter, InputAdapter, ServiceAdapter und RenderAdapter als getrennte Zuständigkeiten. Das ist zunächst ein konzeptioneller Entwurf; Firmwarecode wurde noch nicht geändert.

### 15.5 Fortschritt

- [x] Seiten 0–45 samt FT8-Sonderansichten in einer konsolidierten Bestandsliste dokumentiert.
- [x] Symbolische `MenuSSB::kPage`-Überlagerung mit BFO-Seite 12 erkannt.
- [x] Vorhandene Mini_OS-Funktionen den ATS-Zielkategorien zugeordnet.
- [x] Nicht vorhandene/ungeprüfte ATS-Funktionen als offene Portierungen abgegrenzt.
- [x] Menümodell-Spezifikation unter `docs/MENU_MODEL_SPEC.md` erstellt.
- [ ] Review der Spezifikation und vollständiger Abgleich verbleibender Renderer-/Settings-Details.
- [ ] Erst danach strukturelle Firmwaremigration beginnen.

**Arbeitsgrenze:** Nur statische Quellprüfung und Markdown-Dokumentation. Keine Firmwaredatei geändert. Keine Actions, Builds, Flash- oder Hardwaretests.


## 16. ATS Settings-/Renderer-Abgleich (2026-12-21)

- [x] ATS Settings 22 sichtbare Einträge mit Commands und direkten Aktionen dokumentiert.
- [x] Historischen Settings-Indexversatz (Zurück und Zoom-Sonderbehandlung) festgehalten.
- [x] ATS Fullscreen-Liste: 320×170, drei sichtbare Zeilen, 36-px-Zeilenabstand, cyan/blauer Rahmen, Auswahloutline, Zähler und Scrollindikator verifiziert.
- [x] Sidebar, Parameter-Popup und eigenständige Programmoberflächen getrennt dokumentiert.
- [x] Mini_OS-Renderer-Unterschied: derzeit überwiegend einzelne große Auswahl statt ATS-Dreizeilenliste; Spezialrenderer für Weather/Moon/Decoder/Utilities bleiben getrennt.
- [x] Iconheader mit 17 Bitmap-Slots und Maps 18/22 Einträge geprüft. Die Maps werden im untersuchten `Menu_german.cpp.src` und `drawFullScreenMenu()` nicht referenziert; nicht ungeprüft übernehmen.
- [ ] Iconheader-Verwendung in sämtlichen übrigen ATS-Quelldateien abschließend prüfen.
- [x] Mini_OS-Settings-Einträge einzeln auf ATS-Settings-Commands abbilden.
- [ ] Danach Spezifikation final reviewen und erst dann strukturelle Firmwaremigration beginnen.

Details: `docs/MENU_MODEL_SPEC.md`, Abschnitt 11.


## 17. Mini_OS-Settings-Mapping abgeschlossen (2026-12-21)

- [x] Alle 22 ATS-Settings einzeln gegen Mini_OS-Seiten/Handler geprüft.
- [x] Vorhanden: Helligkeit, Theme, UI-Layouts, UKW-Stereo/Region, DSP-Patches, EiBi-Fahrplanladen, WLAN/NTP, Boot-Log-Toggle.
- [x] Teilweise/kein direktes Gegenstück: Datum/Zeit-Editor, UTC-Offset (derzeit statischer Text), Diagnose-Log (Boot-Log ist nicht gleichwertig).
- [x] Offen/kein Menü-Handler nachgewiesen: Schlaf, Schlafmodus, Zoom-Menü, Scrollrichtung, RDS-Text, Kalibrierung, Firmwareupdate, USB, TCP, Bluetooth, About.
- [x] Mini_OS-Erweiterungen Dateimanager, CPU-Profil, Systeminfo-Platzhalter und RX-/FM-Zusatzoptionen als solche markiert.
- [x] ATS-Iconheader gegen weitere wahrscheinliche UI-/Renderdateien und alle drei Sprachvarianten der Menüdatei geprüft; keine Referenzen auf die Icon-Maps in diesen geprüften Dateien gefunden. Der übrige Quellbaum ist noch nicht vollständig ausgeschlossen.
- [ ] Restlichen ATS-Quellbaum bei Bedarf gezielt auf Iconheader-Einbindung prüfen.
- [ ] Fehlende Settings nur nach Funktions-/Hardwareprüfung als Portierungsentscheidung behandeln.

Details: `docs/MENU_MODEL_SPEC.md`, Abschnitte 11 und 12.

## 18. Symbolische Ziel-IDs vorbereitet (2026-12-21)

- [x] Menü-, Eintrags- und Command-Identitäten als getrennte, typisierte IDs festgelegt.
- [x] ATS-Hauptmenüeinträge bleiben in der festgelegten Reihenfolge; sichtbare Indizes sind keine stabilen IDs.
- [x] ATS-CMD-Werte und Mini_OS-menuPage-Bestandswerte bleiben von den neuen IDs getrennt.
- [x] Nicht portierte Programme erhalten vorbereitete Entry-/Command-IDs, aber keinen behaupteten Implementierungsstatus.
- [x] Deklarative Grundlage: firmware/ats-mini-os/src/menus/MenuModelIds.h.
- [x] ATS-Definitionstabellen mit Eintragsreihenfolge, Elternmenü, Renderer und Availability ergänzen.
- [ ] Jede alte Mini_OS-Seite/Handler-/Exitkombination auf die neuen IDs abbilden.
### 18.1 Settings-Erweiterungen

- [x] Mini_OS-Erweiterungen erhalten eigene Unterkategorien unter EINSTELLUNGEN: Speicher, System/Leistung, Verbindung, Radioempfang und Diagnose.
- [x] Die 22 ATS-Settings-Einträge bleiben als unveränderte, zusammenhängende Reihenfolge erhalten.
- [x] Eintrags- und Command-IDs für die Kategorien sind im MenuModelIds-Header ergänzt.
- [x] Konkrete Reihenfolge der fünf Erweiterungs-Untermenüs nach den ATS-Settings in der Definitionstabelle festlegen.


## 19. Deklarative Zieltabellen erstellt (2026-12-21)

- [x] `MenuModelDefinitions.h` mit statischen Definitionstabellen angelegt.
- [x] 23 ATS-Hauptmenüeinträge in Originalreihenfolge definiert.
- [x] PROGRAMME (9), DECODER (7) und RF-MONITOR (4) in ATS-Reihenfolge definiert.
- [x] Spectrum-Referenzliste separat erhalten; nicht ungeprüft mit Scanner/Seek/FM-Panorama verbunden.
- [x] UI-Layouts als UI-LAYOUTS → UKW/FM und LW/MW/KW mit den bereits vorhandenen Layoutoptionen abgebildet.
- [x] Settings: 22 ATS-Einträge unverändert als erster Block; fünf Mini_OS-Kategorien danach.
- [x] Settings-Erweiterungen mit Rücksprungzielen versehen.
- [x] Verfügbarkeit pro Eintrag als Implemented, Conditional, PortPending oder Always erfasst.
- [x] Noch nicht portierte Funktionen mit konkreten TODO(PORT)-Kommentaren an den Definitionen markiert.
- [x] Statische Größenprüfungen für ATS-Hauptmenü, Programme, Decoder, RF-Monitor und Settings ergänzt.
- [ ] Vollständige Legacy-Page-/Handler-/Exit-Matrix inklusive Short-Press, Long-Press, Session-Restore und Aufräumaktionen abschließen.
- [ ] Menüdefinitionen erst nach Review mit MenuController/Dispatcher verbinden.

Die Definitionstabellen enthalten 14 Arrays mit 101 Eintragsdefinitionen. Sie sind deklarativ und werden aktuell noch nicht vom Laufzeitcode eingebunden.


## 20. Legacy-Adapter-Inventur (2026-12-21)

Detaillierte Bestandsmatrix: `docs/LEGACY_MENU_ADAPTER_MATRIX.md`.

- [x] Legacy-Seiten 0–45 samt bekannter Funktion und neuem ATS-Ziel dokumentiert.
- [x] Alte Hauptmenüindizes 0–23 explizit gegen die ATS-Hierarchie abgeglichen.
- [x] Rotation, Short-Press, Long-Press und Session-/Restore-Sonderfälle erfasst.
- [x] Page 29 FM-Panorama, Page 12/MenuSSB-Überlappung und Page-15-Layoutanzahl als Risiken dokumentiert.
- [x] FREQUENZ-LINE als PortPending korrigiert, da alter „Frequenz*“-Platzhalter auf Zielseite 255 zeigt und Keypad ein eigener Flow ist.
- [ ] Page-15-Layoutanzahl und Page-12/MenuSSB-Aufrufpfade technisch auflösen.
- [ ] Übrige Radio-Commands und Popup-Renderer vollständig auf Handler und Exitverhalten prüfen.
- [ ] Legacy-Page-/Selection-Adapter vollständig und kollisionsfrei spezifizieren.

### 20.1 Page-15-Auswahlgrenze korrigiert

- [x] Renderer hat fünf sichtbare Einträge (Zurück plus vier Layouts).
- [x] Handler besitzt vier auswählbare Layout-IDs.
- [x] Encoder-Rotationszähler von sechs auf fünf korrigiert; keine Layoutoption entfernt.

### 20.2 Page-12/MenuSSB

- [x] Symbolischer Pagewert 12 und BFO-Überlappung nachgewiesen.
- [x] Dispatchreihenfolge zeigt, dass die späteren MenuSSB-Auswahlzweige im geprüften normalen Encoderpfad nicht erreichbar sind.
- [x] MenuSSB nicht als neue stabile Seite oder ATS-Menüpunkt übernommen.
- [ ] Verwaisten Altcode nur nach vollständiger Referenzprüfung und separater Freigabe bereinigen.


### 20.3 ATS-Command-Baseline

- [x] Radio-Commands, Settings-Commands und Programm-Commands aus ATS Menu.h gegen Mini_OS-Seiten/Handler abgeglichen.
- [x] FREQUENZ-LINE, Spectrum, RF-Monitor, EiBi ON AIR und weitere nicht gleichwertige Funktionen ausdrücklich als PortPending markiert.
- [ ] Auswahlargumente, Ziel-Entry-IDs, Renderer und Exit-/Restore-Verhalten für jeden Command vollständig spezifizieren.


## 2026-12-21 – erneuter Referenzabgleich und Migrationsauftrag

- [x] Mini_OS-Branch-HEAD erneut verifiziert: `c944e77c57914e8e5431e1b2aec9de938a23a3e3`.
- [x] ATS-Referenz-HEAD erneut verifiziert: `f018c5181657a5199d897a88bc505a9ba48509d3`.
- [x] ATS-Originalquellen `Menu.h`, `Menu_german.cpp.src` und `XXLMenuIcons.h` als maßgebliche Referenz bestätigt.
- [x] Mini_OS-Displayrenderer und bestehendes Menümodell als Integrationsbasis identifiziert.
- [x] Darstellungsparität präzisiert: Vollbildmenüs, kompakte Sidebar-/Popup-Menüs und eigenständige Programmseiten dürfen nicht zu einem einzigen generischen Vollbildrenderer vereinheitlicht werden.
- [ ] ATS-Menübaum samt aller Untermenüs und Einstellungen vollständig aus dem aktuellen Referenzcode extrahieren und gegen die bisherige Matrix prüfen.
- [ ] Alle Menüaktionen, Command-IDs, Renderer und Rücksprungpfade auf Mini_OS abbilden.
- [ ] Vollständige ATS-Reihenfolge und Beschriftung in das zentrale Mini_OS-Menümodell übertragen.
- [ ] ATS-Icons und Layoutdetails in Mini_OS nachbilden.
- [ ] Codeintegration und Paritätsprüfung abschließen.

**Nutzerauftrag:** vollständige Menü-Migration einschließlich Untermenüs, möglichst 1:1 hinsichtlich Aufbau, Reihenfolge und Design. ATS-Repository nur lesen. Änderungen ausschließlich in `dev/first-build-preparation`.


## 2026-12-21 – Sichtbarer Portierungsstatus im Menü

**Kennzeichnung:** Ein Sternchen am Ende eines Menülabels (`*`) bedeutet: ATS-Funktion/Programm noch nicht vollständig nach Mini_OS portiert.

- [x] CW-Decoder, RTTY-Decoder und NAVTEX mit Sternchen markiert.
- [x] CW Trainer, HF Bandmonitor, FM-DX und EiBi ON AIR mit Sternchen markiert.
- [x] RF-Waterfall, Signalhistorie und RF-Bandmonitor mit Sternchen markiert.
- [x] FT8 ORIGINAL und FT8 WATERFALL (AMBERWAVE) bleiben ohne Sternchen; beide FT8-Decoder sind bereits integriert/ausgetauscht.
- [x] FT8 WATERFALL (AMBERWAVE) als Implemented statt PortPending geführt.
- [x] CW-Decoder als PortPending geführt, bis der ATS-Port vollständig ist.

Bei erfolgreichem Abschluss einer Portierung wird der Stern entfernt und der Eintrag erst dann als Implemented geführt. ATS-Menüreihenfolge und Anzahl bleiben unverändert.


## Runtime-Stand 2026-12-21 – erste ATS-Menüpfade

Hauptmenü (23 Einträge): Reihenfolge und Auswahlzahl entsprechen jetzt der ATS-Referenz. Die Menüaktionen verwenden eine explizite Zielseiten-Tabelle; Arraypositionen werden nicht als dauerhafte IDs ausgegeben.

PROGRAMME (9):
1. DECODER → DECODER-Menü
2. RF-MONITOR → RF-MONITOR-Menü
3. CW TRAINER * → PortPending
4. HF BANDMONITOR * → PortPending
5. FM-DX * → PortPending
6. EiBi ON AIR * → PortPending
7. WETTERBERICHT → bestehende Wetterseite
8. MONDKALENDER → bestehende Kalenderseite
9. ZURÜCK → Hauptmenü

DECODER (7):
1. ZURÜCK → PROGRAMME
2. DECODER-FREQUENZEN → bestehende Decoder-Frequenzkategorien
3. CW-DECODER * → PortPending
4. RTTY-DECODER * → PortPending
5. FT8 ORIGINAL → vorhandener Original-Engine-Flow
6. FT8 WATERFALL (AMBERWAVE) → vorhandener Amberwave-/Experimental-Engine-Flow
7. NAVTEX * → PortPending

RF-MONITOR (4): RF-WATERFALL *, SIGNALHISTORIE * und BANDMONITOR * bleiben PortPending; ZURÜCK führt nach PROGRAMME.

Hauptmenü-Adapter: Lautstärke→Legacy-Seite 1, Keypad→19, Band→8, Modulation→16, BFO→12, Steps→9, Suche→24, Scannen→23, Speicher→22, Rauschsperre→25, Bandbreite→7, AGC/Dämpfung→11, Auto-Lautstärke→AVC-Auswahl auf Seite 11, Soft-Mute→Soft-Mute-Auswahl auf Seite 11, UI LAYOUTS→13, PROGRAMME→46, EINSTELLUNGEN→bestehende Einstellungsseite 5. FREQUENZ-LINE, DUAL RX, VFO A/B, VHF SPEKTRUM und ALL BAND SPEKTRUM sind weiterhin nicht als ATS-Funktionen portiert und werden nicht gestartet.

Offen: Die ATS-Einstellungsstruktur mit 22 Einträgen ist noch nicht zur Laufzeit eingebunden. Radio-Sidebar-/Popup-Verhalten und vollständige ATS-Handler-Parität sind ebenfalls offen.


## Runtime-Stand 2026-12-21 – ATS-Einstellungen

Die Einstellungsseite enthält 27 Einträge in der Modellreihenfolge: 22 ATS-Einträge und danach die fünf Mini_OS-Kategorien SPEICHER, SYSTEM/LEISTUNG, VERBINDUNG, RADIOEMPFANG und DIAGNOSE.

| Settings-Eintrag | Runtime-Ziel / Status |
|---|---|
| HELLIGKEIT | vorhandene Display-Helligkeitsseite |
| DATUM-ZEIT, UTC OFFSET, SCHLAF, SCHLAFMODUS | PortPending |
| THEMEN | vorhandene Theme-Auswahl |
| UI DESIGNS | UI-Layoutgruppe |
| ZOOM-MENÜ, SCROLLRICHTUNG, RDS-RADIO TEXT | PortPending |
| UKW STEREO, UKW REGION | vorhandene Receiver-Optionen |
| KALIBRIEREN | PortPending |
| DSP PATCHES | vorhandene DSP-Profilseite |
| LADE EiBi | vorhandener EiBi-Downloadflow |
| UPDATE FIRMWARE, USB PORT, TCP PORT, BLUETOOTH | PortPending |
| WLAN-VERBINDUNG | vorhandene WLAN-Modusseite |
| ÜBER | PortPending |
| DIAGNOSE-LOG | Conditional; nicht mit BOOT-LOG gleichgesetzt |
| SPEICHER | Dateimanager-Untermenü |
| SYSTEM/LEISTUNG | CPU-Profil, Systeminfo (PortPending) |
| VERBINDUNG | WLAN-Modi, NTP-Synchronisation |
| RADIOEMPFANG | RSSI/SNR, Rauschsperren-Optionen, Dämpfung |
| DIAGNOSE | BOOT-LOG |

Die Settings-Auswahl wird über MenuEntryIds und den zentralen Katalog aufgelöst. Nicht verfügbare oder bedingte Einträge werden nicht dispatcht. ParameterPopup ist noch nicht visuell umgesetzt; die vorhandenen Aktionsseiten bleiben vorerst die Mini_OS-Adapter.


## Runtime-Visualisierung 2026-12-21 – FullScreenList

Die ATS-Referenz trennt klar zwischen FullScreenList, RadioSidebar, ParameterPopup/RadioMenuPopup und ProgramScreen/SpecialFlow. Die aktuellen Mini_OS-Listen (Hauptmenü, PROGRAMME, DECODER, RF-MONITOR, Einstellungen, Settings-Kategorien und UI-Layouts) verwenden nun das ATS-Listenlayout mit drei sichtbaren Zeilen, Nummern, Auswahlrahmen und Scroll-Indikator.

Lautstärke und Helligkeit zeigen bei aktiver Änderung eigene Slider-Popups. Die übrigen Parameterseiten nutzen noch die vorhandenen Mini_OS-Dialogdarstellungen; das ist keine vollständige ATS-Parität.

Referenzfunktionen in ats-mini/Menu_german.cpp.src (SHA 50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb):
- doSideBar ab Zeile 1216; clickHandler ab 1263.
- drawFullScreenMenu ab 2075.
- drawVolumePopup ab 2164; drawBrightnessPopup ab 2192.
- drawSettingsPopup ab 2270; drawSideBar ab 2346.
- drawRadioMenuPopup ab 2624.

Mini_OS Renderer-Commit: 050e6c000cbc969dda427e2d0a4d53f6685b3949
DisplayDriver.cpp Blob-SHA: c10683239e7d8547cff0df253bac98e6049135d0

Offen bleiben RadioSidebar, RadioMenuPopup und die übrigen SettingsPopup-/ProgramScreen-Ansichten.


## Runtime-Visualisierung 2026-12-21 – Popup-Adapter

| Mini_OS-Seite | Darstellung |
|---|---|
| 1 Lautstärke | Slider-Popup während aktiver Änderung |
| 2 Helligkeit | Slider-Popup während aktiver Änderung |
| 4 WLAN-Modi | SettingsPopup mit aktiver Modusmarkierung |
| 7 Bandbreite | RadioMenuPopup |
| 8 Band | RadioMenuPopup mit Bandgrenzen und aktueller Frequenz |
| 9 Schrittweite | RadioMenuPopup |
| 10 Themes | SettingsPopup mit aktiver Theme-Markierung |
| 11 AGC / Soft-Mute / AVC | RadioMenuPopup |
| 12 BFO | RadioMenuPopup |
| 16 Modulation | RadioMenuPopup |
| 17 CPU-Profil | SettingsPopup |
| 25 Receiver-Optionen | RadioMenuPopup |
| 27 DSP-Patches | SettingsPopup |

Diese Darstellung ist ein erster Mini_OS-Adapter auf Basis der ATS-Referenz. Die vollständige ATS-Kompakt-Sidebar im normalen Radioempfang, alle dynamischen Livewerte und die vollständige Eingabe-/Kommandozustandsmaschine sind weiterhin offen.

Renderer-Commit: 55b2e261d639a4d734ca228e6540096e2b4b9e70
DisplayDriver.cpp Blob-SHA: 70fdf0c43c3b50527b891135f58ff2ec3f956907


## 2026-12-21 – Quick Menu / Long-Press Overlay

The previously open “RadioSidebar während des Empfangs” task is clarified: the ATS interaction targeted here is the **Quick Menu**, not a second always-visible radio sidebar. ATS opens it with a long encoder press while the normal radio screen remains visible behind a centered overlay.

- [x] Quick Menu overlay implemented in Mini_OS with theme-aware panel colors.
- [x] Rotation wraps through six supported entries; short press opens the selected action; long press dismisses the overlay.
- [x] Supported routes: Decoder → page 47 (first action; routes to page 26); Volume → page 1 slider; Band → page 8; Modulation → page 16; Keypad → page 19; Settings → page 49.
- [x] WEFAX excluded until a Mini_OS WEFAX runtime is available.
- [x] Overlay is painted after the regular radio layout; signal/audio/decoder/waterfall code remains untouched.
- [ ] Device test all entry routes and confirm overlay redraw behavior on each radio layout.

- [ ] ATS-command-specific RadioSidebar cards from `drawSideBar()` are a separate remaining task; do not confuse them with the now-ported Long-Press Quick Menu.

- [x] Quick Menu now includes a seventh **Exit** item; short press dismisses the overlay without opening a page or changing radio settings.
