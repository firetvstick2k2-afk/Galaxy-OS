# Mini_OS – Übergabe Menü-Migration ATS Mini Dev
**Stand:** 21.12.2026  
**Repository:** `firetvstick2k2-afk/Mini_OS`  
**Arbeitsbranch:** `dev/first-build-preparation`  
**ATS-Referenz:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`

> Diese Datei ist die kompakte Start- und Übergabeanweisung für den nächsten Chat. Vor jeder weiteren Änderung zuerst den aktuellen Branch-HEAD und die betroffenen Dateien/SHA erneut abrufen. Diese Übergabe ersetzt keine Detaildokumente, sondern verweist auf sie.

---

## 1. Verbindliche Arbeitsregeln

- [ ] Ausschließlich auf `dev/first-build-preparation` arbeiten.
- [ ] `main` niemals anfassen, außer der Nutzer sagt ausdrücklich: **„Please Main überschreiben“**.
- [ ] ATS-Referenzrepository nur lesen; keine Änderungen dort.
- [ ] Ausschließlich den primären GitHub-Account verwenden: `firetvstick2k2-afk` (Primary-Verbindung).
- [ ] Den gesperrten Account `13HN2709` niemals verwenden.
- [ ] Vor jeder Änderung vollständigen aktuellen Dateiinhalt und Blob-SHA abrufen.
- [ ] Vor dem Anlegen neuer Dateien prüfen, dass sie nicht bereits existieren.
- [ ] Änderungen sinnvoll und nachvollziehbar committen; anschließend Branch-HEAD, Commit und betroffene Dateien erneut verifizieren.
- [ ] Jede erledigte Arbeit in den Markdown-Dokumenten abhaken; offene Punkte und neue Ideen ebenfalls dokumentieren.
- [ ] **Keine GitHub Actions, Builds, Tests, Flash-Vorgänge oder Hardwaretests starten.** Der Nutzer führt Builds und Gerätetests selbst aus.
- [ ] Niemals einen grünen Build oder bestandene Tests behaupten, wenn sie nicht tatsächlich vom Nutzer bestätigt wurden.
- [ ] Keine Paket-/Application-ID, Lizenz-/TSL1-/Licence-Studio-/Product-Claim-/Admin-Aktivierung, Hardware-Pins, RadioCore, Bootloader/Recovery/Partitionen/Slots/Offsets, `FlashSize=8M`, DSP-/Decoder-Kern oder Waterfall-Performancepfad verändern.
- [ ] Keine bestehenden Mini_OS-Funktionen stillschweigend entfernen.

## 2. Projektziel und Reihenfolge

Ziel ist die **vollständige ATS-Mini-Dev-Menühierarchie inklusive Reihenfolge und Platzierung** in Mini_OS. Die aktuelle Mini_OS-Menüstruktur soll nicht bloß optisch angepasst werden. ATS ist die verbindliche Strukturvorlage.

Verbindliche Reihenfolge:
1. ATS-Quellstand und Menü-Handler zuverlässig klären.
2. Vollständige Radio-Seitenleisten-/Popup- und Exit-/Restore-Matrix abschließen.
3. Symbolische Adapter-/Command-Zuordnung finalisieren.
4. ATS-Menüsystem in Mini_OS integrieren, ohne vorhandene Funktionen zu verlieren.
5. Menüparität prüfen.
6. Erst danach normale ATS-Programmoberflächen/Layoutansichten portieren.
7. Danach weitere Programme/Funktionen einzeln portieren.
8. Decoder-Portierungen erst nach Menüfundament fortsetzen: CW → RTTY → NAVTEX. FT8/FT4 gelten bereits als vorhanden und werden nicht erneut portiert; allenfalls in das gemeinsame Menü einhängen.

Vor Veröffentlichung Lizenzen, Drittanbieterrechte und Credits prüfen.

## 3. ATS-Menühierarchie – verbindliche Referenz

### Hauptmenü (exakt diese Reihenfolge)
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

### Programme
1. DECODER
2. RF-MONITOR
3. CW TRAINER
4. HF BANDMONITOR
5. FM-DX
6. EiBi ON AIR
7. WETTERBERICHT
8. MONDKALENDER
9. ZURÜCK

### Decoder
1. ZURÜCK
2. DECODER-FREQUENZEN
3. CW-DECODER
4. RTTY-DECODER
5. FT8 ORIGINAL
6. FT8 WATERFALL (Amberwave)
7. NAVTEX

### RF-Monitor
- RF-WATERFALL
- SIGNALHISTORIE
- BANDMONITOR
- ZURÜCK

### Einstellungen (ATS-Reihenfolge)
HELLIGKEIT, DATUM-ZEIT, UTC OFFSET, SCHLAF, SCHLAFMODUS, THEMEN, UI DESIGNS, ZOOM-MENUE, SCROLLRICHTUNG, RDS-RADIO TEXT, UKW STEREO, UKW REGION, KALIBRIEREN, DSP Patches, LADE EiBi, Update Firmware, USB PORT, TCP PORT, BLUETOOTH, WLAN-VERBINDUNG, ÜBER, DIAGNOSE-LOG.

Mini_OS-Erweiterungen bleiben erhalten, müssen aber in passende Unterkategorien verschoben werden. Decoder, Wetter und Mondkalender dürfen nicht als zusätzliche Hauptmenüeinträge stehen. Nicht vorhandene ATS-Funktionen bleiben als PortPending dokumentiert und dürfen nicht als bereits verfügbar dargestellt werden.

## 4. Bereits erledigt und dokumentiert

### Menümodell (deklarativ, noch nicht zur Laufzeit eingebunden)
- [x] `MenuModelIds.h` und `MenuModelDefinitions.h` angelegt.
- [x] 14 deklarative Menüarrays mit insgesamt 101 Einträgen.
- [x] ATS-Hauptmenü mit exakt 23 Einträgen.
- [x] Programme 9, Decoder 7, RF-Monitor 4, Spectrum 3.
- [x] UI-Layouts 3, FM-Layouts 6, AM/KW/MW/LW-Layouts 5.
- [x] Einstellungen: 22 ATS-Punkte in Originalreihenfolge plus fünf Mini_OS-Erweiterungskategorien.
- [x] Untermenüs für Speicher, System/Leistung, Verbindung, Radioempfang und Diagnose.
- [x] Stabile IDs, Commands, Entry-Kinds, Availability, Zielmenüs und ViewKinds definiert.
- [x] Fünf `static_assert`-Zählprüfungen.
- [x] Statische Konsistenzprüfung: Enum-Referenzen, doppelte IDs und 101 Einträge geprüft.
- [x] 31 Einträge als PortPending und 29 TODO(PORT)-Kommentare gekennzeichnet (Stand vor der sichtbaren Sternchen-Kennzeichnung; PortPending bleibt die maßgebliche technische Statusangabe).
- [ ] Menümodell ist noch nicht in den Runtime-Sketch eingebunden – absichtlich noch keine Verhaltensänderung.

### Mini_OS-Bestand und Altseiten
- [x] Legacy-Seiten 0–45 und deren Grundverhalten erfasst.
- [x] Alte 24 Hauptmenü-Indizes gegen ATS 23 Einträge abgeglichen.
- [x] Decoderfrequenzlisten: 11 dynamische Kategorien und **74 Presets** dokumentiert (nicht 78).
- [x] Preset-Gruppen, Reihenfolge, Modulation/Bandbreite und Startindizes dokumentiert.
- [x] Decoder-Vorschau-/Tuningverhalten und Unterschiede zur FT8-Vorschau mit Rollback dokumentiert.
- [x] Scanner-Service und Seek-Service mit Encoder-, Short-/Long-Press-, Abbruch- und Frequenz-Restore-Verhalten dokumentiert.
- [x] Seite 15: Auswahlzahl von 6 auf 5 korrigiert, weil Renderer und Handler nur fünf Positionen (Zurück plus vier Layouts) besitzen. Keine Builds ausgeführt.
- [x] Seite 12 / `MenuSSB::kPage`-Überlappung mit BFO dokumentiert; keine Dateien gelöscht.
- [x] Seite 29 FM-Panorama als vorhandener Legacy-Renderer ohne belegten aktiven Menüpfad dokumentiert; vor jeder Bereinigung alle Referenzen prüfen.
- [x] AGC/Auto-Lautstärke/Soft-Mute-Fehlinitialisierung auf Legacy-Seite 11 dokumentiert; noch nicht im Firmwarecode behoben.

### ATS-Quellstandprüfung – aktueller Blocker
- [x] ATS-Referenzbranch `development` und Commit `f018c5181657a5199d897a88bc505a9ba48509d3` geprüft.
- [x] `ats-mini/Menu.h`, `ats-mini/ats-mini.ino`, `ats-mini/Draw.cpp`, `ats-mini/Common.h`, `ats-mini/Draw.h` und `ats-mini/Button.cpp` abgerufen.
- [x] Rekursiven Git-Tree dieses ATS-Commits geprüft.
- [x] Deklarationen/Aufrufstellen gefunden, aber keine Definitionen der zentralen Funktionen `doSideBar()`, `clickHandler()` und `drawRadioMenuPopup()` in den geprüften versionierten Dateien.
- [x] Diese Quellstandlücke in allen drei Detaildokumenten unter Abschnitt 14.7 dokumentiert.
- [ ] Ursache klären: unvollständiger Branch, generierte/nicht eingecheckte Quellen oder falscher Referenz-Commit/Branch.
- [ ] **Bis zur Klärung keine Radio-Menülogik raten und keinen Adapter dafür implementieren.**

## 5. Mini_OS-Funktionen, die erhalten bleiben müssen

- Decoder-Frequenzlisten samt Live-Vorschau und Radio-Rollback → Programme → Decoder → Decoder-Frequenzen.
- Vorhandene FT8/FT4-Flows und Subviews → Programme → Decoder; nicht neu portieren.
- CW-Decoder → Programme → Decoder → CW-Decoder.
- Speicherplätze/Umbenennung → Hauptmenü Speicher.
- Scanner → Hauptmenü Scannen.
- Seek → Hauptmenü Suche.
- Wetter-Spezialseite → Programme → Wetterbericht.
- Mond-Spezialseite → Programme → Mondkalender.
- Dateimanager → Einstellungen → Speicher/Dateimanager.
- CPU-Profile → Einstellungen → System/Leistung.
- FM- und AM/KW/MW/LW-Layouts → UI Layouts.
- WLAN-Modi/NTP → Einstellungen → Verbindung.
- Boot-Log → Einstellungen → Diagnose.
- RSSI/SNR/Squelch/ATT/Region/Stereo → Einstellungen/Radioempfang.
- SSB-BFO-Feinabstimmung → Hauptmenü BFO; vorhandenes `MenuSSB` erhalten.
- EiBi-Zeitplan laden ist **nicht** gleich EiBi ON AIR.
- FM-FFT/Panorama ist **nicht automatisch** RF-Monitor-Waterfall/Signalhistorie/Bandmonitor.
- Scanner/Seek/Panorama sind **nicht automatisch** ATS VHF-/All-Band-Spektrum.

## 6. Noch offene technische Arbeit – priorisierte Checkliste

### P0 – ATS-Referenz vervollständigen
- [ ] ATS-Branch/Commit mit vollständigen Radio-Menüimplementierungen ermitteln.
- [ ] Prüfen, ob Quellarchive, Submodule, generierte Quellen oder ausgelassene Dateien die fehlenden Handler enthalten.
- [ ] Verifizieren, dass der gefundene Quellstand wirklich zum ATS Mini Dev Referenzgerät/gewünschten Stand gehört.
- [ ] Referenz-Commit und Quellenpfade in den Detaildokumenten festhalten.

### P1 – Radio-Seitenleiste und Popup vollständig analysieren
Erst mit vollständigem Quellstand:
- [ ] Lautstärke
- [ ] Keypad / Frequenz-Line
- [ ] Band
- [ ] Modulation
- [ ] BFO
- [ ] Steps
- [ ] Bandbreite
- [ ] Rauschsperre
- [ ] AGC/Dämpfung
- [ ] Auto-Lautstärke / AVC
- [ ] Soft-Mute
- [ ] Dual RX
- [ ] VFO A/B
- [ ] Speicher
- [ ] Suche und Scannen
- [ ] VHF Spektrum und All Band Spektrum
- [ ] UI Layouts
- [ ] Parameterbereiche, Encoder-Schritte, Beschleunigung, Short-/Long-Press, Zurück-/Exit-Verhalten und Radio-State-Restore pro Funktion dokumentieren.
- [ ] ATS `CMD_*` Werte nicht als Mini_OS-Seiten-IDs übernehmen: ATS Commands sind Zustands-/Action-IDs, keine fortlaufenden Menüindizes.

### P2 – Adapterdesign vervollständigen
- [ ] Jede Menüauswahl auf stabilen `MenuEntryId` und `CommandId` abbilden.
- [ ] Ziel-ViewKind/Renderer und Rücksprungverhalten festlegen.
- [ ] `LegacyPageId` typisiert zuordnen; keine unkontrollierte Wiederverwendung numerischer Legacy-Seiten.
- [ ] Scanner-/Seek-Adapter gegen ATS-Verhalten abgleichen.
- [ ] Vorschau-Verhalten explizit festlegen: Frequenz übernehmen, Zustand wiederherstellen oder Rollback.
- [ ] Alle 74 Presets mit Reihenfolge/Modulation/Bandbreite erhalten.
- [ ] Seite-11-Initialisierungsfehler beim späteren Adapter beheben.
- [ ] AGC/AVC/Soft-Mute-Commandargumente endgültig zuordnen.
- [ ] Dual-RX-/VFO-Spezialabläufe und Abbruch-/Restore-Verhalten gesondert absichern.

### P3 – Runtime-Integration (erst nach P0–P2)
- [ ] Symbolische Menü-/Commanddefinitionen zuerst ohne Laufzeitverhaltensänderung integrieren.
- [ ] MenuController/ViewRouter implementieren.
- [ ] Exakte ATS-Menübaumstruktur und Reihenfolge anbinden.
- [ ] Mini_OS-Serviceadapter anschließen.
- [ ] Alle bestehenden Funktionen erreichbar halten; alte Direktpfade/Duplikate erst entfernen, wenn neue ATS-Pfade verbunden und geprüft sind.
- [ ] Statische Quellprüfungen und Diff-Review durchführen.
- [ ] Nutzer führt anschließend Build und Hardwaretest aus; Ergebnisse dokumentieren.

### P4 – Weitere Ports nach Menüparität
- [ ] Normale ATS-UI-Layouts/Ansichten vergleichen und portieren.
- [ ] RF-Monitor-Funktionen einzeln abgleichen und portieren.
- [ ] CW Trainer, HF Bandmonitor, FM-DX, EiBi ON AIR und weitere Programme einzeln bewerten.
- [ ] Danach Decoder-Portfolge CW → RTTY → NAVTEX; FT8/FT4 nicht erneut portieren.
- [ ] Lizenz-/Attributions- und Release-Checkliste erstellen.

## 7. Bekannte Detaildokumente

Diese drei Dateien enthalten die fortlaufenden technischen Detailanalysen und müssen bei jeder neuen Erkenntnis synchron gehalten werden:
- `docs/LEGACY_MENU_ADAPTER_MATRIX.md`
- `docs/IMPLEMENTATION_SEQUENCE.md`
- `docs/ATS_MENU_MIGRATION_PLAN.md`

Weitere wichtige Dateien:
- `MENU_MODEL_SPEC.md` – abschließend prüfen.
- `MenuModelIds.h` und `MenuModelDefinitions.h` – deklaratives Menümodell, noch ohne Runtime-Einbindung.

## 8. Letzter verifizierter Mini_OS-Stand

- **Branch:** `dev/first-build-preparation`
- **HEAD bei Erstellung dieser Übergabe:** `aa3379a69f6fd3a37ab11051d7024b96aece94ac`
- **Letzter Commit:** `docs(menu): ATS Radio-Quellstandlücke dokumentieren`
- **Commit-URL:** https://github.com/firetvstick2k2-afk/Mini_OS/commit/aa3379a69f6fd3a37ab11051d7024b96aece94ac
- `docs/LEGACY_MENU_ADAPTER_MATRIX.md` Blob: `2772d27d9e039f4bd78b12d79e376caa968ec8e6`
- `docs/IMPLEMENTATION_SEQUENCE.md` Blob: `a4867d8b1be7cd86ee42e39d9135b2d6f5b42e5d`
- `docs/ATS_MENU_MIGRATION_PLAN.md` Blob: `52428d27acaf9b3323d0c555007a6e31fcec204e`

**Wichtig:** Diese SHAs sind ein Übergabestand. Vor neuen Änderungen immer erneut den aktuellen Branch-HEAD und die aktuellen Datei-SHAs abrufen.

## 9. Startanweisung für den nächsten Chat

Bitte nicht sofort Code ändern. Zuerst:
1. Diese Übergabe und die drei Detaildokumente lesen.
2. Branch-HEAD und Datei-SHAs live verifizieren.
3. Den ATS-Referenz-Blocker lösen: fehlende Definitionen von `doSideBar()`, `clickHandler()`, `drawRadioMenuPopup()` und den Radio-Handlern auffinden.
4. Erst danach die Radio-Command-Matrix fertigstellen.
5. Weiterhin jede Erkenntnis, erledigte Aufgabe, offene Aufgabe und neue Idee in den Markdown-Dateien dokumentieren.

**Keine Builds oder GitHub Actions starten.** Der Nutzer übernimmt das selbst.


## Neue Arbeitsrunde – vollständige ATS-Menümigration (2026-12-21)

**Ziel bestätigt:** ATS Mini Dev Hauptmenü und sämtliche Untermenüs hinsichtlich Aufbau, Reihenfolge und Design möglichst 1:1 in Mini_OS übernehmen.

- Mini_OS-HEAD geprüft: `c944e77c57914e8e5431e1b2aec9de938a23a3e3` auf `dev/first-build-preparation`.
- ATS-HEAD geprüft: `f018c5181657a5199d897a88bc505a9ba48509d3` auf `development` (read-only).
- Originalquellen: `Menu.h`, `Menu_german.cpp.src`, `XXLMenuIcons.h`.
- Wichtig: ATS hat Vollbildlisten, kompakte Radio-/Sidebar-Popups und Spezialseiten; jede Ansicht behält ihren eigenen Typ und ihr eigenes Verhalten.
- Command-IDs werden nicht als Mini_OS-Menüindizes missbraucht.
- Die vorhandene Mini_OS-Menümodellierung wird vervollständigt und anschließend mit den realen Handlern verbunden.

### Nächste Schritte
- [ ] Vollständige ATS-Untermenü-/Settings-Inventur und Handler-Matrix abschließen.
- [ ] Alle Mini_OS-Menüquellen und Eingabewege vollständig abgleichen.
- [ ] Menümodell und Reihenfolge vervollständigen.
- [ ] ATS-Design, Icons, Auswahlfenster, Footer, Popup-/Sidebar-Darstellung integrieren.
- [ ] Alle Eltern-/Kind-/Zurückpfade anbinden.
- [ ] Statische Paritätsprüfung; Nutzer-Build und Hardwaretest bleiben nutzerseitig.

Keine Actions, Builds, Flashs oder Hardwaretests gestartet. Keine geschützten Decoder-/Audio-/DSP- oder Boot-/Partitionsbereiche geändert.


## 2026-12-21 – Menü-Sternchen für unvollständige Portierungen

- [x] Sichtbarer Status: `*` am Ende eines Menüeintrags kennzeichnet eine noch nicht vollständig portierte ATS-Funktion.
- [x] Decoder: CW-DECODER *, RTTY-DECODER *, NAVTEX *.
- [x] Programme: CW TRAINER *, HF BANDMONITOR *, FM-DX *, EiBi ON AIR *.
- [x] RF-Monitor: RF-WATERFALL *, SIGNALHISTORIE *, BANDMONITOR *.
- [x] FT8 ORIGINAL und FT8 WATERFALL (AMBERWAVE) sind beide bereits portiert und bleiben ohne Sternchen.
- [x] FT8 WATERFALL (AMBERWAVE) im Status auf Implemented korrigiert.
- [x] CW-Decoder bis zum vollständigen ATS-Port als PortPending markiert.
- [ ] Nach Abschluss jedes offenen Ports Sternchen entfernen und Status erst nach Codeintegration ändern.

Die Kennzeichnung verändert weder ATS-Reihenfolge noch Anzahl der Menüeinträge. Keine Builds/Actions/Hardwaretests gestartet.


## 2026-12-21 – Runtime-Pilot 1 umgesetzt

- [x] Hauptmenü mit 23 Einträgen in ATS-Reihenfolge gerendert.
- [x] Hauptmenü-Auswahl/Rotation und Back-Position auf 23 Einträge umgestellt.
- [x] PROGRAMME-, DECODER- und RF-MONITOR-Untermenüs gerendert und navigierbar gemacht.
- [x] Back-/Elternpfade für Programme, Decoder, Decoder-Frequenzkategorien, RF-Monitor, Wetter und Mondkalender ergänzt.
- [x] FT8 ORIGINAL und FT8 WATERFALL (AMBERWAVE) an die bestehenden Engine-Auswahlpfade angeschlossen; Amberwave-Zuordnung durch ExperimentalFtxDecoder.h geprüft.
- [x] UI-LAYOUTS-Reihenfolge und Rücksprünge korrigiert.
- [x] AGC-/Soft-Mute-/AVC-Optionsumfang auf 14 Einträge vereinheitlicht, damit AVC auf der Hauptmenüroute erreichbar ist.
- [x] PortPending-Funktionen bleiben gesperrt; Sternchen werden nur an unvollständig portierten Programmen/Unterprogrammen angezeigt.
- [ ] ATS-EINSTELLUNGEN vollständig als Runtime-Menü integrieren.
- [ ] Radio-Popups/Sidebars und sämtliche Handler-/Exit-/Restore-Pfade 1:1 angleichen.
- [ ] Icons und letzte Layoutdetails portieren.
- [ ] Nutzer-Compile und Live-Gerätetest.

Commits auf dev/first-build-preparation:
- 45b04a8da24042ad193551985d27be3ae30e48ae – ATS-Menü-Rendering.
- bded1192416f848bc349ed4c3383953eecd21ecf – ATS-Menü-Navigation und Legacy-Adapter.
- ec336a74715aa176711dd9e6bd0f6b8bf02fb6f8 – Sternchen auf tatsächlich offene Programm-Portierungen begrenzt.

Quellstände nach den Änderungen:
- DisplayDriver.cpp: 5d3b4d2543cbfa6243a763e6a1d650e66a0e1ba4
- ats-mini-os.ino: e543d3c6a09deb6d81aa1956b2b6bf79c72f0383

Keine manuelle Action/Build-Auslösung und kein Flash-/Hardwaretest durch ChatGPT. Ein automatisch durch den Firmware-Push gestarteter Compile-Run wird separat verifiziert; ein erfolgreicher Compile wird erst nach Abschluss gemeldet.


## 2026-12-21 – Runtime-Pilot 2: Settings-Hierarchie

- [x] ATS-EINSTELLUNGEN mit 27 Einträgen zur Laufzeit eingebunden (22 ATS + 5 Mini_OS-Kategorien).
- [x] Settings-Entry-Auswahl über MenuEntryIds und zentralen Katalog.
- [x] PortPending-/Conditional-Sperre über isMenuEntryRoutable.
- [x] Fünf Erweiterungs-Untermenüs für Speicher, System/Leistung, Verbindung, Radioempfang und Diagnose.
- [x] Elternpfade für Helligkeit, Themen, UI-Layouts, DSP-Patches, WLAN, CPU-Profil und Radioempfang ergänzt.
- [x] Dateimanager-Rückkehr in das Speicher-Untermenü ergänzt.
- [ ] Kompakte ATS ParameterPopup-/Sidebar-Darstellung und ProgramScreen-Ansichten fehlen noch.
- [ ] Vollständige Handler-/Exit-/Restore-Parität und abschließender Nutzer-Hardwaretest offen.

Commits auf dev/first-build-preparation:
- 5bcbc48590d144e78c3d7cb0981d9c3da33dbe46 – Settings-Rendering.
- 507850fb000192665fd8335f1cd03b7ce37ed9e7 – Settings-Runtime und Kategorien.
- ce2a98ba5dccfb1b73327cbb898d3d2fcf9c6e62 – Dateimanager-Rückkehr zum Speicher-Untermenü.

Aktuelle Quellstände:
- DisplayDriver.cpp: 928770d616d2e977ca926db5a3637882f3abc126
- ats-mini-os.ino: a47537e1d639978ddd03527c5b4950837ac4c3c6

Automatische Compile-Workflow-Runs aus den Firmware-Pushes #124 bis #129 wurden beobachtet; keine davon wurde manuell gestartet. Der neueste Stand wird noch auf Abschluss geprüft. Kein Flash-/Hardwaretest ausgeführt.


## 2026-12-21 – Runtime-Pilot 3: ATS-Listenlayout

- [x] Drei-Zeilen-FullScreenList mit Nummerierung, Auswahlrahmen, Scroll-Indikator und Untermenü-Pfeilen umgesetzt.
- [x] Lautstärke- und Helligkeits-Popups im ATS-Stil ergänzt.
- [x] ATS-Referenzfunktionen in Menu_german.cpp.src erneut geprüft und genaue Positionen dokumentiert.
- [x] ATS Quick Menu als Long-Press-Overlay während des normalen Empfangs portiert; keine zusätzliche dauerhaft sichtbare Sidebar.
- [x] RadioMenuPopup-Adapter für Radio-Parameter portiert (Hardware-/Runtime-Validierung offen).
- [ ] Restliche SettingsPopup- und ProgramScreen-Ansichten portieren.

ATS-Referenz (read-only):
- Menu_german.cpp.src SHA 50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb
- Menu.h SHA 2f96e589f4d90e98795c3f3f4bd938650ef6e00b

Mini_OS:
- Commit 050e6c000cbc969dda427e2d0a4d53f6685b3949 – ATS-FullScreenList und Slider-Popups.
- DisplayDriver.cpp Blob-SHA c10683239e7d8547cff0df253bac98e6049135d0

Workflow-Status zum Dokumentationszeitpunkt: Runs #124–#126 erfolgreich; #127–#130 noch in Arbeit. Kein manuelles Dispatch, kein Flash und kein Hardwaretest.


## 2026-12-21 – Runtime-Pilot 4: Radio- und Settings-Popups

- [x] RadioMenuPopup-Adapter für Band, Bandbreite, Steps, AGC/Soft-Mute/AVC, BFO, Modulation und Receiver-Optionen.
- [x] SettingsPopup-Adapter für WLAN, Themes, CPU-Profil und DSP-Patches.
- [x] Bandgrenzen und aktuelle Frequenz im Band-Popup.
- [x] Aktive WLAN-/Theme-Auswahl markiert.
- [ ] ATS-Parameter-Sidebars aus `drawSideBar()` sind ein eigener offener Port; sie sind nicht das Quick Menu.
- [ ] Popup-Livewerte und vollständige Encoder-/Klick-Interaktion weiter angleichen.
- [ ] ProgramScreen/SpecialFlow-Parität weiter vervollständigen.

Mini_OS Commit 55b2e261d639a4d734ca228e6540096e2b4b9e70 – Radio- und Settings-Popup-Adapter.
DisplayDriver.cpp Blob-SHA 70fdf0c43c3b50527b891135f58ff2ec3f956907.

ATS-Referenz Menu_german.cpp.src SHA 50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb. Workflow-Runs #124–#126 sind erfolgreich; #127–#131 sind zum Zeitpunkt dieses Eintrags noch in Arbeit. Kein manuelles Dispatch und kein Hardwaretest.


## Ergänzung 2026-12-21 – Quick Menu / Long-Press

- [x] ATS-Verhalten aus `Draw.cpp` und `ats-mini.ino` verifiziert: Long-Press öffnet das Quick Menu als Overlay über dem normalen Radio-Bildschirm.
- [x] Mini_OS-Long-Press öffnet das Quick Menu, sofern kein anderes Menü, BFO-Abgleich oder Frequenzcursor aktiv ist.
- [x] Encoder-Drehung bewegt die Auswahl; kurzer Druck startet die gewählte Funktion; langer Druck schließt das Overlay.
- [x] Sechs verfügbare Einträge sind angebunden: Decoder, Volume, Band, Modulation, Keypad und Settings.
- [x] WEFAX bleibt ausgelassen, bis der WEFAX-Port in Mini_OS verfügbar ist.
- [x] Overlay wird nach dem normalen Radio-Layout gezeichnet; Decoder-/Audio-/DSP-/Waterfallpfade bleiben unangetastet.
- [ ] Live-Test am Gerät: Quick Menu öffnen, alle sechs Einträge anwählen, Overlay schließen und Radio-Refresh prüfen.
- [ ] Danach übrige ProgramScreen-/SpecialFlow-Ansichten und vollständige Encoder-/Restore-Matrix weiterbearbeiten.

- [ ] Separate ATS-Parameter-Sidebars (`drawSideBar()`) for radio/settings commands remain to be ported; the Long-Press Quick Menu is complete as a separate interaction.

- [x] Decoder-Eintrag im Quick Menu nach Review korrigiert: Einstieg in ATS-Decoder-Untermenü Seite 47, Auswahl 1 (erste Aktion); von dort führt DECODER-FREQUENZEN weiter zur Kategorienseite 26.

- [x] Zusatzwunsch umgesetzt: Quick Menu enthält nun **Exit** als siebten Eintrag. Kurzer Encoder-Druck auf Exit schließt ausschließlich das Overlay; das Radio bleibt auf dem aktuellen Bildschirm und alle Einstellungen bleiben unverändert.
- [ ] Hardwaretest: Exit anwählen und bestätigen, dass der normale Radio-Bildschirm ohne Einstellungsänderung sichtbar bleibt.


## 2026-12-21 – Verbindliche Testfreigabe erst nach vollständiger Fertigstellung

**Präzisierung des Nutzers zum Begriff Boot:** Gemeint sind ausschließlich die beim Firmwarestart initialisierten Dienste, Tasks und Worker (Startup-/Service-Lifecycle). Nicht gemeint sind Bootloader, Recovery-Image, Partitionstabelle, Flash-Offets oder Slot-Konfiguration. Diese Bereiche bleiben unabhängig davon unverändert und außerhalb dieses Arbeitsumfangs.

**Entscheidung des Nutzers:** Es wird erst getestet, wenn die vollständige Mini_OS-Vorbereitung abgeschlossen ist. Das gilt ausdrücklich auch für Memory Management und den Start-/Lifecycle-Bereich der Dienste und Worker. Decoder-Portierungen sind von dieser Fertigstellungsbedingung ausgenommen.

- [ ] ATS-Menüsystem einschließlich aller noch offenen Radio-/Settings-Parameter-Sidebars, ProgramScreen-/SpecialFlow-Ansichten, Navigation, Exit-/Restore-Verhalten und statischer Paritätsprüfung vollständig abschließen.
- [ ] Memory Management vollständig abschließen und per Code-Review prüfen: Speicherlimits/Begrenzungen, Task-/Worker-Lebenszyklen, Stop-/Wait-Synchronisierung, Ressourcenfreigabe, Fehler-/Abbruchpfade sowie dokumentierte offene Risiken.
- [ ] Startup der Dienste/Worker vollständig prüfen: Initialisierungsreihenfolge und Abhängigkeiten, Task-Erzeugung und Fehlerbehandlung, Ressourcen-/Queue-/Semaphore-Lebensdauer, Start-/Stop-/Restart-Pfade und sauberes Herunterfahren bzw. Suspend/Resume. Decoder-Worker und geschützte Decoder-/Audio-/DSP-Pfade sind ausdrücklich ausgenommen.
- [ ] Alle übrigen Nicht-Decoder-Module und Integrationspfade auf Vollständigkeit, Fehlerbehandlung und Seiteneffekte prüfen.
- [ ] Abschlussreview: Code-Diff, Querverweise, statische Prüfungen und Dokumentation synchronisieren; keine unbelegten Aussagen zu Build- oder Hardwarestatus.
- [ ] Erst nach Erledigung aller oben genannten Punkte eine gemeinsame Hardware-Testcheckliste erstellen und dem Nutzer zur Durchführung übergeben.

**Ausnahme Decoder:** FT8 ORIGINAL und FT8 WATERFALL (AMBERWAVE) gelten als bereits integriert. Noch nicht vollständig portierte Decoder/Programme (z. B. CW, RTTY, NAVTEX) bleiben sichtbar mit `*` bzw. `PortPending` markiert. An den geschützten Decoder-, Audio-, DSP-, PSRAM- und zeitkritischen Waterfallpfaden wird im Rahmen dieser Vorbereitungsrunde nicht gearbeitet.

**Test-Sperre:** Bis zur vollständigen Erledigung dieser Checkliste keine Aufforderung zu Geräte-/Flash-/Hardwaretests und keine vorgezogene Testphase. Automatische CI-Runs, die durch normale Commits ausgelöst werden, dürfen lediglich beobachtet und korrekt dokumentiert werden; keine Workflows manuell starten.


### Ergänzung – bedarfsgesteuerter Dienst- und Worker-Start

**Nutzeranforderung:** Beim Firmwarestart dürfen keine unnötigen Dienste oder Worker gestartet werden, die ohne aktuellen Bedarf dauerhaft RAM und weitere Ressourcen belegen.

Verbindliche Architekturziele für den Startup-/Service-Lifecycle:
- [ ] Beim Boot nur essenzielle Basisdienste initialisieren, die für einen funktionsfähigen Grundbetrieb unmittelbar erforderlich sind.
- [ ] Optionale bzw. selten genutzte Dienste erst beim tatsächlichen Bedarf starten (lazy/on-demand start).
- [ ] Vorhandene Abhängigkeiten explizit abbilden; einen Dienst nicht vorsorglich starten, nur weil eine andere Funktion ihn später eventuell benötigt.
- [ ] Pro Dienst sicherstellen, dass höchstens die vorgesehene Task-Instanz existiert; doppelte Workerstarts verhindern.
- [ ] Nach Ende des Bedarfs Worker kontrolliert stoppen, tatsächliches Task-Ende abwarten und zugehörige Ressourcen freigeben.
- [ ] Wiederanlauf muss reproduzierbar sein: keine veralteten Handles, Semaphore, Queues oder Zustände wiederverwenden.
- [ ] Falls ein Dienst aus Stabilitätsgründen dauerhaft laufen muss, den Grund und seinen minimalen Ressourcenbedarf dokumentieren.
- [ ] Decoder-Worker und geschützte Decoder-/Audio-/DSP-Pfade sind von dieser Optimierungsrunde ausgenommen.

**Review-Kriterium:** Für jeden Dienst/Worker eine Lifecycle-Matrix erstellen: Startgrund, Startzeitpunkt, Abhängigkeiten, RAM-/Stack-/Queue-Bedarf, Stop-Bedingung, Freigabe und Restart-Verhalten. Nicht benötigte Dienste dürfen beim normalen Start keine unnötigen Tasks oder dauerhaft reservierten Ressourcen erzeugen.
