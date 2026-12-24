# Legacy-Menü-/Adapter-Matrix Mini_OS

Stand: 2026-12-21  
Branch: `dev/first-build-preparation`  
Referenz: ATS Mini Dev, Branch `development`

## Zweck und Sicherheitsgrenzen

Dieses Dokument hält fest, wie die bestehenden Mini_OS-Seiten, Handler und Sonderzustände in die neue ATS-Menühierarchie überführt werden können. Es ist eine Bestands- und Adapterplanung, keine Freigabe zur sofortigen Laufzeitumstellung.

- [x] Aktuellen Hauptsketch, Menürenderer und Menüdefinitionen erneut geprüft.
- [x] Legacy-Seiten 0–45 mit bekannten Handler-/Rendererpfaden erfasst.
- [x] Hauptmenü-Zielseiten und die zentralen Short-/Long-Press-Sonderpfade geprüft.
- [x] Decoder-, FT8-, FileManager-, Scanner-, Seek- und Layout-Sonderzustände berücksichtigt.
- [ ] Alle Entry-/Exit-Pfade der übrigen Radio-Commands und Popup-Renderer vollständig prüfen.
- [x] Page-15-Layout-Anzahl-Differenz auflösen.
- [x] MenuSSB-/BFO-Page-12-Überlappung im geprüften Dispatchpfad als verwaisten Legacy-Zweig eingeordnet.
- [ ] Adapter-Mapping für jeden alten Seitenwert und jede relevante Auswahl fertigstellen.
- [ ] Erst nach Review Controller/Dispatcher mit der Laufzeit verbinden.

**Nicht verhandelbar:** Keine Änderung an Package/Application-ID, Lizenz-/TSL1-/Licence-Studio-/Product-Claim-/Admin-Aktivierung, Hardwarepins, RadioCore, Bootloader/Recovery/Partitionen/Slots/Offsets, `FlashSize=8M`, DSP-/Decoder-Kern oder Waterfall-Performancepfad. Keine bestehenden Mini_OS-Funktionen still entfernen. Keine Actions/Builds/Flash-/Hardwaretests durch den Assistenten.

## 1. Aktueller Legacy-Zustand

Der Hauptsketch verwendet derzeit getrennte globale Zustände:

- `menuOpen`: Menü geöffnet/geschlossen.
- `menuPage`: numerische Bestandsseite 0–45.
- `menuSelection`: aktuelle Auswahl innerhalb der Seite.
- zusätzliche Spezialzustände wie `sliderAdjustmentActive`, `fmMode`, `memoryEditActive`, Decoder-/FT8-Session- und Preview-Zustände.

Diese Werte sind nicht austauschbar. Die neue `MenuId`, `MenuEntryId` und `CommandId` ersetzen sie nicht automatisch. Die Adapterebene muss die alte Seite, Auswahl und den jeweiligen Sessionzustand gemeinsam behandeln.

## 2. Legacy-Seiten 0–45

| Legacy-Seite | Aktuelle Funktion | Ziel in der ATS-Hierarchie | Adapterhinweis |
|---:|---|---|---|
| 0 | Altes Hauptmenü mit 24 Positionen | ATS-Hauptmenü | Alte Indizes nicht übernehmen; neue 23 ATS-Einträge verwenden |
| 1 | Lautstärke / Slider | Hauptmenü → LAUTSTÄRKE | Slider-Aktivierung und Speichern erhalten |
| 2 | Anzeige: Helligkeit, Layout-Label, Farbschema | EINSTELLUNGEN → HELLIGKEIT / THEMEN; Layouts unter UI LAYOUTS | Helligkeit und Theme getrennt routen; Auswahl „Layout“ im aktuellen Renderer gesondert prüfen |
| 3 | Radio-Untermenü | Aufteilen auf MODULATION, BAND, BANDBREITE, STEPS, RAUSCHSPERRE, BFO, AGC/DÄMPFUNG, AUTO-LAUTSTÄRKE, SOFT-MUTE und DSP-PATCHES | Kein zusätzliches Radio-Untermenü auf ATS-Hauptmenüebene behalten |
| 4 | WLAN-Modi inkl. NTP | EINSTELLUNGEN → VERBINDUNG | WLAN-Modus und NTP als getrennte Ziele erhalten |
| 5 | Legacy-EINSTELLUNGEN mit Anzeige, CPU, Systeminfo-Platzhalter, Dateimanager, UTC-Text, Layouts, EiBi, WLAN, Boot-Log | ATS-EINSTELLUNGEN plus fünf Mini_OS-Unterkategorien | Direkte Altpfade erst entfernen, wenn die neuen Ziele funktionieren |
| 6 | Dateimanager / Explorer mit internem `fmMode` | EINSTELLUNGEN → SPEICHER → DATEIMANAGER | Interne Datei-/Ordner-, Kopier-, Verschiebe-, Lösch-, Umbenenn- und Erstellzustände erhalten |
| 7 | Bandbreite | Hauptmenü → BANDBREITE | Modulationsabhängige Auswahl erhalten |
| 8 | Bandwahl | Hauptmenü → BAND | Aktuellen Bandindex und Rückkehrzustand erhalten |
| 9 | Schrittweite | Hauptmenü → STEPS | Aktuelle Schrittwahl erhalten |
| 10 | Themen/Farbschema | EINSTELLUNGEN → THEMEN | Theme-Speichern und Radio-Rückkehr erhalten |
| 11 | AGC, Soft-Mute, AVC | Hauptmenü → AGC/DÄMPFUNG, AUTO-LAUTSTÄRKE, SOFT-MUTE | Auswahlbereiche und getrennte Werte nicht vermischen |
| 12 | BFO-Einstellung | Hauptmenü → BFO | BFO-Feinabstimmung und Speichern erhalten; siehe Page-12-Überlappung |
| 13 | Legacy-Layoutgruppe | Hauptmenü → UI LAYOUTS | Neue ATS-Einstiegshierarchie verwenden |
| 14 | UKW/FM-Layoutauswahl | UI LAYOUTS → UKW/FM | Bestehende fünf Layoutoptionen und Layout-IDs erhalten |
| 15 | LW/MW/KW-Layoutauswahl | UI LAYOUTS → LW/MW/KW | Vier vorhandene Layoutoptionen und Legacy-IDs erhalten; Auswahlanzahl-Differenz prüfen |
| 16 | Modulation | Hauptmenü → MODULATION | Bandabhängige AM/FM/USB/LSB-Auswahl erhalten |
| 17 | CPU-Profil | EINSTELLUNGEN → SYSTEM/LEISTUNG → CPU-PROFIL | Profilwahl und Persistenz erhalten |
| 18 | Wetter-Sonderbildschirm | PROGRAMME → WETTERBERICHT | Bestehenden Spezialrenderer und WLAN-/Datenstart erhalten |
| 19 | Frequenz-Keypad | Hauptmenü → KEYPAD | Keypad-Session und Radio-Snapshot erhalten; nicht mit ATS FREQUENZ-LINE gleichsetzen |
| 20 | Mondkalender-Sonderbildschirm | PROGRAMME → MONDKALENDER | Bestehenden Spezialrenderer erhalten |
| 21 | CW-Decoder | PROGRAMME → DECODER → CW-DECODER | Decoder-Eintritt, WLAN-Suspend und WLAN-Restore erhalten |
| 22 | Speicherplätze / Umbenennen | Hauptmenü → SPEICHER | Speichern, Abrufen, Umbenennen und ausgewählten Slot erhalten |
| 23 | Scanner / Peaks | Hauptmenü → SCANNEN | Scannerstart/-stopp, Peak-Auswahl und Tuning erhalten; nicht als ATS-Spektrum deklarieren |
| 24 | Seek | Hauptmenü → SUCHE | Seekstart/-stopp und Rückkehrzustand erhalten |
| 25 | RX-/FM-Optionen: Squelch, RSSI/SNR, ATT, Region, Stereo | EINSTELLUNGEN → RADIOEMPFANG; passende ATS-Settings | Squelch separat dem Hauptmenüpunkt RAUSCHSPERRE zuordnen; FM-Region/Stereo als Settings |
| 26 | Decoder-Kategorien | PROGRAMME → DECODER → DECODER-FREQUENZEN | Kategorien und Unterseiten 30–40 zusammenhalten; Live-Preview und Rücksetzung erhalten |
| 27 | DSP-Patch-Profile | EINSTELLUNGEN → DSP PATCHES | Profile und Persistenz erhalten |
| 28 | FT8/FT4-Auswahl / Engine | PROGRAMME → DECODER → FT8 ORIGINAL bzw. bestehende FT8/FT4-Session | FT8/FT4 ist bereits vorhanden; nicht neu portieren |
| 29 | Legacy-FM-Panorama-Sonderrenderer in `drawRadioUtilityPage()` | Kein bestätigtes ATS-Ziel | Im geprüften Hauptsketch kein aktiver Menüeinstieg/Handler nachgewiesen; vor jeder Bereinigung alle Referenzen prüfen |
| 30–40 | Dynamische Decoder-Preset-Kategorieseiten | PROGRAMME → DECODER → DECODER-FREQUENZEN | Seitenwerte dynamisch über Kategoriezuordnung; nicht als feste neue MenuId verwenden |
| 41 | FT8-Hauptansicht | PROGRAMME → DECODER → FT8 ORIGINAL | Bestehende Session-/Ansichtslogik erhalten |
| 42 | FT8-Aktionsansicht | FT8-Sitzungsunteransicht | Aktionen und Rückkehr zur FT8-Hauptansicht erhalten |
| 43 | FT8-Presetvorschau | FT8-Sitzungsunteransicht | Radiozustand vor Preview sichern; Abbruch muss zuverlässig zurückrollen |
| 44 | FT8-Lautstärke-Unteransicht | FT8-Sitzungsunteransicht | Lautstärkeänderung und Rückkehr zur Aktionsebene erhalten |
| 45 | FT8-QTH-/Locator-Eingabe | FT8-Sitzungsunteransicht | Cursor, Eingabevalidierung und Speichern erhalten |

## 3. Altes Hauptmenü: explizite Indexabbildung

Der aktuelle Renderer enthält 24 alte Positionen. Die zugehörige `targetPages[24]`-Tabelle verwendet unter anderem `255` für nicht implementierte Platzhalter. Diese Indizes dürfen nicht in die neue ATS-Liste übernommen werden.

| Alte Auswahl | Alter Eintrag | Aktueller Zielseitenwert | Neuer ATS-Zielpunkt |
|---:|---|---:|---|
| 0 | Zurück | Sonderfall | Menü schließen / Radio |
| 1 | Decoder-Frequenzen | 26 | PROGRAMME → DECODER → DECODER-FREQUENZEN |
| 2 | FT8 / FT4 Decoder | 28 | PROGRAMME → DECODER → FT8 ORIGINAL / bestehende FT4-Auswahl |
| 3 | CW DECODER | 21 | PROGRAMME → DECODER → CW-DECODER |
| 4 | Modulation | 16 | MODULATION |
| 5 | Bänder | 8 | BAND |
| 6 | Lautstärke | 1 | LAUTSTÄRKE |
| 7 | Keypad | 19 | KEYPAD |
| 8 | DUAL RX* | 255 | DUAL RX – PortPending |
| 9 | VFO A/B* | 255 | VFO A/B – PortPending |
| 10 | Frequenz* | 255 | FREQUENZ-LINE – PortPending; Keypad ist kein Ersatz |
| 11 | BFO | 12 | BFO |
| 12 | STEP | 9 | STEPS |
| 13 | Suche | 24 | SUCHE |
| 14 | Scannen | 23 | SCANNEN |
| 15 | Speicher | 22 | SPEICHER |
| 16 | Rauschsperre | 25 | RAUSCHSPERRE / Radioempfang-Unterfunktionen |
| 17 | Bandbreite | 7 | BANDBREITE |
| 18 | AGC/Dämpfung | 11 | AGC/DÄMPFUNG |
| 19 | Auto-Lautstärke | 11 | AUTO-LAUTSTÄRKE |
| 20 | Soft-Mute | 11 | SOFT-MUTE |
| 21 | Einstellungen | 5 | EINSTELLUNGEN |
| 22 | Wetterbericht | 18 | PROGRAMME → WETTERBERICHT |
| 23 | Mondkalender | 20 | PROGRAMME → MONDKALENDER |

Die alten Einträge Decoder-Frequenzen, FT8/FT4, CW, Wetter und Mond werden aus dem Hauptmenü entfernt, sobald die neuen ATS-Pfade verbunden sind. Vorher keine Altpfade löschen.

## 4. Encoder-Rotation

Rotation wird aktuell zentral im Encoder-Eventloop verarbeitet. Sie ist nicht für alle Seiten ein generisches „Auswahlindex erhöhen“.

Besondere Rotationspfade:

- FT8-Seite 41: Ansichtsauswahl oder Nachrichten-Scrollposition.
- FT8-Seite 42: Aktionsauswahl.
- FT8-Seite 43: Presetauswahl und verzögerte Presetvorschau.
- FT8-Seite 44: Lautstärke ändern.
- FT8-Seite 45: QTH-Locator-Zeichen ändern.
- Scanner-Seite 23: bei gestopptem Scanner Peaks auswählen und Frequenz tunen.
- Decoder-Kategorien 26 sowie dynamische Seiten 30–40: Kategorie-/Presetauswahl; Presetvorschau erst nach Encoder-Ruhezeit.
- Speicher-Seite 22: Slot oder gerade bearbeitetes Namenszeichen.
- CW-Seite 21: Kanal-/Frequenzauswahl.
- Keypad-Seite 19: Frequenz-Keypad-Eingabe.
- Dateimanager-Seite 6: Dateiauswahl, Aktionen, Zielordner und Namenszeichen abhängig von `fmMode`.
- Lautstärke-/Helligkeitsseiten 1/2: bei aktivem Slider Werte verändern.
- Alle übrigen Menüseiten: Auswahl zyklisch anhand der jeweiligen Seitenanzahl.

Während ein Menü geöffnet ist, wird die Rotation auf einen logischen Schritt pro Rastung begrenzt. Beschleunigung ist für normales Frequenz-Tuning vorgesehen, nicht für Menüs.

## 5. Short-Press und Auswahlaktionen

- Ohne geöffnetes Menü: ausstehendes Frequenz-Tuning bestätigen; bei passendem Decoder-Preset ggf. Decoder direkt starten; sonst Hauptmenü öffnen.
- Seite 0: alte Hauptmenüauswahl über `targetPages` routen; `255` ist ein nicht implementierter Platzhalter.
- Seiten 26 und 30–40: Kategorie öffnen, zurück zur Kategorie oder Preset starten; Preview-/Tuningzustand beachten.
- Seite 22: Speicher abrufen, speichern oder Namenscursor bewegen.
- Seite 23: Scanner starten/stoppen und Peak übernehmen.
- Seite 24: Seek starten/stoppen.
- Seiten 41/42: FT8-Ansicht und Aktionsmenü navigieren; Aktion kann Preview, QTH, Audio, Logging, Scrollen oder Sessionende auslösen.
- Seite 43: ausgewähltes Preset nach erfolgreicher Vorschau starten und Preview-Zustand committen.
- Seiten 44/45: zurück zur FT8-Aktionsebene bzw. QTH-Zeichen bewegen/speichern.
- Seite 28: FT8-/FT4-Modus und Engine auswählen und Session starten.
- Seite 21: CW-Decoder verlassen und WLAN-Zustand wiederherstellen.
- Seite 19: Keypad-Eingabe übernehmen oder abschließen.
- Seite 6: Datei-/Ordneraktionen abhängig von `fmMode`.
- Seiten 1/2: Slider aktivieren bzw. beenden.
- Seiten 13–15: Layoutgruppen öffnen, Layout anwenden oder zurückkehren.
- Seite 18/20: Wetter-/Mond-Sonderbildschirm schließen.
- Seite 5: Legacy-Einstellungszweige wie CPU-Profil, Dateimanager, Layout, EiBi, WLAN und Boot-Log.
- Seiten 4/17: WLAN-Modus bzw. CPU-Profil wählen.
- Seiten 10/27: Theme bzw. DSP-Patch-Profil wählen.
- Seiten 7/8/9/16: Bandbreite, Band, Schrittweite bzw. Modulation wählen.
- Seiten 11/25: AGC, Soft-Mute, AVC, Squelch, ATT, FM-Region oder Stereo einstellen.
- Seite 12: BFO-Feinabstimmung starten bzw. BFO-Auswahl anwenden.

## 6. Long-Press und Aufräumaktionen

Long-Press ist ausdrücklich kein universeller Menüschließer.

- BFO-Feinabstimmung: beenden und ausstehenden Wert speichern.
- Speicher-Seite 22: Rename-Modus starten oder Umbenennung speichern; abhängig vom Zustand auch Speicheraktion.
- Scanner-Seite 23: Scanner stoppen und zur alten Hauptmenüauswahl zurückkehren.
- Seek-Seite 24: Seek stoppen und zurückkehren.
- CW-Seite 21: Decoder verlassen, WLAN wiederherstellen und zum alten Menü zurückkehren.
- FT8-Seite 41: Decoder-Session stoppen und zum alten Hauptmenü zurückkehren.
- FT8-Seite 42: zurück zur FT8-Hauptansicht.
- FT8-Seite 43: Preset-Preview abbrechen; ursprünglichen Radiozustand wiederherstellen. Bei fehlgeschlagener Wiederherstellung nicht blind weiter navigieren.
- FT8-Seiten 44/45: zurück zur FT8-Aktionsebene; QTH-Eingabezustand ggf. wiederherstellen.
- FT8-Seite 28: bei aktiver Session zurück zur Aktionsebene, sonst zum alten Hauptmenü.
- Decoder-Preset-Seiten 30–40: zurück zur Decoder-Kategorieauswahl und Preview-Status zurücksetzen.
- Slider: Slider beenden und Menü schließen.
- Dateimanager-Seite 6: je nach `fmMode` Umbenennung/Erstellung speichern, Ordner verlassen, Aktion abbrechen oder Dateimanager beenden.
- Sonstiger Menüfall: ausstehende Helligkeit/Theme-Werte speichern und Menü schließen.

`closeMenuToRadio()` speichert ausstehende Helligkeits-/Themeänderungen, setzt Sliderstatus zurück, schließt das Menü und setzt die Legacy-Seite/Auswahl auf 0. Diese Aufräumsemantik darf nicht durch einen generischen Parent-Pop ersetzt werden.

## 7. Session- und Servicegrenzen

### CW-Decoder
- WLAN kann vor dem Eintritt suspendiert werden.
- Audio-Capture-/Decoder-Eintritt kann fehlschlagen oder blockiert sein.
- Beim Verlassen muss WLAN wiederhergestellt werden.
- Ein Decoder-Preset kann CW direkt starten.

### FT8/FT4
- FT8/FT4 ist bereits implementiert und wird nicht erneut portiert.
- Sessioneintritt verwaltet Audio-Ausgabe, WLAN-Modus, UTC-Synchronisation und Decoderengine.
- Presetvorschau sichert Radio-/VFO-/BFO-Zustand und muss bei Abbruch vollständig zurückrollen.
- Long-Press beendet oder verlässt je nach Unterseite unterschiedliche Sessionebenen.

### Dateimanager
- `menuPage == 6` enthält einen eigenen Zustandsautomaten `fmMode` für Liste, Dateiaktionen, Löschbestätigung, Zielordner und Namensbearbeitung.
- Kopieren, Verschieben, Löschen, Umbenennen und Ordnererstellung müssen erhalten bleiben.
- Ein Rücksprung in den Settings-Bereich darf nicht versehentlich den Explorerzustand zerstören.

### Scanner und Seek
- Scanner und Seek sind eigenständige Services mit Start-/Stop-/Tick-Verhalten.
- Scanner-Peak-Auswahl kann die Radiofrequenz ändern und das Menü schließen.
- Diese Funktionen sind nicht gleichbedeutend mit ATS VHF-/All-Band-Spektrum oder RF-Monitor.

## 8. Erkannte Unklarheiten und Risiken

1. **FREQUENZ-LINE:** Der alte Hauptmenüeintrag „Frequenz*“ hat Zielseite 255 und ist nicht implementiert. Die vorhandene Keypad-Seite 19 ist ein eigener Flow. ATS FREQUENZ-LINE bleibt daher `PortPending`.
2. **DUAL RX / VFO A/B:** Alte Hauptmenüeinträge sind Platzhalter (Zielseite 255). Vorhandene Labels sind kein Funktionsnachweis.
3. **Spectrum/RF-Monitor:** Scanner, Seek und FM-Panorama sind keine nachgewiesenen ATS-Äquivalente.
4. **Page 15 Layoutanzahl – korrigiert:** Der Encoder-Rotationscode wurde von sechs auf fünf Auswahlpositionen korrigiert. Das entspricht den fünf gerenderten Labels (Zurück plus vier Layouts) und den vier vorhandenen Layout-IDs. Keine Layoutoption wurde entfernt.
5. **Page 12 / MenuSSB – Dispatchpfad geklärt, Altcode bleibt:** `MenuSSB::kPage` ist symbolisch und hat den Wert 12, der zugleich als BFO-Seite verwendet wird. `MenuSSB::kItemCount` ist 8, während der Encoder und BFO-Renderer zwei Einträge verwenden. Die beiden BFO-Auswahlzweige für Auswahl 0/1 stehen im Hauptsketch vor dem späteren `MenuSSB::kPage`-Zweig; mit dem aktuellen Auswahlbereich kann dieser spätere Zweig nicht über die normale Encoder-Navigation erreicht werden. `MenuSSB::itemLabel` wurde im geprüften Hauptsketch und DisplayDriver nicht referenziert. Keine neue stabile Page-ID daraus ableiten. Die Klasse/Dateien bleiben bis zu einer separaten Cleanup-Prüfung unangetastet.
6. **Legacy-FM-Panorama Page 29:** Renderer vorhanden, aber im geprüften Hauptsketch kein aktiver Menüeinstieg/Handler nachgewiesen. Vor Bereinigung Quellbaumreferenzen prüfen.
7. **Doppelte Layout-Einstiege:** Die alten Settings-Seiten 5/6/7 und Layoutgruppe 13/14/15 führen teilweise zu denselben Layoutseiten. Erst entfernen, wenn ATS UI LAYOUTS vollständig verbunden ist.
8. **Rückkehrindizes:** Alte Sonderseiten setzen teilweise feste `menuSelection`-Werte im alten Hauptmenü. Diese Werte dürfen nicht ungeprüft auf die neue 23-Einträge-Liste übertragen werden.

## 9. Nächste Schritte

- [x] Page-15-Anzahl-Differenz anhand Encoder-, Renderer- und Layout-IDs auflösen.
- [ ] MenuSSB-/BFO-Page-12-Überlappung und tatsächliche Aufrufpfade klären.
- [ ] Vollständige Command-/Popup-/Renderer-/Exit-Matrix für übrige Radiofunktionen erstellen.
- [ ] Legacy-Page-Adapter mit typisierten Legacy-IDs und klaren Zielmenüs spezifizieren.
- [ ] Parent-Stack-/Zurückverhalten entwerfen, das Session-Restore und Sonder-Aufräumaktionen explizit ausführt.
- [ ] Statische Quellprüfung und Review vor der ersten Runtime-Integration.
- [ ] Erst nach Nutzer-Build und Hardwareprüfung alte Pfade/Duplikate entfernen.

**Aktueller Umfang:** Nur Dokumentation und deklarative Menüdefinitionen. Keine bestehende Laufzeitdatei geändert. Keine GitHub Actions, Builds, Flash- oder Hardwaretests gestartet.


## 10. ATS-Command-zu-Mini_OS-Bestandsmapping

Die ATS-`CMD_*`-Werte sind Aktions-/Ansichtszustände, keine Menüindizes. Die neue `CommandId`-Ebene bleibt davon getrennt.

### 10.1 Radio- und Hauptmenücommands

| ATS-Command | Mini_OS-Bestand | Status / Adapterhinweis |
|---|---|---|
| `CMD_VOLUME` | Seite 1, Lautstärke-Slider | Vorhanden |
| `CMD_FREQ_KEYPAD` | Seite 19, FrequencyKeypad | Vorhanden; eigener Eingabeflow |
| `CMD_BAND` | Seite 8 | Vorhanden |
| `CMD_MODE` | Seite 16 | Vorhanden |
| `CMD_BFO` | Seite 12 | Vorhanden; Page-12-Überlappung gesondert klären |
| `CMD_STEP` | Seite 9 | Vorhanden |
| `CMD_SEEK` | Seite 24 / SeekService | Vorhanden; kein Ersatz für Spektrum |
| `CMD_SCAN` | Seite 23 / ScanService | Vorhanden; kein Ersatz für ATS VHF-/All-Band-Spektrum |
| `CMD_MEMORY` | Seite 22 / MemoryService | Vorhanden |
| `CMD_SQUELCH` | Seite 25, Auswahlbereich Squelch | Vorhanden |
| `CMD_BANDWIDTH` | Seite 7 | Vorhanden |
| `CMD_FREQ` | alter Hauptmenü-Platzhalter „Frequenz*“ mit Zielseite 255 | PortPending; Keypad ist nicht gleich FREQUENZ-LINE |
| `CMD_AGC` | Seite 11 | Vorhanden |
| `CMD_AVC` | Seite 11 | Vorhanden |
| `CMD_SOFTMUTE` | Seite 11 | Vorhanden |
| `CMD_DUAL_RX` | alter Platzhalter ohne Zielseite | PortPending |
| `CMD_SPECTRUM` | Seite 23 ist Scanner/Peakliste | PortPending; keine Funktionsgleichheit nachgewiesen |
| `CMD_SPECTRUM_MENU` | kein verbundener Mini_OS-Menüpfad | Separates ATS-Referenzmenü angelegt; Einträge PortPending |
| `CMD_SPECTRUM_INPUT` | kein bestätigter unabhängiger VHF-Spectrum-Keypad-Flow | PortPending |
| `CMD_ALL_SPECTRUM` | kein gleichwertiger Mini_OS-Renderer nachgewiesen | PortPending |
| `CMD_ALL_SPECTRUM_INPUT` | kein gleichwertiger Mini_OS-Eingabeflow nachgewiesen | PortPending |
| `CMD_DECODER_FREQUENCIES` | Seite 26 und dynamische Seiten 30–40 | Vorhanden; Live-Preview und Radio-Rollback erhalten |

### 10.2 ATS-Settings-Commands

| ATS-Command | Mini_OS-Bestand | Status / Adapterhinweis |
|---|---|---|
| `CMD_BRT` | Seite 2, Auswahl 1 | Vorhanden |
| `CMD_CAL` | kein entsprechender Menühandler gefunden | PortPending; Hardware-/DSP-Abgleich erforderlich |
| `CMD_RDS` | kein RDS-Radiotext-Menühandler gefunden | PortPending |
| `CMD_UTCOFFSET` | Seite 5 zeigt festen UTC-Text | PortPending; kein Editor |
| `CMD_FM_REGION` | Seite 25, Auswahl 13–15 | Vorhanden |
| `CMD_THEME` | Seite 10 | Vorhanden |
| `CMD_UI` | Seiten 13–15 | Vorhanden; mehrere alte Einstiege |
| `CMD_ZOOM` | kein Gegenstück gefunden | PortPending |
| `CMD_SCROLL` | kein Gegenstück gefunden | PortPending |
| `CMD_SLEEP` | kein Gegenstück gefunden | PortPending |
| `CMD_SLEEPMODE` | kein Gegenstück gefunden | PortPending |
| `CMD_LOADEIBI` | Seite 5, Auswahl 8 | Vorhanden; nur EiBi-Datei/Fahrplan laden |
| `CMD_USBMODE` | kein Gegenstück gefunden | PortPending |
| `CMD_TCPMODE` | kein Gegenstück gefunden | PortPending |
| `CMD_BLEMODE` | kein Gegenstück gefunden | PortPending |
| `CMD_WIFIMODE` | Seite 5, Auswahl 9 → Seite 4 | Vorhanden; WLAN-Modi und NTP sind in Mini_OS zusammengefasst |
| `CMD_DATETIME` | SystemClock/NTP vorhanden, kein manueller Editor | PortPending |
| `CMD_UPDATEFW` | kein entsprechender Menühandler gefunden | PortPending; geschützte Update-/Bootpfade nicht ungeprüft verändern |
| `CMD_FM_STEREO` | Seite 25, Auswahl 16–18 | Vorhanden |
| `CMD_DSP_PATCHES` | Seite 27 | Vorhanden |
| `CMD_ABOUT` | kein About-Menühandler gefunden | PortPending; Lizenz-/Claim-System bleibt geschützt |

### 10.3 Programme und Spezialansichten

| ATS-Command | Mini_OS-Bestand | Status / Adapterhinweis |
|---|---|---|
| `CMD_PROGRAMMES` | kein gleichwertiges Programme-Untermenü | Neue ATS-Menütabelle vorbereitet |
| `CMD_DECODER_MENU` | Seite 26 zeigt Decoder-Kategorien, nicht die vollständige ATS-Decoderliste | Neue ATS-Untermenüstruktur erforderlich |
| `CMD_CW_DECODER` | Seite 21 / CW-Decoder | Vorhanden; WLAN suspend/restore beachten |
| `CMD_FTX_DECODER` | Seiten 28, 41–45 | FT8/FT4 vorhanden; nicht erneut portieren |
| `CMD_RTTY_DECODER` | kein bestätigter RTTY-Decoder | PortPending |
| `CMD_AMBERWAVE_FTX` | kein bestätigter Amberwave-FT8-View | PortPending; nicht mit vorhandenen FT8-Views gleichsetzen |
| `CMD_WEFAX_DECODER` | kein bestätigter WEFAX-Decoder | PortPending |
| `CMD_NAVTEX_DECODER` | kein bestätigter NAVTEX-Decoder | PortPending |
| `CMD_FM_DX` | kein bestätigter FM-DX-Programmport | PortPending |
| `CMD_BAND_OPENING` | kein bestätigter HF-Bandmonitor-Port | PortPending; EiBi-Ladeliste ist nicht gleichwertig |
| `CMD_MORSE_REMOTE` | kein bestätigter CW-Trainer-/Morse-Remote-Port | PortPending |
| `CMD_RF_MONITOR_MENU` | kein gleichwertiges RF-Monitor-Untermenü | Neue ATS-Menütabelle vorbereitet; Kinder PortPending |
| `CMD_RF_MONITOR` | FM-Panorama-Renderer auf Legacy-Seite 29 | Keine Gleichwertigkeit nachgewiesen; PortPending |
| `CMD_EIBI_ON_AIR` | EiBi-Datei laden auf Seite 5 | PortPending; On-Air-Stationsbrowser ist eine andere Funktion |
| `CMD_WEATHER` | Seite 18 | Vorhandener Spezialbildschirm |
| `CMD_MOON_CALENDAR` | Seite 20 | Vorhandener Spezialbildschirm |
| `CMD_WIFI_INFO` | WLAN-Statusinformationen werden im Display verwendet; Seite 4 ist primär Modusauswahl | Teilweise; Read-only-Informationsansicht gesondert abgleichen |

### 10.4 Verbindliche Adapterregeln

- [x] ATS-`CMD_*`-Werte bleiben von Mini_OS-Commands getrennt.
- [x] Vorhandene Mini_OS-Funktionen werden nur dann als Implemented markiert, wenn ein konkreter Handler/Service vorhanden ist.
- [x] Ein vorhandenes ähnlich benanntes Feature ist kein Gleichwertigkeitsnachweis.
- [x] `CMD_FREQ` / FREQUENZ-LINE bleibt von `CMD_FREQ_KEYPAD` getrennt.
- [x] EiBi-Datei laden bleibt von EiBi ON AIR getrennt.
- [x] Scanner/Seek/FM-Panorama bleiben von ATS-Spektrum und RF-Monitor getrennt.
- [ ] Für jeden Command den finalen Adapter mit Ziel-MenuId, Ziel-EntryId, Legacy-Seite, Auswahlargument und Exit-/Restore-Verhalten festlegen.

## 11. Korrigierter Page-15-Auswahlzähler (2026-12-21)

- [x] Vorhandene AM/KW/MW/LW-Layoutliste im Renderer geprüft: fünf sichtbare Positionen (Zurück plus vier Layouts).
- [x] Vorhandene Layout-ID-Abbildung geprüft: vier auswählbare Layout-IDs.
- [x] Encoder-Rotationsgrenze auf fünf Positionen korrigiert; die nicht gerenderte sechste Auswahl ist entfernt.
- [x] Keine Layoutoption, Layout-ID oder bestehende Renderfunktion entfernt.
- [ ] Nutzerseitigen Build und Hardwaretest durchführen; durch den Nutzer.

## 12. Page-12/MenuSSB-Dispatchprüfung (2026-12-21)

- [x] `MenuSSB::kPage` als symbolischen Aliaswert 12 verifiziert.
- [x] BFO-Seite 12 im Renderer mit zwei sichtbaren Einträgen und Encoder-Auswahlbereich 0–1 verifiziert.
- [x] Dispatchreihenfolge geprüft: Die BFO-Zweige für Auswahl 0 und 1 stehen vor dem späteren `MenuSSB::kPage`-Zweig.
- [x] Im geprüften Hauptsketch und DisplayDriver keine Verwendung von `MenuSSB::itemLabel` gefunden.
- [x] Keine neue Legacy- oder stabile Menü-ID für MenuSSB angelegt.
- [ ] Vor einer späteren Entfernung der MenuSSB-Dateien alle übrigen Quellbaumreferenzen vollständig prüfen und Cleanup separat freigeben.


## 13. ATS-Command-Baseline dokumentiert

- [x] ATS-Radio-Commands mit Mini_OS-Seiten und Services abgeglichen.
- [x] ATS-Settings-Commands mit Mini_OS-Seiten und bekannten Handlers abgeglichen.
- [x] ATS-Programm-Commands mit bestehenden Programmen und PortPending-Status abgeglichen.
- [x] Nicht gleichwertige Features ausdrücklich getrennt gehalten.
- [ ] Auswahlargumente, Ziel-Entry-IDs, ViewKind und Exit-/Restore-Verhalten je Command abschließend festlegen.


## 14. Auswahlpfade und Navigationsaktionen – Quellprüfung (2026-12-21)

**Geprüfte Quelle:** `firmware/ats-mini-os/ats-mini-os.ino`, Blob-SHA `7b9408c438c73670bf0f1a3288447396326510a6`, Branch `dev/first-build-preparation`. Die folgenden Zuordnungen stammen aus dem aktuellen Encoder-/ShortPress-/LongPress-Dispatch. Sie beschreiben den Mini_OS-Iststand, nicht bereits die endgültige ATS-Implementierung.

### 14.1 Bestätigte Untermenü-Einstiege und Auswahlbereiche

| Legacy-Seite | Auswahl | Aktion / Ziel | Rückweg / Seiteneffekt |
|---|---:|---|---|
| 3 – Radio | 2 | Seite 8 – Band | Zurück zu Hauptmenü-Auswahl 2 |
| 3 – Radio | 3 | Seite 7 – Bandbreite | Zurück zu Hauptmenü-Auswahl 3 |
| 3 – Radio | 4 | Seite 9 – Schrittweite | Zurück zu Hauptmenü-Auswahl 4 |
| 3 – Radio | 5 | Seite 11 – AGC/Soft-Mute/AVC | Zurück zu Hauptmenü-Auswahl 5 |
| 3 – Radio | 6 | Seite 12 – BFO | Zurück zu Hauptmenü-Auswahl 6 |
| 3 – Radio | 7 | Seite 27 – DSP-Patch | Zurück zu Radio-Auswahl 7 |
| 5 – Einstellungen | 1 | Seite 2 – Display | Display-Untermenü; Zurück zu Einstellungen-Auswahl 1 |
| 5 – Einstellungen | 2 | Seite 17 – CPU-Profil | Zurück zu Einstellungen-Auswahl 2 |
| 5 – Einstellungen | 4 | Dateimanager öffnen (Seite 6) | Eigener Dateimanager-Flow |
| 5 – Einstellungen | 6 | Seite 14 – FM-Layouts | Legacy-Rückweg über Einstellungen-Auswahl 5/6-Kontext; beim neuen Modell auf UI LAYOUTS normalisieren |
| 5 – Einstellungen | 7 | Seite 15 – AM/KW/MW/LW-Layouts | Legacy-Rückweg über Einstellungen-Auswahl 6/7-Kontext; beim neuen Modell auf UI LAYOUTS normalisieren |
| 5 – Einstellungen | 8 | EiBi-Fahrplandownload | Downloadaktion; danach Rückkehr zum Radio |
| 5 – Einstellungen | 9 | Seite 4 – WLAN-Modus | Zurück zu Einstellungen-Auswahl 9 |
| 5 – Einstellungen | 10 | Boot-Diagnose-Log umschalten | Direkte Aktion; kein Untermenü |
| 3 – Radio | 6 / BFO | Seite 12, Auswahl 1 | BFO-Einstellung verlassen; BFO-Drehmodus wird separat aktiviert |
| 3 – Radio | 7 / DSP | Seite 27, Auswahl 1–3 | DSP-Profil anwenden; danach Rückkehr zum Radio |

### 14.2 Bestätigte Parameter-Auswahlseiten

| Legacy-Seite | Auswahlbereich | Bedeutung / Handler |
|---|---|---|
| 7 – Bandbreite | 0 = zurück; 1..n = Bandbreitenoption | `radio.setBandwidthChoice()`; SSB-Auswahl wird zusätzlich in Settings gespeichert |
| 8 – Band | 0 = zurück; 1..n = Band | `radio.selectBand()`; danach Radio-Rückkehr |
| 9 – Schrittweite | 0 = zurück; 1..n = Schrittweite | `radio.setStepChoice()`; danach Radio-Rückkehr |
| 11 – Empfang | 0 = zurück; 1 = AGC Auto; 2–5 = AGC Gain; 6–9 = Soft-Mute-Stufen; 10–13 = AVC-Gain | Jede erfolgreiche Auswahl wird angewendet und beendet das Menü |
| 12 – BFO | 0 = zurück; 1 = BFO-Drehmodus | BFO-Drehmodus verlässt das Menü und wird als eigener Eingabezustand geführt |
| 16 – Modulation | 0 = zurück; 1 = AM; 2 = USB; 3 = LSB (wenn verfügbar) | `radio.setModulation()`; danach Radio-Rückkehr |
| 25 – RX/FM-Optionen | 0 = zurück; 1–7 = Squelch; 8–12 = ATT; 13–15 = UKW-Region; 16–18 = UKW-Stereo | Konkrete Radio-Parameter werden gesetzt; danach Radio-Rückkehr |
| 17 – CPU-Profil | 0 = zurück; 1..n = Profil | Performance-Profil setzen und speichern; danach Radio-Rückkehr |

### 14.3 Eingabe- und Rückkehrregeln, die der Adapter erhalten muss

- [x] Kurzer Druck auf Hauptmenü-Auswahl öffnet die zugeordnete Legacy-Seite bzw. startet die direkte Aktion.
- [x] Auswahl 0 ist auf mehreren Legacy-Unterseiten ein expliziter Zurück-Eintrag; sie darf nicht pauschal als „Menü schließen“ interpretiert werden.
- [x] Slider für Lautstärke (Seite 1/Auswahl 1) und Helligkeit (Seite 2/Auswahl 1) haben einen eigenen Anpassungszustand: Drehen ändert den Wert, kurzer oder langer Druck beendet die Anpassung.
- [x] BFO besitzt einen separaten Drehzustand außerhalb des normalen Menü-Scrollens.
- [x] Lange Taste beendet Scanner (Seite 23) und Seek (Seite 24) mit Service-Aufräumaktion und Rückkehr an die jeweilige ATS-nahe Auswahl.
- [x] Lange Taste beendet CW (Seite 21) über `cwDecoder.exit()` und stellt WLAN über `restoreWifiAfterDecoder()` wieder her.
- [x] Lange Taste beendet FT8/FT4 (Seite 41) über `stopFtxDecoderSession()`; Audiozustand und WLAN werden kontrolliert wiederhergestellt.
- [x] FT8-Unterseiten 42–45 haben jeweils eigene Rückwege; Preset-Preview (43) muss vor dem Zurückkehren erfolgreich zurückgerollt werden.
- [x] Dateimanager (Seite 6) behandelt Long-Press abhängig vom Modus: Bearbeitung speichern, Verzeichnis hoch, Aktion abbrechen oder Manager schließen.
- [x] Speicher (Seite 22) nutzt Long-Press zum Umbenennen bzw. Speichern eines belegten/leeren Slots; dies ist keine allgemeine Zurück-Aktion.
- [x] Die vollständige Hauptmenü-Auswahl-zu-Zielseiten-Tabelle einschließlich aller 24 Legacy-Auswahlindizes gegen Renderer und Dispatch abgeschlossen.
- [ ] Die vollständige Auswahl-/Argument-Matrix für Scanner, Seek, Decoder-Kategorien und alle dynamischen Presets muss in stabile Entry-IDs überführt werden.
- [ ] Die ATS-Command-Ziele und Mini_OS-Handler müssen danach in einem typisierten Adapter zusammengeführt werden; die Legacy-Seitenzahlen dürfen nicht als neue MenuId/EntryId weiterleben.

**Ergebnis dieser Prüfphase:** Die Radio-Untermenüs, Parameterbereiche und kritischen Long-Press-/Restore-Aktionen sind weiter konkretisiert. Die Matrix ist noch nicht vollständig genug für Runtime-Integration. Es wurde keine Firmwaredatei geändert; keine Actions, Builds, Flash- oder Hardwaretests wurden gestartet.


### 14.4 Vollständige Legacy-Hauptmenü-Auswahlabbildung (Display + Dispatch)

Die alte Mini_OS-Hauptmenüliste besitzt 24 Auswahlindizes (0–23). Sie enthält einen eigenen Zurück-Eintrag und entspricht daher nicht direkt den 23 ATS-Haupteinträgen. Die Tabelle wurde gegen `DisplayDriver.cpp::drawMenu()` und `ats-mini-os.ino` (Zielseitentabelle und Short-Press-Dispatch) abgeglichen.

| Legacy-Auswahl | Angezeigtes Label | Zielseite / Verhalten | ATS-Ziel / Entscheidung |
|---:|---|---|---|
| 0 | Zurück | Menü schließen / Radio | Kein ATS-Menüeintrag; globale Zurück-Aktion |
| 1 | Decoder-Frequenzen | Seite 26 – Decoder-Kategorien | PROGRAMME → DECODER → DECODER-FREQUENZEN |
| 2 | FT8 / FT4 Decoder | Seite 28 – FT8/FT4-Auswahl | PROGRAMME → DECODER; vorhandene Implementierung erhalten |
| 3 | CW DECODER | Seite 21 – CW-Decoder | PROGRAMME → DECODER → CW-DECODER |
| 4 | Modulation | Seite 16 | Hauptmenü → MODULATION |
| 5 | Bänder | Seite 8 | Hauptmenü → BAND |
| 6 | Lautstärke | Seite 1 | Hauptmenü → LAUTSTÄRKE |
| 7 | Keypad | Seite 19 | Hauptmenü → KEYPAD |
| 8 | DUAL RX* | Ziel 255 / keine Aktion | Hauptmenü → DUAL RX; PortPending, Stern ist kein Implementierungsnachweis |
| 9 | VFO A/B* | Ziel 255 / keine Aktion | Hauptmenü → VFO A/B; PortPending |
| 10 | Frequenz* | Ziel 255 / keine Aktion | Hauptmenü → FREQUENZ-LINE; PortPending, nicht mit Keypad gleichsetzen |
| 11 | BFO | Seite 12 | Hauptmenü → BFO |
| 12 | STEP | Seite 9 | Hauptmenü → STEPS |
| 13 | Suche | Seite 24 | Hauptmenü → SUCHE |
| 14 | Scannen | Seite 23 | Hauptmenü → SCANNEN |
| 15 | Speicher | Seite 22 | Hauptmenü → SPEICHER |
| 16 | Rauschsperre | Seite 25 | Hauptmenü → RAUSCHSPERRE |
| 17 | Bandbreite | Seite 7 | Hauptmenü → BANDBREITE |
| 18 | AGC/Dämpfung | Seite 11 – Empfang | Hauptmenü → AGC/DÄMPFUNG; genaue ATS-Aufteilung mit AUTO-LAUTSTÄRKE und SOFT-MUTE abgleichen |
| 19 | Auto-Lautstärke | Seite 11 – Empfang | Hauptmenü → AUTO-LAUTSTÄRKE; Handler-/Auswahlargument noch zu verifizieren |
| 20 | Soft-Mute | Seite 11 – Empfang | Hauptmenü → SOFT-MUTE |
| 21 | Einstellungen | Seite 5 | Hauptmenü → EINSTELLUNGEN |
| 22 | Wetterbericht | Seite 18 | PROGRAMME → WETTERBERICHT |
| 23 | Mondkalender | Seite 20 | PROGRAMME → MONDKALENDER |

**Dispatch-Auffälligkeit – Seite 11:** Der Hauptmenü-Dispatch öffnet Seite 11 für die Auswahlindizes 18, 19 und 20, initialisiert die Auswahl aber nur mit Sonderfällen für die alten Indizes 15, 16 und 17. Diese Sonderfälle treffen laut Zielseitentabelle tatsächlich auf Speicher, Rauschsperre und Bandbreite zu – nicht auf die drei Seite-11-Einstiege. Damit starten AGC/Dämpfung, Auto-Lautstärke und Soft-Mute nach dem geprüften Pfad zunächst auf Auswahl 0 („Zurück“). Das ist als bestehende Dispatch-Inkonsistenz dokumentiert; in dieser Inventur wurde sie nicht im Firmwarecode korrigiert.

- [x] Alle 24 alten Hauptmenü-Auswahlindizes gegen Labels, Zielseitentabelle und Short-Press-Dispatch abgeglichen.
- [x] ATS-Zielposition für jeden vorhandenen Eintrag festgelegt; fehlende Funktionen bleiben PortPending.
- [x] Alte direkte Decoder-, Wetter- und Mondpfade als Umzug in die ATS-Programme-Hierarchie markiert.
- [ ] Die Seite-11-Dispatch-Inkonsistenz bei der späteren Adapterimplementierung gezielt korrigieren und durch statische Prüfung absichern.
- [ ] Die Auswahlargumente der drei Empfangsfunktionen (AGC/Dämpfung, Auto-Lautstärke, Soft-Mute) final gegen die ATS-Commands abgleichen.


## 14.5 Decoder-Kategorien und dynamische Frequenz-Presets

**Geprüfte Quellen:**
- `firmware/ats-mini-os/ats-mini-os.ino`, Blob-SHA `7b9408c438c73670bf0f1a3288447396326510a6`
- `firmware/ats-mini-os/src/display/DisplayDriver.cpp`, Blob-SHA `df6db75597b6a41ae61ca6e2e5d32104ecc298d4`
- `firmware/ats-mini-os/src/radio/DecoderFrequencyList.h`, Blob-SHA `998250aeedb90f0b7ef219bbcd57b0318ce1ff6c`

Die Legacy-Seite 26 ist die Kategorieauswahl. Die dynamischen Seiten 30–40 werden über `decoderCategoryForPage(page) = page - 30` auf elf Kategorien abgebildet. Jede Kategorie enthält einen Zurück-Eintrag plus ihre Presets.

| Kategorieindex | Legacy-Seite | Kategorie | Presets | Startindex im Preset-Array |
|---:|---:|---|---:|---:|
| 0 | 30 | CW | 9 | 0 |
| 1 | 31 | FT8 | 10 | 9 |
| 2 | 32 | FT4 | 8 | 19 |
| 3 | 33 | RTTY | 5 | 27 |
| 4 | 34 | DWD / Pinneberg | 9 | 32 |
| 5 | 35 | NCDXF Beacons | 5 | 41 |
| 6 | 36 | Zeitzeichen | 6 | 46 |
| 7 | 37 | Kurzwellen-Rundfunk | 8 | 52 |
| 8 | 38 | SSB QSO | 7 | 60 |
| 9 | 39 | Signal-/Datenfunk | 5 | 67 |
| 10 | 40 | CB-Funk | 2 | 72 |

**Gesamt:** 11 Kategorien, 74 Presets. Die Arraybereiche sind lückenlos und reichen von Index 0 bis 77.

### Bedien- und Preview-Verhalten

- Encoder-Drehung in Seite 26 wählt zwischen Zurück und elf Kategorien.
- Kurzer Druck öffnet die dynamische Kategorie-Seite 30–40.
- Encoder-Drehung in einer Kategorie wählt zwischen Zurück und den dortigen Presets.
- Nach zwei Sekunden ohne weitere Drehung wird das gewählte Preset tatsächlich auf das Radio angewendet (Band ALL, Modulation, Bandbreite, Frequenz); das ist keine rein grafische Vorschau.
- Kurzer Druck auf ein Preset startet den zugehörigen Decoder oder schließt das Menü nach einer reinen Hörfrequenz-Auswahl.
- Long-Press in einer dynamischen Kategorie kehrt zu Seite 26 zurück und setzt die Preview-Auswahl zurück; ein automatisches Zurücksetzen des bereits eingestellten Radios ist in diesem Pfad nicht implementiert.
- Die Auswahl eines Presets mit DecoderKind CW startet CW und öffnet die CW-Ansicht. WLAN wird für den Decoder suspendiert und bei fehlgeschlagenem Start wiederhergestellt.
- Presets mit DecoderKind FT8 oder FT4 starten die bestehende FT8-/FT4-Session und öffnen die FT8-Ansicht. Offline-Synchronisation wird nur für FT8 Original berücksichtigt.
- Presets mit DecoderKind None sind reine Empfangs-/Tuning-Presets; sie beenden das Menü nach erfolgreicher Abstimmung.
- Die FT8-Preset-Vorschau in den separaten Seiten 42/43 besitzt einen Radio-Snapshot und Rollback. Dieser Schutzmechanismus ist **nicht** identisch mit der allgemeinen Decoder-Frequenz-Vorschau auf Seiten 30–40.

### ATS-Zielzuordnung und Grenzen

- Alle elf Frequenzkategorien gehören im Zielbaum unter PROGRAMME → DECODER → DECODER-FREQUENZEN.
- CW, RTTY, FT8 Original, FT8 Waterfall (Amberwave) und NAVTEX bleiben eigenständige Decoder-Einträge gemäß ATS-Hierarchie.
- Mini_OS-FT4 bleibt als vorhandene Erweiterung erhalten, auch wenn FT4 kein eigener Eintrag in der dokumentierten ATS-Decoderliste ist.
- Die vorhandenen RTTY-Frequenz-Presets beweisen keinen fertigen RTTY-Decoder. RTTY-Decoder-Port bleibt separat offen.
- DWD-/Pinneberg-, NCDXF-, Zeitzeichen-, Rundfunk-, SSB-QSO-, Signal-/Datenfunk- und CB-Presets sind überwiegend reine Empfangs-/Tuning-Presets; sie dürfen nicht als fertige Spezialdecoder dargestellt werden.
- Die Decoder-Frequenzliste darf nicht mit dem ATS-Eintrag DECODER-FREQUENZEN oder mit den eigenständigen Decoder-Ansichten verwechselt werden; sie ist die Mini_OS-Bestandsimplementierung, die in den ATS-Zielpfad einzuhängen ist.

- [x] Alle elf dynamischen Kategorie-Seiten und 74 Presets gegen die Quellarrays abgeglichen.
- [x] Auswahl 0, Encoder-Preview, Short-Press und Long-Press-Verhalten dokumentiert.
- [x] CW-/FT8-/FT4-Startpfade von reinen Hörfrequenz-Presets unterschieden.
- [x] Fehlende RTTY-Decoder-Funktion nicht aus vorhandenen RTTY-Presets abgeleitet.
- [ ] Preset-IDs und Kategorien in stabile MenuEntryIds überführen; keine Seitenzahlen 26/30–40 als neue IDs übernehmen.
- [ ] Radio-Preview-Verhalten für den neuen Menücontroller explizit entscheiden: übernehmen, zurückrollen oder bewusst auf der gewählten Frequenz verbleiben.
- [ ] Beim Port die 74 Frequenz-Presets und ihre Reihenfolge/Modulation/Bandbreite erhalten, sofern keine separat dokumentierte ATS-Abweichung beschlossen wird.

## 14.6 Scanner und Seek – Service-, Eingabe- und Exit-Matrix

**Geprüfte Quellen:**
- `firmware/ats-mini-os/ats-mini-os.ino`, Blob-SHA `7b9408c438c73670bf0f1a3288447396326510a6`
- `firmware/ats-mini-os/src/display/DisplayDriver.cpp`, Blob-SHA `df6db75597b6a41ae61ca6e2e5d32104ecc298d4`
- `firmware/ats-mini-os/src/radio/ScanService.h`, Blob-SHA `6f67d3f128a49ee7a831f650a4c162c57a40d8be`
- `firmware/ats-mini-os/src/radio/ScanService.cpp`, Blob-SHA `98ad5f4df4554211d86b38b19b1529a3212f1184`
- `firmware/ats-mini-os/src/radio/SeekService.h`, Blob-SHA `165d0183fe32eb2dcce5c6aa09af084f8b14c076`
- `firmware/ats-mini-os/src/radio/SeekService.cpp`, Blob-SHA `4e05a4fd7e5a738c41373173dc1c27a1737282fc`

### Scanner – Legacy-Seite 23

- [x] Short-Press bei Idle startet `scanner.start(radio)`; die aktuelle Frequenz wird als Rückkehrfrequenz gespeichert.
- [x] Der Scan verwendet das aktive Band und dessen aktuelle Schrittweite.
- [x] Maximal 256 Messpunkte werden aufgenommen. Ist das Band größer, wird ein auf die aktuelle Frequenz zentriertes 256-Punkte-Fenster verwendet; es ist dann kein vollständiger Bandsweep.
- [x] Der Service arbeitet kooperativ: pro Tick maximal ein Tuning- oder Messschritt; Messung frühestens 560 ms nach dem Tuning, passend zum 500-ms-RSSI/SNR-Aktualisierungszyklus.
- [x] Beim vollständigen Scan oder beim Stop wird die gespeicherte Ausgangsfrequenz wieder eingestellt.
- [x] Während des Scans beendet Short-Press den Scan. Nach vorhandenen Messdaten kann der nächste Short-Press den ausgewählten Messpunkt übernehmen und das Menü schließen.
- [x] Encoder-Drehung nach vorhandenen Messdaten sucht zyklisch den nächsten lokalen RSSI-Peak (mit Fallback auf den stärksten erreichbaren Messpunkt) und stimmt das Radio direkt auf diesen Punkt ab.
- [x] Long-Press stoppt den Scan und kehrt zum Hauptmenü zurück; ein bereits vorhandener Teilscan bleibt als Messdatenbasis verfügbar.
- [ ] Scanner ist nicht gleichbedeutend mit ATS VHF SPEKTRUM oder ALL BAND SPEKTRUM. Diese ATS-Ansichten bleiben eigene Port-/Vergleichsaufgaben.
- [ ] Peak-Auswahl und 256-Punkte-Fenster bei der ATS-Menüintegration als bestehendes Mini_OS-Verhalten erhalten oder eine bewusste, dokumentierte Abweichung beschließen.

### Seek – Legacy-Seite 24

- [x] Short-Press startet Seek, wenn der Service nicht läuft; während des Laufens stoppt Short-Press den Suchlauf.
- [x] Der aktuelle Einstieg verwendet fest `direction=1` (aufwärts) und `threshold=12`; im aktuellen Menü ist keine Richtungs-/Schwellenauswahl vorhanden.
- [x] Seek nutzt die aktive Bandgrenze und Schrittweite; bei USB/LSB wird der Suchbereich auf 1800–30000 kHz begrenzt.
- [x] Pro Kandidat wird mindestens 560 ms auf die aktualisierte Signalqualität gewartet. Ab dem ersten Kandidaten gilt RSSI >= 12 als Treffer.
- [x] Am Bandende wird zyklisch am anderen Bandende weitergesucht.
- [x] Bei Treffer bleibt das Radio auf der gefundenen Frequenz. Bei erfolgloser vollständiger Suche wird die Ausgangsfrequenz wieder eingestellt.
- [x] Long-Press stoppt Seek und kehrt zum Hauptmenü zurück. `SeekService::stop()` stellt dabei die Ausgangsfrequenz nicht selbst wieder her; beim Abbruch kann die zuletzt geprüfte Frequenz aktiv bleiben.
- [ ] Die ATS-Funktion SUCHE muss gegen den ATS-Seek-Handler verglichen werden; Mini_OS-Schwelle 12 und feste Aufwärtsrichtung nicht ungeprüft als ATS-Verhalten übernehmen.
- [ ] Für den neuen Adapter explizit festlegen, ob ein Abbruch die Ausgangsfrequenz wiederherstellt oder die zuletzt geprüfte Frequenz beibehält; keine stillschweigende Verhaltensänderung.

### Gemeinsame Navigationsregeln

- Scanner und Seek sind eigenständige Laufzeitansichten/Services, keine gewöhnlichen Listen-Untermenüs.
- Der neue Menücontroller muss den aktiven Service beim Verlassen sauber stoppen und den passenden Radiozustand erhalten.
- Scanner- und Seek-Long-Press sind nicht mit dem globalen Long-Press zum Schließen eines normalen Menüs gleichzusetzen.
- Keine der beiden Mini_OS-Funktionen belegt die ATS-Spectrum-/RF-Monitor-Funktionalität.

- [x] Service-Zustände, Start-/Stop-Aktionen, Dreh-/Klick-/Langdruckpfade und Radio-Rückkehrverhalten dokumentiert.
- [ ] Stabile Entry-/Command-IDs und ViewKind-Zuordnung für SUCHE und SCANNEN ergänzen.
- [ ] ATS-Handler und Mini_OS-Serviceverhalten direkt gegenüberstellen, bevor der Runtime-Adapter geschrieben wird.


## 14.7 ATS-Quellstandprüfung – Radio-Menüimplementierungen nicht auffindbar

**Prüfstand:** ATS-Referenzrepository `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

### Geprüfte Dateien
- `ats-mini/Menu.h` – Deklarationen für `doSideBar()`, `clickHandler()`, `drawRadioMenuPopup()` sowie die Radio-Parameterfunktionen.
- `ats-mini/ats-mini.ino` – Aufrufstellen für `doSideBar()` und `clickHandler()`; in der vollständigen abgerufenen Datei keine Implementierungen dieser Funktionen gefunden.
- `ats-mini/Draw.cpp` – Aufruf von `drawRadioMenuPopup()`; in der vollständigen abgerufenen Datei keine Implementierung gefunden.
- `ats-mini/Common.h`, `ats-mini/Draw.h`, `ats-mini/Button.cpp` – ebenfalls keine Definitionen der gesuchten Funktionen.
- Der rekursive Git-Tree des genannten Commits wurde geprüft; in den versionierten Dateien sind keine offensichtlichen zusätzlichen Menu-/Radio-Implementierungsdateien vorhanden.

### Konsequenz
Die bisherige Funktions-/Bedienmatrix für Radio-Seitenleiste und Parameter-Popups kann anhand dieses aktuell abgerufenen ATS-Quellstands nicht belastbar vervollständigt werden. Deklarationen und Aufrufstellen belegen noch nicht das tatsächliche Verhalten (Encoderbereiche, Short-/Long-Press, Wertebereiche, Rücksprung und Radio-State).

- [x] ATS-Branch und konkreten Referenz-Commit festgehalten.
- [x] Menu.h, ats-mini.ino und Draw.cpp vollständig abgerufen und nach den Funktionsdefinitionen geprüft.
- [x] Rekursiven ATS-Git-Tree auf weitere versionierte Implementierungsdateien geprüft.
- [ ] Klären, ob der ATS-Branch unvollständig ist, die Implementierungen in einem nicht eingecheckten/generated Source liegen oder ein anderer Referenz-Commit/Branch als Vorlage gilt.
- [ ] Erst nach Klärung die tatsächlichen Handler für Lautstärke, Band, Modulation, BFO, Steps, Bandbreite, Squelch, AGC, AVC/Auto-Lautstärke, Soft-Mute, Dual RX und VFO A/B auswerten.
- [ ] Bis dahin keine Radio-Menü-Adapterimplementierung und keine Verhaltensannahmen aus älteren Quellständen übernehmen.

**Sicherheitsentscheidung:** Keine Firmwaredatei geändert. Keine Builds, GitHub Actions, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624); diese Funktionen sind im Sprachquelltext tatsächlich definiert.
- [x] ATS-Radio-Handler und grundlegende Menüaufrufe gefunden: u. a. `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; die IDs sind weiterhin Commands/Zustandswerte, keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs sind in denselben Quellen enthalten.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die zugehörige Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz für die ATS-Bediensemantik verwenden; englische/italienische Variante nur bei unklaren oder abweichenden Handlerdetails vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die tatsächlich kompilierte Firmware eingebunden werden. Keine Build-Aktion ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt nur hinsichtlich des Build-Include-/Generierungswegs und der Referenzvalidierung teilweise offen. Die Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository wurde ausschließlich gelesen. Mini_OS-Code wurde in diesem Schritt nicht geändert. Keine GitHub Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624); diese Funktionen sind im Sprachquelltext tatsächlich definiert.
- [x] ATS-Radio-Handler und grundlegende Menüaufrufe gefunden: u. a. `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; die IDs sind weiterhin Commands/Zustandswerte, keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs sind in denselben Quellen enthalten.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die zugehörige Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz für die ATS-Bediensemantik verwenden; englische/italienische Variante nur bei unklaren oder abweichenden Handlerdetails vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die tatsächlich kompilierte Firmware eingebunden werden. Keine Build-Aktion ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt nur hinsichtlich des Build-Include-/Generierungswegs und der Referenzvalidierung teilweise offen. Die Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository wurde ausschließlich gelesen. Mini_OS-Code wurde in diesem Schritt nicht geändert. Keine GitHub Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624).
- [x] Radio-Handler gefunden: `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624).
- [x] Radio-Handler gefunden: `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624).
- [x] Radio-Handler gefunden: `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** \`firetvstick2k2-afk/ats-mini-dev\`, Branch \`development\`, Commit \`f018c5181657a5199d897a88bc505a9ba48509d3\`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften \`Menu.h\`, \`ats-mini.ino\` oder \`Draw.cpp\`, sondern in den versionierten Sprachquellen \`ats-mini/Menu_english.cpp.src\`, \`ats-mini/Menu_german.cpp.src\` und \`ats-mini/Menu_italian.cpp.src\`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] \`Menu_english.cpp.src\` vollständig abgerufen; Blob-SHA \`e45256e97c9182e5d2899d4842afa5e8e81ab2d3\`.
- [x] \`Menu_german.cpp.src\` vollständig abgerufen; Blob-SHA \`50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb\`.
- [x] \`Menu_italian.cpp.src\` vollständig abgerufen; Blob-SHA \`949ace8eb768bb02d5ecdb0442245aa5f7977724\`.
- [x] Die drei Dateien enthalten u. a. \`doSideBar()\` (ab Zeile 1216), \`clickHandler()\` (ab Zeile 1263) und \`drawRadioMenuPopup()\` (ab Zeile 2624).
- [x] Radio-Handler gefunden: \`doMode\`, \`doStep\`, \`doAgc\`, \`doBandwidth\`, \`doVolume\`, \`doBfo\`, \`doSoftMute\`, \`doBand\`, \`doAvc\`, \`doMemory\`, \`doSquelch\`, \`clickSeek\`, \`clickScan\`, \`clickVfo\`, \`clickMenu\`.
- [x] \`clickMenu()\` ordnet Radio-Menüpunkte den \`CMD_*\`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] \`Draw.cpp\` ruft \`drawRadioMenuPopup(currentCmd)\` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die \`.cpp.src\`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** \`firetvstick2k2-afk/ats-mini-dev\`, Branch \`development\`, Commit \`f018c5181657a5199d897a88bc505a9ba48509d3\`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften \`Menu.h\`, \`ats-mini.ino\` oder \`Draw.cpp\`, sondern in den versionierten Sprachquellen \`ats-mini/Menu_english.cpp.src\`, \`ats-mini/Menu_german.cpp.src\` und \`ats-mini/Menu_italian.cpp.src\`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] \`Menu_english.cpp.src\` vollständig abgerufen; Blob-SHA \`e45256e97c9182e5d2899d4842afa5e8e81ab2d3\`.
- [x] \`Menu_german.cpp.src\` vollständig abgerufen; Blob-SHA \`50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb\`.
- [x] \`Menu_italian.cpp.src\` vollständig abgerufen; Blob-SHA \`949ace8eb768bb02d5ecdb0442245aa5f7977724\`.
- [x] Die drei Dateien enthalten u. a. \`doSideBar()\` (ab Zeile 1216), \`clickHandler()\` (ab Zeile 1263) und \`drawRadioMenuPopup()\` (ab Zeile 2624).
- [x] Radio-Handler gefunden: \`doMode\`, \`doStep\`, \`doAgc\`, \`doBandwidth\`, \`doVolume\`, \`doBfo\`, \`doSoftMute\`, \`doBand\`, \`doAvc\`, \`doMemory\`, \`doSquelch\`, \`clickSeek\`, \`clickScan\`, \`clickVfo\`, \`clickMenu\`.
- [x] \`clickMenu()\` ordnet Radio-Menüpunkte den \`CMD_*\`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] \`Draw.cpp\` ruft \`drawRadioMenuPopup(currentCmd)\` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die \`.cpp.src\`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.9 Detaillierte ATS-Radio-Verhaltensmatrix

- [x] Eigene Referenzmatrix erstellt: [`docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`](ATS_RADIO_MENU_BEHAVIOR_MATRIX.md).
- [x] `enc`/`enca`-Zuordnung, Radio-Parameter-Handler, Short-/Long-Press-Verhalten, VFO-/Memory-/Band-State und Popup-Anzeige anhand der deutschen ATS-Quelle dokumentiert.
- [x] Build-Sprachauswahl verifiziert: `.github/workflows/build.yml` kopiert `Menu_german.cpp.src` nach `Menu.cpp`; `ats-mini/Makefile` kompiliert `Menu.cpp`.
- [ ] Physische Short-/Long-Press-Erzeugung, Parameter-Tabellen, Seek-/Scan-Core und Persistenzpfade noch nachverfolgen.
- [ ] Adapter weiterhin gesperrt, bis die offenen Core-Abhängigkeiten belegt sind.

**Arbeitsregel eingehalten:** Nur Dokumentation im Mini_OS-Branch geändert; ATS-Repository nur gelesen. Keine Builds, Actions, Tests oder Hardwarezugriffe gestartet.

## 14.10 Physische Button-Zeitgrenzen verifiziert

- [x] Button-Debounce: 50 ms; Click: 50–<500 ms; mittlerer Druck: 500–<2000 ms; echter Long-Press: ab 2000 ms während des Haltens.
- [x] `clickHandler(..., bool shortPress)` erhält `true` für den mittleren Druck, nicht für den >=2-s-Long-Press. VFO-A/B-Klickzuordnung entsprechend präzisiert.
- [x] Detaillierte Korrektur und Quellenbelege stehen in `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 8.
- [ ] Mini_OS-Interaktionsentscheidung zum Mitteldruck dokumentieren, bevor ein Adapter diese Bedienung übernimmt.

## 14.11 SEEK-/SCAN-Core geprüft

- [x] SEEK: AM/FM nutzt Hardware-Stationensuche; SSB nutzt BFO-Step-Navigation; Zeitplanmodus nutzt EiBi next/previous.
- [x] SCAN: Center-Sweep mit 10-kHz-Schritten, RSSI/SNR-Messung, Abbruch über Rotary/Button/BLE/Serial/TCP und Wiederherstellung von Frequenz/BFO/Mute dokumentiert.
- [x] Details und Quellenstellen: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 9.
- [ ] `seekMode()`-Persistenz und `SCAN_POINTS`-Konstante nachweisen.
- [ ] ATS-SCAN mit bestehender Mini_OS-Scanner-Engine vergleichen; nichts ersetzen, bevor die Semantik klar ist.

## 14.12 SEEK-/SCAN-Konstanten und SEEK-Zustand abgeschlossen

- [x] SEEK-Modus ist ein nicht persistenter static-RAM-Zustand; Zeitplan ist nur aktiv, wenn kein FM-Modus, EiBi-Daten und Uhr verfügbar sind.
- [x] SCAN verwendet 256 Punkte und 10-ms-Polling; Tune-Complete-Fallback nach 350 ms.
- [x] Detaillierte Belege: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 10.
- [ ] Memory-Speicher-/Löschpfad und VFO-Persistenz noch prüfen.

## 14.13 VFO-/Memory-Persistenz geprüft

- [x] VFO A/B speichert beide Slots plus aktiven Slot persistent im bands-Namespace.
- [x] Memory-Slots liegen im RAM und besitzen einen separaten SAVE_MEMORIES-Preferences-Pfad.
- [ ] clickMemory() ruft setMemory() auf, fordert im sichtbaren Menüpfad aber kein SAVE_MEMORIES an. Klären, ob weiterer Hintergrundpfad speichert oder ein ATS-Referenzfehler vorliegt.
- [x] Details: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 11.
- [ ] Mini_OS-Memory-UX erst nach geklärter Persistenzsemantik festlegen.


## Ergänzung 2026-12-21: Memory-Prüfung und Modell-Runtime-Abgleich

- [x] ATS-Memory-Persistenzpfad abschließend eingegrenzt; gezielter Save-Request fehlt im lokalen Menü-Klickpfad. Einzelheiten und Quellen-SHAs: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 12.
- [x] Mini_OS MemoryService ist mit der Legacy-Seite 22 verbunden: Startup-Laden, Speichern, Recall und Long-Press-Umbenennen.
- [ ] Explizite Löschbedienung für belegte Slots festlegen; `MemoryService::erase()` ist vorhanden, aber im sichtbaren Menüpfad nicht aufgerufen.
- [x] Das neue ATS-Menümodell ist derzeit deklarativ; der Sketch nutzt weiterhin Legacy-`menuPage`/`menuSelection` und enthält keine Runtime-Referenz auf `MiniOsMenu` / `CommandId`.
- [ ] Adapter-API und schrittweises Routing entwerfen; bestehende Legacy-Funktionen bis zur erfolgreichen Einzelmigration beibehalten.

**Korrektur des früheren offenen Memory-Punkts:** Es ist nicht mehr offen, ob ATS `clickMemory()` einen gezielten `SAVE_MEMORIES`-Request stellt; im untersuchten lokalen Klickpfad tut es das nicht. Ein späterer allgemeiner `SAVE_ALL`-Vorgang kann die Änderung mitnehmen, ist aber keine direkte Persistenzgarantie.

## Ergänzung 2026-12-21: Adapter-Lookup und Legacy-Index-Abweichung

### Deklaratives Modell

- [x] `MenuEntryDefinition` enthält Parent-ID, stabile Entry-ID, Command-ID, Entry-Kind, Availability, Zielmenü, View-Kind und Label.
- [x] 14 getrennte Definitionstabellen erkannt.
- [x] Noch kein zentraler Katalog vorhanden, der `MenuId` in Tabellenzeiger und Count auflöst.
- [x] `menuEntryCount()` ist nur ein Template-Helfer für eine bereits bekannte Tabelle und kein Lookup-Dispatcher.

### Legacy-Runtime

- [x] `ats-mini-os.ino` bindet `MenuModelDefinitions.h` nicht ein.
- [x] Menü-Klicks werden weiterhin anhand von `menuPage` und `menuSelection` in expliziten Zweigen behandelt.
- [x] Das Legacy-Hauptmenü verwendet `targetPages[24]`.
- [x] **Nicht kompatible Position 0:** Legacy-Hauptmenüindex 0 schließt das Menü (Zurück); Modelltabellenindex 0 ist `MainVolume`. Deshalb darf keine direkte Indexkonvertierung erfolgen.
- [ ] Vollständige Zuordnung aller Legacy-Menüseiten zu stabilen `MenuId`-Werten erstellen.
- [ ] Vollständige Zuordnung aller Modell-Commands zu existierenden Runtime-Handlern erstellen.

### Adapter-Vertrag – Entwurfsentscheidung

1. Katalog: `MenuId -> {entries, count}`, mit expliziten Fällen für alle unterstützten Menüs.
2. Lookup: `MenuId + MenuEntryId -> const MenuEntryDefinition*`; Parent-ID und eindeutige ID validieren.
3. Gate: `PortPending` blockieren; `Conditional` nur nach konkreter Runtime-Prüfung zulassen.
4. Routing: `CommandId` nur über explizite Registry auf bestehende Handler abbilden.
5. Navigation: Submenu/Back nur über validiertes `targetMenu`; Legacy-Seite separat abbilden.
6. Fehler: typed result statt stiller No-op oder implizitem Fallback.
7. Übergang: Legacy-Seiten und Services bleiben zunächst aktiv; keine Radio-/Persistenzlogik duplizieren.

- [x] Vertragsanforderungen und Indexrisiko dokumentiert.
- [ ] Adapterheader/-quelle erst nach Abschluss des Seiten- und Command-Mappings implementieren.
- [ ] Einen risikoarmen Submenu-/Back-Pilot nachweisbar auswählen.

**Quellstände:** `MenuModelDefinitions.h` `372c7059ced6aaad97eddb54ac03951211adf865`; `ats-mini-os.ino` `7b9408c438c73670bf0f1a3288447396326510a6`. Keine Runtime-Datei geändert.

## Ergänzung 2026-12-21: Display- und Seitenmodell-Abgleich

- [x] `DisplayDriver::drawMenu()` zeigt eine eigenständige Legacy-Hauptmenüliste (24 Positionen).
- [x] Legacy beginnt mit „Zurück“ und enthält zusätzliche Mini_OS-Funktionen wie Decoder-Frequenzen, FT8/FT4, CW-Decoder, Wetter und Mondkalender.
- [x] ATS-Modell-Hauptmenü beginnt mit Lautstärke und hat andere Hierarchie-/Eintragsstruktur.
- [x] Dynamische Listen (Band, Modulation, Bandbreite, Schrittweite) hängen vom aktuellen Radiozustand bzw. BandManager ab.
- [x] Memory, SEEK, SCAN, CW, Decoder und FT8 werden als eigene Spezialseiten gerendert.
- [ ] Legacy-Seiten vollständig in ATS-Entsprechung / Mini_OS-Erweiterung / Spezialansicht klassifizieren.
- [ ] Dynamische Datenquellen und Rücksprungkontext für jeden Pilotpfad dokumentieren.
- [ ] Pilot erst auswählen, wenn Rendering und Eingabe-Semantik gemeinsam abgeglichen sind.

**Adapter-Regel:** Keine neue ATS-Tabelle ungeprüft an die alte `drawMenu()`-Auswahl übergeben. Stabile Entry-IDs sind notwendig, aber allein nicht ausreichend; auch Darstellung, dynamische Auswahl und Navigationskontext müssen explizit zugeordnet sein.

**Quelle:** `DisplayDriver.cpp` Blob `df6db75597b6a41ae61ca6e2e5d32104ecc298d4`.

## Ergänzung 2026-12-21: Vollständiges Command-Mapping und Pilot

- [x] Alle ATS-Hauptmenü-Commands gegen Legacy-Seiten geprüft.
- [x] Programme-/Decoder-/RF-Monitor-Befehle geprüft.
- [x] Layout- und Settings-Befehle geprüft.
- [x] Dynamische/zusammengelegte Legacy-Seiten 11 und 25 als Mehrfachzuständigkeiten markiert.
- [x] Spezialseiten 18–28, 30+ und 41–45 erfasst.
- [x] Nicht gleichwertige Funktionspaare ausdrücklich getrennt (u. a. AVC/Auto-Volume, EiBi-Download/EiBi ON AIR, Keypad/Frequency Line, Scanner/Spektrum).
- [x] Pilot ausgewählt: `MainBack` → `Back` → `closeMenuToRadio()`.
- [x] Menü-Katalog und ID-Lookup implementieren.
- [x] MainBack-Pilot über ID-Lookup und Routability-Prüfung angebunden.
- [ ] Legacy-Rendering parallel erhalten.

**Wichtig:** Das ausführliche Tabellenmapping und die Begründungen stehen in `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 14.3. Ein als `Implemented` deklarierter Eintrag gilt erst dann als runtime-verfügbar, wenn die konkrete Command-/Entry-ID auf einen semantisch passenden Handler abgebildet wurde.



## Ergänzung 2026-12-21: zentraler ID-Katalog und MainBack-Pilot

- [x] Zentrale Registrierung aller 14 Menütabellen in `MenuModelCatalog.h`.
- [x] Menü- und Entry-Lookup anhand stabiler IDs, unabhängig von Tabellenpositionen.
- [x] Availability-/Kind-/Command-Prüfung; `PortPending` und `Conditional` werden nicht freigegeben.
- [x] Pilot `MainBack` im bestehenden Legacy-Klickpfad angebunden.
- [x] Bestehender Rücksprung `closeMenuToRadio()` bleibt unverändert.
- [x] Lookup-Fehler führt zu keiner Aktion.
- [ ] Nächsten risikoarmen Command nach separater Semantikprüfung auswählen.
- [ ] Weitere Routingpfade einzeln ergänzen und mit den Dokumenten abgleichen.
- [ ] Nutzer-Build und Hardwaretest ausstehend.

**Runtime-Dateien:** `firmware/ats-mini-os/src/menus/MenuModelCatalog.h` (neu) und `firmware/ats-mini-os/ats-mini-os.ino`.  
**Scope:** Kein Legacy-Renderer ersetzt; keine ATS-Quelldatei geändert; keine Actions/Builds/Tests gestartet.
