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
- [ ] Automatischen Run dieses Pakets vollständig verifizieren, bei Fehler erst korrigieren.
- [ ] Gerätetest: jede Wahl mit Drehung abbrechen, bestätigte Wahl nach Neustart prüfen, FM/AM-Layouts getrennt, EiBi-Aufruf und WLAN-Wartepfad, Rücksprung Dateimanager/CPU. Kein Flash-/Gerätetest oder manuell gestarteter Build durch Assistenten.

### Nächste Schritte
- [ ] Radio-Parameter einzeln nach ATS, insbesondere getrennte AGC/Dämpfung und Soft-Mute, Squelch-Werte/Modus, Band, Step, BFO, Such-/Scan-/Speicherführung, kompakte Sidebar. Dämpfung als temporäre Settings-Erweiterung nach sinnvoller Platzierung im Radio-Menü neu bewerten, nicht entfernen bevor der reale Pfad erhalten ist.
- [ ] Noch verbleibende nicht vorhandene Settings-Funktionen DATUM-ZEIT, UTC OFFSET, RDS, Kalibrierung, USB/TCP/Bluetooth, Firmwareupdate sind echte PortPending und nicht als nutzbar behauptet; zunächst vorhandene Schnittstellen bzw. sichere Anzeige-/Adapterpfade prüfen. Geschützte Kern-/Hardware-/Lizenzbereiche bleiben tabu.
- [ ] Alle Programm-/Decoder-Unteransichten, Speicherdialoge und Spezialansichten mit sichtbarem tatsächlichem BACK/EXIT. Kein DSP-/Audio-/FTX-Lifecycle-Eingriff.
