# ATS-MiniDev Radio-Layouts in Galaxy OS

23.12.2026 • Nutzerauftrag: bisherige getrennte FM- und AM/LW/MW/KW-Layoutlisten zugunsten der tatsächlichen ATS-MiniDev-Architektur ersetzen. Alle elf ursprünglichen Layouts mit gleicher Darstellung, Schrift, Farbsystem und tatsächlich vorhandenen Bedienfunktionen. DAB Style nur UKW; **auf ausdrücklichen Wunsch Andres ist Phys1cs statt TinyRadio der automatische Fallback auf Nicht-FM**. Bei Rückkehr zu UKW wieder DAB, ohne eine andere Auswahl zu speichern.

## Identität und Ausgangspunkt
- Schreibziel ausschließlich `firetvstick2k2-afk/Galaxy-OS`, Branch `dev/first-build-preparation`, Basis `fc449def73b2a7c9c55a9f1c97a2c3b36cd4e77c`, #128 vollständig grün.
- Ausschließlich lesende Referenz `firetvstick2k2-afk/ats-mini-dev`, Branch development, `f018c5181657a5199d897a88bc505a9ba48509d3`. Main und ATS bewusst unverändert.
- ATS-Quellen: `Draw.cpp/Draw.h`, `Menu_german.cpp.src` (uiLayoutDesc, drawInfo), `Layout-*.cpp`, `Themes.cpp/.h`, `Battery.cpp`, `EIBI.cpp` (Bandanzeige), `Utils.cpp` (S-Meter), `Phys1cs.cpp/Graphics.cpp/FontData.h`, `MultiSpectrumCapture.h`. MIT- und Roboto-OFL-Lizenz notices unter `src/display/ats/` erhalten.
- Vorige Menü-/Overlay-Arbeiten und vier neue Einstellungen bleiben erhalten; Audits siehe `ATS_MENU_PARITY_AUDIT_2026-12-23.md`.

## Gemeinsame Architektur
- [x] Stabile IDs 0–10 wie ATS: Original, S-Meter, NewUI, Waterfall, Clean, TEF6686, TinyRadio, HJB, DAB, Neon Bars, phys1cs. Eine einzige Liste unter beiden bestehenden UI-Layout-Menüpunkten; keine FM:/AM:-Gruppen, keine separaten aktiven Auswahlrouten.
- [x] Ein persistenter NVS-Schlüssel `ui_layout`. Alte FM-Layoutwahl wird einmal abgebildet (DAB→8, HJB→7, TEF→5, Decoder→3, Live FFT→9) weil Galaxy im FM startet; neuer Default 5 wie ATS. Die alten NVS-Werte werden nicht überschrieben; Rollback über Git bleibt möglich.
- [x] DAB-Fallback auf tatsächlichen Modulationszustand: FM -> DAB; AM/SSB -> Phys1cs; gespeicherte Auswahl bleibt DAB. Alle übrigen Layouts bandunabhängig.
- [x] Elf originale ATS-Themen Default, Bluesky, eInk, Pager, Orange, Night, Phosphor, Space, Magenta, Light, Dark mit kompletter ColorTheme-Struktur und originalen 16-Bit-Werten. `ats_theme` einmalig migriert (Classic/TEF Blue -> Default, Amber -> Orange). Theme-/Layoutvorschau beim Drehen, dauerhaft erst auf Klick. Die zuvor bestätigte blaue Menü-/Quick-Menü- und Decoder-UI bleibt separat, kein globaler Paletteingriff in Decoderansichten.
- [x] Phys1cs in der tatsächlichen ATS-Quelle hat eine **layout-eigene**, feste phys1cs.com-r0.13-Palette (keine Abhängigkeit von einer Auswahl im globalen Themes-Menü). Vollständiger originaler Roboto-Fontatlas und Anti-Alias-Zeichnung übernommen, samt OFL-Lizenz. Auch bei DAB-Fallback oder einem anderen globalen Theme eigener Phys1cs-Hintergrund und eigene Farben.
- [x] `AtsLayoutRenderer` nutzt angepasste Original-Zeichnungsroutinen in elf getrennten .inc-Dateien und einen gemeinsamen View-Adapter. Dieser bekommt echte unveränderliche RadioSnapshot- und Statusdaten; keine Hardware-/Funkbefehle aus Layoutcode. Vorhandene Layout-Vollbildrenderpfade ersetzt, alte Quelldateien im Git-Verlauf/ohne aktive Einbindung erhalten. Menüs/Overlays bleiben über vorhandenen DisplayDriver auf gleichem Canvas vor einem Sprite-Transfer; Quick-Menü bleibt deckend und neonblau.

## Layout-Matrix / Datenadapter

| ID | ATS-Layout | Übernahme/Adapter |
|---|---|---|
|0|Original|Originale Font7-Frequenz, Info-Sidebar, S-Meter/Peak, RDS und bewegte Skala; echte Step/BW/AGC/Vol/PI-/AVC-/Uhrzeitwerte.|
|1|S-Meter|Originaler großer S/SN-Meter, interpolierte AM/FM-Skalen, kleine Ruler-Skala und Stereoanzeige.|
|2|NewUI|Originale zentrierte Band-/Frequenz-/Senderzeile und symmetrischer farbiger Balken.|
|3|Waterfall|Originale Waterfall-Anordnung; 23-Zeilen-RSSI-Visualisierung, kleine echte RSSI-abhängige Breite wie Referenz (kein RF-Spektrum). Keine zweite große Sprite-Allokation.|
|4|Clean|Originale UI-Geometrie und Bandplan-Hinweis-Tabelle, aktuelle echte Empfangsart/Frequenz bleibt unangetastet.|
|5|TEF6686|Ein einziger Original-Renderer für FM und Nicht-FM, PS/RT oder Bandplan/Target/EiBi, RDS-Uhr, echtes WEB/MO/ST, Peak-/Balkenverhalten. Keine automatisch geänderte Frequenz oder Modulation aus Zielhinweis.|
|6|TinyRadio|Originale kompakte Zeilen und Frequenzruler; realer LW/MW/SW/VHF-Status, tatsächliche BW/AGC/Soft-Mute-Werte statt hart hinterlegter Beispielwerte; ungemessene AFC/RF-Felder als -- statt fälschlich OK.|
|7|HJB|Original-Graph mit echter RSSI/SNR-Historie, Stereo, RDS-/Frequenzzeile, Sender/EiBi und Skalendarstellung.|
|8|DAB|Originales FM-DAB-Bild, Logo/PI/PTY/RDS-Clock/RT. Vorhandener Galaxy-Logo-Client verwaltet Locks und Netz; keine neue Logo-/WLAN-Verbindung. Nicht-FM-Fallback **Phys1cs**.|
|9|Neon Bars|Originale 24 farbige Balken, Hüllkurve und Peak-Decays, tatsächliche 64 gemessene Audio-Bins aus existierendem unabhängigen Galaxy-FmAudioFftService. Read-only CopyLatestBins statt neue Capture-Sampling-/FFT-Implementierung. Kein Fake-Spektrum wenn keine Daten. Vorhandene Capture-Auflösung/Abtastrate bewusst nicht verändert; dies ist deshalb nicht ein numerisch identischer ATS-FFT-Core. Nur normales Radio-Layout aktiv; vor tatsächlichem Direktdecodereinstieg Subscriber freigeben, kein parallel aktivierter Decoder.|
|10|Phys1cs|Alle sieben Originalbereiche, Spezialfont/Palette, digitale Frequenz, BFO/UTC, Status/Batterie. Drehen browsed Bereiche, Klick Volume/Menü, einzelne Carrier-Frequenzstellen mit echten 10-kHz-Grundeinheiten für FM und kHz für AM/SSB, Seek an bestehende echte Suchansicht. Langdruck beendet Stellen-Edit bzw. öffnet außerhalb der Bearbeitung das ausdrücklich gewünschte Galaxy-Quick-Menü (statt ATS-Doppelbedienung). Kein BFO-/Tuner-/Decoder-Core-Eingriff.|

## Schutzumfang / konkrete Unterschiede
- [x] Bestehende Galaxy RadioCore/Tuner-Schnittstellen für Frequenz, Modulation, RDS-Modi, Bandgrenzen, Seek, BFO und Volume verwendet. RDS-Flags aus neuer RDS-Auswahl, getrennte PS/PI/PTY/CT/RT-Felder wo die ATS-Layouts diese darstellen. Tatsächlicher EiBi-Name und originaler engerer Bandlabel-Match statt generischem Platzhalter.
- [x] Bestehende ADC-Batterieanzeige (GPIO4, Faktor 1,702 wie vorher) in Original-ATS-SOC-Geometrie; keine neue Hardware-Konfiguration. BLE-Anzeige mangels tatsächlichen BLE-Dienstes inaktiv (keine vorgetäuschte Funktion). VFO bleibt reales einzelnes A, kein vorgetäuschtes B. Separate Such-/Scan-/Decoder-Bildschirme werden weiterhin vom bewährten Galaxy-Menü geroutet, nicht durch einen kopierten ATS-Command/Lifecycle ersetzt.
- [x] Keine Modifikation von RadioCore, TunerDriver, Decoder-DSP/FT8/FT4/CW, AudioCaptureService, Sampling-/FFT-Verarbeitung, Slot-/Session-Lifecycle, Lizenzierung, Boot/Flash/Partition/Pins. Lediglich read-only Zugriff auf neueste Zeile des bestehenden unabhängigen Audio-FFT-Service und Auswahl des normalen Radio-Layouts, Abschaltung vor Direktdecoderstart. 
- [x] Host-Testquellcode für vollständige 11 IDs, 11 Themes, DAB->Phys1cs-Fallback, Migration und sieben Bereiche/Frequenzstellen ergänzt. Alle bisherigen Tests beibehalten, nur alte Split-Layout-Assertions ersetzt. Statische Differenz-/Identitätsprüfung, kein manuell ausgelöster Build/Action/Flash/Hardwaretest.

## Abnahme / nächste Schritte
- [ ] Automatisch ausgelösten Run nach Push prüfen, Hosttest und Firmware-Kompilierung, DBFM 3,5 MiB Slotlimit sowie Release verifizieren. Bei rot konkrete Ursache beheben, vor weiterem Paket grün.
- [ ] Gerätetest: elf Einträge in EINER Liste, alle Layouts einzeln in FM/LW/MW/KW/SSB; DAB->Phys1cs->DAB sowie gespeicherte Auswahl nach Neustart; originale TEF-Geometrie, sichtbare Frequenz/Einheiten, BFO negativ/positiv, Signal/RT/PTY/PI, Logo und WiFi/USB-Batterie; Theme-Auswahl, feste Phys1cs-Palette und Schrift; Neon Bars realer Ausschlag, ohne Capture verfügbarkeitsgerechte Meldung, Decoderstart/Exit ungestört. Original-, Schnellmenü-, Lautstärke-, WLAN-Status- und BACK-Regression. 
- [ ] Nicht als bereits pixelgenau am Gerät verifiziert behaupten. Andre übernimmt den Hardwaretest; bei eventuellen Fonts, Gamma, Abständen, Menüinteraktionen anhand Foto/Video gezielt korrigieren.

## CI-Korrektur Run #129 – 23.12., 06:26 MEZ
- [x] [Run #129](https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/51255135473): Menü-/WLAN-Hostprüfung grün, Firmware-Kompilierung rot. Erster Fehler: `AtsLayoutRenderer.h:149:10: fatal error: AtsSharedDrawing.inc: No such file or directory`. Arduino-Sketch-Staging übernimmt die .inc-Fragmente nicht. Alle zwölf innerhalb der Renderer-Klasse inkludierten Fragmente verlustfrei nach .h umbenannt; exakt dieselben Blob-SHAs, nur Header-Includes angepasst. Keine Layout-/Radio-/Decoder-Logik geändert.
- [ ] Automatisch folgenden Run prüfen. Keine manuelle Auslösung.

## Von Andre am 23.12. 06:26 beauftragte Folgepakete (nach grünem Layout-Port)
- [ ] PROGRAMME: CW TRAINER, HF BANDMONITOR, FM-DX, EiBi ON AIR vollständig aus ATS referenzieren und portieren.
- [ ] PROGRAMME / RF-MONITOR: RF-WATERFALL, SIGNALHISTORIE, BANDMONITOR vollständig portieren.
- [ ] Stern nur bei echter implementierter Funktion entfernen; bestehende Decoder und geschützte Kern-/DSP-/Capture-Pfade unangetastet; Referenzrepo strikt nur lesen. Kohärente Pakete, Dokumentation und automatische Push-CI wie gehabt.

## CI-Korrektur Run #130 – 23.12., 06:34 MEZ
- [x] [Run #130](https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/51256379011): Menü-/WLAN-Test grün; vollständige Übersetzung bis zum Linker, Fehler `undefined reference to AtsLayouts::statusLines` im TEF6686-Renderer. Verbliebene Referenz auf ATS-globalen EiBi-Status ersetzt durch den tatsächlich schon im Galaxy-Displaypfad übergebenen Bool-Wert `eibiDownloading` aus `EiBiService::downloading()`. Kein zusätzlicher 192-Byte-Statuspuffer, keine neue Allokation/Tasks, kein Eingriff in EiBi-Downloadlogik oder geschützte Pfade. Grafik der Downloadanzeige bleibt unverändert. 
- [ ] Automatisch folgenden Run prüfen (keine manuelle Auslösung).

## Reihenfolge Folgeaufträge (23.12., 06:29/06:33 MEZ)
- [ ] Nach sieben Programmen/RF-Monitor: vier Einstellungen KALIBRIEREN, UPDATE FIRMWARE, USB PORT (nicht USB-Logging), BLUETOOTH (in Galaxy noch nicht vorhanden; echte neue Implementierung). Danach DUAL RX, VFO A/B, VHF SPEKTRUM, ALL BAND SPEKTRUM. Decoder erst zuletzt nach Andres gesonderter Anweisung; bis dahin unverändert.
- [ ] Für jedes Paket: vorhandenes stabiles Galaxy-OS-Speicher-/Watchdog-/Ressourcenmanagement zuerst nachvollziehen und wiederverwenden. Allokation nur bei Bedarf, Release bei Exit/Abbruch/Fehler; keine dauerhaft unnötigen großen Buffer/Sprites, keine blockierenden langen Schleifen oder WDT-Deaktivierung; begrenzte Arbeit pro Loop und bestehende Ressourcen-Arbitration. Flash-Slotgröße, Heap/PSRAM, WDT-relevante Pfade dokumentieren. CI belegt keine Laufzeit-Stabilität auf Hardware. Keine Änderung geschützter Pfade ohne gesonderte Zustimmung. Stabilität vor Tempo.

## CI-Abnahme #131
- [x] Run #131, Entwicklungsbranch-Commit e299d3734a4ea5fd85d8e37f35793dfe92307517: Menüprüfung, Firmware-Kompilierung, DBFM-Slotprüfung und Release erfolgreich. Firmware 2.002.928 / 3.670.016 Byte. Andre benachrichtigt 06:43 MEZ; tatsächlicher Gerätetest bleibt offen. ATS-Referenz-HEAD unverändert. Folgepakete in `docs/ATS_PROGRAMME_PORT_2026-12-23.md`.
