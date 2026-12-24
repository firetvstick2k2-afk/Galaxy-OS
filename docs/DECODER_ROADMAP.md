# Galaxy OS – zusätzliche RX-Decoder (Entwicklungsplan)

Stand: 24.12.2026. Andre hat die Kandidaten nach dem Sprachprojekt ausdrücklich für die weitere Planung freigegeben. Keine neue Hardware, keine Lötarbeiten, keine Kabel/Codec/Mikrofon und keine Sendeoption. Auf den unveränderten ATS Mini V4/V4B mit funktionierendem Audioeingang begrenzen. Bestehende Decoderkerne, Audioaufnahme, Betriebsstabilität, Worker-Lebenszyklen, 8-MB-Flash/DBFM-Partitionen und Main nicht verändern.

## Reihenfolge (jeweils separate Arbeitspakete; noch nicht umgesetzt)

- [ ] **BPSK31** – schmalbandiger Empfang von Amateurfunk-Text ohne UTC-Slots. Einzelkanal, danach PSK63/125; AFC und saubere Varicode-Auswertung, publizierte Referenzen und reale Anwendungsprüfung. Erweiterte QPSK-Modi nur nach separater Ressourcenprüfung.
- [ ] **HF-APRS / AX.25 300 Baud** – öffentlich ausgestrahlte Amateurfunk-Daten/Positionsmeldungen in SSB, gültige Rahmen-FCS zwingend, kein TX/Relay. 1600/1800-Hz-Tonpaar als existierender Ansatz (Bandpass, Frequenzabweichung und tatsächliche 4-kHz-Abtastung prüfen). Kein VHF-1200-Baud-Packet auf 2 m: ATS-Mini hat dort keinen Empfangsbereich.
- [ ] **SSTV RX** – zunächst Martin 1, dann weitere Modi schrittweise, nur falls vorhandener GPIO11-Audioeingang und Firmware-Abtastung genügen. Erster statischer Machbarkeitsbefund unten. Ein empfangenes Farbbild auf unveränderter Hardware ist das Abnahmekriterium; kein zusätzlicher Draht oder Mikrofon.
- [ ] **Olivia / Contestia** – zunächst schmale ausgewählte Modi (z. B. Olivia 8-250); Symbol-/Tonkennung, FEC, Decodierzeit und echte Aufnahmen überprüfen. Weitere Modi nur bei hinreichendem RAM/CPU.
- [ ] **WSPR** – lokaler Empfang sehr schwacher Ausbreitungsbaken (nicht Online-WSPR-Datenanzeige), Rufzeichen, Grid, Leistung, Entfernung. 2-min-Slot, genaues UTC und frequenzstabiler Empfänger; Downsampling/pufferarme Verarbeitung und CPU messen, Lizenz jeder Referenz separat prüfen. Keine Meldungen ins Internet ohne separate Zustimmung.
- [ ] **Feld-Hell (Hellschreiber)** – einfache 122,5-Baud-Bildschrift als schmaler laufender Pixelstreifen, geringer Speicherbedarf erwartet, nicht als OCR versprechen.

### SSTV ohne Hardware-Umbau: vorläufiger Befund

Galaxy OS verfügt bereits über einen funktionierenden Audioeingang für die CW/FT8-Anwendungen: GPIO11/ADC. Der vorhandene gemeinsame FTX-Audiopfad hat 4 kHz; das separat und ausschließlich aktive WEFAX-Modul hat 6 kHz und arbeitet bereits mit Bildtönen von 1500 bis 2300 Hz. Daraus folgt prinzipielle Abtastbarkeit der SSTV-Töne bis 2300 Hz; tatsächliche Bandpass-/ADC-Qualität, Taktstabilität, Pixel-Demodulation und Farbbild-Puffer sind noch nicht am ATS geprüft. Kein bestehender Capture-/Decoderpfad wird dafür umgestellt. Amberwave bietet SSTV auf derselben IO11-Audioleitung wie FT8/CW an, verlangt diese aber bei **älterer V3S-Hardware**, da sie dort nicht bereits verbunden ist; der Schaltplan/Boardtyp des konkreten Geräts ist entscheidend. H.J. Berndts alternative I2S-Mikrofonlösung ist nicht unser Ansatz. SSTV ist also ein sinnvoller Software-Machbarkeitskandidat, keine bestätigte Gerätefunktion. Wenn das Bild ohne Hardwaremodifikation nicht zuverlässig gelingt, verbleibt SSTV als nicht umgesetzt.

### Referenzen (read-only, selektive Portierung; Lizenz/Revision vor jeder Übernahme prüfen)

- [joaquimorg/ham_decoder (RX Analyzer)](https://github.com/joaquimorg/ham_decoder) – MIT-Projekt auf ESP32-S3 mit PSK, Olivia/Contestia, HF-AX.25 300 Bd, SSTV; Referenzhardware hat andere Audioanschlüsse und mehr Flash, keine komplette Firmware übernehmen.
- [Amberwave](https://github.com/hoanb1/amberwave) – MIT-ATS-ähnliche Firmware mit SSTV/FT8/CW über IO11; V3S-Board/Pins/Flash unterscheiden sich, keine Firmware und keine Hardwaremodifikation übernehmen.
- [SSTV Handbook – Grundlagen](https://www.sstv-handbook.com/download/sstv_02.pdf) – 1500–2300 Hz Bildtöne.
- [WSJT-X WSPR-Protokoll](https://wsjt.sourceforge.io/wsjtx-main_en.html) – technische Referenz, nicht pauschal MIT.
- [Fldigi PSK](https://www.w1hkj.org/FldigiHelp/psk_page.html), [Olivia](https://www.w1hkj.org/FldigiHelp/olivia_page.html), [Hellschreiber](https://www.w1hkj.org/FldigiHelp/feld_hell_page.html) – Protokollinformationen; keine pauschale Quellcodeübernahme.
- [TAPR HF Packet](https://files.tapr.org/psr/psr020.pdf) – historische 300-Baud-HF-AFSK-Referenz.

## Abnahme vor Freigabe

- [ ] Nach Abschluss der vier Sprachimages und Prüfung der bestehenden Gerätefunktionen je Decoder separate Analyse, Lizenzaudit, bounded RX-Implementierung, synthetische/autorisiert verfügbare und echte öffentliche Amateurfunktestvektoren, automatischer CI-Compile und Nutzer-Gerätetest.
- [ ] Speicher/Watchdog/Mindestheap und Laufzeit beim Start, Decode, Abbruch, Moduswechsel und 10–30-min-Empfang messen. Worker nur im aktiven Decoder; kein Hintergrund-Multi-Decode, keine Änderung der DBFM-Slotgrenzen.
- [ ] Menüs, Frequenzvorgaben, vier Sprachkataloge, README und saubere Übergabe aktualisieren; keine neue Dekoderfunktion als fertig ausgeben, bevor realer Empfang bestätigt ist.

Derzeit nur Planung, kein Decoder-Code hinzugefügt, keine Hardwaretests ausgelöst.

### Nutzerergänzung 24.12.2026, 21:25–21:27 MEZ
- [x] Zielgerät ausdrücklich ATS Mini **V4**. Andre berichtet, dass seine bereits integrierten Decoder laufen; JS8 auf dem Gerät noch nicht getestet. SSTV ist ausdrücklich freigegeben, weiterhin ausschließlich ohne Hardware-Umbau.
- [ ] Für **jeden neuen Decoder** passende bekannte Amateurfunk-/öffentliche Empfangsfrequenzen in seinem Actions-Menü mit der bestehenden 2-Sekunden-Hörvorschau und zusätzlich in der **Frequenzsammlung** unter Programme führen. Quellen/Frequenzen/Modulationen prüfen, vorhandene Navigation/Preview-Restore erhalten.
- [x] Fortsetzung ausdrücklich eigenständig nach Abschluss der Sprachversionen erlaubt. Bewährte Dev-Basis mit CI-Tag und vier BINs für Nutzer erhalten; neue Decoder schrittweise, nur RX, keine Hardwaremodifikation. Keine manuell ausgelösten Builds/Actions/Flashs sowie kein Main-Push ohne ausdrückliche Freigabe.
