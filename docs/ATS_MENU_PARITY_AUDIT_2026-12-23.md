# Galaxy OS – Menüparität mit ATS Mini Dev (23.12.2026)

## Verbindlicher Referenz- und Arbeitsstand

- Ziel: ausschließlich `firetvstick2k2-afk/Galaxy-OS`, Branch `dev/first-build-preparation`.
- Referenz: `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, HEAD `f018c5181657a5199d897a88bc505a9ba48509d3` (nur gelesen).
- Ausgangs-HEAD Galaxy OS: `6f070881999a4ebe50aa6681ed526d148e408c20`, Run #119 grün. Neuer Commit/CI ist separat zu verifizieren.
- Gelesen: ATS `Menu_german.cpp.src`, `Menu.h`, `Common.h`, `Draw.cpp`, `About.cpp`, `Display.h`, Sketch; Galaxy `MenuModel*`, `DisplayDriver.cpp`, `galaxy-os.ino`, WLAN-Modusschnittstelle.
- Nutzerfotos bestätigen die Abweichungen: Galaxy-Einstellungsüberschrift überlappt Produktname, NTP-Auswahl doppelt und abgeschnitten, uneinheitliche Schrift; ATS hat kompakte getrennte Kopfzeile, drei Zeilen, BACK vor Helligkeit. Keine Fotos im Repo abgelegt.

## Paket 1 – gemeinsames Menüfundament, WLAN und ÜBER

- [x] ATS verwendet tatsächlich LovyanGFX Font0 (6×8), Font2 (16px) und Font4 (26px), nicht FreeSansBold/Orbitron als Standard-XXL-Menüschrift. Listen und gemeinsame Werte-Popups auf Referenzfamilie, passende Positionen, Farben, Footer, transparente Schrift und explizite UTF-8-Messung umgestellt. Titel, Produkttext und Zähler haben getrennte Regionen. Bei langen Werten passen Font2/Font0 und erst nötigenfalls Ellipse statt Überlauf. Keine Decoder-Ansicht im geschützten FTX-Renderer geändert.
- [x] Root-Einstellungen aus einem semantischen Katalog dargestellt, rotiert und geklickt; BACK als erste Zeile mit Rückkehr zum ausgewählten Hauptmenüpunkt EINSTELLUNGEN. Rückkehr von Settings-Kategorien anhand stabiler Eintrags-ID statt verschobener Zahlen. Helligkeit öffnet direkt die Regelung.
- [x] Auch Hauptmenü, Programme, Decoder-Liste, RF-Monitor und Settings-Unterkategorien beziehen Anzeigenamen/PortPending aus ihren Katalogen; tatsächlich fehlende Funktionen erhalten die bereits vereinbarte Sternkennzeichnung, vorhandene FT8-Auswahl bleibt unverändert.
- [x] USB-LOGGING ist die einzige entsprechende sichtbare Root-Einstellung und zeigt EIN/AUS; keine Änderung an interner Diagnostik.
- [x] WLAN: ATS-Referenz enthält die fünf Werte Off, WEB CTRL, WEB+Conn, Connect, Sync Only und WLAN-Info. Galaxy nutzt identische Auswahl und bestehende unveränderte Modus-IDs. Beim bloßen Öffnen oder Rotieren wird WLAN nicht aktiviert; Auswahl fordert die vorhandene sichere Modusänderung an und schließt bei Annahme. WLAN-Info zeigt tatsächlichen Modus, Status, SSID/IP, AP-/Signal-/Hostinformation und Klick zurück. Zusätzlich ausdrücklich gewünschte BACK-Auswahl mit sichtbarem Hinweis und Rückkehr zu Einstellungen, ohne Netzwerkänderung.
- [x] ÜBER: zuvor PortPending und praktisch nicht benutzbar. Jetzt zwei kompakte Informationsseiten mit Builddatum, korrekter Galaxy-OS-Projektkennung und Referenz-/Bibliothekscredits; Encoder wechselt Seiten, Klick führt zurück. Keine erfundene Release-Versionsnummer oder Lizenzänderung.
- [x] Host-Test für Katalog, Root-BACK, routbares ÜBER, USB-Log, eindeutige IDs, WLAN-Modus-/Info-/Back-Auswahl und geschützte CW/RTTY-Platzhalter hinzugefügt; CI führt ihn vor Firmware-Compile aus.
- [x] Automatischer Run #120 zu `615b2d86fde53cba3a296eb8197feaebe80ae15e` komplett grün: Host-Menütest, Firmware-Compile, Slotlimit und Release erfolgreich ([Run](https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/51229910042)). Gerätetest weiter offen.

## Settings-Pfadmatrix – tatsächliche ATS-Quelle und Galaxy-Abgleich

Das ATS-Array enthält 22 Einträge; der tatsächliche Renderer fügt BACK an Position 1 ein und überspringt wegen seiner expliziten Indexabbildung ZOOM-MENUE. Diese Inkonsistenz wird nicht als Indexfehler nachgebaut. Galaxy hat gemäß früherer Nutzerentscheidung SCHLAF, SCHLAFMODUS, ZOOM-MENÜ und SCROLLRICHTUNG entfernt; keine Wiederaktivierung ohne neue Freigabe. Die übrigen Galaxy-spezifischen Kategorien sind noch zu entflechten.

| ATS sichtbarer Pfad | Galaxy nach Paket 1 / nächster Prüfschritt |
|---|---|
| BACK | Root klickbar, Auswahl im Hauptmenü wiederhergestellt |
| HELLIGKEIT | Direkter ATS-Slider, Bestätigen/Zurück; Persistenz prüfen |
| DATUM-ZEIT | PortPending, geplanten Editor getrennt abgleichen |
| UTC OFFSET | PortPending, nicht fälschlich als fertig ausgeben |
| SCHLAF / SCHLAFMODUS | Bewusst entfernt (Nutzerentscheidung) |
| THEMEN | Werte-Popup-Font korrigiert; tatsächliche Themen, Back und Auswahlpfade weiter prüfen |
| UI DESIGNS | Paket 2: einzelner direkter Werte-Selector, acht vorhandene Galaxy-Layouts |
| SCROLLRICHTUNG | Bewusst entfernt |
| RDS-RADIO TEXT | PortPending; bestehende RDS-Darstellung und mögliche Adapter prüfen |
| UKW STEREO / UKW REGION | Paket 2: zwei direkte Werte-Popups; tatsächliche zusätzliche Galaxy-Optionen erhalten |
| KALIBRIEREN | PortPending; geschützte Radiohardware nicht unaufgefordert verändern |
| DSP PATCHES | Wert-Popup vorhanden; Referenzoptionen und Rückweg prüfen, keine DSP-Kernänderung |
| LADE EiBi | Paket 2: direkter bisheriger Downloadpfad, Runtime-Statusanzeige am Gerät prüfen |
| UPDATE FIRMWARE / USB PORT / TCP PORT / BLUETOOTH | PortPending; vorhandene Dienste gezielt gegen tatsächliche ATS-Optionen prüfen, keine unaufgeforderten Firmware-Updates oder Sicherheitsänderungen |
| WLAN-VERBINDUNG | Paket 1, direkter Referenz-Selector + Info + ausdrücklicher BACK |
| ÜBER | Paket 1, echte zwei Informationsseiten + Rückkehr |
| DIAGNOSE-LOG | Bewusste Galaxy-Abweichung USB-LOGGING EIN/AUS |
| SPEICHER / SYSTEM/LEISTUNG / VERBINDUNG / RADIOEMPFANG | Paket 2: Kategorien entfernt; NTP im WLAN-Selector, Squelch im Hauptmenü, direkte Erweiterungen Dateimanager/CPU/Dämpfung |

## Weiteres Abnahme-Gate

- [x] Vollständigen Run #120 zu Paket 1 als grün verifiziert (23.12., 04:01 Uhr MEZ).
- [x] Paket 2: Settings-Root-Hierarchie entflechtet und direkte vorhandene Werte-/Aktionspfade eingerichtet; siehe Details unten. Automatischer Run und echte Gerätetests bleiben offen.
- [ ] Dann Radio-Parameter (Band, Modulation, Step, BFO, Such-/Scan-/Speicherpfad, Squelch, Bandbreite, AGC/Dämpfung, Soft-Mute) einzeln gegen ATS-Optionen, Bedienung und Darstellung prüfen.
- [ ] Programme, Decoder-Frequenzwahl, RF-Monitor, aktuelle Layoutauswahl und Schnellmenü: sämtliche sichtbaren Pfade, echte Adapter und Rückkehrzustände prüfen. PortPending-Programme nicht portieren oder aktivieren.
- [ ] **Sichtbares und tatsächlich funktionierendes BACK/EXIT in jedem Menü/Untermenü** (Nutzerwunsch 03:36), auch wo die Referenz nur einen Klick/Long-Press anbietet. Keine Sackgassen, keine nur versteckten Long-Press-Ausgänge. Bestätigung, Abbruch und Zustandserhalt nachvollziehbar.
- [ ] Alle definierten Layout-/Wertpfade auf 320×170 auf Überläufe, gleiche Font-Wirkung und klare Kopf-/Fußzeile prüfen. Reale Geräteparität bleibt Nutzer-Hardwaretest.
- [ ] Geschützte Bereiche bleiben unverändert: Decoder-DSP/Audio/Slot-Lifecycle, Radio-Core, Boot/Flash/Partition/Pins, Lizenzierung, ATS-Referenzrepo. Manuelle Flash-/Workflow-Aktionen durch den Nutzer.

## Paket 2 – direkte Einstellungen und Entflechtung (04:02 MEZ)

Ausgang: Galaxy `615b2d86fde53cba3a296eb8197feaebe80ae15e`, grüner Run #120. ATS weiterhin `f018c5181657a5199d897a88bc505a9ba48509d3`; nur gelesen. Abgleich mit `Menu_german.cpp.src` insbesondere Zeilen 360–450 (Wertelisten), 710–750 (Encoder), 1180–1210 (Settings-Dispatch), 2270–2325 (SettingsPopup). Die ausgearbeiteten Galaxy-Adapter behalten die existierenden Hardware-, Speicher- und Layout-IDs; Drehen ändert die Auswahl, Bestätigen wendet an, BACK verwirft ohne Änderung. Das ist bei live wirkenden ATS-Empfangsoptionen eine bewusste stabilitätsorientierte Zwischenlösung.

| Vorheriger Pfad | Neu / Begründung |
|---|---|
| EINSTELLUNGEN → SPEICHER → DATEIMANAGER | DATEIMANAGER direkt, vorhandener Dateimanager und Rückweg zur aufrufenden Zeile erhalten |
| EINSTELLUNGEN → SYSTEM/LEISTUNG → CPU-PROFIL | CPU-PROFIL direkt, Profile/Persistenz unverändert; SYSTEMINFO war ausschließlich PortPending und keine ATS-Funktion, bleibt als spätere Idee dokumentiert, nicht als leere zusätzliche sichtbare Kategorie |
| EINSTELLUNGEN → VERBINDUNG → WLAN-MODI / NTP | Bereits in direkter WLAN-VERBINDUNG (Sync Only ist NTP), kein doppelter Menüpfad |
| EINSTELLUNGEN → RADIOEMPFANG → RSSI/SNR bzw. RAUSCHSPERREN-OPTIONEN | Hauptmenü RAUSCHSPERRE direkt, ausschließlich die vorhandenen sieben Squelch-Presets, keine Vermischung mit Stereo, Region, Dämpfung. Aktueller Schwellenwert vorausgewählt, BACK ohne Änderung. ATS erlaubt feinere Werte und Modusumschaltung; exakter Radio-Parameterausbau bleibt nächste Etappe. |
| EINSTELLUNGEN → RADIOEMPFANG → DÄMPFUNG | Direkt als Galaxy-Erweiterung, fünf vorhandene Werte Auto/4/8/16/24 auf identische Tuner-Indizes abgebildet; spätere Integration in AGC/DÄMPFUNG im Radio-Paket prüfen. |
| UKW STEREO | Eigener ATS-Wertepopup: Auto und Mono wie Referenz, zusätzlich vorhandene Galaxy-Stereo-Priorität mit unveränderter ID. |
| UKW REGION | Eigener Popup: EU/AU, US und Japan. ATS fasst EU/JP/AU zusammen, Galaxy unterscheidet wegen tatsächlicher abweichender Bandgrenzen Japan; Werte nicht zusammenlegen. |
| UI DESIGNS / UI LAYOUTS | Beide Pfade öffnen denselben einzelnen ATS-Wertepopup. Keine künstliche Layout-Gruppenebene; alle vier vorhandenen FM- und vier AM-Layouts samt separaten gespeicherten IDs erhalten. Vorauswahl anhand aktuellem Radiomodus. ATS hat elf Layouts, die nicht vorhandenen Renderer werden nicht vorgetäuscht oder in diesem Menüpaket portiert. |
| LADE EiBi | Wie ATS direkter Aufruf statt Zwischenmenü mit zweitem Klick; bisheriger Download-/WLAN-Wartepfad bleibt genau erhalten. |
| THEMEN, DSP PATCHES, CPU-PROFIL | Einheitlicher Referenz-Parameterrahmen inkl. BACK bei Auswahl 0, kein Wechsel zur alten großen Legacy-Anzeige. Vorhandene Themen/Patchprofile/CPU-Werte unverändert. |
| HELLIGKEIT | Klick speichert und kehrt aus Settings-Popup zur zuvor gewählten Root-Zeile zurück, passend zum sichtbaren Zurück-Hinweis. Lautstärke bleibt bestehender Direktregler. |

- [x] Vier künstliche Settings-Kategorien aus sichtbarer Tabelle, Renderer und Click-Dispatch entfernt; echte Galaxy-Erweiterungen bleiben drei direkte Endeinträge (Dateimanager, CPU, Dämpfung). Einstellungen jetzt 22 Einträge durch bewusste Abweichungen, nicht aufgrund künstlicher Auffüllung.
- [x] Gemeinsame, typisierte Wertelisten für Stereo, Region, Dämpfung, Squelch und UI-Design treiben Auswahlgrenzen, Texte, reale IDs, Vorauswahl und Klick. Keine Auswirkung bei Drehen oder BACK; LongPress kehrt ebenfalls zum aufrufenden Menü zurück.
- [x] Bestehende Werte-Popups zeichnen auch BACK im selben Stil, Band-Selector vermeidet das potenziell ungültige Indexieren der Hauptmenüliste.
- [x] Host-Test um sämtliche neuen Wertemappings, BACK, eindeutige Indizes, acht vorhandene Layouts und Wegfall der Kategorien erweitert.
- [x] Run #121 zu `dff4f78ccff2a7233428800179bf79576e2c03d7` vollständig grün: Menü-Hosttests, Firmware-Compile, Slotlimit und Release erfolgreich ([Run](https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/51234419338)).
- [ ] Gerätetest: jede Wahl mit Drehung abbrechen, bestätigte Wahl nach Neustart prüfen, FM/AM-Layouts getrennt, EiBi-Aufruf und WLAN-Wartepfad, Rücksprung Dateimanager/CPU. Kein Flash-/Gerätetest oder manuell gestarteter Build durch Assistenten.

### Nächste Schritte
- [ ] Radio-Parameter einzeln nach ATS, insbesondere getrennte AGC/Dämpfung und Soft-Mute, Squelch-Werte/Modus, Band, Step, BFO, Such-/Scan-/Speicherführung, kompakte Sidebar. Dämpfung als temporäre Settings-Erweiterung nach sinnvoller Platzierung im Radio-Menü neu bewerten, nicht entfernen bevor der reale Pfad erhalten ist.
- [ ] Noch verbleibende nicht vorhandene Settings-Funktionen DATUM-ZEIT, UTC OFFSET, RDS, Kalibrierung, USB/TCP/Bluetooth, Firmwareupdate sind echte PortPending und nicht als nutzbar behauptet; zunächst vorhandene Schnittstellen bzw. sichere Anzeige-/Adapterpfade prüfen. Geschützte Kern-/Hardware-/Lizenzbereiche bleiben tabu.
- [ ] Alle Programm-/Decoder-Unteransichten, Speicherdialoge und Spezialansichten mit sichtbarem tatsächlichem BACK/EXIT. Kein DSP-/Audio-/FTX-Lifecycle-Eingriff.

## Paket 3 – Radio-Parameter und Rückwege (23.12., 04:23 MEZ)

Ausgangs-HEAD `dff4f78ccff2a7233428800179bf79576e2c03d7`, Run #121 grün. Referenz ATS ausschließlich gelesen (HEAD `f018c5181657a5199d897a88bc505a9ba48509d3`): `Menu_german.cpp.src` Zeilen 670–681 (Squelch-Klick), 874–924 (AGC, Modus, Squelch, Soft-Mute, Band), 1107–1127 (Hauptmenü), 2624–2710 (Parameter-Popups). Galaxy `TunerDriver.cpp` und `RadioCore` nur bezüglich vorhandener Grenzwerte und Adapter gelesen. Kein Eingriff in eigentliche Empfangs-, Tuner-, Decoder-, Audio- oder Speicherdienste.

| Menü | Korrektur/Abweichung |
|---|---|
| AGC/DÄMPFUNG | Ein eigener direkter Wertepopup, mit bestehenden AGC-Auto-/vier Manualwerten und ATT-Aus-/vier Dämpfungswerten. Bisher gemeinsame AGC/Soft-Mute-Liste entfällt; Dämpfung ist jetzt am richtigen Hauptmenüpunkt, nicht doppelt in Einstellungen. Aktueller effektiver ATT bzw. AGC-Wert wird vorausgewählt. Bestehende ATT-Übersteuerung wird beim expliziten AGC-Bestätigen deaktiviert, sonst hätte der gewählte AGC-Wert keine Wirkung. Kein Tuner-Code geändert. Einzelwerte werden weiterhin mit bestehendem NVS-Adapter gespeichert. |
| SOFT-MUTE | Eigenes direktes Wertepopup samt Balken, aktuell 0/4/8/12 dB und BACK. Galaxy-Tuner erlaubt genau diese vier Werte; ATS bietet 0–32, keine nicht unterstützten Werte vorgetäuscht. |
| RAUSCHSPERRE | Eigener ATS-artiger Wert-/Balkenpopup mit vollständigem vorhandenen Tunerbereich 0–100 dB, statt sieben grober Presets. RSSI/SNR per Langdruck umschaltbar, Drehen ändert den Vorschauwert, Klick bestätigt, BACK auswählbar an beiden Enden des Bereichs. OFF ist je Modus vorhanden; keine Änderungen beim bloßen Drehen/Abbrechen. ATS geht bis 127, Galaxy-API endet tatsächlich bei 100; kein Kern-Eingriff. |
| BFO | Hauptmenü öffnet direkt die sichtbare Wertanzeige (Hz und Balken), kein „BFO einstellen“-Zwischenmenü und kein unsichtbarer Einstellmodus. Bestehende 10-Hz-Schritte und ±16 kHz bleiben. Klick/LongPress speichern und EXIT zur Radioansicht. Alte interne Seite 12 nicht mit neuer Page 61 überlagert. |
| SPEICHER | 99 Slots + separat auswählbarer BACK-Sentinel, weder Abruf noch Speichern bei BACK. Anzeige des tatsächlich gewählten gespeicherten Senders (Name/Frequenz) statt aktueller Radiofrequenz; leerer Slot klar gekennzeichnet. Namenseditor: explizite Abbruchauswahl am Ende, zusätzlich gedreht bei gedrücktem Encoder; Klick/LongPress bei BACK verwirft, normale LongPress-Speicherfunktion erhalten. |
| SUCHE | Direkte Start/Stop-Ansicht plus separat auswählbares BACK, Klick auf BACK stoppt denselben Service wie bisheriger LongPress und kehrt zum gewählten Hauptmenüpunkt zurück. |
| SCANNEN | BACK auch bei laufendem oder fertigem Scan über Drehwahl, bei Peak-Auswahl nach Umlauf oder bei nur einem Peak. Extra Bool statt reserviertem 8-Bit-Peakindex, alle 256 Messpunktindizes bleiben darstellbar. Klick auf BACK nutzt vorhandenen Stop- und Return-Pfad; Peak-Logik bleibt unverändert. |
| Farben/Schriften | Neue und gemeinsam genutzte Radio-Parameteransichten verwenden Referenz-Formen und Font0/2/4, keine Legacy-Bold-Popups für AGC/Soft-Mute/BFO. Utilities mit Cyanrahmen, kompakterer Schrift, getrennten Bedienhinweisen. |

- [x] Display-Tabelle, Auswahlgrenzen, aktueller Wert, Klick- und Rückwege für die obigen Adapter abgeglichen.
- [x] Host-Test deckt alle 202 gültigen Squelch-Wert/Modus-Kombinationen sowie BACK-Wrap, AGC/ATT-Mapping und Soft-Mute-Werte ab.
- [x] Einstellungsmenü jetzt 21 Einträge, da Dämpfung zum Hauptmenü zurückgeführt (Dateimanager/CPU als echte Galaxy-Erweiterungen bleiben).
- [x] Run #122 zu `9c3ecf4f79f3266355cc1977c12333c76cb2ea50` vollständig grün: Host-Menütest, Firmware-Compile, Slotlimit und Release erfolgreich ([Run](https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/51237287794)). Keine manuell ausgelösten Builds oder Hardwaretests.
- [ ] Gerätetest: Auswahl an/off, RSSI/SNR/Abbruch ohne Änderung und Persistenz; AGC nach ATT-Override; BFO im SSB-Empfang; leeren/gefüllten Speicherplatz abrufen/speichern/Name abbrechen; Scan/Suche starten, stoppen, BACK aus jedem Zustand. Kein Gerätetest als erfolgreich behauptet.
- [ ] Rest: exakte Band-/Modulations-/Step-/Bandbreiten-Wertelisten, ATS Seek-Zeitplan vs bestehende Suche, kompakte Sidebar/Keypad, Programme/Decoder-Frequenzen, Wetter/Mond und Dateimanager-UI samt Back, echte PortPending-Settings prüfen. Nur bestehende unterstützte Dienste nutzen; später zu portierende Programme weiter mit Stern. Optische/Runtime-Parität weiterhin erst am Gerät abnehmbar.

## Paket 4 – restliche vorhandene Menüpfade und Unteransichten (23.12., 04:37 MEZ)

Verifizierter Ausgangs-HEAD `9c3ecf4f79f3266355cc1977c12333c76cb2ea50`, vollständiger Run #122 grün. ATS `f018c5181657a5199d897a88bc505a9ba48509d3` nur gelesen. Referenz zusätzlich: `ats-mini/ats-mini.ino` (CMD_FREQ und clickFreq), `FreqKeypad.cpp`, `src/DecoderMenuUi.h`, `src/radio/DecoderFrequencyList.h`, `src/weather/WeatherUi.cpp` und `src/moon/MoonUi.cpp`. Galaxy `TunerDriver.cpp`, `RadioCore.cpp`, `ClockService`, `TcpRemoteService`, `WifiClient` ausschließlich lesend geprüft.

| Menü/Pfad | Abgleich und Korrektur |
|---|---|
| Hauptmenü / Programme / Decoder / RF-Monitor | Gemeinsames typisiertes Menümodell steuert zusätzlich echte Ziele, Auswahlgrenzen und Rückkehr. Hosttest prüft für jeden Hauptmenüpunkt: implementierter Eintrag hat realen Zieladapter, PortPending hat keinen. Wetter/Mond und Decoder-Frequenzkategorien führen zu ihrem aufrufenden Menü zurück; keine neuen Decoder-Kerne aktiviert. |
| BAND | Vorhandene Galaxy-Bänder mit echtem Index, aktuelle Vorauswahl und BACK; keine nicht unterstützten ATS-Bänder vorgetäuscht. |
| MODULATION, STEPS, BANDBREITE | Gemeinsame Wertetabellen für Zeichnen, Rotieren, Vorauswahl und Anwenden. ATS-Modulationsreihenfolge LSB/USB/AM bei erlaubten SW-Frequenzen, FM bzw. AM wenn hardwarebedingt keine anderen Modi zugelassen. Konkreter Bug: TunerDriver liefert generell stepChoiceCount=4, RadioCore akzeptiert im FM aber fünf Werte. Deshalb war 1 MHz im Renderer sichtbar, jedoch nicht normal anwählbar. Menüadapter kennt jetzt genau fünf FM- und vier AM/SSB-Schritte ohne Core-Änderung. Bandbreiten behalten bereits vorhandene fünf FM-, sieben AM-, sechs SSB-Filter und echte IDs. |
| FREQUENZ-LINE | Vorhandener Galaxy-Digit-Tuning-/Ausrichtungsadapter war ausschließlich per Encoder-Geste erreichbar. Jetzt Hauptmenüeintrag funktionsfähig, direkter eigener Wertpopup, Drehen Frequenz/BFO, gedrückt Drehen Stelle, Klick richtet aus und verlässt. Referenz nutzt eigenen CMD_FREQ, nicht Keypad. Kein neuer Tuner-/DSP-Pfad. |
| KEYPAD | Referenz-4×4-Geometrie und deren tatsächlich abweichender FreeSansBold-Font behalten, sichtbares BACK statt CLOSE. Verlassen per Klick oder Longpress kehrt zur Keypad-Zeile zurück. Eingabeprüfung vor Bandwechsel: keine Doppel-Dezimalpunkte, keine unvollständig interpretierten Werte oder Überläufe, SSB-Grenzen prüfen; unzulässige Eingaben bleiben rot im Keypad. |
| SCHNELLMENÜ | Bewusste Galaxy-Erweiterung, sieben existierende Funktionen erhalten; kompakte drei Zeilen, Auswahlrahmen und BACK im ATS-Stil, Theme-Palette bleibt. |
| DATEIMANAGER | Galaxy-spezifische Funktion, nicht ATS-original. Einheitliche drei Zeilen, lesbarer Pfad, Auswahlrahmen, kein abgeschnittener Langdruckhinweis. Löschen bleibt bestätigungspflichtig (NEIN/BACK). Kopier-/Verschiebeziel hat „Ordner hoch“ und BACK/Abbruch; bei Abbruch kein Schreibvorgang, Rückkehr zur Quell-Dateiaktion. Namensdialog hat tatsächlichen auswählbaren BACK; gedrücktes Drehen oder Ende der Zeichenauswahl, Klick/Longpress bei BACK verwirft. Pfad-Überlänge und Kopieren/Verschieben auf dieselbe Datei abgelehnt. Keine FileManager-Service-Änderung. |
| DECODER-FREQUENZEN | Bestehende Kategorie-/Presetdaten und Start-/Preview-Dienste unverändert. Ansichten mit Font2/4, Überlaufschutz und tatsächlichem BACK. Longpress kehrt zur vorherigen Kategorie zurück. ATS und Galaxy haben unterschiedliche Preset-/Decoderverfügbarkeit, geplante RTTY/WEFAX/NAVTEX-Ports bleiben unberührt. |
| FTX-Aktionsmenü, Engine-Auswahl, Frequenzlisten, Lautstärke, QTH | Menü, nicht aktiver Decoder-Renderer: kompakte ATS-Referenzgeometrie 280×154 bei (20,8), drei Zeilen, Font2, kompakter Status/Footer, Scrollbalken, begrenzte Textbreiten. Engine-Auswahl und FT8/FT4-Presetlisten bekommen explizites BACK ohne einen Decoder zu starten. Beim Abbruch vorhandene Pending-Start-/Preview-Cancel-Routine verwenden; keine Frequenz für BACK, bei Fehler im Rücksetzpfad nicht blind weiter. Lautstärke Klick BACK, QTH editierbarer BACK per gedrückt Drehen, Abbruch lädt vorhandenen gespeicherten Locator. Bestehende Original/FFT-Engine-IDs, Aufnahme, FFT/DSP, Sitzungs- und Slotverhalten nicht umgebaut. |
| WETTER / MONDKALENDER | Vorhandene ähnliche ATS-Anzeige mit Grafik/Prognose erhalten. Beide Ansichten einschließlich Lade-/Fehlerzustand zeigen jetzt eindeutigen Klick-BACK; Wetterseiten lassen sich drehen. Open/Close-Rückweg zum tatsächlichen Programme-Eintrag, keine neue Netzwerkanfrage und kein Worker-Umbau. ATS hat zusätzliche animierte Wettergrafiken, keine vollständige Portierung der Programme in diesem Menüauftrag. |

### Tatsächlich fehlende bzw. bewusst zurückgestellte Funktionen

- [x] Alle im Hauptmenü als implementiert geführten Einträge haben jetzt einen konkreten Adapter (inkl. Frequenz-Line). Bereits als zukünftig geplante App/Funktion markierte Stern-Einträge werden nicht aktiviert.
- [ ] DATUM-ZEIT: ClockService besitzt UTC-Setter/lokale Konvertierung, jedoch fehlt der sichere mehrfeldrige manuelle Editor. Nicht als vorhandene Funktion umdeuten. Änderung am tatsächlichen UTC-Zustand könnte FT8-Zeitannahme betreffen; separat nach Wunsch.
- [ ] UTC OFFSET: bestehende ClockService-Zeitzone fest Europe/Berlin mit CET/CEST. Kein freier Offset-Setter. Fix erfordert eigenes Zeit-/SNTP-Konzept, nicht nur UI.
- [ ] RDS-RADIO TEXT: Galaxy zeigt PS/RT/CT abhängig vom Empfang, ATS bietet tatsächliche auswählbare RDS-Flags. Kein gleichwertiger Konfigurationsadapter, bleibt PortPending.
- [ ] KALIBRIEREN: kein nachgewiesener ATS-gleicher Hardware-Kalibrierpfad. Nicht mit BFO verwechseln.
- [ ] TCP PORT: vorhandener opt-in TCP-Remote-Dienst (Port 60000) über WLAN-Webkonfiguration, kein öffentliches lokales Setter-Interface in WifiClient. Kein unbeabsichtigtes Aktivieren von Netzwerkzugriff. USB PORT, BLUETOOTH und Firmwareupdate: nicht als lokal funktionsgleich nachgewiesen. USB-LOGGING ist die vorhandene explizit vereinbarte Ausnahme.
- [ ] DUAL RX, VFO A/B, Spektren sowie markierte Programme und Ersatzdecoder: später wie vereinbart; existierende Scanner/Panorama sind nicht gleichwertig und werden nicht als fertiger ATS-Port deklariert.
- [ ] ATS-Radio-Seitenleiste ist zusätzlich zum aktiven Fullscreen-Popup ein anderer Referenzdarstellungsmodus; vorhandene Galaxy-Fullscreen-Popups wurden an tatsächlich gezeichnete ATS-Popups angeglichen. Inaktive alternative Anzeige und echte geräteabhängige Optik sind kein CI-Nachweis.

### Prüfgrenzen / nächster Abnahmeschritt

- [x] Codepfade und Modell statisch geprüft; Hosttest erweitert (FM-Schritt 1 MHz, Modus-/Filter-Mapping, Main-Routing und Frequenz-Line-Schritt).
- [ ] Vollständigen automatisch gestarteten Build dieses Pakets prüfen, rot zuerst korrigieren.
- [ ] Nach grün: finale read-only Menüpfadprüfung; noch erkennbare konkrete Back-/Darstellungsfehler gezielt korrigieren. Erst dann Testfreigabe für echte Geräte-Abnahme. Gerätetest: jede Haupt-/Untermenüzeile ohne Stern öffnen, Drehung, Bestätigung und BACK, besonders WLAN/Info/USB-Logging, AGC/ATT, Squelch, Frequenz-Line, 1-MHz-Step, Decoder-Menü BACK (keinen ausstehenden FT8-Start nach Abbruch), QTH, Dateimanager Abbruch (keine Dateioperation), Wetter/Mond. Referenz und Galaxy per Sichttest parallel vergleichen. CI ist kein Beweis pixelgenauer Parität.


## Paket 5 – Gerätetest #123: direkte Radio-Pop-ups und Quick-Menü (23.12., 05:08 MEZ)

Andre bestätigt am Gerät die grundsätzliche Menüparität von Firmware #123 (Run [51239752620](https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/51239752620), vollständig grün). Die vier Fotos belegen die noch offenen Punkte: Hauptmenü LAUTSTÄRKE → fälschlich AUDIO/ZURÜCK → erst danach Balken-Vollbild; Quick-Menü mit durchschimmerndem Radiolayout und Flackern. Nutzerwunsch: ein Klick öffnet den Regler direkt über dem aktuellen Radiolayout, drehen, ein Klick zurück zum Radio; keine vorgeschaltete Ebene. HELLIGKEIT ebenso. Echte Untermenüs mit BACK bleiben. Quick-Menü: deckend dunkler Hintergrund und Neon-Cyan/Blau statt Grün.

Ausgang Galaxy `cbe05ba2454e70f0aa095a671885258bd3456739`, ausschließlich `dev/first-build-preparation`. Referenz nur gelesen: ATS `f018c5181657a5199d897a88bc505a9ba48509d3`, `ats-mini/Menu_german.cpp.src` (clickMenu, clickSettings, clickSidebar, drawVolumePopup, drawBrightnessPopup, drawRadioMenuPopup) sowie `ats-mini/Network.cpp` (WLAN-Status). ATS-Referenz enthält neben den Vollbildvarianten auch Radio-Seitenleisten; hier hat der ausdrücklich gewünschte kleine Einblendungsdialog Vorrang. 

- [x] Ursache Lautstärke: Der Main-Dispatch setzte Auswahl 1 und sliderAdjustmentActive, doch die anschließend separate if/else-Kette überschreibt Auswahl mit 0. Ausschließlich ein Dispatch-Zweig, sofort live drehen, Klick oder Langdruck beendet und speichert über vorhandenen Pfad. Helligkeit ebenfalls zurück zum Radio.
- [x] Kompakte echte Overlay-Karte für Lautstärke/Helligkeit mit Balken, BFO, Squelch, AGC/ATT, Soft-Mute, Frequenz-Line, Band, Modulation, Steps, Bandbreite, Layout, Theme, CPU, DSP-Patch-Profil, Stereo und FM-Region. Bestehende Wertebereiche, BACK bei Auswahlparametern und Speicher-/Anwendungsadapter beibehalten; keine neuen Hardwarewerte. Frequenz-Line behält gedrückt Drehen zur Stellenwahl. Komplexe Menü- und Decoder-Ansichten bleiben Vollbild.
- [x] Ursache Quick-Menü: Erst Radiolayout auf TFT übertragen, danach Quick-Menü separat aufs echte Display gezeichnet; das erzeugt bei jeder Aktualisierung ein sichtbares Zwischenbild. Nun Radio und deckend dunkle, neon-cyanfarbene Karte im selben vorhandenen Sprite zusammensetzen, genau einmal übertragen. Bei fehlendem Sprite nur die bereits sichtbare Karte aktualisieren, kein ständiges Neuzeichnen des Radiobildes; beim Verlassen vollständige Wiederherstellung. Unveränderte Auswahl/Regler werden nicht ständig neu gezeichnet. Quick-Menü reagiert pro Rasterschritt statt Beschleunigung.
- [x] WLAN: Nur ausdrücklich gespeicherter aktiver Modus startet nach dem Boot-Splash; OFF und ungespeicherte Defaults bleiben aus. Bestehende nichtblockierende Verbindungszustände visualisieren (verbindet, verbunden, Setup, kein Profil, fehlgeschlagen). Nach Erfolg/Fehler vier Sekunden Anzeige; kein Blockieren des Encoders. SSID und echte IP, Hostname GalaxyOS.local nur wenn mDNS tatsächlich aktiv; mDNS-Name und WLAN-Info entsprechend geändert (vorher mini-os.local). Sync-only/Decoder-/TCP-Lifecycle unverändert, Verbindungs-Timeouts unverändert.
- [x] Host-Testfälle für Overlay-Klassifizierung ergänzt; keine Ausführung von Build/Tests durch Assistenten. Vorhandene Prüfschritte laufen nur durch bestehenden automatischen GitHub-Workflow.
- [ ] Automatisch ausgelösten Run prüfen und bei grün Andre Testversion melden. Gerät: Lautstärke ohne AUDIO-Zwischenmenü, sofortiges Verstellen, Bestätigung zurück zum Radio; Helligkeit dito; Quick-Menü bei Encoder still/bewegt, kein Frequenz-Durchscheinen, Cyan; WLAN beim Boot mit gespeicherten Modi OFF, Connect, WEB CTRL, WEB+Conn, Sync Only, Erfolg und Timeout; Hostname erreichbar nur bei mDNS; getestete übrige Menüs und Radio-Layouts unverändert.
- [ ] Nach grün: weitere tatsächlich fehlende nicht-Decoder-Einstellungen in eigenem Paket. RDS-Flags/UI, lokale Zeitzonenwahl und sichere Adapter für bestehende USB/TCP-Funktionen prüfen. Kein Stern ohne tatsächliche Funktion entfernen; kein Eingriff in geschützte Decoder, DSP, Audio-Capture, Slot-Lifecycle, Radio-Core, Flash, Partition oder Pins. Firmwareupdate/BT/Kalibrierung nur bei sicheren vorhandenen Schnittstellen. 

### CI-Korrektur Paket 5
- [x] Run #124 (4335f88) rot im ersten Host-Test: neue Testtabelle `directPages` kollidierte im selben Scope mit vorhandener Tabelle. In `overlayPages` umbenannt; Testfälle unverändert, Firmware-Kompilierung hatte hier noch nicht begonnen. Kein manueller Run.
- [ ] Automatisch folgenden Run prüfen.


## Paket 6 – tatsächlich verfügbare, bisher markierte Einstellungen (23.12., 05:20 MEZ)

Ausgang Galaxy `e85e76afaa88aeb88be13d4be0df2cb661dda3cf`, Run [#125](https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/51245041934) vollständig grün: Host-Menütest, Firmware-Kompilierung, Slotlimit und [Release](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-125) tatsächlich bestätigt. Hardwaretest der Pop-ups durch Andre ausstehend. ATS-Referenz `f018c5181657a5199d897a88bc505a9ba48509d3` nur gelesen; `Menu_german.cpp.src` Z. 379–443 (RDS/UTC/USB/TCP-Wertetabellen), Z. 1181ff (Einstellungsdispatch).

- [x] UTC OFFSET Stern entfernt: gesamte ATS-MiniDev-Tabelle mit 40 festen UTC-Verschiebungen einschließlich halber und Viertelstunden; zusätzlich AUTO CET/CEST als bewusste Galaxy-Kompatibilität für bisherige Europe/Berlin-Nutzer. Bestehende Default-Zeitzone bleibt automatisch. Eigener persistenter Schlüssel `clock_zone` in dedizierter Settings-NVS, gültige Codes/Default bei unbekannten Werten. Echte POSIX-TZ-Konvertierung mit umgekehrtem Vorzeichen und exakten Minuten. Lokale Anzeige und lokale Umrechnung ändern sich, UTC-Epoch/NTP-Synchronisierung und Decoder-Slot-Zeit nicht. Beim späteren SNTP-Start wird die gewählte Ortszeit verwendet. BACK verwirft ohne Änderung, Klick bestätigt.
- [x] TCP PORT Stern entfernt: Off und Ad hoc (60000) über den tatsächlich existierenden opt-in TcpRemoteService. Kein neu erfundener Listener, keine automatische Aktivierung des Dienstes, kein Eingriff in TCP-Protokoll/Radiokern. Menü und bestehende WLAN-Webkonfiguration verwenden denselben `tcpon`-Schlüssel und einen gemeinsamen Setter, dieser übernimmt die Änderung erst nach erfolgreicher Speicherung. Hinweis für Ad hoc: nur in vertrauenswürdigem WLAN verwenden. Listener bleibt wie zuvor an aktiven WLAN-Zustand gebunden, nicht im Sync-only-Modus. Kein Verändern von USB-Logging.
- [x] Beide neuen Einstellungen nutzen die neue kompakte Overlay-Karte, echte bestehende Menüziele und BACK, keine zusätzliche Ebene.
- [x] SYNC ONLY: Ergebnis-Anzeige erhält die unmittelbar vor der automatischen WLAN-Abschaltung festgestellte letzte Verbindung (oder Fehler) kurzzeitig, damit die Statusmeldung nicht sofort verschwindet. Es wird nichts an Verbindung, Abschaltung oder Zeitabgleich geändert, keine zusätzliche WLAN-Aktivierung.
- [x] Host-Testfälle für Routability, 40 ATS-Werte, stabile Codes, POSIX-Vorzeichen, Viertelstunden, kleine/ungültige Ausgabepuffer, TCP-Wahl Off/Ad hoc sowie Overlay-Klassifizierung hinzugefügt. Nur statische Differenzprüfung durch Assistenten; tatsächlicher Build über vorhandenen Push-Workflow.
- [ ] Neuer automatisch gestarteter Run prüfen, Slotlimit/Release bestätigen, Andre Firmware liefern. Gerätetest: UTC+5:45, negative Zeitverschiebung und AUTO CET/CEST; Neustart-Persistenz, BACK, unveränderte UTC (kein neuer Zeitabgleich bzw. Epoch-Setter); TCP von lokalem Menü nur ausdrücklich ein/aus, Webanzeige konsistent, mit WLAN aus kein Listener, Sync Only kein Listener; Warten/Ergebnis-Popup und Regression des Radio-Menüs.

### Noch nicht sicher portierte Stern-Einstellungen

- [ ] RDS-RADIO TEXT: ATS-Modi PS, PS+CT, PS+PI, PS+PI+CT, ALL-CT EU/US, ALL EU/US nachgewiesen. Galaxy-Snapshot enthält PS/RT/CT/PI/PTY, aber die Anzeige nutzt PI primär für Logo und bietet kein vollständiges PI/PTY-/RBDS-Anzeigekonzept in sämtlichen Radio-Layouts. Nicht auf bloßes RT-An/Aus reduzieren oder als gleichwertig vortäuschen. Als eigener UI-Port ohne Radio-Core-Änderung planen.
- [ ] DATUM-ZEIT: manueller UTC-Epoch-Editor aus ATS wäre eine tatsächliche Zeitänderung und muss hinsichtlich FT8-/NTP-Verhalten separat abgesichert werden; bleibt markiert. UTC OFFSET ist bewusst nur Ortszeit, kein Ersatz dafür.
- [ ] KALIBRIEREN, USB PORT (nicht USB-Logging), BLUETOOTH, UPDATE FIRMWARE: hardware-/protokollabhängige Schnittstellen weiter abgleichen. Keine Sternentfernung ohne funktionsfähigen Adapter. Keine Änderungen an Decoder/DSP/Audio/FTX-Lifecycle, Radio-Core, Boot/Flash/Partition/Pins/Lizenz oder Referenzrepository.


## Paket 7 – weitere echte Sternchen-Funktionen: RDS und Datum/Zeit (23.12., 05:32 MEZ)

Ausgang Galaxy `8bbbf53b3a7a4edf87182dc3c9daee4d5a9e800b`, vollständiger [Run #126](https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/51246291977) grün, [Release #126](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-126) veröffentlicht. Andre bestätigt per zwei Fotos den neuen Lautstärke-Overlay und das cyanblaue deckende Quick-Menü. Fehlende Umlaute in Quick-Menü (SCHNELLMENÜ, LAUTSTÄRKE, WÄHLEN) sind als separater Feinschliff ausdrücklich **nach** den Sternchen-Funktionen gewünscht. ATS `f018c5181657a5199d897a88bc505a9ba48509d3` nur gelesen; `Station.cpp` Z. 44–117, 206ff (32er RDS-/RBDS-PTY-Tabellen, PS/PI/RT/CT/PT-Flags), `Common.h` Z. 39–45, `Menu_german.cpp.src` Z. 379ff und 579ff (RDS-Auswahl, UTC-Editor).

- [x] RDS-RADIO TEXT Stern entfernt: alle acht tatsächlichen ATS-Auswahlmodi PS, PS+CT, PS+PI, PS+PI+CT, ALL-CT EU/US, ALL EU/US mit identischen Flag-Kombinationen und tatsächlichen 32er PTY-Tabellen für RDS (EU) und RBDS (US). STANDARD (GALAXY) zusätzlich als nicht störender Default (bisherige PS/RT/CT-Anzeige). Auswahl per direktem Popup, BACK ohne Änderung und NVS-Persistenz `disp_rds`. Nur Kopie für die Anzeige gefiltert, keinerlei Änderung an Raw RDS-Daten, RadioCore, Logo-/TCP-/Decoder-Diensten. PS bleibt in allen Referenzmodi; CT-Anzeige entsprechend Flag. PI/PTY erscheinen in vorhandener RadioText-Zeile, falls RT zugleich aktiv ist wechseln vorhandener RT (10 s) und PI/PTY (4 s), keine bestehenden Frequenz-/Meter-/PS-Felder verschoben. Alle tatsächlich vorhandenen FM-Layouts mit RT-Feld nutzen die Darstellung, nicht vorhandene RDS-Felder in Spezial-/FFT-Layouts nicht vorgetäuscht. Bewusste Integrationsabweichung zu einzelnen ATS-Layout-Badges.
- [x] DATUM-ZEIT Stern entfernt: tatsächlicher UTC-Mehrfeldeditor Jahr/Monat/Tag/Stunde/Minute/Sekunde (2024–2105, gültige gregorianische Daten, Schaltjahr/Monatslänge, wrap Uhrwerte), aktuelle UTC vorbefüllt sofern verfügbar. Drehen ändert nur den staged Editor, Klick geht zum nächsten Feld; bei SPEICHERN kann Drehen zu BACK wechseln, Langdruck jederzeit BACK ohne Änderung. Expliziter Hinweis „UTC PRÜFEN (FT8)“; echte Änderung ausschließlich durch Benutzer-Klick auf SPEICHERN, bei vollständig ausgeschaltetem WLAN ohne Modusübergang/ausstehenden Sync-only und keinem aktiven/ausstehenden FTX. Sonst klare Blockierung und BACK statt stilles Umschreiben. Validierte UTC-Epoch wird allein über vorhandene `ClockService::setUtcEpoch()` gesetzt; kein neuer Clock-/SNTP-/FTX-Lifecycle, keine Änderung an Decoder-Protokoll/DSP/Audio/Slotlogik. Ortszeitzone bleibt unabhängig; keine falsche Behauptung über Persistenz nach Stromverlust.
- [x] Host-Testquellcode erweitert für alle RDS-Modi, PI/PTY/RT-Selektion, EU/US Unterschiede, Standard-Default, RDS-Routability; Datum/Zeit-Routability, Schaltjahr, Monats-/Uhr-Grenzen, Epoch, SAVE/BACK und Sperrzustand. Statische Codeprüfung; Build/Hosttests laufen ausschließlich automatisch durch den bestehenden Push-Workflow.
- [ ] Automatisch folgenden Run vollständig prüfen; tatsächliches Gerät: RDS-Flags pro Menüwahl, US/EU PTY, RT/PI/PTY-Wechsel, CT aus/an, Persistenz und BACK; manuelle Zeit bei aktivem WLAN gesperrt, OFF erlaubt, gültiges Datum kontrollieren, Langdruck/Back unverändert, UTC-Offset unabhängig, FT8/Decoder selbst unverändert. UTC nicht unabsichtlich verstellen.

### Weiter offen, Sicherheitsgrenze

- [ ] KALIBRIEREN: ATS übernimmt USB/LSB-spezifische Hardwarekalibrierung pro Band; vorhandener Galaxy-BFO ist kein gleichwertiger Kalibrierparameter. Nicht ohne getrennten Hardware-/Tuner-/DSP-Abgleich in den geschützten Kern eingreifen.
- [ ] USB PORT: ATS Ad hoc ist echter serieller Steuerungsmodus, nicht einfach USB-LOGGING. Bestehende Galaxy-USB-Diagnose und vorhandene TCP-Fernsteuerung nicht ohne klare Protokollentscheidung umfunktionieren.
- [ ] BLUETOOTH: ATS BLE-Modi/Central/Peripheral/HID/Audio sind getrennte Dienste, keine gleichwertige lokale Galaxy-Schnittstelle nachgewiesen. Eigener Port mit Ressourcen- und Hardwareprüfung nötig.
- [ ] UPDATE FIRMWARE: ATS OTA ist realer Flash-/Updatepfad. Kein Port ohne separat bestätigten Update-/Rollback-/Partitionsplan; niemals automatisches Flashen.
- [ ] Umlaute am Ende: Quick-Menü nutzt noch direkte Font2/Font0-`drawString`, statt bestehenden manuellen deutschen Glyphenrenderer. Audit Hauptmenü, direkte Pop-ups, sämtliche Settings/Programme, Back-Hinweise und deutsche Wetter-/Mond-/Scan-/Suchtexte. Nur Anzeige-/Textebene ändern; echte Decoder und Dienste unangetastet.


## Paket 8 – letzter Menü-Feinschliff: deutsche Umlaute (23.12., 05:43 MEZ)

Ausgang Galaxy `b60111953ad7c31bc7194ae802c380a21519a386`, Run [#127](https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/51248502520) vollständig grün, Hosttest, tatsächliche Firmware-Kompilierung, Slotlimit und [Release #127](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-127) bestätigt und Andre gemeldet. Nutzer bestätigte am Gerät #125: blaues deckendes Schnellmenü und Lautstärke-Einblendung entsprechen dem gewünschten Prinzip; einzig die Umlaute in Quick-Menü fehlen. Explizite Nutzerpriorität: fehlende Einstellungsfunktionen zuerst, Umlaute als Schlussarbeit.

- [x] Ursprung Quick-Menü: direkte `drawString`-Aufrufe in Font2/Font0 ohne sichere deutsche Glyphen. SCHNELLMENÜ, LAUTSTÄRKE, WÄHLEN und alle Quick-Menü-Zeilen/Fußzeilen auf den vorhandenen ATS-artigen `drawFittedMenuText`-Renderer umgestellt. Unveränderte Menügröße, Farben, Funktionen, Auswahl und ein gemeinsamer Sprite-Transfer; kein Rückgriff auf nachträgliches TFT-Malen.
- [x] Gemeinsame, reine UTF-8-Glyphen-Dekodierung für ÄÖÜäöü mit handgezeichneten zwei Punkten (auch bei Font0), Breite und UTF-8-sichere Kürzung. Scharf-s wie bisher im ATS-Digitalrenderer als ss, unbekannte mehrbyte Zeichen einmal als Fragezeichen statt Byte-Artefakten. Alte Legacy-Ausrichtung verwendet dieselbe Glyphenbreite und Großschreibung auch deutscher Kleinbuchstaben.
- [x] Alle aktiven Haupt-/Einstellungen-/Programme-/Decoder-Menüs, direkten Radio-Wertekarten, WLAN-Status/Info, Datum-Zeit, Speicher/Dateimanager, Keypad und FTX-Menüadapter auf Textaufrufe und Beschriftung geprüft. Bereits korrekt gerenderte Menüpfade unverändert. Unbenutzte ATS-Referenz und Decoder-Implementierungen nicht verändert. Deutscher Speichername nutzt im Editor konsistent denselben Renderer und Cursorbreite, Daten-/Speicherlogik bleibt unangetastet.
- [x] Restliche tatsächlich gefundene ASCII-Transliterationen korrigiert: Scan/Suche LÄUFT und ZURÜCK, Wetter-Ortsname (z.B. Münster), Gefühlt, Teilweise bewölkt, Mond „gültige Uhrzeit“ und „NÄCHSTER Voll-/Neumond“, Legacy-SSB „Zurück“. Standard-Font-Aufrufe für deutsche dynamische Beschriftung auf gefittete Textausgabe gestellt. Kein Wetter-Netzwerk-/Mondberechnungs-/Radio-Core-/DSP-Eingriff.
- [x] Host-Testquellcode für alle sechs deutschen Umlautglyphen, UTF-8-Byteanzahl, ß-Referenzdarstellung und unbekannte/abgeschnittene UTF-8 ergänzt. Kein manuell gestarteter Build/HW-Test; vorhandener Push-Workflow prüft automatisch.
- [ ] Automatisch gestarteten Run und Release vollständig verifizieren. Gerätetest: Quick-Menü SCHNELLMENÜ/LAUTSTÄRKE/WÄHLEN; Hauptmenü, Einstellungen ÜBER/HELLIGKEIT, AGC/DÄMPFUNG, Scan/Suche, Wetter/Mond, FTX-Menübeschriftungen ohne Start eines Decoders, keine Überläufe, alle BACK-Wege. 
- [ ] Separat geplant/offen: KALIBRIEREN, USB PORT Ad hoc, BLE und UPDATE FIRMWARE benötigen einen eigenen sicheren Hardware-/Protokoll-/Update-Port, bleiben sichtbar markiert; damals von Andre ausdrücklich ausgenommen: die zu ersetzenden bzw. noch fehlenden Decoder. Bisher vier ehemals markierte Einstellungen tatsächlich implementiert (UTC OFFSET, TCP PORT, RDS-RADIO TEXT, DATUM-ZEIT). ATS MiniDev weiterhin ausschließlich Referenz.
