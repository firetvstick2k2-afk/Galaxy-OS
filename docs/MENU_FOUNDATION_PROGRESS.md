# Galaxy OS – Menüfundament: Arbeitsstand

**Arbeitsrepository:** `firetvstick2k2-afk/Galaxy-OS`  
**Arbeitsbranch:** `dev/first-build-preparation`  
**ATS-Referenz:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development` (read-only)  
**Stand:** 22.12.2026

## 1. Verbindliche Nutzerentscheidung und Ziel

- [x] Das frühere Galaxy-OS-Fullscreen-Menü wurde bewusst durch das scrollbare Listenmenü aus ATS Mini Dev ersetzt.
- [x] Das Listenmenü bleibt die Zieloberfläche. Keine Rückkehr zum alten Galaxy-OS-Fullscreen-Menü.
- [x] Ziel ist zunächst ein vollständiger, bedienbarer Menübaum. Jede Funktion soll über den normalen Menüweg erreichbar sein.
- [x] Funktionen, die in Galaxy OS noch nicht existieren oder noch nicht angebunden sind, bleiben als sichtbare Einträge erhalten und werden mit `*` markiert.
- [x] Ein Klick auf einen solchen Eintrag soll eine eindeutige Rückmeldung geben, dass die Funktion noch nicht implementiert ist. Kein stilles Ignorieren und keine vorgetäuschte Funktion.
- [x] Die vom Nutzer geschätzten 60–80 % bisher nicht reagierender Menüaktionen sind eine qualitative Einschätzung, keine gemessene Quote.
- [x] Erst nach dem Menüfundament und den grundlegenden Bedien-/Funktionstests folgt die nächste große Phase: systematisches Memory Management / Speicherhaushalt.
- [x] Die Menüstruktur ist notwendige Testinfrastruktur und wird nicht als Ursache des historischen Watchdog-Ereignisses behandelt.

## 2. Bedeutung der Sternchen – zwei getrennte Fälle

### Normale Menüfunktionen

Ein Stern kennzeichnet eine Funktion, die noch fehlt, noch nicht angebunden ist oder bewusst als späterer Arbeitspunkt vorgesehen ist. Der Menüeintrag bleibt sichtbar und soll beim Anklicken eine klare Statusmeldung ausgeben.

### Decoder

Die Sternchen an den Decoder-Einträgen haben eine eigene Bedeutung und dürfen nicht mit normalen offenen Menüports gleichgesetzt werden:

- FT8 Original bleibt erhalten.
- FT8 Waterfall (Amberwave) bleibt erhalten.
- Alle anderen Decoder sind für einen späteren eins-zu-eins-Austausch vorgesehen.
- Diese Decoder werden im aktuellen Menüfundament-Arbeitspaket nicht angefasst. Keine Reparatur-, Portierungs- oder Umbauversuche an diesen Decoder-Implementierungen.

## 3. Bereits vorhandene Menü-Arbeitsgrundlagen

Die vorhandenen Dokumente bleiben die maßgebliche Detailbasis; keine konkurrierende zweite Menü-Matrix anlegen:

- `docs/ATS_MENU_MATRIX.md` – ATS-Menübaum und erster ATS↔Galaxy-Abgleich.
- `docs/ATS_MENU_MIGRATION_PLAN.md` – Phasen und bisherige Migrationsschritte.
- `docs/LEGACY_MENU_ADAPTER_MATRIX.md` – bisherige Galaxy-Legacy-Seiten, Eingabe- und Rückkehrpfade.
- `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md` – Radio-Menüverhalten und ATS-Referenz.
- `docs/DECODER_MATRIX.md` / `docs/DECODER_MIGRATION_PLAN.md` – Decoder-Bestand und spätere Austauschplanung.

## 4. Aktueller statischer Quellbefund

Vor der Prüfung wurden Repository und Branch bestätigt. Gelesene aktuelle Blob-SHAs:

| Datei | Blob-SHA |
|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7` |
| `firmware/galaxy-os/src/menus/MenuModelDefinitions.h` | `e1bbcf9c597e1c5d7000c27bd9774f20d8b84ab5` |
| `firmware/galaxy-os/src/menus/MenuModelIds.h` | `8f0e758d5a4bbb2fc6112d8a81d2ee307bf2f891` |
| `firmware/galaxy-os/src/menus/MenuModelCatalog.h` | `b1cf1d1c5f50f0ca0c3cdd441771a66d7cff11f9` |
| `firmware/galaxy-os/src/display/DisplayDriver.cpp` | `a778693c7ad602fe1a0fc8da589367aa90d5e51d` |
| `firmware/galaxy-os/src/display/DisplayDriver.h` | `bd8ccbe37715c3b2440a15894a0c80aead4b1fd0` |

Erste Befunde:

- [x] Die deklarativen Menüdefinitionen enthalten den ATS-Hauptmenübaum mit 23 Einträgen.
- [x] Programme (9 Einträge), Decoder (7 Einträge), RF-Monitor (4 Einträge), Spektrum, UI-Layouts und Settings sind als getrennte Menüdefinitionen vorhanden.
- [x] Die beiden FT8-Menüeinträge sind als implementiert deklariert.
- [x] Noch nicht portierte normale Funktionen besitzen teilweise bereits `PortPending`-Status und Sternchen im Label.
- [x] `MenuModelCatalog.h` hält `PortPending`-Einträge derzeit ausdrücklich nicht für routbar.
- [x] `MenuModelDefinitions.h` beschreibt die Definitionsebene selbst als deklarativ; sie dispatcht keine Aktionen und rendert keine UI.
- [x] Im Hauptsketch ist weiterhin umfangreiche Legacy-Navigation über numerische `menuPage`-Werte und direkte Encoder-Handler vorhanden.
- [x] Der Legacy-Hauptmenüpfad protokolliert bei einem nicht implementierten Ziel (`targetPage == 255`) derzeit eine Meldung über Serial. Eine für den Nutzer sichtbare Display-Rückmeldung ist in diesem geprüften Pfad noch nicht belegt.
- [ ] Vollständige Verbindung der ATS-Menüdefinitionen mit Renderer, Encoder-Dispatcher und konkreten Galaxy-Funktionen nachweisen.
- [ ] Für jeden sichtbaren Eintrag den tatsächlichen Klickpfad und den Rückweg prüfen.
- [ ] Prüfen, ob Sternchen bei allen normalen offenen Einträgen konsistent sichtbar sind und Decoder-Sternchen korrekt als Austauschstatus dokumentiert sind.

## 5. Arbeitsreihenfolge

1. [ ] Bestehende Menü-Matrix und Legacy-Adapter-Matrix vollständig weiterverwenden und aktualisieren.
2. [ ] Menüs und Einträge hierarchisch durchgehen: Hauptmenü, Radiofunktionen, Programme, Decoder-Menü (nur Navigation/Status; Decoder außer FT8 nicht anfassen), RF-Monitor, Spektrum, UI-Layouts und Settings samt Untermenüs.
3. [ ] Für jeden Eintrag Rotation, Klick, sichtbare Reaktion, Rückkehr und Seiteneffekte erfassen.
4. [ ] Vorhandene Funktionen korrekt an die Zielmenüeinträge anbinden.
5. [ ] Noch fehlende Funktionen sichtbar mit `*` kennzeichnen und beim Anklicken eine eindeutige Nicht-implementiert-Rückmeldung anzeigen.
6. [ ] Menüführung und Rücksprungverhalten vollständig statisch prüfen.
7. [ ] Erst danach grundlegende Gerätetests durch den Nutzer.
8. [ ] Anschließend Memory Management / Speicherhaushalt als eigenes Arbeitspaket wieder aufnehmen.

## 6. Schutzgrenzen

- Ausschließlich `dev/first-build-preparation`.
- `main` bleibt unangetastet.
- ATS Mini Dev bleibt read-only.
- Vor jeder Codeänderung Repository, Branch, aktuellen Dateiinhalt und Blob-SHA erneut abrufen.
- Menügrundlage nicht zurückrollen und nicht durch das alte Galaxy-OS-Fullscreen-Menü ersetzen.
- Keine Decoder außer FT8 Original und FT8 Waterfall (Amberwave) in diesem Arbeitspaket ändern.
- Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests durch den Assistenten starten.
- Statische Quellprüfung klar von Build- und Gerätetests unterscheiden.

## 7. Sitzungsprotokoll

- [x] Nutzerklärung zur Menüherkunft und zum bewussten Wechsel auf die ATS-Listenansicht aufgenommen.
- [x] Nutzerklärung zur Schätzung von 60–80 % nicht reagierenden Menüaktionen aufgenommen.
- [x] Unterschiedliche Bedeutung der normalen Funktionssternchen und Decoder-Sternchen aufgenommen.
- [x] Erste statische Bestandsaufnahme der Menüdefinitionen, des Katalogs und des Legacy-Dispatchs durchgeführt.
- [ ] Vollständige Menüpunkt-für-Menüpunkt-Inventur fortsetzen.
- [ ] Erst nach der Inventur eine konkrete, möglichst zusammenhängende Implementierung planen.

**Verifikationsgrenze:** Bisher nur statische Quellprüfung. In diesem Arbeitsschritt wurden keine Firmwaredateien geändert und keine Builds, Actions, Flash-Vorgänge oder Gerätetests ausgeführt.


## 8. Zusätzliche Renderer-/Dispatch-Prüfung

Weitere statische Prüfung von `DisplayDriver.cpp` und den Short-Press-/Encoderpfaden in `galaxy-os.ino`:

| Datei | Blob-SHA |
|---|---|
| `firmware/galaxy-os/src/display/DisplayDriver.cpp` | `a778693c7ad602fe1a0fc8da589367aa90d5e51d` |
| `firmware/galaxy-os/galaxy-os.ino` | `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7` |

### Bestätigte Listenansicht

- [x] Der Renderer zeigt in der ATS-Listenansicht drei Einträge gleichzeitig.
- [x] Die Auswahl wird über einen sichtbaren Rahmen hervorgehoben.
- [x] Ein Positionszähler und ein Scrollindikator zeigen die Position in der Liste.
- [x] Encoder-Drehung bewegt die Auswahl; der Footer weist auf Drehen und Klicken hin.
- [x] Das ist die gewünschte scrollbare Listenbedienung und nicht das alte Galaxy-OS-Konzept „ein Menüpunkt pro Vollbild“.

### Konkrete Inkonsistenzen, die vor einer Änderung weiter geprüft werden müssen

- [ ] Die Renderer-Bedingung `fullScreenList` enthält Seite 46 (Programme) und die Settings-Seiten 49–54, lässt aber die Seiten 47 (Decoder) und 48 (RF-Monitor) aus. Obwohl für beide Seiten eigene Listenarrays und Auswahlzähler existieren, fallen sie aktuell in den darunterliegenden Legacy-Einzelansichtsrenderer. Das ist eine wahrscheinliche Ursache für uneinheitliche Bedien-/Darstellungserfahrung und muss im späteren Menüpaket gezielt behandelt werden.
- [ ] Die Hauptmenüdefinitionen führen FREQUENZ-LINE, DUAL RX, VFO A/B, VHF SPEKTRUM und ALL BAND SPEKTRUM als `PortPending`, die sichtbaren Labels im Renderer tragen dafür aktuell aber kein Sternchen.
- [ ] Die ATS-Settings-Definition enthält mehrere `PortPending`-Einträge (u. a. Datum/Zeit, UTC Offset, Schlaf, Schlafmodus, Zoom, Scrollrichtung, RDS-Text, Kalibrierung, Firmware-Update, USB/TCP-Port, Bluetooth und About), die sichtbaren Settings-Labels im Renderer tragen dafür aktuell ebenfalls nicht durchgehend ein Sternchen.
- [ ] Die Programmliste zeigt Sternchen an den vorgesehenen noch offenen Programmen. Diese Sternchen bedeuten „noch nicht implementiert/angebunden“.
- [ ] Decoder-Sternchen bleiben davon ausgenommen: CW, RTTY und NAVTEX sind gemäß Nutzerentscheidung für den späteren eins-zu-eins-Austausch vorgesehen. Die Decoder selbst werden in dieser Phase nicht verändert; FT8 Original und FT8 Waterfall (Amberwave) bleiben erhalten.
- [ ] Bei `targetPage == 255` im Hauptmenü wird bisher nur auf Serial protokolliert. Eine sichtbare Displaymeldung beim Klick auf einen normalen nicht implementierten Menüpunkt ist damit noch nicht belegt.
- [ ] Bei den PortPending-Einträgen unter PROGRAMME und DECODER erfolgt ebenfalls nur eine Serial-Meldung. Für das gewünschte Testgerüst muss eine klare, sichtbare UI-Rückmeldung vorgesehen werden, ohne die vorgesehenen Decoder-Austauschpfade anzufassen.
- [ ] Die Menüdefinitionen sind weiterhin deklarativ und der aktive Hauptsketch verwendet an den geprüften Stellen Legacy-Seitenzahlen und direkte Handler. Die vollständige Integration der stabilen MenuId/EntryId in den Laufzeitdispatcher ist noch nicht nachgewiesen.

### Nächster konkreter Arbeitsschritt

1. [ ] Die vollständigen Renderer- und Short-Press-Pfade für die Seiten 0, 46–49 sowie alle Settings-Unterseiten in einer gemeinsamen Tabelle abgleichen.
2. [ ] Für jeden sichtbaren Eintrag den Zustand festhalten: funktionierend angebunden, fehlend/mit Stern zu markieren, Decoder-Austausch (nicht anfassen), oder noch nicht eindeutig geprüft.
3. [ ] Erst nach Abschluss dieser Tabelle das erste zusammenhängende Implementierungspaket festlegen. Vorher keine Menü-Routing- oder Decoderänderungen.

**Verifikationsgrenze:** Nur statische Quellprüfung. Die festgestellten Inkonsistenzen sind noch nicht geändert. Kein Build, keine Action, kein Flash und kein Hardwaretest.


### Zusätzlicher Beschriftungsabgleich

- [ ] Die deklarative Decoderdefinition nennt den zweiten FT8-Eintrag `FT8 WATERFALL (AMBERWAVE)`; der aktive Renderer zeigt aktuell `FT8-FFT DEKODER`. Der Nutzer hat den bestehenden Amberwave-FT8-Waterfall als zu erhaltende Implementierung benannt. Vor einer reinen Labelkorrektur muss der tatsächliche Startpfad noch einmal geprüft werden, damit die Beschriftung nicht versehentlich eine andere Engine/Funktion suggeriert.


## 9. Settings-Routing und Rücksprungpfade

**Geprüfter Quellbereich:** `galaxy-os.ino`, Short-Press-Dispatcher, Zeilenbereich 1380–1455; Blob-SHA weiterhin `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7`.

- [x] Die Settings-Hauptliste auf Seite 49 verwendet stabile `Settings...`-Entry-IDs als Lookup in `MenuModelCatalog`.
- [x] Nicht routbare Einträge (PortPending oder Conditional) werden bereits zentral abgefangen. Die Rückmeldung erfolgt in diesem Pfad jedoch nur über Serial, nicht sichtbar auf dem Display.
- [x] Vorhandene Adapter sind für Helligkeit, Themen, UI-Layouts, UKW-Stereo, UKW-Region, DSP-Patches, EiBi-Download und WLAN vorhanden.
- [x] Die fünf Galaxy-Erweiterungskategorien führen zu getrennten Seiten: Speicher (50), System/Leistung (51), Verbindung (52), Radioempfang (53), Diagnose (54).
- [x] Speicher führt in den Dateimanager; System/Leistung führt zum CPU-Profil; Verbindung führt zu WLAN-Modi/NTP; Radioempfang führt zu RSSI/SNR-, Squelch- und Dämpfungsoptionen; Diagnose schaltet das Boot-Log.
- [x] Die Rücksprünge aus den Kategorien auf Seite 49 sind über feste Auswahlpositionen abgebildet.
- [ ] Die Rücksprünge aus den Unterseiten 2, 4, 10, 13, 17, 25 und dem Dateimanager gegen alle Abbruch-/Long-Press-Pfade vollständig prüfen.
- [ ] NTP-Menüpunkt und WLAN-Modi sind derzeit beide an die WLAN-Seite 4 angebunden; Auswahl-/Statussemantik und Rückkehrposition müssen separat geprüft werden.
- [ ] Bei allen Settings-PortPending-Einträgen eine sichtbare Nicht-implementiert-Rückmeldung vorsehen, ohne sie fälschlich als routbar zu behandeln.
- [ ] Conditional `DIAGNOSE-LOG` auf der ATS-Settings-Hauptseite ist aktuell nicht routbar; die vorhandene Boot-Log-Funktion liegt stattdessen in der Diagnose-Unterkategorie. Prüfen, ob diese bewusste Trennung ist oder eine fehlende ATS-Aktion darstellt.

**Zwischenstand:** Die Settings-Navigation besitzt bereits mehrere echte, typisierte Adapter und ist nicht pauschal funktionslos. Die verbleibenden Lücken liegen sowohl in noch nicht implementierten ATS-Funktionen als auch in der fehlenden sichtbaren Statusrückmeldung und noch nicht vollständig geprüften Rückwegen.


## 10. Korrektur und vollständiger Label-/Statusabgleich

**Wichtige Korrektur zur vorigen Fassung von Abschnitt 8:** Die dortige Aussage, dass Decoder (Seite 47) und RF-Monitor (Seite 48) nicht in der Fullscreen-Listenansicht lägen, war falsch. Die aktuelle Renderer-Bedingung lautet:

`page == 0 || page == 5 || page == 13 || page == 14 || page == 15 || page == 26 || (page >= 46 && page <= 54)`

Damit sind Seiten 46 bis 54 – ausdrücklich auch 47 und 48 – bereits als ATS-Listenansicht enthalten. Diese vermeintliche Lücke wird nicht als Arbeitspunkt weitergeführt. Der zuvor erwähnte eigene Listenarray-/Auswahlpfad ist vorhanden und wird über die gemeinsame Fullscreen-List-Renderfunktion dargestellt.

### Verifizierte Status-/Label-Abweichungen

Abgleich zwischen `MenuModelDefinitions.h` (deklarativer Status), `DisplayDriver.cpp` (tatsächlich sichtbare Texte) und `galaxy-os.ino` (Short-Press-Dispatcher):

| Bereich / Eintrag | Modellstatus | sichtbares Label | Dispatcher-Befund |
|---|---|---|---|
| Hauptmenü FREQUENZ-LINE | PortPending | ohne Stern | Zielseite 255; nur Serial-Log |
| Hauptmenü DUAL RX | PortPending | ohne Stern | Zielseite 255; nur Serial-Log |
| Hauptmenü VFO A/B | PortPending | ohne Stern | Zielseite 255; nur Serial-Log |
| Hauptmenü VHF SPEKTRUM | PortPending | ohne Stern | Zielseite 255; nur Serial-Log |
| Hauptmenü ALL BAND SPEKTRUM | PortPending | ohne Stern | Zielseite 255; nur Serial-Log |
| Programme CW TRAINER / HF BANDMONITOR / FM-DX / EiBi ON AIR | PortPending | Stern vorhanden | Klick wird nur per Serial gemeldet |
| Decoder CW / RTTY / NAVTEX | PortPending, späterer 1:1-Austausch | Stern vorhanden | Klick wird nur per Serial gemeldet; Decoder bleiben unberührt |
| RF-WATERFALL / SIGNALHISTORIE / BANDMONITOR | PortPending | Stern vorhanden | Klick wird nur per Serial gemeldet |
| Settings DATUM-ZEIT / UTC OFFSET / SCHLAF / SCHLAFMODUS | PortPending | ohne Stern | Katalog-Gate; nur Serial-Status |
| Settings ZOOM-MENÜ / SCROLLRICHTUNG / RDS-RADIO TEXT | PortPending | ohne Stern | Katalog-Gate; nur Serial-Status |
| Settings KALIBRIEREN | PortPending | ohne Stern | Katalog-Gate; nur Serial-Status |
| Settings UPDATE FIRMWARE / USB PORT / TCP PORT / BLUETOOTH | PortPending | ohne Stern | Katalog-Gate; nur Serial-Status |
| Settings ÜBER | PortPending | ohne Stern | Katalog-Gate; nur Serial-Status |
| Settings SYSTEMINFO | PortPending | ohne Stern | Unterseiten-Handler meldet nur Serial |
| Settings DIAGNOSE-LOG | Conditional | ohne Stern | wird durch `isMenuEntryRoutable()` derzeit gesperrt; vorhandenes BOOT-LOG liegt in Diagnose-Unterkategorie |

### Bereits angebundene Einträge – nicht als fehlend markieren

- [x] Hauptmenü: Lautstärke, Keypad, Band, Modulation, BFO, Steps, Suche, Scannen, Speicher, Rauschsperre, Bandbreite, AGC/Dämpfung, Auto-Lautstärke, Soft-Mute, UI-Layouts, Programme, Einstellungen und Zurück besitzen im geprüften Legacy-Dispatcher konkrete Ziele/Aktionen.
- [x] Programme: Decoder-Untermenü, RF-Monitor-Untermenü, Wetterbericht, Mondkalender und Zurück besitzen konkrete Routen.
- [x] Decoder: Decoder-Frequenzen, FT8 Original und FT8 Waterfall/Amberwave besitzen konkrete Routen. Die beiden FT8-Pfade bleiben geschützt.
- [x] Settings: Helligkeit, Themen, UI-Designs, UKW-Stereo, UKW-Region, DSP-Patches, EiBi-Laden und WLAN-Verbindung besitzen Adapter.
- [x] Mini_OS-Erweiterungen: Dateimanager, CPU-Profil, WLAN/NTP-Verbindung, Radioempfangsoptionen und Boot-Log-Diagnose sind als Erweiterungs-Unterkategorien vorhanden.

### Noch nicht abschließend klassifiziert

- [ ] Die Menüdefinition enthält ein separates Spectrum-Referenzmenü. Die sichtbaren Hauptmenüeinträge VHF SPEKTRUM und ALL BAND SPEKTRUM sind PortPending; prüfen, ob und wie das Spectrum-Referenzmenü später zugänglich sein soll, ohne die ATS-Hauptmenüstruktur zu verändern.
- [ ] UI-Layouts: Definitionstabellen, Legacy-Seiten 13–15 und sichtbare Layoutauswahl vollständig gegeneinander abgleichen; die vorhandenen vier FM-/vier AM-KW-MW-LW-Layouts nicht versehentlich als ATS-Original-Layoutliste ausgeben.
- [ ] Settings: NTP ist eine Mini_OS-Erweiterung, während der ATS-Settings-Eintrag DATUM-ZEIT/UTC OFFSET noch nicht portiert ist. Die zwei Funktionen nicht gleichsetzen.
- [ ] Decoder-Frequenzkategorien: Die sichtbare Kategorie-Liste enthält aktuell kein NAVTEX, obwohl die ATS-Referenz 12 Kategorien inklusive NAVTEX aufführt. Das ist ein eigener Kategorien-/Navigationspunkt und nicht der Decoder-Austausch selbst.
- [ ] Short-Press- und Long-Press-Rückwege für alle Settings-Unterseiten abschließen; vorhandene Rücksprungkontexte nicht durch pauschales Schließen ersetzen.

### Nächster Arbeitsschritt

Die eigentliche offene Aufgabe ist nun klarer: **keine neue Listenansicht bauen**, sondern die vorhandenen Menüeinträge konsistent mit ihrem Modellstatus beschriften und für normale PortPending-Funktionen eine sichtbare Statusrückmeldung bereitstellen. Vorher wird die verbleibende Menü-/Unterseiten-Matrix vervollständigt. Decoder-Austauschmarker bleiben ausgenommen.


## 11. UI-Layout- und Decoder-Frequenznavigation

**Geprüfter Quellstand:** `galaxy-os.ino` Blob `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7`; `DisplayDriver.cpp` Blob `a778693c7ad602fe1a0fc8da589367aa90d5e51d`; `MenuModelDefinitions.h` Blob `e1bbcf9c597e1c5d7000c27bd9774f20d8b84ab5`.

### UI-Layouts (Seiten 13–15)

- [x] Hauptmenü → UI LAYOUTS öffnet Seite 13.
- [x] Der aktuelle Galaxy-OS-Stand trennt die Auswahl in UKW/FM sowie LW/MW/KW; diese Trennung ist als Ist-Zustand dokumentiert, aber ausdrücklich **nicht** das gewünschte Endergebnis.
- [x] Nutzerentscheidung vom 22.12.2026: Die Menüstruktur und die UI-Layout-Auswahl von Galaxy OS müssen später **100 % eins zu eins** an `ats-mini-dev` (Branch `development`, read-only Referenz) angeglichen werden.
- [x] Die UI-Layouts sollen wie im Referenz-OS als **eine gemeinsame, gemischte Allround-Liste** angeboten werden. Keine getrennten FM- und LW/MW/KW-Untermenüs bzw. Layoutgruppen.
- [ ] Die aktuelle Aufteilung Seite 13 → UKW/FM (Seite 14) bzw. LW/MW/KW (Seite 15) später durch die exakte ATS-Referenzstruktur ersetzen.
- [ ] Alle Layout-Einträge, Reihenfolge, Bezeichnungen, Gruppierung und Auswahl-/Rückkehrlogik direkt mit `ats-mini-dev` vergleichen; keine eigene Zusammenstellung oder nur ungefähr gleichwertige Liste verwenden.
- [ ] Menüparität insgesamt prüfen: Hierarchie, Reihenfolge, Labels, Untermenüs und Bedienverhalten müssen dem ATS Mini Dev entsprechen. Galaxy-spezifische Erweiterungen dürfen die ATS-Struktur nicht verändern und sind separat/außerhalb der 1:1-Struktur zu behandeln.
- [ ] Vor Umsetzung die tatsächliche ATS-Referenzdatei und deren aktuelle Blob-SHA erneut abrufen; ATS bleibt read-only. Die spätere Änderung erfolgt ausschließlich im Galaxy-OS-Arbeitsbranch.
- [ ] Die aktuellen Modelltabellen `kUiLayoutsFmEntries` und `kUiLayoutsAmKwMwLwEntries` sind ein Zwischenstand und müssen im Rahmen dieses Paritätsarbeitspakets durch die gemeinsame Referenzliste ersetzt werden; ihre getrennte Form ist kein Zielzustand.


### Verbindliche 1:1-Referenzparität (Nutzerentscheidung 22.12.2026)

- [x] Maßgebliche Referenz für Menüstruktur und UI-Layouts ist `firetvstick2k2-afk/ats-mini-dev`, Branch `development` (nur lesend).
- [x] Galaxy OS soll die ATS-Menüstruktur und die UI-Layout-Auswahl vollständig und exakt übernehmen: **100 % 1:1**, nicht nur eine ähnliche oder teilweise angeglichene Umsetzung.
- [x] Insbesondere muss die UI-Layout-Auswahl eine einzige gemischte Allround-Liste wie im ATS Mini Dev sein. Die derzeitige Galaxy-Aufteilung in FM-Layouts und separate LW/MW/KW-Layouts ist nur der aktuelle Ist-Zustand und wird später aufgehoben.
- [ ] Für die Umsetzung die ATS-Quelle erneut vollständig prüfen und Reihenfolge, Texte, Gruppierung, Layout-IDs/-Zuordnung sowie Short-/Long-Press-Verhalten exakt erfassen.
- [ ] Galaxy-eigene Zusatzfunktionen nur separat ergänzen, ohne ATS-Menübaum oder gemeinsame Layoutliste zu verändern.

### Decoder-Frequenzkategorien (nur Menü-/Presetnavigation)

- [x] Seite 26 zeigt Zurück plus die vorhandenen Frequenzkategorien.
- [x] Auswahl einer Kategorie öffnet die zugehörige dynamische Presetliste; Short-Press startet das Preset, nicht den Decoder-Menüeintrag.
- [x] Long-Press aus einer Presetliste kehrt zu den Decoder-Kategorien zurück.
- [x] Decoder-Presetvorschau wird verzögert angewendet; der Decoder bleibt dabei geschlossen.
- [ ] Die sichtbare Kategorie-Liste enthält aktuell CW, FT8, FT4, RTTY, DWD/Pinneberg, NCDXF, Zeitzeichen, Kurzwellen-Rundfunk, SSB QSO, Signal-/Datenfunk und CB-Funk; die ATS-Referenz enthält zusätzlich NAVTEX.
- [ ] Die NAVTEX-Kategorie-Differenz bleibt ein reiner Menü-/Frequenzlisten-Abgleich. Sie ist keine Freigabe, den NAVTEX-Decoder zu portieren oder den Decoder-Austauschmarker zu verändern.
- [ ] Rücksprung per Short-Press und Long-Press aus allen Presetlisten noch einmal als durchgängigen Weg prüfen.

### Menüebene – bestätigte Rückwege

- [x] PROGRAMME → DECODER; DECODER Zurück führt zu PROGRAMME, Auswahlposition 0.
- [x] PROGRAMME → RF-MONITOR; RF-MONITOR Zurück führt zu PROGRAMME, Auswahlposition 1.
- [x] PROGRAMME Zurück führt zum Hauptmenü, Auswahlposition PROGRAMME.
- [x] PROGRAMME → Wetterbericht/Mondkalender; Short-Press auf der jeweiligen Spezialseite führt zurück zur passenden PROGRAMME-Auswahlposition.
- [x] Die Listenansicht der Seiten 46–54 ist bestätigt; keine Sonderbehandlung für 47/48 erforderlich.

**Zwischenstand:** Die Kernnavigation der ATS-Menüs und UI-Layout-Gruppen ist bereits vorhanden. Offene Arbeit konzentriert sich auf Statuskennzeichnung, sichtbare Rückmeldung bei normalen PortPending-Einträgen, den abschließenden Rückweg-Audit und die noch nicht gleichwertigen ATS-Funktionen. Die Decoder-Ersatzarbeit bleibt außerhalb dieses Arbeitspakets.


## 12. Prüfung möglicher sichtbarer Statusmeldungen

**Geprüfte Dateien:**
- `DisplayDriver.h`, Blob `bd8ccbe37715c3b2440a15894a0c80aead4b1fd0`
- `DisplayDriver.cpp`, Blob `a778693c7ad602fe1a0fc8da589367aa90d5e51d`

- [x] Die Display-Schnittstelle besitzt aktuell keine allgemeine `notifyMessage()`-/Toast-/Banner-API.
- [x] `notifyTuning()` ist eine eng begrenzte Frequenz-/Tuning-Rückmeldung und kein generischer Statuskanal.
- [x] Die sichtbare `fileMessage`-Ausgabe gehört ausschließlich zum Dateimanager-Renderer.
- [x] WLAN-Statusmeldungen und FT8-Nachrichten sind an ihre jeweiligen Spezialseiten gebunden; sie sind kein wiederverwendbarer Menü-Status.
- [ ] Für normale PortPending-Menüeinträge muss eine kleine, klar begrenzte Statusanzeige konzipiert werden. Sie soll den aktuellen Menübaum nicht verlassen, keine Funk-/WLAN-/Decoderzustände verändern und nach kurzer, definierter Zeit wieder verschwinden.
- [ ] Vor Implementierung prüfen, ob die Meldung direkt im Menü-Footer/unterhalb der Liste angezeigt werden kann, ohne die drei sichtbaren Zeilen, Auswahlmarkierung oder ATS-Listenoptik zu beschädigen.
- [ ] Der Statuskanal darf nicht für Decoder-Sternchen als „nicht implementiert“ verwendet werden, solange die Decoder-Austauschentscheidung nur als separate Roadmap-Kennzeichnung geführt wird.

**Architekturhinweis:** Da es keine vorhandene generische Displaymeldung gibt, sollte die spätere Lösung klein und zentral bleiben. Keine verteilten Spezialmeldungen in jedem einzelnen Menühandler erzeugen.


## 13. Verbindliche Präzisierung: vollständige ATS-1:1-Parität

Die Nutzerentscheidung vom 22.12.2026 präzisiert das bisherige Ziel: Es geht nicht nur um die Übernahme der scrollbaren Listenansicht oder um einen ähnlichen Menübaum. **Die Menüstruktur und UI-Layouts von Galaxy OS sollen später zu 100 % eins zu eins dem ATS Mini Dev entsprechen.** Die ATS-Referenz bleibt read-only; umgesetzt wird ausschließlich im Galaxy-OS-Arbeitsbranch.

- [x] Keine getrennten FM- und LW/MW/KW-Layoutgruppen als Endzustand.
- [x] Eine gemeinsame, gemischte Allround-Layoutliste wie in ATS Mini Dev ist verbindlich.
- [x] Die derzeitigen Galaxy-Seiten 13–15 und die getrennten Layouttabellen sind als Ist-Zustand/Abweichung erfasst, nicht als gewünschte Architektur.
- [ ] Vollständige ATS-Referenzaufnahme (Menübaum, Reihenfolge, Bezeichnungen, Layoutliste und Bedienpfade) vor der späteren Umsetzung.
- [ ] 1:1-Abgleich und Umsetzung in einem zusammenhängenden Arbeitspaket; keine vorgezogene Änderung während der laufenden Menüinventur.

**Status:** Anforderung dokumentiert; noch keine Firmware- oder Menüdefinitionsdatei geändert. Nur eine statische Dokumentationsänderung.



## 14. Short-/Long-Press-Audit der Settings-Unterseiten und Decoder-Presetlisten

**Geprüfter Quellstand:** `firmware/galaxy-os/galaxy-os.ino`, Blob-SHA `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7`. Geprüft wurden die Short-Press- und Long-Press-Zweige im Encoder-Dispatcher; keine Firmwaredatei wurde geändert.

### Short-Press – Rückwege und Aktionen

- [x] Seite 2 (Anzeige/Helligkeit): Zurück führt bei aktivem ATS-Settings-Rückkehrkontext über `returnFromAtsSettingsChild()` zurück in den aufrufenden Kontext; ohne Kontext wird das Menü geschlossen.
- [x] Seite 4 (WLAN): Zurück führt über den gespeicherten ATS-Settings-Rückkehrkontext zurück. Die WLAN-Modusauswahl bleibt eine eigene Aktion.
- [x] Seite 10 (Themen): Zurück führt über den ATS-Settings-Rückkehrkontext zurück; eine Theme-Auswahl wird gespeichert bzw. beim Verlassen übernommen.
- [x] Seite 17 (CPU-Profil): Zurück führt über den ATS-Settings-Rückkehrkontext zurück; eine gültige Profilwahl wird angewendet und gespeichert.
- [x] Seite 25 (Radioempfang): Zurück führt über den ATS-Settings-Rückkehrkontext zurück; die Unteroptionen bedienen Squelch, RSSI/SNR und weitere Empfangsparameter.
- [x] Seite 27 (DSP-Patches): Zurück führt über den ATS-Settings-Rückkehrkontext zurück; eine gültige Patch-Auswahl wird angewendet und gespeichert.
- [x] Seiten 13–15 (UI-Layouts): Short-Press auf Zurück führt aus der Layoutgruppe zurück zur ATS-Settings-/Hauptmenü-Einstiegsposition oder aus den getrennten FM-/AM-KW-MW-LW-Listen zur Layoutgruppe. Layoutauswahl speichert aktuell getrennte FM- bzw. AM-Layoutwerte und schließt zum Radio.
- [x] Seite 26 (Decoder-Frequenzkategorien): Zurück führt zur Decoder-Menüseite; eine Kategorie öffnet die zugehörige Presetliste.
- [x] Decoder-Presetlisten (dynamische Seiten 30–40): Zurück führt zu Seite 26 und stellt die vorherige Kategorieauswahl wieder her. Presetwahl startet das Preset.
- [x] Dateimanager (Seite 6): Long-Press im normalen Browsermodus nutzt bei aktivem Settings-Rückkehrkontext den gespeicherten Rückweg; ohne diesen Kontext wird das Menü geschlossen. Long-Press in Bearbeitungs-/Aktionsmodi bricht zunächst den jeweiligen Modus ab bzw. bestätigt den dort vorgesehenen Editierabschluss.

### Long-Press – festgestelltes Verhalten

- [x] Long-Press aus den Settings-Unterseiten 2, 4, 10, 17, 25 und 27 fällt derzeit in den allgemeinen Menü-Schließpfad und schließt das Menü zum Radio. Er verwendet nicht den Short-Press-Rückkehrkontext.
- [x] Long-Press aus den UI-Layoutseiten 13, 14 und 15 schließt derzeit ebenfalls das Menü zum Radio; er führt nicht stufenweise zur übergeordneten Layoutgruppe bzw. zum Aufrufer zurück.
- [x] Long-Press direkt auf Seite 26 schließt das Menü. Aus einer Decoder-Presetliste (Seiten 30–40) führt Long-Press dagegen zurück zu den Decoder-Kategorien auf Seite 26.
- [x] Diese unterschiedlichen Long-Press-Wege sind aktueller Legacy-Iststand, nicht automatisch ein Fehler. Ob sie exakt dem ATS Mini Dev entsprechen, bleibt bis zum direkten Referenzabgleich offen.
- [ ] Short- und Long-Press-Verhalten der Settings-Unterseiten und UI-Layouts mit der ATS-Referenz vergleichen. Keine Vereinheitlichung oder Änderung vor diesem Abgleich.
- [ ] Insbesondere die gemischte gemeinsame Allround-Layoutliste muss später ihre tatsächliche ATS-Short-/Long-Press-Semantik übernehmen; die jetzigen Seiten 13–15 sind nur der Galaxy-Iststand.

### Referenzzugriff / offene Verifikation

- [ ] Die direkte ATS-Quelldatei konnte in diesem Prüfschritt nicht anhand der angenommenen Pfade abgerufen werden (GitHub meldete für die getesteten Pfade `NOT_FOUND`; die Code-Suche lieferte für die abgefragten Bezeichner keine Treffer). Vor dem Paritätsarbeitspaket Repository-Dateibaum bzw. korrekte Quellpfade der read-only Referenz ermitteln und die tatsächlichen Dateien samt Blob-SHAs abrufen.
- [x] Galaxy-Quellbefund und bestehende Dokumentationsmatrix wurden geprüft; keine Änderung an Firmware, Menüdefinitionen oder ATS-Referenz vorgenommen.

**Verifikationsgrenze:** Statische Quellprüfung des Galaxy-Dispatchers. Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest.



## 15. Ergänzender Audit: Galaxy-eigene Settings-Kategorien und Sonderpfade

**Geprüfter Quellstand:** `firmware/galaxy-os/galaxy-os.ino`, Blob-SHA `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7`. Geprüft wurden die Settings-Dispatcher-Zweige, Rückkehr-Helfer und Long-Press-Behandlung. Diese Seiten sind Galaxy/Mini-OS-Erweiterungen und dürfen die spätere ATS-1:1-Menüstruktur nicht verändern.

### Settings-Hauptseite und Kategorien (Seite 49)

- [x] Short-Press auf eine routbare ATS-Settings-Funktion verwendet einen expliziten Adapter und setzt bei Unterseiten den Rückkehrkontext auf Seite 49 plus Auswahlposition.
- [x] Die Kategorien Storage (50), System (51), Connection (52), Radio Reception (53) und Diagnostics (54) öffnen ihre jeweiligen Unterseiten.
- [x] Short-Press auf Zurück der Seite 49 führt zum Hauptmenü und setzt die ATS-Settings-Rückkehrsperre zurück.
- [x] Long-Press auf Seite 49 führt ebenfalls zum Hauptmenü und setzt die Rückkehrsperre zurück.
- [x] Nicht routbare/Conditional-Einträge auf Seite 49 werden durch den Modell-Gate blockiert; aktuell erfolgt nur Serial-Feedback, keine sichtbare Displaymeldung.
- [ ] Die vollständige Eintragsklassifikation und sichtbare Kennzeichnung normaler PortPending-Einträge bleibt Teil des geplanten Menü-Implementierungspakets.

### Galaxy-Unterkategorien

- [x] Storage (50): Dateimanager wird mit Rückkehrkontext geöffnet; der zweite Eintrag kehrt zu Settings/Storage zurück.
- [x] System (51): CPU-Profil öffnet Seite 17 mit Rückkehrkontext; Systeminfo ist aktuell PortPending und zeigt nur Serial-Feedback; Zurück führt zurück zur Kategorie.
- [x] Connection (52): WLAN-Modus und NTP/WLAN-Zeitpfad öffnen beide Seite 4, setzen aber unterschiedliche Rückkehr-Auswahlpositionen; der dritte Eintrag führt zurück zur Kategorie.
- [x] Radio Reception (53): Drei Optionen führen mit gespeicherter Auswahlposition zu Seite 25; der vierte Eintrag führt zurück zur Kategorie.
- [x] Diagnostics (54): Boot-Log wird direkt umgeschaltet/gespeichert; der zweite Eintrag führt zurück zur Kategorie.
- [x] Der Rückkehr-Helfer löscht den aktiven Rückkehrkontext erst, wenn die Rückkehr Seite 0 (Main) oder Seite 49 (Settings) erreicht. Dadurch können mehrstufige Wege wie Kategorie → Unterseite → Kategorie → Settings korrekt fortgesetzt werden.

### Short-/Long-Press-Abweichungen und offene Fragen

- [x] Long-Press auf den Kategorien 50–54 fällt – sofern kein eigener Spezialzweig greift – in den allgemeinen Menü-Schließpfad und schließt zum Radio. Er führt nicht zurück zur Seite 49.
- [x] Dateimanager (Seite 6) ist eine Ausnahme: Im Browser-Grundmodus führt Long-Press mit aktivem Rückkehrkontext zurück zur gespeicherten Kategorie; ohne Kontext wird das Menü geschlossen. In Bearbeitungs-/Aktionsmodi wird zunächst der Modus beendet bzw. eine Editieraktion abgeschlossen.
- [x] Die vorhandene Rückkehrlogik unterscheidet damit bewusst zwischen Short-Press (stufenweiser Rückweg) und Long-Press (meist Menü schließen), aber diese Semantik ist noch nicht mit ATS Mini Dev verglichen.
- [ ] Die Galaxy-eigenen Kategorien und Zusatzseiten später separat halten bzw. außerhalb des ATS-Menübaums anbieten. Die ATS-Menüstruktur selbst muss exakt bleiben.
- [ ] Short-/Long-Press-Verhalten der ATS-Menüeinträge und Layoutauswahl erst nach vollständiger Referenzaufnahme angleichen. Galaxy-spezifische Zusatzseiten nicht als Beleg für ATS-Verhalten verwenden.

### Auditabschluss / nächste Prüfschritte

- [x] Settings-Unterseiten, Rückkehrkontext und Long-Press-Sonderfälle statisch geprüft.
- [x] Bestehende Menüprogress-Dokumentation aktualisiert; keine neue konkurrierende Matrix angelegt.
- [ ] Als nächstes verbleiben die systematische Zuordnung aller Menüeinträge zu Modell-ID, Laufzeitseite, Short-Press-Ziel, Long-Press-Wirkung und sichtbarer Rückmeldung sowie der vollständige ATS-Referenzabgleich.
- [ ] Vor jeder Codeänderung alle betroffenen Quelldateien erneut abrufen und ihre aktuellen Blob-SHAs dokumentieren.

**Verifikationsgrenze:** Statische Quellprüfung. Kein Build, keine Action, kein Flash und kein Hardwaretest.



## 16. ATS-Referenzzugriff wiederhergestellt: tatsächlicher Quellpfad gefunden

**Read-only-Referenz:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`. Der Branch wurde erneut bestätigt. Der zuvor angenommene Pfad `firmware/ats-mini/...` war falsch; die ATS-Firmware liegt im Verzeichnis `ats-mini/`.

### Erfolgreich gelesene ATS-Quelldateien

| Datei | Blob-SHA | Befund |
|---|---|---|
| `README.md` | `db690af4b447a38e50462a9b3165f6fe10ae104b` | Repository-/Projektidentität und Firmwarebeschreibung bestätigt |
| `ats-mini/ats-mini.ino` | `7e6080223c60184c54b2e540e22a1ad5b9d3bd80` | Hauptsketch, Setup und Eingabe-/Radio-Laufzeit |
| `ats-mini/Menu.h` | `2f96e589f4d90e98795c3f3f4bd938650ef6e00b` | ATS-Command-IDs, Menü-/Settings-Kommandos und Layout-IDs |
| `ats-mini/Draw.cpp` | `972dc08124caee23dd410f42ea3486fde97ddbde` | Renderer-Einstieg, Layout-Renderer und Status-Overlay |
| `ats-mini/Draw.h` | `9fb90ac4a7ad2974a957e9bb0de1fba42212fcf3` | Display-/Menü-Rendering-Schnittstellen |
| `ats-mini/Common.h` | `7c423524ead8839fcb361a19ad4a46a0f8056d33` | Gemeinsame Firmwaredefinitionen |
| `ats-mini/Utils.h` | `8db00c740121d7f69580329b8459689b7aff529f` | Generische Statusanzeige-Schnittstelle (`statusShow`, `statusTick`) |

### Gesicherte erste Referenzbefunde

- [x] Der ATS-Quellpfad wurde gefunden; die vorherige Annahme eines `firmware/ats-mini/`-Unterbaums war falsch.
- [x] ATS besitzt dedizierte Command-IDs für Hauptmenü, Settings, Decoder-Menü, Programme und RF-Monitor.
- [x] `Draw.cpp` leitet Hauptmenü, Settings, Spektrum-Menü, Decoder-Menü, Programme und RF-Monitor-Menü an denselben `drawFullScreenMenu(currentCmd)`-Renderer weiter.
- [x] Der ATS-Renderer hat ein eigenes Status-Overlay; `Utils.h` definiert dafür `statusShow()` und `statusTick()`.
- [x] Die ATS-Layout-IDs sind nicht auf FM und AM/KW/MW/LW als getrennte Menügruppen festgelegt; die Rendering-Auswahl erfolgt über einen gemeinsamen `uiLayoutIdx`. DAB Style (Index 8) ist FM-spezifisch; außerhalb FM wird TinyRadio als Alternative gezeichnet.
- [ ] Die tatsächliche Menüeintragsliste und die vollständige Short-/Long-Press-Dispatchlogik müssen noch aus den zugehörigen ATS-Quelldateien gelesen werden.
- [ ] Die exakte gemeinsame Allround-Layoutliste samt Eintragsreihenfolge, Auswahlverhalten und Rückkehrpfaden muss noch direkt aus dem ATS-Renderer/Dispatcher rekonstruiert werden.
- [ ] Den Quellbaum vollständig lokalisieren: Die verfügbaren GitHub-Dateifunktionen bieten hier keine Verzeichnisauflistung; mehrere vermutete Dateinamen/Pfade lieferten weiterhin 404. Keine ATS-Datei wurde geändert.

### Nächster Schritt

1. [ ] ATS-Quellmodule für Menürenderer und Click-/Encoder-Dispatch anhand der tatsächlichen Includes/Projektstruktur lokalisieren.
2. [ ] ATS-Menübaum und Layoutliste vollständig erfassen und gegen die bestehenden Galaxy-Matrizen abgleichen.
3. [ ] Erst nach abgeschlossenem Referenzabgleich den Galaxy-Implementierungsumfang festlegen.

**Verifikationsgrenze:** Ausschließlich statische Lesung der ATS-Referenz und Galaxy-Dokumentation. Keine Firmwareänderung, kein Build, keine Action, kein Flash und kein Hardwaretest.



## 17. ATS-Referenz: Menü- und Eingabe-Dispatcher weiter eingegrenzt

**Zusätzliche geprüfte Referenzdateien:** `ats-mini/Menu.h` (Blob-SHA `2f96e589f4d90e98795c3f3f4bd938650ef6e00b`), `ats-mini/Draw.cpp` (Blob-SHA `972dc08124caee23dd410f42ea3486fde97ddbde`), `ats-mini/ats-mini.ino` (Blob-SHA `7e6080223c60184c54b2e540e22a1ad5b9d3bd80`), `ats-mini/Utils.h` (Blob-SHA `8db00c740121d7f69580329b8459689b7aff529f`).

### Bestätigte Struktur

- [x] `Menu.h` definiert die ATS-Command-IDs für Hauptmenü, Settings, UI, Spectrum, Decoder-Frequenzen, Decoder, Programme und RF-Monitor.
- [x] Die Menü-Kommandos sind im Header als gemeinsame Command-Familien organisiert; `isMenuMode()` und `isSettingsMode()` klassifizieren die Modi.
- [x] `Draw.cpp` delegiert die Darstellung der Menü-Hauptkommandos an `drawFullScreenMenu(currentCmd)`; die Menüfamilien verwenden damit denselben Renderer-Einstieg.
- [x] `Utils.h` stellt eine generische Status-API bereit: `statusShow(line1, line2, duration)`, `statusTick(now)` und zwei Statuszeilen.
- [x] `ats-mini.ino` enthält den zentralen Firmware-Loop und ruft `clickHandler(currentCmd, shortPress)` für die normale Eingabeweiterleitung auf.
- [x] Der gemeinsame Layoutzustand wird über `uiLayoutIdx` ausgewertet. Die Layoutauswahl ist damit keine getrennte FM-/AM-Menüarchitektur; einzelne Layouts können intern bandabhängig gerendert werden.
- [x] DAB Style wird im Renderer als FM-spezifisch behandelt; außerhalb FM wird TinyRadio als Fallback dargestellt. Das ist Rendering-Verhalten, nicht der Beleg für zwei getrennte Layout-Menüs.

### Noch nicht belegte Punkte

- [ ] Die tatsächliche Definition von `drawFullScreenMenu()` wurde in `Draw.cpp` nicht gefunden; die Datei enthält den Renderer-Aufruf, nicht die Menüeintragslisten.
- [ ] Die Definition von `clickHandler()` wurde in `ats-mini.ino` nicht gefunden; dort ist nur die zentrale Aufrufstelle im Loop sichtbar.
- [ ] Die bisher geprüften naheliegenden Dateinamen für Menü-/Dispatcher-Module sind im Branch `development` nicht vorhanden. Der GitHub-Dateizugriff bietet in der aktuell verfügbaren Tool-Schnittstelle keine Verzeichnisauflistung; die Code-Suche arbeitet laut Toolbeschreibung auf dem Default-Branch und kann daher den explizit benötigten Entwicklungsbranch nicht zuverlässig abdecken.
- [ ] Deshalb sind die exakte ATS-Menüeintragsreihenfolge, die konkreten Short-/Long-Press-Aktionen und die vollständige Allround-Layoutliste weiterhin nicht als vollständig geprüft markiert.

### Konsequenz für Galaxy OS

- [x] Keine Menü- oder Layoutänderung aus Teilinformationen ableiten.
- [x] Galaxy bleibt auf `dev/first-build-preparation`; ATS bleibt ausschließlich read-only.
- [ ] Vor der Umsetzung müssen die fehlenden ATS-Dateien bzw. ein vollständiger Quellbaumzugriff verfügbar sein. Danach werden Menübaum, Layoutliste und Eingabeaktionen vollständig in die vorhandenen Matrizen übernommen.

**Verifikationsgrenze:** Statische Quellprüfung und Dokumentation. Kein Firmwarecode geändert, kein Build, keine Action, kein Flash und kein Hardwaretest.



## 18. ATS-Quellbaum gefunden – Menüdefinition und Dispatch eindeutig lokalisiert

**Wichtige Korrektur zu Abschnitt 17:** Der vollständige Verzeichniszugriff ist jetzt über die GitHub-Contents-API möglich. Die zuvor als fehlend bezeichneten Definitionen liegen nicht in separaten `Menu.cpp`-/`DrawMenu.cpp`-Dateien, sondern in `ats-mini/Menu_german.cpp.src` (deutsche Sprachvariante) bzw. `ats-mini/Menu_english.cpp.src`. Damit sind die Menülisten, der Dispatcher und der Fullscreen-Renderer nun direkt prüfbar.

**Referenzdatei:** `ats-mini/Menu_german.cpp.src`, Branch `development`, Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`, 2745 Zeilen. Englische Variante ebenfalls geprüft: `ats-mini/Menu_english.cpp.src`, Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.

### ATS-Menübaum (deutsche Labels und tatsächliche Reihenfolge)

**Hauptmenü – 23 Einträge (Index 0–22):**
1. LAUTSTÄRKE
2. KEYPAD
3. BAND
4. MODULATION
5. BFO
6. STEPS
7. SUCHE
8. SCANNEN
9. SPEICHER
10. RAUSCHSPERRE
11. BANDBREITE
12. FREQUENZ-LINE
13. AGC/DÄMPFUNG
14. AUTO-LAUTSTÄRKE
15. SOFT-MUTE
16. DUAL RX
17. VFO A/B
18. VHF SPEKTRUM
19. ALL BAND SPEKTRUM
20. UI LAYOUTS
21. PROGRAMME
22. EINSTELLUNGEN
23. ZURÜCK

**Programme – 9 Einträge:**
1. DECODER
2. RF-MONITOR
3. CW TRAINER
4. HF BANDMONITOR
5. FM-DX
6. EiBi ON AIR
7. WETTERBERICHT
8. MONDKALENDER
9. ZURÜCK

**Decoder – 7 Einträge:**
1. ZURÜCK
2. DECODER-FREQUENZEN
3. CW-DECODER
4. RTTY-DECODER
5. FT8 ORIGINAL
6. FT8 WATERFALL
7. NAVTEX

**RF-Monitor – 4 Einträge:**
1. RF-WATERFALL
2. SIGNALHISTORIE
3. BANDMONITOR
4. ZURÜCK

**Spektrum – 2 Einträge:**
1. VHF SPEKTRUM
2. Gesamtes Bandspektrum

**Decoder-Frequenzkategorien – 12 Einträge:**
CW; FT8; FT4; RTTY; DWD / Pinneberg; NCDXF-Baken; Zeitzeichen; Kurzwellen-Rundfunk; SSB-QSO; Signal / Datenfunk; CB-Funk; NAVTEX.

**Einstellungen – 22 Einträge, einschließlich dynamischem Diagnose-Label:**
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
16. Update Firnware (ATS-Originalschreibweise)
17. USB PORT
18. TCP PORT
19. BLUETOOTH
20. WLAN-VERBINDUNG
21. ÜBER
22. DIAGNOSE-LOG (Label wechselt zwischen EIN/AUS)

### Gemeinsames Layout-Menü – verbindliche Referenz

Die ATS-Quelle besitzt **eine gemeinsame UI-Layout-Auswahl** mit einem einzigen Index `uiLayoutIdx` und einer einzigen Liste `uiLayoutDesc`. Sie ist nicht in FM- und AM/KW/MW/LW-Menüs getrennt.

Die elf Einträge in exakter Indexreihenfolge (0–10):
0. Original
1. S-Meter
2. NewUI
3. Waterfall
4. Clean
5. TEF6686
6. TinyRadio
7. HJB
8. DAB
9. Neon Bars
10. phys1cs

DAB (Index 8) wird beim Rendern bandabhängig behandelt: Bei FM wird DAB Style gezeichnet, bei Nicht-FM wird TinyRadio als Fallback dargestellt. Das erzeugt keine zweite Layoutliste. Der Standardwert im geprüften Quellstand ist `uiLayoutIdx = 10` (phys1cs).

### Dispatcher und Bedienlogik – bestätigte Regeln

- [x] Hauptmenü-Rotation: `doMenu(scrollDirection * enc)`; Auswahl läuft über `clickMenu(menuIdx, shortPress)`.
- [x] Programme, RF-Monitor, Decoder und Spektrum besitzen jeweils eigene Auswahlindizes; Rotation läuft über `doSideBar()`.
- [x] Programme-Auswahl öffnet Decoder/RF-Monitor-Untermenüs oder die jeweiligen Funktionen; Zurück führt zum Hauptmenü.
- [x] Decoder-Auswahl: Zurück führt zu Programme; Decoder-Frequenzen öffnet die Kategorien; CW/RTTY/FT8 Original/FT8 Waterfall/NAVTEX öffnen die jeweiligen Decoder-UIs.
- [x] RF-Monitor-Auswahl öffnet Waterfall, Signal History oder Band Monitor; Zurück führt zu Programme.
- [x] Einstellungen: Index 0 ist Zurück zum Hauptmenü; andere Einträge werden über `clickSettings()` geroutet.
- [x] Hauptmenü `VFO A/B` unterscheidet Short Press (aktuellen VFO in den anderen kopieren) und Long Press (VFO umschalten und gespeicherten Zustand wiederherstellen).
- [x] Die übrigen in `clickMenu()` erkennbaren Aktionen sind anhand der Command-Routen zugeordnet: Lautstärke, Keypad, Band, Modulation, BFO, Steps, Suche, Scan, Speicher, Squelch, Bandbreite, Frequenz-Eingabe, AGC/ATT, AVC, Soft-Mute, Dual RX, Spectrum, Layouts, Programme, Settings und Zurück.
- [ ] Die komplette Long-Press-Semantik aller Menüpunkte ist noch nicht separat als Matrix erfasst. Der Parameter `shortPress` wird im Menüdispatcher insbesondere an VFO A/B weitergereicht; für eine vollständige Aussage müssen die Button-/Long-Press-Verzweigungen im Hauptloop und die betroffenen Funktionshandler gemeinsam ausgewertet werden.
- [ ] Decoder-Frequenzkategorien und Presetlisten benötigen noch einen eigenen vollständigen Rücksprung-/Short-/Long-Press-Abgleich.

### Renderer-Verhalten

- [x] Ein gemeinsamer `drawFullScreenMenu(cmd)` rendert Hauptmenü, Einstellungen, Spectrum, Decoder, Programme und RF-Monitor.
- [x] Drei Menüzeilen sind gleichzeitig sichtbar; ausgewählte Zeile wird mit Rahmen hervorgehoben.
- [x] Positionszähler und vertikale Scrollanzeige sind vorhanden.
- [x] Footer zeigt Drehen zum Wählen und Klick zum Bestätigen.
- [x] Status-Overlay wird nach dem gemeinsamen Menü-Renderer gezeichnet.

### Nächste Schritte

1. [ ] Short-/Long-Press-Verhalten im Hauptloop vollständig gegen `clickHandler()` und die Menühandler abgleichen.
2. [ ] ATS-Layoutliste und Menübaum strukturell gegen Galaxy-OS-Matrizen vergleichen; dabei ATS-Originalfunktionen und spätere Erweiterungen klar trennen.
3. [ ] Rücksprungverhalten für Decoder-Frequenzkategorien und Presetlisten vollständig nachweisen.
4. [ ] Erst danach den zusammenhängenden Galaxy-Umsetzungsumfang festlegen.

**Verifikationsgrenze:** ATS-Referenz und Galaxy-Dokumentation statisch gelesen. Noch keine Galaxy-Firmware geändert, kein Build, keine Action, kein Flash und kein Hardwaretest.



## 19. Erster direkter ATS ↔ Galaxy-Abgleich: UI-Layouts und Strukturabweichung

**Galaxy-Quellen erneut gelesen:** `firmware/galaxy-os/src/menus/MenuModelDefinitions.h` (Blob-SHA `e1bbcf9c597e1c5d7000c27bd9774f20d8b84ab5`) und `firmware/galaxy-os/src/menus/MenuModelCatalog.h` (Blob-SHA `b1cf1d1c5f50f0ca0c3cdd441771a66d7cff11f9`). ATS-Referenz: `Menu_german.cpp.src`, Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.

### Bestätigte strukturelle Abweichung

- [x] ATS besitzt genau eine Layoutliste mit elf Einträgen: Original, S-Meter, NewUI, Waterfall, Clean, TEF6686, TinyRadio, HJB, DAB, Neon Bars, phys1cs.
- [x] Galaxy besitzt derzeit ein vorgeschaltetes Menü `UI LAYOUTS` mit zwei getrennten Untergruppen `UKW / FM` und `LW / MW / KW`.
- [x] Galaxy FM-Untergruppe enthält: DAB Style, TEF6686 FM Version, Decoder, Live FFT Waterfall.
- [x] Galaxy AM/KW/MW/LW-Untergruppe enthält: HJB, Decoder/Wasserfall, TinyRadio, TEF6686 KW/MW/LW.
- [x] Diese Galaxy-Auswahl ist nicht 1:1 die ATS-Liste und die Gruppierung weicht ausdrücklich von der ATS-Struktur ab.
- [x] ATS-DAB-Einschränkung ist eine interne Renderentscheidung bei gemeinsamem Layoutindex (FM: DAB Style; Nicht-FM: TinyRadio-Fallback), kein Grund für getrennte Layout-Auswahllisten.

### Umsetzungskonsequenz – noch nicht ausgeführt

- [ ] Galaxy-Menü muss auf eine gemeinsame Layoutauswahl in ATS-Reihenfolge umgestellt werden.
- [ ] Vorhandene Galaxy-Layouts dürfen nicht blind gelöscht werden: jedes vorhandene Rendering muss einem ATS-Layout zugeordnet, als Galaxy-Erweiterung gekennzeichnet oder als nicht ATS-paritätisch dokumentiert werden.
- [ ] Insbesondere TEF6686-FM/KW-MW-LW-Varianten und Decoder-/Waterfall-Ansichten benötigen eine bewusste Zuordnung; Namensähnlichkeit reicht nicht.
- [ ] Auswahlverhalten muss einen gemeinsamen persistenten Layoutindex und bandabhängige Renderer-Regeln sauber abbilden, ohne bestehende Radiozustände zu beschädigen.

### Weitere bereits sichtbare Abgleichpunkte

- Galaxy-Deklarationen enthalten für ATS-Hauptmenü, Programme, Decoder und RF-Monitor jeweils passende Eintragszahlen; diese Zählgleichheit beweist jedoch noch keine identische Beschriftung, Reihenfolge, Command-Wirkung oder Navigation.
- Galaxy-Spectrum-Liste enthält einen eigenen Zurück-Eintrag, während ATS-Referenzarray `spectrumMenu[]` nur die beiden Spectrum-Aktionen enthält. Rücksprungverhalten muss daher separat über die umgebende Bedienlogik abgebildet werden.
- Galaxy-Einstellungen enthalten die 22 ATS-Einträge und hängen anschließend fünf Galaxy-spezifische Kategorien an. Die ATS-Liste endet bei DIAGNOSE-LOG; die Erweiterungen dürfen die ATS-Reihenfolge nicht verschieben.
- Galaxy-Diagnose-Log ist als Conditional modelliert. ATS zeigt an dieser Stelle einen umschaltbaren Status `DIAG-LOG: EIN/AUS`; die ATS-Funktion selbst schaltet `webDiagEnabled` um und speichert die Einstellung. Galaxy muss diese konkrete Semantik separat abgleichen.

**Status:** Direkter Strukturvergleich begonnen. Keine Firmwareänderung. Nächster Fokus bleibt vollständige Eingabe-/Rücksprungmatrix und anschließend Eintrag-für-Eintrag-Abgleich aller Menüfamilien.


## 20. Eingabe- und Decoder-Frequenznavigation: ATS-Referenz gegen Galaxy

**Erneut geprüfte Quellen (statische Prüfung):**
- ATS `ats-mini/Menu_german.cpp.src`, Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- ATS `ats-mini/ats-mini.ino`, Blob-SHA `7e6080223c60184c54b2e540e22a1ad5b9d3bd80`.
- Galaxy `firmware/galaxy-os/galaxy-os.ino`, Blob-SHA `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7`.
- Galaxy `MenuModelDefinitions.h`, Blob-SHA `e1bbcf9c597e1c5d7000c27bd9774f20d8b84ab5`.

### ATS: bestätigte Short-/Long-Press-Semantik

- [x] Hauptmenü-Aufruf geht über `clickMenu(menuIdx, shortPress)`; die Menüauswahl selbst wird bei Rotation über `doMenu(scrollDirection * enc)` verändert.
- [x] Im Hauptmenü ist `VFO A/B` der explizit bestätigte Short-/Long-Press-Sonderfall: kurzer Druck kopiert den aktuellen VFO-Zustand in den anderen VFO; langer Druck wechselt den VFO und stellt dessen gespeicherten Zustand wieder her.
- [x] Die übrigen Hauptmenüeinträge öffnen ihre jeweiligen Aktionen/Unterseiten; `clickMenu()` setzt dafür zunächst `currentCmd = CMD_NONE` und schaltet dann anhand des ausgewählten Kommandos.
- [x] Die Programme-, Decoder- und RF-Monitor-Listen werden über ihre eigenen Auswahlindizes bedient. Ihre Menühandler erhalten keinen `shortPress`-Parameter; ein Long-Press-Sonderverhalten dieser Listen ist im geprüften Handler nicht definiert.
- [x] Decoder-Frequenzseite besitzt dagegen eine explizite Long-Press-Rücksprungbehandlung im Hauptloop: Long Press ruft `decoderFrequencyBack()` auf.
- [x] Decoder-UIs besitzen eigene Long-Press-Exit-Pfade (FT8, Amberwave, CW, NAVTEX, RTTY, WEFAX). Diese sind keine Long-Press-Regeln für die Decoder-Menüliste selbst.
- [ ] Die vollständige Behandlung des physischen Encoder-Events vor Eintritt in diese Handler muss bei Bedarf noch mit dem Button-Treiber abgeglichen werden; die hier dokumentierten Aussagen beziehen sich auf die ATS-Anwendungslogik.

### ATS: Decoder-Frequenznavigation vollständig aus Handler abgeleitet

1. Öffnen aus dem Decoder-Menü: `decoderFrequencyOpen()` stellt zunächst eine eventuell aktive Vorschau zurück, setzt Kategorie und Preset auf Index 0, deaktiviert die Presetansicht und öffnet `CMD_DECODER_FREQUENCIES`.
2. Drehen in der Kategorienansicht: ändert `decoderCategoryIndex` innerhalb der verfügbaren Kategorien.
3. Kurzer Druck in der Kategorienansicht: öffnet die Presetliste der ausgewählten Kategorie und setzt deren Auswahl auf Index 0.
4. Drehen in der Presetansicht: ändert den Presetindex, setzt die zuletzt abgestimmte Auswahl zurück und startet die Verzögerung für die Vorschau neu.
5. Nach 2 Sekunden ohne weitere Auswahlbewegung kann `decoderFrequencyTick()` das Preset vorhören/abstimmen. Dabei wird der ursprüngliche VFO-/BFO-Zustand gesichert und bei Bedarf wiederhergestellt.
6. Kurzer Druck in der Presetansicht: stellt bei Bedarf das ausgewählte Preset ein, übernimmt die Vorschau und startet den zum Preset gehörenden Decoder (CW, FT8/FT4, RTTY, NAVTEX oder WEFAX).
7. Long Press / Back in der Presetansicht: stellt die Vorschau zurück und kehrt zur Kategorienansicht zurück.
8. Long Press / Back in der Kategorienansicht: stellt die Vorschau zurück und kehrt zum Decoder-Menü zurück.

**Wichtig:** Der Preset-Klick startet nicht bloß eine Frequenzübernahme. Er kann direkt den zugeordneten Decoder öffnen. Die verzögerte Vorschau und das Zurücksetzen des ursprünglichen Funkzustands gehören zur ATS-Funktion und dürfen bei einer späteren Portierung nicht verloren gehen.

### Galaxy: vorhandene Navigation und Abweichungen

- [x] Galaxy besitzt ebenfalls eine Kategorienseite (Page 26) und dynamische Preset-Unterseiten (Pages 30+). Die Kategorienrotation und Presetrotation sind getrennt.
- [x] Galaxy Kategorien-Back führt zurück zum Decoder-Menü (Page 47); Kategorienauswahl öffnet die zugehörige Preset-Unterseite.
- [x] Galaxy Preset-Back führt zurück zur Kategorienseite und stellt die Kategorieauswahl wieder her.
- [x] Galaxy Preset-Klick verwendet `startDecoderPreset()` und die bestehende FTX-Vorschau-/Commit-Logik; die genaue Funktionsgleichheit mit ATS muss pro Presetklasse geprüft werden.
- [ ] Galaxy-Seiten 30+ und die ATS-Presetdaten müssen vollständig Kategorie für Kategorie auf Eintragszahl, Reihenfolge, Label, Frequenz, Modulation, Decoderzuordnung und Rücksprung geprüft werden.
- [ ] Insbesondere ist zu prüfen, ob alle ATS-Kategorien und Presets in Galaxy vorhanden sind und ob die ATS-Vorschauzeit sowie vollständige Wiederherstellung des Funkzustands gleichwertig abgebildet sind.
- [ ] Die Galaxy-Long-Press-Behandlung auf Page 26 und den Preset-Unterseiten ist noch gesondert gegen ATS zu verifizieren; die hier gelesenen Galaxy-Rotations-/Click-Zweige belegen zunächst die Short-Press-Navigation.

### Umsetzungsrelevante Folgerungen – noch keine Firmwareänderung

- [ ] VFO A/B ist eine konkrete fehlende ATS-Funktion in Galaxy und muss später inklusive Short-/Long-Press und Zustandswiederherstellung portiert werden.
- [ ] Decoder-Frequenzlisten sind keine einfache statische Untermenüfolge. Vorschau, Commit, Decoderstart und zweistufiges Back-Verhalten sind Teil der Referenzsemantik.
- [ ] Die Galaxy-Liste muss die ATS-Kategorie-/Presetstruktur vollständig übernehmen, ohne die vom Nutzer festgelegte Ausnahme für Decoder-Ersatzmarker zu verletzen.
- [ ] Kein Decoder-Ersatzmarker (CW, RTTY, NAVTEX und weitere Nicht-FT8-Decoder) wird in diesem Audit als gewöhnliche fehlende Menüfunktion behandelt oder vorzeitig implementiert.

**Verifikationsgrenze:** Beide Quellstände und die Menü-/Navigationshandler wurden statisch gelesen. Es wurden keine Firmwaredateien geändert, kein Build und keine GitHub Action gestartet und kein Gerät getestet.


## 21. Vollständiger Decoder-Preset-Abgleich: ATS gegen Galaxy

**Geprüfte Quelldateien und Blob-SHAs:**
- ATS `ats-mini/src/radio/DecoderFrequencyList.h`: vollständiger Inhalt über GitHub API gelesen (Dateiinhalt als Referenz; der Blob-SHA wird im nächsten Quellenindex ergänzt, sobald die Datei über den Datei-Endpunkt abgerufen ist).
- ATS `ats-mini/Menu_german.cpp.src`: `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb` (Einbindung der Decoderliste und Navigation).
- Galaxy `firmware/galaxy-os/src/radio/DecoderFrequencyList.h`: `998250aeedb90f0b7ef219bbcd57b0318ce1ff6c`.
- Galaxy `firmware/galaxy-os/galaxy-os.ino`: `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7` (Kategorie-Start/-Größen und Bedienpfade).

### Umfang und Kategorien

| ATS-Kategorie (Reihenfolge) | ATS-Presets | Galaxy-Presets | Befund |
|---|---:|---:|---|
| CW | 9 | 9 | Anzahl identisch |
| FT8 | 10 | 10 | Anzahl identisch; bestehender FT8-Pfad erhalten |
| FT4 | 8 | 8 | Anzahl identisch |
| RTTY | 5 | 5 | Frequenzliste vorhanden; Decoder bleibt Ersatzplanung |
| DWD / Pinneberg | 9 | 9 | Anzahl identisch |
| NCDXF-Baken | 5 | 5 | Anzahl identisch |
| Zeitzeichen | 6 | 6 | Anzahl identisch |
| Kurzwellen-Rundfunk | 8 | 8 | Anzahl identisch |
| SSB-QSO | 7 | 7 | Anzahl identisch |
| Signal / Datenfunk | 10 | 5 | Galaxy hat 5 Einträge weniger |
| CB-Funk | 2 | 2 | Anzahl identisch |
| WEFAX | 16 | 0 | Kategorie fehlt in Galaxy |
| NAVTEX | 3 | 0 | Kategorie fehlt in Galaxy |

- [x] ATS: 13 Kategorien, 98 Presets.
- [x] Galaxy: 11 Kategorien, 74 Presets.
- [x] Die beiden vorhandenen FT8-Presetgruppen sowie FT4 sind in der Anzahl deckungsgleich.
- [x] Die Kategorien CW, RTTY, DWD, NCDXF, Zeitzeichen, Kurzwelle, SSB-QSO und CB stimmen in der Anzahl überein.
- [ ] Bei allen zahlenmäßig gleichen Kategorien sind Label, Frequenz, Modulation und Reihenfolge noch feldweise zu vergleichen; gleiche Anzahl ist kein Nachweis identischer Daten.
- [ ] Signal / Datenfunk: die fünf fehlenden Galaxy-Einträge exakt identifizieren.
- [ ] WEFAX und NAVTEX als Frequenz-/Presetgruppen bewerten und gegebenenfalls in der Menüstruktur berücksichtigen, ohne die dazugehörigen Decoder vorzeitig zu portieren.

### Decoder-Ersatzplanung – ausdrücklich getrennt

Die ATS-Liste ordnet Presets den Decoderarten CW, FT8, FT4, RTTY, WEFAX und NAVTEX zu. Galaxy kennt in seiner Presetstruktur derzeit nur `None`, `CW`, `FT8` und `FT4`.

- FT8 Original und FT8 Waterfall bleiben bestehen.
- Alle Nicht-FT8-Decoder bleiben gemäß Nutzerentscheidung Ersatz-/Neuentwicklungsumfang; insbesondere werden CW, RTTY, WEFAX und NAVTEX nicht durch bloßes Ergänzen von Presetdaten als funktionsfähig ausgegeben.
- Frequenzlisten und Decoderimplementierungen sind getrennte Ebenen: Ein Preset kann als Empfangsfrequenz angezeigt und ausgewählt werden, ohne einen nicht vorhandenen Decoder zu starten.
- Vor einer späteren Ergänzung muss die Startlogik ausdrücklich verhindern, dass ein Nicht-FT8-Preset versehentlich einen nicht vorhandenen oder falschen Decoderpfad aufruft.

### Weitere Funktionsabweichung: Vorschauverhalten

- ATS wartet nach Auswahlbewegung in der Presetliste **2 Sekunden**, sichert den ursprünglichen VFO-/BFO-Zustand, stimmt das ausgewählte Preset zur Vorschau ab und stellt den Zustand bei Back wieder her.
- Galaxy verwendet für die Decoder-Presetvorschau die gemeinsame Encoder-Settle-Zeit `kEncoderTuneSettleMs`; die Vorschau bleibt ausdrücklich vom Decoderstart getrennt.
- [ ] Die tatsächliche Zeitkonstante von `kEncoderTuneSettleMs` muss gegen die ATS-2-Sekunden-Vorgabe geprüft werden.
- [ ] Die Wiederherstellung muss für VFO, Bandzustand, BFO, Modulation, Bandbreite und Step feldweise verglichen werden.
- [ ] Galaxy-Presetstart muss für jede Decoderart auf sichere Behandlung geprüft werden; der aktuelle Enum enthält keine RTTY-/WEFAX-/NAVTEX-Decoderarten.

### Ergebnis und nächster Prüfblock

**Befund:** Die Galaxy-Presetliste ist nicht 1:1 vollständig. Es fehlen zwei ATS-Kategorien (WEFAX und NAVTEX) und fünf Einträge in Signal / Datenfunk. Die übrigen elf Kategorien stimmen zunächst nur in der Anzahl überein; Datenidentität ist noch offen.

**Noch keine Firmwareänderung.** Nächster Schritt ist der feldweise Vergleich der vorhandenen 74 Galaxy-Presets gegen die entsprechenden ATS-Einträge sowie die Prüfung der Preview-/Restore-Funktionen. Danach erst wird die nötige, sichere Umsetzung festgelegt.

**Verifikationsgrenze:** Statische Quelltextprüfung. Kein Build, keine GitHub Action und kein Gerätetest.


## 22. Korrektur der Decoder-Preset-Zählung und neuer Frequenzwunsch

Die vertiefte Prüfung der tatsächlichen Array-Grenzen hat einen Zählfehler in Abschnitt 21 offengelegt. Die korrekten Werte lauten:

- ATS-Preset-Array: **98 Einträge** (`cecaa1ef00b16944f0abae0171d5a5a881c86f11`).
- Galaxy-Preset-Array: **75 Einträge** (`998250aeedb90f0b7ef219bbcd57b0318ce1ff6c`).
- Galaxy-Kategorien-Konfiguration: `kDecoderCategoryCount = 11`; die konfigurierten Größen summieren sich aber nur auf **74** (`kDecoderCategorySize = {9, 10, 8, 5, 9, 5, 6, 8, 7, 5, 2}`).
- Die letzte Kategorie beginnt bei Index 72 und umfasst laut Konfiguration nur Indizes 72 und 73. Das Preset an Index 74 (`CB KANAL 25`, 27245 kHz AM) liegt damit außerhalb der konfigurierten Kategorien und ist über diese Navigation nicht erreichbar.
- Die bisherige Aussage „Galaxy hat 74 Presets“ war als Array-Anzahl falsch. Richtig ist: 75 im Array, davon nur 74 durch die aktuelle Kategorienkonfiguration erreichbar.

### Screenshot-Frequenz 4724 kHz USB

Der Nutzer hat einen Screenshot mit folgender Angabe bereitgestellt:
- **4724 kHz (USB)**
- Bezeichnung im Screenshot: **U.S. Air Force High Frequency Global Communications System (HFGCS)**

Quellabgleich:
- ATS-Presetliste: kein Eintrag mit 4724 kHz.
- Galaxy-Presetliste: kein Eintrag mit 4724 kHz.
- Nahe vorhandene Einträge sind 4583 kHz USB (Pinneberg DDK 2) und 4625 kHz USB (UVB-76); keiner davon ist 4724 kHz.
- [ ] Die vollständige vom Nutzer gewünschte HFGCS-Frequenzgruppe als zusätzliche Presets in **Signal / Datenfunk** aufnehmen:
  - `4724 kHz USB` – `HFGCS Night` (im Nutzerscreenshot ausdrücklich gezeigt)
  - `8992 kHz USB` – `HFGCS`
  - `11175 kHz USB` – `HFGCS Day`
  - `15016 kHz USB` – `HFGCS`
- [ ] Vor Aufnahme jede Frequenz und die jeweilige Tag-/Nachtzuordnung unabhängig anhand aktueller, belastbarer Frequenzreferenzen prüfen. Die Screenshot-Angabe belegt unmittelbar nur 4724 kHz USB und die dortige HFGCS-Beschriftung; sie belegt weder die drei weiteren Frequenzen noch eine aktuell aktive Aussendung.

### Nutzerentscheidung zur Frequenzübernahme

- [x] Nutzer wünscht ausdrücklich, die zusätzlichen ATS-Mini-Frequenzen in Galaxy OS zu übernehmen.
- [x] Die ATS-WEFAX- und NAVTEX-Frequenzgruppen sollen ebenfalls in der Frequenzlisten-/Kategorienstruktur berücksichtigt werden.
- [x] Die Frequenzlisten-Erweiterung bleibt strikt getrennt von der Decoder-Neuentwicklung. Nicht-FT8-Decoder werden nicht dadurch als implementiert markiert, dass ihre Frequenz-Presets ergänzt werden.
- [ ] Vor Umsetzung: ATS- und Galaxy-Presets feldweise abgleichen (Name, Frequenz, Modulation, Bandbreite, Decoderkennung), Kategoriegrenzen korrigieren und die vollständige ATS-Struktur abbilden.
- [ ] Danach als zusammenhängendes Änderungspaket die ATS-Presets übernehmen, die Galaxy-Kategorienavigation auf die vollständige Anzahl erweitern, den derzeit nicht erreichbaren CB-Kanal 25 einordnen und alle vier gewünschten HFGCS-Presets (4724, 8992, 11175 und 15016 kHz USB) ergänzen.

**Zusätzlicher Befund:** Galaxy verwendet ebenfalls `kEncoderTuneSettleMs = 2000`; die reine Vorschauverzögerung entspricht damit zeitlich der ATS-Vorgabe von zwei Sekunden. Die vollständige Zustandswiederherstellung ist weiterhin separat zu prüfen.

**Verifikationsgrenze:** Statische Quelltextprüfung und Vergleich mit dem vom Nutzer bereitgestellten Screenshot. Keine Firmwaredatei geändert, kein Build, keine GitHub Action und kein Gerätetest.


## 23. Sitzungsübergabe – Menü-/Decoder-Preset-Audit (22.12.2026)

### Repository- und Branch-Sicherung
- Repository: `firetvstick2k2-afk/Galaxy-OS`
- Arbeitsbranch: `dev/first-build-preparation`
- Branch-HEAD bei Übergabe: `87cd7b709bc0800ff30447142fcca559153511a4`
- ATS-Referenz bleibt ausschließlich lesend: `firetvstick2k2-afk/ats-mini-dev`, Branch `development`.
- `main` wurde nicht verändert.
- Vor dieser Dokumentationsänderung wurden Branch, aktueller Dokumentinhalt und Blob-SHA erneut abgerufen.

### Erledigter Auditstand
- [x] ATS-Originalquellen und die echten Menümodule `.cpp.src` gefunden und gelesen.
- [x] ATS-Menübaum, Untermenüs, gemeinsame Listenansicht und gemeinsame UI-Layoutliste dokumentiert.
- [x] Galaxy-Menübaum und bestehende Abweichungen inventarisiert.
- [x] Decoder-Frequenz-Presetdateien beider Projekte vollständig abgerufen.
- [x] Array-Zählung korrigiert: ATS 98, Galaxy 75; Galaxy-Kategorienavigation erreicht derzeit nur 74.
- [x] Nicht erreichbares Galaxy-Preset identifiziert: `CB KANAL 25`, 27245 kHz AM, Array-Index 74.
- [x] Nutzerwunsch zur Übernahme der zusätzlichen ATS-Frequenzen einschließlich WEFAX und NAVTEX festgehalten.
- [x] Screenshot-Frequenz 4724 kHz USB mit beiden Presetdateien abgeglichen: nicht vorhanden.
- [x] Die gewünschte HFGCS-Gruppe mit vier Frequenzen in `Signal / Datenfunk` vorgemerkt: 4724, 8992, 11175 und 15016 kHz, jeweils USB.
- [x] 2000-ms-Vorschauzeit in Galaxy gegen ATS (2 Sekunden) geprüft; Zeitwert stimmt überein.

### Offene Arbeiten – in dieser Reihenfolge
1. [ ] ATS- und Galaxy-Presets feldweise vergleichen: Label, Frequenz, Modulation, Bandbreite, Decoderkennung und Reihenfolge. Gleiche Anzahl allein genügt nicht.
2. [ ] ATS-Kategorien und -Grenzen vollständig aus der Referenz rekonstruieren; insbesondere Signal / Datenfunk, WEFAX und NAVTEX.
3. [ ] Decoder-Frequenz-Vorschau und Restore-Zustand in Galaxy vollständig gegen ATS prüfen (VFO, Band, BFO, Modulation, Bandbreite, Step und Rücksprung).
4. [ ] Sichere Trennung zwischen Preset-Tuning und Decoderstart festlegen. FT8 Original und FT8 Waterfall bleiben erhalten; alle Nicht-FT8-Decoder bleiben Ersatz-/Neuentwicklungsumfang.
5. [ ] Danach ein zusammenhängendes Firmwarepaket planen: ATS-Presets ergänzen, Kategorienavigation korrigieren, CB Kanal 25 erreichbar machen und die komplette HFGCS-Gruppe (4724 / 8992 / 11175 / 15016 kHz USB) aufnehmen.
6. [ ] Erst nach abgeschlossenem Menü-/Preset-Audit die weiteren Menüfamilien und Short-/Long-Press-Abweichungen fertig vergleichen.
7. [ ] Nach Abschluss der Menügrundlage später zum umfassenden Memory-/Worker-/Lifecycle-Audit zurückkehren; kein vorgezogener Wechsel in diese Phase.

### HFGCS – Frequenzwunsch
- Screenshot-Angabe: 4724 kHz USB, Beschriftung „U.S. Air Force High Frequency Global Communications System (HFGCS)“.
- Beide geprüften Presetdateien enthalten 4724 kHz nicht.
- Gewünschte Presets und kurze Listenbezeichnungen, jeweils Kategorie `Signal / Datenfunk`:
  - `4724 kHz USB` – `HFGCS Night`
  - `8992 kHz USB` – `HFGCS`
  - `11175 kHz USB` – `HFGCS Day`
  - `15016 kHz USB` – `HFGCS`
- Der Nutzer hat ausdrücklich die Aufnahme aller vier Frequenzen gewünscht; es soll **nicht** bei 4724 kHz allein bleiben.
- 4724 kHz samt HFGCS-Beschriftung stammt aus dem Nutzerscreenshot. Die drei weiteren Frequenzen wurden im Gespräch als HFGCS-Vorschläge benannt. Vor Firmware-Implementierung alle vier Einträge und insbesondere die Day-/Night-Zuordnung unabhängig verifizieren. Keine Aussage über eine aktuell aktive Aussendung treffen.

### Arbeitsregeln und Verifikationsgrenze
- Ausschließlich `dev/first-build-preparation`; ATS-Referenz nur lesend; `main` bleibt unangetastet.
- Vor jeder Dateiänderung Repository, Branch, aktuellen Inhalt und Blob-SHA prüfen.
- Änderungen und neue Ideen in dieser bestehenden Markdown-Dokumentation fortführen; keine konkurrierende zweite Menü-Inventardatei anlegen.
- Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests eigenständig starten.
- Bisherige Arbeit in diesem Audit: Dokumentation und statische Quelltextprüfung. Keine Firmwaredatei geändert; kein Build und kein Gerätetest durchgeführt.

### Einstieg für die nächste Sitzung
Zuerst die beiden Presetdateien erneut mit den oben dokumentierten Blob-SHAs abrufen und den feldweisen Vergleich vervollständigen. Dabei die ATS-Referenz nicht verändern. Erst wenn die komplette Zuordnung samt Kategoriegrenzen nachvollziehbar ist, das gebündelte Firmware-Änderungspaket vorbereiten.


## 24. Feldweiser Decoder-Preset-Audit und Navigation – 22.12.2026

**Erneut frisch abgerufene Quellen (statische Prüfung):**

| Repository / Datei | Branch | Blob-SHA |
|---|---|---|
| Galaxy `firmware/galaxy-os/src/radio/DecoderFrequencyList.h` | `dev/first-build-preparation` | `998250aeedb90f0b7ef219bbcd57b0318ce1ff6c` |
| ATS `ats-mini/src/radio/DecoderFrequencyList.h` | `development` | `cecaa1ef00b16944f0abae0171d5a5a881c86f11` |
| Galaxy `firmware/galaxy-os/galaxy-os.ino` | `dev/first-build-preparation` | `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7` |
| Galaxy `firmware/galaxy-os/src/radio/BandManager.h` | `dev/first-build-preparation` | `ef827d8c8545727a45cf893c757dfee3f55bef55` |
| Galaxy `firmware/galaxy-os/src/radio/BandManager.cpp` | `dev/first-build-preparation` | `52edc2d13dc94ce1829595a43fed1479721574f7` |
| Galaxy `firmware/galaxy-os/src/radio/RadioCore.cpp` | `dev/first-build-preparation` | `bc8f5c9ccbd97979573ca034f7e8b189cf02ed76` |
| ATS `ats-mini/Common.h` | `development` | `7c423524ead8839fcb361a19ad4a46a0f8056d33` |
| ATS `ats-mini/Menu_german.cpp.src` | `development` | `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb` |

### 24.1 Vollständige Array- und Kategorienstruktur

- [x] ATS-Array enthält 98 Presets und 13 Kategorien.
- [x] Galaxy-Array enthält 75 Presets.
- [x] Die ATS-Kategorien beginnen bei den Indizes 0, 9, 19, 27, 32, 41, 46, 52, 60, 67, 77 und 79; NAVTEX beginnt bei 95.
- [x] ATS Signal / Datenfunk umfasst 10 Presets (Index 67–76), CB umfasst 2 (77–78), WEFAX 16 (79–94), NAVTEX 3 (95–97).
- [x] Galaxy besitzt derzeit sechs Signal-/Datenfunk-Einträge (Index 67–72) und zwei CB-Einträge (73–74). Es fehlen daher vier ATS-Signal-/Datenfunk-Presets: Russia PIP Day 5448 kHz, Russia PIP Night 3756 kHz, Russia Squeaky Day 5367 kHz und Russia Squeaky Night 3364 kHz.
- [x] WEFAX (16) und NAVTEX (3) fehlen im Galaxy-Array vollständig.

### 24.2 Korrigierter Befund: Galaxy-Kategoriengrenzen sind falsch

Der aktuelle Galaxy-Sketch enthält:

`kDecoderCategoryCount = 11`

`kDecoderCategoryStart = {0, 9, 19, 27, 32, 41, 46, 52, 60, 67, 72}`

`kDecoderCategorySize = {9, 10, 8, 5, 9, 5, 6, 8, 7, 5, 2}`

Die Größen summieren sich auf 74, obwohl das Array 75 Einträge enthält. Die Grenzen passen außerdem nicht zur tatsächlichen Array-Reihenfolge:

- Die Signal-/Datenfunkgruppe beginnt bei 67 und enthält sechs Einträge (67–72), nicht fünf.
- Die konfigurierte CB-Gruppe beginnt fälschlich bei Index 72. Dadurch wird `HF DATA HUNT 21.070` als erstes CB-Preset behandelt.
- Der konfigurierte CB-Bereich umfasst Index 72 und 73. Dadurch ist `CB KANAL 25` an Index 74 weiterhin unerreichbar.
- [ ] Beim späteren Umbau müssen Kategorienamen, Startindizes und Größen gemeinsam aus einer einzigen konsistenten Definition abgeleitet werden. Keine isolierte Korrektur nur der letzten Arraygröße.

### 24.3 Feldvergleich der bestehenden Einträge

- [x] Frequenz und Modulation der bisherigen 75 Galaxy-Presets entsprechen für die vorhandenen Positionen der ATS-Referenz, soweit die ATS-Reihenfolge bis einschließlich CB-Kanal 25 reicht.
- [x] Die neun CW-Presets haben in beiden Projekten dieselben Frequenzen und USB-Modulation. Abweichung: Galaxy setzt Bandbreitenwahl 0, ATS setzt 4. Die Bedeutung der beiden Werte muss anhand der jeweiligen Tuner-/Bandwidth-Tabellen verifiziert werden; nicht ungeprüft überschreiben.
- [x] FT8 und FT4 stimmen bei Frequenz, Modulation und Bandbreitenwahl mit ATS überein. Die bestehenden FT8-Original- und Amberwave-Pfade bleiben geschützt.
- [x] Die fünf RTTY-Presets sowie die fünf Pinneberg-RTTY-Frequenzen sind in Galaxy als reine Empfangs-/Tuning-Presets (`DecoderKind::None`) angelegt; ATS weist den entsprechenden Einträgen RTTY samt Baudraten zu. Diese ATS-Decoderkennung darf nicht blind kopiert werden, da Galaxy dadurch einen nicht vorhandenen Decoderstart suggerieren könnte.
- [x] Das Pinneberg-Preset 147 kHz AM ist in ATS ausdrücklich ein reines Receiver-Preset, weil es unterhalb des unterstützten RTTY-Tuningbereichs liegt.
- [x] Die drei DWD-FAX-Frequenzen sind in beiden Projekten reine Receiver-Presets. Bei 3855 kHz unterscheidet sich die Beschriftung: Galaxy `DWD RTTY 3.855`, ATS `GERMANY DWD FAX 3.855`. Vor einer Labelkorrektur den tatsächlichen Zweck nicht durch den Galaxy-Text verfälschen.
- [x] Einige Länder-/Stationspräfixe unterscheiden sich nur in der Beschriftung (u. a. V32 und UVB-76); Frequenz und Modulation bleiben gleich.
- [ ] Die vier zusätzlichen Signal-/Datenfunk-Presets, WEFAX und NAVTEX müssen in Galaxy ergänzt werden; dabei Decoderkennung bewusst auf einen sicheren, vorhandenen Pfad begrenzen.
- [ ] Die vier vom Nutzer gewünschten HFGCS-Frequenzen (4724 / 8992 / 11175 / 15016 kHz USB) sind zusätzliche Nutzerwünsche und keine ATS-Array-Einträge. Frequenzen und Tag-/Nachtzuordnung vor Aufnahme extern verifizieren.

### 24.4 WEFAX-/NAVTEX-Daten sind mehr als Frequenzwerte

ATS-Presets führen zusätzliche Felder:
- `recommendedBaud` (bei WEFAX 45.45 Baud),
- `recommendedBfoHz` (WEFAX je nach Station z. B. -400, -150, +100 oder +350 Hz).

Galaxy-`DecoderFrequencyPreset` besitzt diese Felder derzeit nicht. Die aktuelle Funktion `tuneDecoderPreset()` setzt Band, Modulation, Bandbreite und Frequenz, aber keinen BFO-Korrekturwert. Eine unveränderte Übernahme der ATS-WEFAX-Frequenzwerte würde daher nicht dieselbe Abstimmung ergeben.

- [x] NAVTEX-Frequenzen im ATS-Array sind als Receiver-Dialwerte 517, 489 und 4209 kHz hinterlegt (Beschriftungen 518, 490 und 4208.5 kHz). Diese Differenz zwischen Anzeige-/Stationsfrequenz und gerundetem Empfänger-Dialwert muss erhalten und verständlich dokumentiert werden.
- [ ] Für die reine Preset-/Tuning-Unterstützung ist zu entscheiden, wie BFO-Korrekturen gespeichert und angewendet werden, ohne einen WEFAX-Decoder als implementiert auszugeben.
- [ ] Baudrate und BFO sind getrennt von der Decoderimplementierung zu behandeln. Die ATS-Werte dürfen nicht ungeprüft als aktive Galaxy-Decoderparameter verwendet werden.

### 24.5 Kritische Abweichung: Galaxy-Preview stellt den vorherigen Funkzustand nicht wieder her

ATS:
- [x] Sichert vor der ersten Vorschau den aktuellen VFO-Zustand und den BFO.
- [x] Stimmt nach 2 Sekunden das ausgewählte Preset ab.
- [x] Stellt beim Zurückgehen aus der Presetliste den ursprünglichen Funkzustand wieder her; das gilt auch beim Verlassen der Kategorienansicht.

Galaxy:
- [x] Verwendet ebenfalls eine Vorschauverzögerung von 2000 ms.
- [x] `tuneDecoderPreset()` wechselt auf das ALL-Band, setzt Modulation, Bandbreite und Frequenz.
- [x] Der geprüfte allgemeine Decoder-Presetpfad sichert vor dieser Vorschau keinen vollständigen Radio-Snapshot.
- [x] Der Long-Press-Rückweg aus einer Preset-Unterseite springt zur Kategorienseite, ohne den vorherigen Band-/Frequenz-/Modulations-/BFO-/Bandbreiten-/Step-Zustand wiederherzustellen.
- [x] Der vorhandene `FtxPresetRadioSnapshot` gehört zum separaten FTX-Preset-/FT8-UI-Pfad und ersetzt keine Zustandswiederherstellung für die allgemeine ATS-Decoder-Frequenzliste.
- [ ] Vor Übernahme weiterer Kategorien muss die allgemeine Vorschau mit Snapshot/Restore abgesichert werden. Die Wiederherstellung muss mindestens Bandindex, Frequenz, Modulation, BFO, Bandbreite und Step umfassen und auch bei Abbruch/Long-Press greifen.

### 24.6 Sichere Decodergrenze

- [x] Galaxy-`startDecoderPreset()` besitzt konkrete Startpfade für CW, FT8 und FT4.
- [x] Andere Presets ohne unterstützten Decoderpfad werden als reine Frequenzauswahl behandelt und schließen das Menü; dadurch wird ein fehlender RTTY-/WEFAX-/NAVTEX-Decoder nicht automatisch gestartet.
- [ ] Beim Hinzufügen der neuen ATS-Daten darf `DecoderKind::RTTY`, `WEFAX` oder `NAVTEX` nicht blind in Galaxy aktiviert werden. Neue WEFAX-/NAVTEX-Einträge müssen zunächst sichere reine Receiver-Presets bleiben.
- [x] FT8 Original und FT8 Waterfall (Amberwave) werden durch diesen Audit nicht verändert.

### Ergebnis und nächster Arbeitsschritt

Der reine Array-Abgleich ist abgeschlossen. Die wesentlichen offenen Punkte sind jetzt konkret:

1. [ ] Galaxy-Kategorien auf 13 ATS-kompatible Gruppen erweitern und alle Start-/Größengrenzen konsistent korrigieren.
2. [ ] Die vier fehlenden Signal-/Datenfunk-Presets ergänzen.
3. [ ] WEFAX (16) und NAVTEX (3) als sichere Receiver-Presets ergänzen; BFO-Korrekturwerte für WEFAX separat modellieren und anwenden.
4. [ ] Die vier HFGCS-Presets nach unabhängiger Frequenzprüfung ergänzen.
5. [ ] Allgemeine Decoder-Presetvorschau mit vollständigem Snapshot/Restore reparieren.
6. [ ] Erst danach das gebündelte Firmwarepaket festlegen. Bestehende FT8-Pfade nicht umbauen; keine Nicht-FT8-Decoderimplementierung in diesem Paket vortäuschen.

**Verifikationsgrenze:** Statische Quelltextprüfung und feldweiser Vergleich der abgerufenen Arrays/Handler. In diesem Schritt wurden keine Firmwaredateien geändert, kein Build und keine GitHub Action gestartet und kein Gerät getestet.


## 25. HFGCS-Frequenzrollen extern gegengeprüft – 22.12.2026

Die vier vom Nutzer gewünschten HFGCS-USB-Frequenzen wurden anhand einer USAF-Basis-Orientierungsunterlage sowie aktueller Frequenzübersichten gegengeprüft.

| Frequenz | Rolle | Vorgesehene Kurzbezeichnung |
|---:|---|---|
| 4724 kHz USB | Sekundärfrequenz, Nachtbetrieb | HFGCS NIGHT |
| 8992 kHz USB | Primärfrequenz, 24-Stunden-Betrieb | HFGCS PRIMARY |
| 11175 kHz USB | Primärfrequenz, 24-Stunden-Betrieb | HFGCS PRIMARY |
| 15016 kHz USB | Sekundärfrequenz, Tagesbetrieb | HFGCS DAY |

- [x] Alle vier Frequenzen sind in den geprüften HFGCS-Übersichten als USB-Voice-Frequenzen geführt.
- [x] 4724 kHz ist als sekundäre Nachtfrequenz eingeordnet.
- [x] 8992 und 11175 kHz sind Primärfrequenzen für den 24-Stunden-Betrieb; sie dürfen nicht als ausschließlich Nacht- bzw. Tagesfrequenz beschriftet werden.
- [x] 15016 kHz ist als sekundäre Tagesfrequenz eingeordnet.
- [ ] Die vier Einträge als zusätzliche Galaxy-Presets in Signal / Datenfunk aufnehmen. Sie sind keine ATS-Original-Presets.
- [ ] Keine starren Sendezeitpläne oder Aussage über aktuelle Aktivität aus diesen Rollen ableiten; tatsächliche Nutzung hängt von Netz-/Stationsplanung und Ausbreitungsbedingungen ab.

**Quellen zur Einordnung:**
- USAF Columbus AFB, *Foreign Instructors Handbook*, Frequenzguide (Primär 8992/11175 24 h; Backup 4724 nachts und 15016 tags): https://www.columbus.af.mil/Portals/39/documents/New%20Students/FIH_1MAR18.pdf
- SWLD HFGCS frequency overview: https://swld.com.au/pages/usa_hfgcs.htm
- Priyom HFGCS overview: https://priyom.org/military-stations/united-states/hfgcs

**Verifikationsgrenze:** Frequenzrollen anhand veröffentlichter Referenzen geprüft. Noch keine Firmwareänderung.


## 26. Renderer-/Page-ID-Abgleich für 13 Decoder-Kategorien – 22.12.2026

**Zusätzlich frisch geprüfte Datei:**
- Galaxy `firmware/galaxy-os/src/display/DisplayDriver.cpp`, Branch `dev/first-build-preparation`, Blob-SHA `a778693c7ad602fe1a0fc8da589367aa90d5e51d`.

### Doppelte Kategorie-Definitionen

- [x] Die Kategorienamen im Decoder-Kategorienmenü sind in `DisplayDriver.cpp` als eigenes Array mit derzeit 11 Kategorien plus Zurück-Zeile hinterlegt.
- [x] Die Preset-Unterseiten besitzen in `drawDecoderFrequencyPage()` ein zweites, unabhängiges Set aus Startindizes, Größen und Titeln; auch dieses Set enthält derzeit nur 11 Kategorien.
- [x] Zusätzlich liegen Startindizes und Größen ein drittes Mal im Hauptsketch (`galaxy-os.ino`). Die drei Stellen können auseinanderlaufen.
- [ ] Beim Implementieren eine gemeinsame Quelle für Kategorien/Startindizes/Größen verwenden oder die drei Stellen in einem einzigen Änderungspaket nachweisbar synchron halten.

### Page-ID-Kollision beim einfachen Erweitern

- [x] Die bisherigen Kategorien-Unterseiten verwenden Page 30–40 für elf Kategorien.
- [x] Page 41 und Page 42 sind bereits für FT4-/FTX-Aktivansicht bzw. FTX-Aktionsseite belegt. Ein schlichtes Erweitern der bisherigen Formel `30 + categoryIndex` auf 13 Kategorien würde bestehende FT4-/FTX-Seiten überschreiben.
- [x] Page 43–45 sind ebenfalls durch FTX-Presets, Lautstärke und QTH belegt.
- [x] In den geprüften beiden Dateien gibt es derzeit keine Verwendung von `menuPage == 55` oder `menuPage == 56`.
- [ ] Die neuen WEFAX- und NAVTEX-Kategorien benötigen daher konfliktfreie Page-IDs (vorläufig 55 und 56) oder eine explizite nicht zusammenhängende Page-ID-Zuordnung. Rotation, Klick, Back, Long-Press, Renderer und Redraw-Intervall müssen dieselbe Zuordnung verwenden.
- [ ] Vor endgültiger Nutzung von Page 55/56 die restlichen Firmwaredateien nach globalen Page-ID-Konventionen und möglichen Kollisionen prüfen.

### Konsequenz

Die Erweiterung auf 13 Kategorien ist kein reines Array-/Zählupdate. Kategorie-Labels, Preset-Startindizes, Auswahlgrößen, dynamische Seitenzuordnung und Renderer müssen gemeinsam geändert werden. FT4/FT8-Seiten 41–45 bleiben unangetastet.

**Verifikationsgrenze:** Statische Quelltextprüfung. Keine Firmwareänderung, kein Build, keine Action und kein Gerätetest.


## 27. ATS-Preset-Erweiterung und Kategorienavigation – 22.12.2026

### Umsetzung
- [x] `DecoderFrequencyPreset` um individuellen BFO-Korrekturwert erweitert.
- [x] Vier fehlende ATS-Signal-/Datenfunk-Einträge (Russia PIP und Squeaky, jeweils Day/Night) ergänzt.
- [x] Vier HFGCS-USB-Presets ergänzt: 4724 Nacht-Backup, 8992/11175 Primärfrequenzen (24 h), 15016 Tages-Backup.
- [x] 16 WEFAX-Empfänger-Dialwerte samt ATS-BFO-Korrekturen ergänzt.
- [x] Drei NAVTEX-Empfänger-Dialwerte ergänzt; nominale Kanalbezeichnung und gerundeter SI4735-Dialwert bleiben unterscheidbar.
- [x] 13 Kategorien mit Startindex, Anzahl und Page-ID zentral in `DecoderFrequencyList.h` definiert.
- [x] CB Kanal 24 und 25 gemeinsam korrekt einsortiert; beide erreichbar.
- [x] WEFAX/NAVTEX auf Page 55/56 gelegt; FT4/FT8-Seiten 41–45 bleiben unberührt.
- [x] Kategorienavigation und Renderer auf die gemeinsame Definition umgestellt.
- [x] Allgemeine Presetvorschau sichert/restauriert Band, Frequenz, Modulation, BFO, Bandbreite und Step; bei Restore-Fehler bleibt der Snapshot erhalten.
- [x] WEFAX-BFO wird angewendet und auf der Presetseite angezeigt.
- [x] RTTY-/WEFAX-/NAVTEX-Einträge bleiben Receiver-only; keine nicht vorhandenen Decoder werden als implementiert ausgegeben.
- [x] Bestehende CW-Bandbreitenwahl 0 nicht überschrieben; Tuner-Mapping bleibt offen.

### Statische Kontrolle
- [x] 102 Preset-Einträge; 13 Kategorien; Summe der Kategoriegrößen ebenfalls 102.
- [x] Bereiche geprüft: 0–8, 9–18, 19–26, 27–31, 32–40, 41–45, 46–51, 52–59, 60–66, 67–80, 81–82, 83–98, 99–101.
- [x] Alte Kategorie-Symbole aus dem Hauptsketch entfernt; Navigation verwendet die zentrale Page-Zuordnung.
- [x] Renderer berücksichtigt die nicht zusammenhängenden Seiten 30–40 und 55/56.
- [x] Keine neuen DecoderKind-Varianten für RTTY/WEFAX/NAVTEX eingeführt.
- [x] Page 55/56 repository-weit in 79 aktiven Firmware-Quelltextdateien (C/C++/Header/Sketch) geprüft; keine konkurrierende Live-Menüseiten-Zuweisung gefunden. Referenz-/Vendor- und Testdateien waren nicht Teil dieser Routing-Prüfung.
- [ ] Baudrate bleibt bis zur Implementierung eines passenden Decoders reine Referenzinformation und wird nicht als aktiver Decoderparameter modelliert.
- [x] CW-Bandbreitenwahl geprüft: Preset-Wert 0 entspricht der UI-Auswahl 0,5 kHz und wird im Tuner auf SI4735-Property 4 (500-Hz-CW-Bandpass) abgebildet. Die Cutoff-Filtereinstellung wurde im selben Aufruf korrigiert; Details in Abschnitt 29.

### Geänderte Dateien und Commits
- `firmware/galaxy-os/src/radio/DecoderFrequencyList.h` – `40738ef1ae3ce023a61e5143e86dd6e450a2f891`
- `firmware/galaxy-os/galaxy-os.ino` – `31a27ea99814a9939b9b7c047d88aba22ef6a961`
- `firmware/galaxy-os/src/display/DisplayDriver.cpp` – `80232348b2db6b2d228a051b70f3b72673b44302`

**Verifikationsgrenze:** Branch, Dateiinhalt und Blob-SHA vor Änderungen frisch geprüft. Statische Quelltext-/Ankerprüfung und Kategorien-Summenprüfung durchgeführt. Keine GitHub Action, kein Build, kein Flash und kein Hardwaretest gestartet. Build und Gerätetest bleiben beim Nutzer.


## 28. NAVTEX-MF-Abstimmbarkeit – 22.12.2026

### Korrektur
- [x] Statische Prüfung des RadioCore-/TunerDriver-Pfads zeigte: SSB/USB ist in Galaxy-OS auf 1.8–30 MHz begrenzt. Die zuvor eingetragenen MF-Dialwerte 517/489 kHz konnten daher im USB-Modus nicht abgestimmt werden.
- [x] NAVTEX 518 International und 490 National auf ihre nominalen AM-Trägerfrequenzen 518/490 kHz umgestellt. Das ALL-Band deckt diese Frequenzen im AM-Modus ab.
- [x] NAVTEX HF 4208.5 bleibt als auf 4209 kHz gerundetes USB-Empfangspreset erhalten; der Wert liegt innerhalb des unterstützten SSB-Bereichs.
- [x] Keine Änderung an der RadioCore-SSB-Untergrenze und keine Aufweichung der Hardwaregrenzen vorgenommen.

### Verifikation / offen
- [x] Statische API-Prüfung: AM-Pfad deckt 490/518 kHz ab; USB-Pfad beginnt bei 1800 kHz.
- [ ] Empfängerprüfung der drei NAVTEX-Presets durch den Nutzer.
- [ ] Decoder bleibt bewusst nicht implementiert; die Einträge sind Empfangs-/Abstimmziele, kein NAVTEX-Decoder.
- [x] Repository-weite Page-ID-Prüfung für 55/56 abgeschlossen: in 79 aktiven Firmware-Quelltextdateien keine konkurrierende Live-Menüseiten-Zuweisung gefunden. Routing bleibt auf DecoderFrequencyList.h, galaxy-os.ino und DisplayDriver.cpp konzentriert.

### Geänderte Datei
- `firmware/galaxy-os/src/radio/DecoderFrequencyList.h` – Commit `d7bb4ca84b521fe24f17e16fb5d5bdb0199d2360`

**Verifikationsgrenze:** Nur statische Quelltext- und API-Prüfung. Kein Build, keine Action, kein Flash und kein Hardwaretest gestartet.


## 29. CW-Bandbreite und SI4735-Cutoff-Filter – 22.12.2026

### Prüfung und Korrektur

- [x] UI-Reihenfolge in `DisplayDriver.cpp` geprüft: die erste SSB-Auswahl nach „Zurück“ ist `0.5 kHz`.
- [x] Presets CW 160 m bis CW 10 m verwenden `bandwidthChoice = 0`; dieser Wert ist damit konsistent zur 500-Hz-CW-Auswahl.
- [x] Galaxy-Tuner-Mapping geprüft: SSB-Auswahl 0 wird auf SI4735-AUDIOBW-Property 4 abgebildet; Property 4 ist der 500-Hz-CW-Bandpass.
- [x] Fehler gefunden: `setBandwidthChoice()` setzte zunächst den passenden SBCUTFLT-Wert (0 für AUDIOBW 0/4/5), überschieb ihn danach aber durch `setSSBConfig(property, 1, ...)` wieder mit 1.
- [x] Korrigiert: `setSSBConfig()` erhält nun den zum Audiofilter passenden SBCUTFLT-Wert direkt. Die redundanten Einzelaufrufe für Audio-Bandbreite und Cutoff entfallen.
- [x] Die übrigen SSB-Auswahlen behalten ihre vorhandene Property-Zuordnung; keine Änderung an Preset-Frequenzen oder CW-Auswahlindizes.

### Page-ID-Audit

- [x] Branch-weite Prüfung der aktiven Firmware-Quelltexte abgeschlossen: 79 C/C++/Header-/Sketch-Dateien durchsucht; keine zusätzliche konkurrierende Live-Zuweisung für Page 55 oder 56 gefunden.
- [x] Die Live-Routingstellen sind die zentrale Kategorienliste, die Navigation im Hauptsketch und der Display-Renderer. FT4-/FT8-Seiten 41–45 bleiben separat.
- [ ] Nutzerseitiger Empfangscheck der CW-Presets und Filterwirkung bleibt offen.

### Verifikationsgrenze

Statische Prüfung der UI-Reihenfolge, der Galaxy-Tuner-Zuordnung und der dokumentierten SI4735-API. Codeänderung auf dem Branch gespeichert. Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest gestartet.


## 30. Decoder-Preset-Preview: Rollback bei Teilfehlern – 22.12.2026

### Prüfung und Korrektur

- [x] Snapshot-Erfassung und Wiederherstellung für Band, Modulation, Frequenz, BFO, Bandbreite und Schrittweite geprüft.
- [x] Die reguläre Vorschau erfasst den Originalzustand nur einmal; weitere Presetwechsel bleiben innerhalb derselben Vorschau-Sitzung.
- [x] Fehlerpfad gefunden: Wenn beim Anwenden eines Presets nach dem Bandwechsel eine spätere Operation fehlschlug, kehrte `tuneDecoderPreset()` sofort zurück. Dadurch konnte der Empfänger in einem teilweise geänderten Zustand bleiben, obwohl ein gültiger Original-Snapshot vorlag.
- [x] Korrigiert: Fehler beim Wechsel auf ALL, bei Modulation, BFO, Bandbreite oder Frequenz lösen nun unmittelbar `restoreDecoderPresetRadioState()` aus.
- [x] Der Fehlerpfad protokolliert die fehlgeschlagene Stufe und ob die Wiederherstellung erfolgreich war oder als Snapshot für einen erneuten Versuch erhalten bleibt.
- [x] Erfolgreiche Vorschauen und die bisherige Commit-/Abbruchlogik bleiben unverändert.

### Weiterhin bewusst unverändert

- Der Snapshot enthält die Einstellungen, die der Preset-Vorschaupfad aktiv verändert: Band, Modulation, Frequenz, BFO, Bandbreite und Schrittweite.
- Laut Tuner-Code bleiben Lautstärke, AGC-/Attenuator-, Soft-Mute- und AVC-Konfiguration als Tuner-Einstellungen erhalten und werden beim Modulationswechsel modeabhängig erneut angewendet.
- Die getrennte FT4-/FT8-Vorschau verwendet weiterhin ihren eigenen Snapshot- und Rollback-Pfad.

### Verifikationsgrenze und offene Punkte

- [x] Statische Prüfung der Funktionsreihenfolge und des Rollback-Aufrufs im Quelltext.
- [ ] Hardwareprüfung: reguläre Preset-Vorschau, Wechsel zwischen Presets, Abbruch sowie absichtlich ausgelöster Tunerfehler.
- [ ] FT4-/FT8-Vorschau separat auf Gerät prüfen.

Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest gestartet.



## 31. Übergänge reguläre Decoder-Vorschau ↔ FT4/FT8 – 22.12.2026

### Audit der Snapshot-Grenzen

- [x] Aktuellen Stand auf `dev/first-build-preparation` geprüft; die reguläre Vorschau und die FT4-/FT8-Vorschau besitzen getrennte Snapshot-Strukturen und Gültigkeitsflags.
- [x] Reguläre Decoder-Vorschau verfolgt: Der Originalzustand wird einmalig erfasst. Weitere Presetwechsel bleiben in derselben Vorschau-Transaktion. Zurück aus einer Presetliste stellt den Zustand wieder her; ein erfolgreich gestarteter Decoder übernimmt die Vorschau durch `commitDecoderPresetRadioState()`.
- [x] FT4-/FT8-Presetvorschau verfolgt: `beginFtxPresetPreview()` erfasst einen eigenen Ausgangszustand. Presetwechsel stellen zunächst den vorherigen FT4-/FT8-Vorschauzustand wieder her. Abbruch stellt den eigenen Snapshot wieder her und gibt ihn erst nach erfolgreicher Wiederherstellung frei.
- [x] FT8 mit ausstehender UTC-/NTP-Synchronisierung geprüft: Die FT4-/FT8-Vorschau bleibt bis zum tatsächlichen Sitzungsstart offen. Erst nach erfolgreichem Eintritt wird sie übernommen. Ein fehlgeschlagener Start bzw. ein Abbruch führt über `cancelFtxPresetPreview()` zurück.
- [x] Wechsel zu einem anderen Decoder während eines ausstehenden FT8-Starts geprüft: `suspendWifiForDecoder()` lässt den Wechsel nur zu, wenn die ausstehende FT8-Vorschau vorher erfolgreich abgebrochen und zurückgesetzt werden konnte.
- [x] FT4-Startpfad geprüft: Nach erfolgreichem Eintritt wird die reguläre Decoder-Vorschau übernommen; bei fehlgeschlagenem Eintritt bleibt der reguläre Snapshot für den Rückweg verfügbar.
- [x] FT8-Startpfad geprüft: Bei sofortigem Start wird die reguläre Vorschau nach erfolgreicher Anforderung übernommen. Bei ausstehendem Start wird sie freigegeben, während der separate FT4-/FT8-Snapshot bis zum tatsächlichen Start bestehen bleibt.
- [x] FT4-/FT8-Seiten 41–45 sowie der FTX-Service-Ein-/Austritt geprüft: Der Service verwaltet Audioaufnahme, Worker, DSP-Engine und Ressourcen; die Radioabstimmung wird über die separaten Vorschau-Snapshot-Funktionen des Hauptsketches verwaltet.
- [x] Short-Press- und Long-Press-Rückwege für reguläre Presetlisten sowie FT4-/FT8-Presetvorschau abgeglichen. Die reguläre Rückkehr aus einer Presetliste stellt vor dem Verlassen den regulären Snapshot wieder her; die FT4-/FT8-Presetseite bricht ihre eigene Vorschau beim Long-Press ab.

### Ergebnis

- [x] Im geprüften Ablauf ist keine gleichzeitige Übernahme oder gegenseitige Überschreibung der beiden gültigen Vorschau-Snapshots erkennbar.
- [x] Keine Codeänderung vorgenommen: Die vorhandenen Commit-, Restore- und Pending-Start-Grenzen sind für die geprüften Übergänge konsistent. Eine zusätzliche pauschale Snapshot-Sperre wäre ohne reproduzierbaren Fehler ein unnötiger Eingriff.
- [ ] Gerätetest: reguläre Vorschau → FT8-Start, reguläre Vorschau → FT4-Start, FT8-Presetvorschau → Abbruch, FT8-Presetvorschau → NTP-Wartephase → Abbruch sowie Wechsel aus einer ausstehenden FT8-Anforderung zu einem anderen Decoder.
- [ ] Bei den Gerätetests insbesondere prüfen, ob Frequenz, Band, Modulation, BFO, Bandbreite und Schrittweite jeweils zum erwarteten Ausgangszustand zurückkehren.

### Geprüfte Dateien

| Datei | aktueller Blob-SHA |
|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | `9129262700a34ade1cefa141fc993c94032c5dfe` |
| `firmware/galaxy-os/src/digital/ftx/FtxDecoderService.cpp` | `4199ca50e2bd077fab928181f00b58baa919a818` |
| `firmware/galaxy-os/src/digital/ftx/FtxDecoderService.h` | `bfe1fd43e0c147112c9e996a7d92a8604953161e` |

**Verifikationsgrenze:** Statische Ablauf- und Quelltextprüfung. Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest gestartet. Die genannten Gerätetests bleiben offen.


## 32. Gerätetest-Checkliste: Decoder-Vorschau und FT4/FT8 – 22.12.2026

Diese Checkliste ist für den späteren Test am Gerät vorbereitet. Sie ist eine manuelle Prüfanleitung, kein bereits ausgeführter Hardwaretest.

### Vor dem Test

- [ ] Gerät mit dem vorgesehenen ATS-Mini-/Galaxy-OS-Stand starten; verwendete Firmwareversion/Commit notieren.
- [ ] Einen stabil empfangbaren Ausgangszustand wählen. Ausgangsfrequenz, Band, Modulation, BFO, Bandbreite und Schrittweite notieren.
- [ ] Ausgangszustand fotografieren oder schriftlich festhalten, damit die Rückkehrwerte eindeutig vergleichbar sind.
- [ ] Für FT4/FT8 die nötigen Empfangsbedingungen prüfen: Audioeingang verfügbar, WLAN-/UTC-Anforderungen erfüllt. Für den NTP-Wartephasentest ausdrücklich einen Zustand verwenden, in dem die Synchronisierung noch aussteht; keine Netzwerkeinstellungen dauerhaft verändern.
- [ ] Lautstärke auf einen sicheren, moderaten Wert stellen. Keine absichtlichen Hardwarefehler oder Stromunterbrechungen provozieren.

### Test A – Reguläre Decoder-Vorschau und Abbruch

1. [ ] Decoder-Menü öffnen und eine reguläre Preset-Kategorie aufrufen.
2. [ ] Ein Preset auswählen und die Vorschau-Abstimmung abwarten.
3. [ ] Prüfen, ob Frequenz, Band, Modulation, BFO, Bandbreite und Schrittweite zum ausgewählten Preset passen.
4. [ ] Ein zweites Preset auswählen und erneut die Vorschau abwarten.
5. [ ] Mit Long-Press zur Kategorienauswahl zurückkehren.
6. [ ] Prüfen, ob alle sechs notierten Ausgangswerte wiederhergestellt wurden.

**Erwartung:** Die Vorschau verändert den Empfänger vorübergehend. Der Abbruch stellt den ursprünglichen Zustand wieder her.

### Test B – Reguläre Vorschau → FT4-Start → Sitzungsende

1. [ ] Reguläre Decoder-Kategorie öffnen und ein FT4-Preset auswählen.
2. [ ] Falls die Vorschau noch nicht auf diesem Preset steht, die Abstimmung abwarten.
3. [ ] FT4 starten und den erfolgreichen Eintritt in die FT4-Oberfläche abwarten.
4. [ ] Prüfen, ob die FT4-Sitzung aktiv bleibt und die Abstimmung auf dem gewählten Preset steht.
5. [ ] FT4 mit Long-Press ordnungsgemäß verlassen.
6. [ ] Prüfen, ob der Empfänger auf dem übernommenen FT4-Preset bleibt und keine alte Vorschau nachträglich zurückspringt.

**Erwartung:** Mit erfolgreichem Decoderstart wird die reguläre Vorschau übernommen. Das Sitzungsende darf diese Übernahme nicht versehentlich rückgängig machen.

### Test C – Reguläre Vorschau → FT8-Start

1. [ ] Reguläre Decoder-Kategorie öffnen und ein FT8-Preset auswählen.
2. [ ] FT8 starten; bei erfüllten UTC-/NTP-Bedingungen den direkten Start abwarten.
3. [ ] Prüfen, ob die FT8-Oberfläche aktiv wird und die Preset-Abstimmung erhalten bleibt.
4. [ ] FT8 ordnungsgemäß verlassen.
5. [ ] Prüfen, ob kein unerwarteter Rücksprung auf den Zustand vor der regulären Vorschau erfolgt.

**Erwartung:** Ein erfolgreicher direkter FT8-Start übernimmt die reguläre Vorschau genau einmal.

### Test D – FT4-/FT8-eigene Presetvorschau abbrechen

1. [ ] FT4-/FT8-Oberfläche öffnen und die interne Preset-Auswahl aufrufen.
2. [ ] Ausgangswerte notieren; anschließend ein anderes Preset zur Vorschau auswählen.
3. [ ] Prüfen, ob die Vorschau auf die neue Frequenz/Modulation umschaltet.
4. [ ] Mit Long-Press die Presetvorschau abbrechen.
5. [ ] Prüfen, ob die vor Öffnen dieser Vorschau notierten Werte wiederhergestellt wurden.

**Erwartung:** Die FT4-/FT8-Vorschau stellt ihren eigenen Snapshot wieder her. Sie darf nicht den Snapshot einer vorherigen regulären Vorschau verwenden.

### Test E – FT8 wartet auf UTC/NTP und wird abgebrochen

1. [ ] Nur durchführen, wenn die konfigurierte FT8-Betriebsart eine UTC-/NTP-Synchronisierung benötigt und diese aktuell noch aussteht.
2. [ ] FT8-Preset auswählen und Start anfordern.
3. [ ] Prüfen, ob die Oberfläche die Wartephase anzeigt und die Anforderung offen bleibt.
4. [ ] Während der Wartephase abbrechen.
5. [ ] Prüfen, ob die FT8-Presetvorschau zurückgenommen wurde und alle notierten Ausgangswerte wiederhergestellt sind.
6. [ ] Prüfen, ob kein verzögerter FT8-Start nach dem Abbruch mehr erfolgt.

**Erwartung:** Abbruch beendet die ausstehende Anforderung und setzt die eigene FT8-Vorschau zurück. Es darf kein späterer Start aus einer bereits abgebrochenen Anforderung erfolgen.

### Test F – Ausstehender FT8-Start → Wechsel zu anderem Decoder

1. [ ] Wie in Test E eine ausstehende FT8-Anforderung herstellen.
2. [ ] Vor Abschluss der Synchronisierung einen anderen Decoder aus dem regulären Menü starten.
3. [ ] Prüfen, ob der Wechsel nur erfolgt, wenn die ausstehende FT8-Vorschau erfolgreich zurückgesetzt werden konnte.
4. [ ] Prüfen, ob der andere Decoder auf seinem eigenen Preset startet und kein späterer FT8-Start dazwischenfunkt.

**Erwartung:** Die alte FT8-Anforderung wird sicher aufgehoben, bevor ein anderer Decoder die Abstimmung übernimmt.

### Testergebnis / Fehlerprotokoll

| Test | Ergebnis | Beobachtung / Ist-Werte |
|---|---|---|
| A – reguläre Vorschau-Abbruch | [ ] offen / [ ] OK / [ ] Fehler | |
| B – FT4-Start und Ende | [ ] offen / [ ] OK / [ ] Fehler | |
| C – FT8-Direktstart | [ ] offen / [ ] OK / [ ] Fehler | |
| D – FT4/FT8-Vorschau-Abbruch | [ ] offen / [ ] OK / [ ] Fehler | |
| E – FT8-NTP-Wartephase abbrechen | [ ] offen / [ ] OK / [ ] Fehler | |
| F – Wechsel aus ausstehendem FT8-Start | [ ] offen / [ ] OK / [ ] Fehler | |

**Bei jedem Fehler festhalten:** Testschritt, angezeigte Frequenz, Band/Modulation, BFO, Bandbreite, Schrittweite, Zeitpunkt und sichtbare Diagnosemeldung. Bei unerwartetem Verhalten den Test abbrechen und den Zustand dokumentieren, statt durch weitere Menüs zu navigieren.

### Status

- [x] Prüfreihenfolge und erwartete Ergebnisse aus dem statischen Snapshot-Audit abgeleitet.
- [x] Checkliste in der Projektdokumentation abgelegt.
- [ ] Gerätetests A–F durch den Nutzer durchführen und Ergebnisse ergänzen.
- [ ] Erst nach reproduzierbarem Fehler eine gezielte Codekorrektur planen.

**Verifikationsgrenze:** Es wurde ausschließlich die Dokumentation ergänzt. Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest gestartet.


## 33. FT8-Decoder: letzte optische Korrekturen nach Geräte-Rückmeldung – 22.12.2026

Der Nutzer hat klargestellt, dass FT8 ORIGINAL und FT8-FFT/Amberwave bereits weitgehend portiert sind und am Gerät sehr gut laufen. Die bisherige Formulierung, beide müssten noch vollständig portiert werden, ist für den aktuellen Arbeitsstand zu pauschal. Es stehen laut Nutzer nur wenige gezielte optische Korrekturen aus.

### FT8 ORIGINAL

- [ ] DXCC-/Callsign-Flaggen werden aktuell nicht angezeigt; Anzeige wiederherstellen und Ursache im Renderer/Flaggenpfad prüfen.
- [ ] Signalwert (Beispiel `-6.0`) exakt in derselben Schriftgröße wie die dekodierte CQ-Nachricht darstellen.
- [ ] KM-/Distanzwert exakt in derselben Schriftgröße wie die dekodierte CQ-Nachricht darstellen.

### FT8-FFT / Amberwave

- [ ] Länderkennung/-beschriftung ist falsch positioniert. Im Nutzerfoto steht ein einzelnes `D` links unterhalb der Frequenzanzeige; die vorgesehene Länder-/Spaltenposition ist zu prüfen und zu korrigieren.
- [x] Nutzer bestätigt, dass der übrige Decoder sehr gut läuft. Waterfall-Rendering und dessen Performance bleiben unangetastet.

### Einordnung und nächster Schritt

- [x] Nutzer-Rückmeldung zum bereits erfolgreichen praktischen Betrieb beider Decoder aufgenommen.
- [x] Schriftgrößen-Vorgabe eindeutig festgehalten: CQ-Nachricht, Signalwert und KM-/Distanzwert erhalten dieselbe Schriftgröße.
- [x] Aktiven Originalrenderer und ATS-Referenz verglichen; vor Änderungen aktuelle Datei-Inhalte und Blob-SHAs abgerufen.
- [x] FT8 ORIGINAL: Callsign-Länderzuordnung, Maidenhead-Distanz, Länderzentrum-Schätzung, Flaggen und Piratenflaggen-Fallback ergänzt.
- [x] FT8 ORIGINAL: SNR (z. B. `-6.0`) und KM-Wert auf dieselbe `FreeSansBold9pt7b`-Schriftgröße wie die CQ-Nachricht gebracht.
- [x] Statische Prüfung und Dokumentation der Änderungen.
- [x] Amberwave-Renderer-Aufruf byte-identisch zum vorherigen Stand; Waterfall-Pfad nicht verändert.
- [ ] Danach Memory-Management- und Menü-Abschluss gemäß vereinbarter Reihenfolge fortsetzen; gemeinsamer Live-Gerätetest mit Diagnose-Log erst nach Abschluss dieser Vorarbeiten.

**Verifikationsgrenze:** Die FT8-ORIGINAL-Codekorrektur ist committed und statisch nachgeprüft. Nutzer-Build und Live-Panelprüfung bleiben offen. Keine Builds, GitHub Actions, Flash- oder Hardwaretests durch den Assistenten gestartet.


### Amberwave-FFT: LAND-Spaltenkopf – 22.12.2026

- [x] Ursache lokalisiert: geerbtes BR_DATUM aus der Frequenz-Kopfzeile wurde beim Zeichnen von LAND nicht überschrieben; der Text wurde dadurch am linken Startpunkt abgeschnitten.
- [x] TL_DATUM unmittelbar vor LAND gesetzt. DECODED sowie Hz/KM behalten ihre eigenen Ausrichtungen.
- [x] Ausschließlich Layout-Anker geändert; Flaggenzuordnung, Piratenflagge, FFT und Waterfall unangetastet.
- [ ] Nutzer-Build und Live-Prüfung.

Code-Commit: bd6c4fa064d6f29640c3645b717177bce472737e. Kein Build/Action/Flash/Hardwaretest durch den Assistenten.
