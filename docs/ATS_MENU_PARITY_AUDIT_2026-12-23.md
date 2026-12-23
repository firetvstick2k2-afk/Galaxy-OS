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
- [ ] Compile-/Slot-/Artifact- und Gerätetest dieses neuen Pakets (noch nicht ausgeführt/verifiziert).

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
| UI DESIGNS | Zwei Galaxy-Layoutgruppen sind noch eine Abweichung vom direkten ATS-Selector; weiter abgleichen |
| SCROLLRICHTUNG | Bewusst entfernt |
| RDS-RADIO TEXT | PortPending; bestehende RDS-Darstellung und mögliche Adapter prüfen |
| UKW STEREO / UKW REGION | Aktuell gemeinsamer RX-Options-Adapter statt exakt zwei eigener Werte-Popups; offen |
| KALIBRIEREN | PortPending; geschützte Radiohardware nicht unaufgefordert verändern |
| DSP PATCHES | Wert-Popup vorhanden; Referenzoptionen und Rückweg prüfen, keine DSP-Kernänderung |
| LADE EiBi | Vorhandener Downloadpfad, Abnahme des Rückwegs und Statusanzeige offen |
| UPDATE FIRMWARE / USB PORT / TCP PORT / BLUETOOTH | PortPending; vorhandene Dienste gezielt gegen tatsächliche ATS-Optionen prüfen, keine unaufgeforderten Firmware-Updates oder Sicherheitsänderungen |
| WLAN-VERBINDUNG | Paket 1, direkter Referenz-Selector + Info + ausdrücklicher BACK |
| ÜBER | Paket 1, echte zwei Informationsseiten + Rückkehr |
| DIAGNOSE-LOG | Bewusste Galaxy-Abweichung USB-LOGGING EIN/AUS |
| SPEICHER / SYSTEM/LEISTUNG / VERBINDUNG / RADIOEMPFANG | Nicht ATS-original; bestehende Funktionen zunächst nicht verloren, nächste Pakete entfernen unnötige Generik und ordnen ausschließlich notwendige Galaxy-Erweiterungen sinnvoll zu |

## Weiteres Abnahme-Gate

- [ ] Zuerst grünen vollständigen Run zum Paket 1 verifizieren. Bei rot Fehler beheben, keine weiteren Pakete aufs ungetestete Firmware-HEAD.
- [ ] Nächstes großes Paket: Settings-Root-Hierarchie und bestehende Legacy-Adapter weiter entflechten. UKW-Stereo/-Region, Themen, UI-Design, DSP-Patch, EiBi, CPU/Dateimanager/Netzwerkzugriff nach ATS-Ansichtssemantik. Keine ungenutzten erfundenen Untermenüs, keine versehentliche Entfernung vorhandener Funktionen.
- [ ] Dann Radio-Parameter (Band, Modulation, Step, BFO, Such-/Scan-/Speicherpfad, Squelch, Bandbreite, AGC/Dämpfung, Soft-Mute) einzeln gegen ATS-Optionen, Bedienung und Darstellung prüfen.
- [ ] Programme, Decoder-Frequenzwahl, RF-Monitor, aktuelle Layoutauswahl und Schnellmenü: sämtliche sichtbaren Pfade, echte Adapter und Rückkehrzustände prüfen. PortPending-Programme nicht portieren oder aktivieren.
- [ ] **Sichtbares und tatsächlich funktionierendes BACK/EXIT in jedem Menü/Untermenü** (Nutzerwunsch 03:36), auch wo die Referenz nur einen Klick/Long-Press anbietet. Keine Sackgassen, keine nur versteckten Long-Press-Ausgänge. Bestätigung, Abbruch und Zustandserhalt nachvollziehbar.
- [ ] Alle definierten Layout-/Wertpfade auf 320×170 auf Überläufe, gleiche Font-Wirkung und klare Kopf-/Fußzeile prüfen. Reale Geräteparität bleibt Nutzer-Hardwaretest.
- [ ] Geschützte Bereiche bleiben unverändert: Decoder-DSP/Audio/Slot-Lifecycle, Radio-Core, Boot/Flash/Partition/Pins, Lizenzierung, ATS-Referenzrepo. Manuelle Flash-/Workflow-Aktionen durch den Nutzer.
