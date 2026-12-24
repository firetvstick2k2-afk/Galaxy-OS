# Galaxy OS – nächster Entwicklungsschritt

Stand 24.12.2026, 02:51 MEZ.

## Stabiler Meilenstein

- [x] #163 (Entwicklungscommit `e8f3b4e3a1229afb8e9e8a8c9cfed1522ba7afb0`, CI Run 51481392637; BIN 2.509.952 Byte) vom Nutzer am ATS Mini V4 getestet: Menü, Untermenüs, Decoderwechsel stabil ohne Reset und FFT ohne WLAN mit Dekodierungen. Alte FT4-Hostdiagnose separat offen.
- [x] Main `4a8074f6ffaebafceea325c19deee9c846c658dd` ist durch nicht-erzwingenden Merge exakt derselbe Dateibaum `e5871b2876206bfc7b89704f59de2d00ad9c13b7`; beide Historien erhalten. Sicherung `backup/main-before-galaxy-163-2026-12-24` → `0cf41d15af3c555b57368824aba500bbf8fa62db`, zusätzlicher #158-Rückfallbranch bleibt bestehen. Main ab jetzt wieder unangetastet.

## Live-Wasserfall (nächste Priorität)

- [x] Referenz: https://www.facebook.com/reel/1508147807952499, ATS Mini V4 im VFO bei 28.445 MHz USB; schnell laufender, kontrastreicher Wasserfall unter Frequenz und farbigem Pegelmesser. Laut Kommentar des Autors PU4WLG-Firmware. Recherche nach Callsign, Autor, GitHub und ATS-Mini-Quellcode erbrachte keinen verifizierten öffentlich lizenzierten Quellcode für genau dieses Reel. Keine fremden Firmwaredateien übernehmen/dekompilieren.
- [x] Galaxy OS vorhandener Pfad `Layout-Decoder.h` zeichnet eine RSSI-Breiten-Historie, kein echtes Frequenzspektrum. `FmAudioFftService` nutzt echte 4-kHz-ADC-Audiosamples, 512-Punkt-FFT, 64×64 History, ca. 12 Zeilen/s; wird derzeit nur in NeonBars genutzt. Der separate Audio-FFT-Pfad ist ein geeigneter Ausgangspunkt. 4 kHz Sampling erlaubt maximal 2 kHz Audio-Bandbreite, kein breitbandiger RF-Wasserfall; Frequenzachse entsprechend ehrlich beschriften. Video genaue Samplingrate unbekannt.
- [ ] Vorschlag: zusätzliches Layout LIVE WATERFALL, bestehende 11 Layout-IDs und Phys1cs-Default erhalten. Oben große gut ablesbare Frequenz, Mode/Band/Step/BW, segmentiertes S-Meter, unten schnelles echtes Audio-Spektrogramm, tiefblauer Grund und deutlich hellere gelb/weiß/cyanfarbene Signale mit klarer Hz-Achse. Kein RSSI-Scheinbild.
- [ ] Technische Planung: 512er FFT mit überlappenden Fenstern, kürzerer Zeilenhop nur im neuen Layout, Ziel ca. 20–25 tatsächlich gemessene Zeilen/s (erst Gerätetest bestätigt). ADC-Ring unter kurzem Lock kopieren, FFT und Palette außerhalb, kompakte History/RGB565-Zeilen statt Pixel-SPI-Calls, keine zusätzliche dauerhafte Task, keine Audioaufnahme bei inaktivem Layout. Verwendet dieselbe geschützte Audio-Capture-Schnittstelle wie NeonBars, FFT/FTX-Decoder und deren Slot-/Audio-Code unangetastet. Empfang nicht per Scan unterbrechen. Speicher und Watchdog beim Layoutwechsel/Decoderwechsel prüfen. Bestehende NeonBars-Ausgabe unverändert lassen.
- [ ] Hosttests für Frequenzbins/Farbskala/Ring, Build- und reale Sicht-/Geschwindigkeits-/Stabilitätstests am V4; danach ggf. feinjustieren. Ausschließlich Entwicklungsbranch. Dualboot/8MB/Partitionen/3,5 MiB unverändert.

## Drei Sprachbuilds (Zukunftsmusik, zurückgestellt)

- [x] Nutzer wünscht später Deutsch, Englisch, Italienisch, jeweils eigene Firmwarebuilds statt Laufzeitumschaltung. ATS MiniDev Referenzcommit f018c5181657a5199d897a88bc505a9ba48509d3 enthält `ats-mini/Menu_german.cpp.src`, `Menu_english.cpp.src`, `Menu_italian.cpp.src`; aktueller Workflow kopiert German beim Build. Galaxy OS aktuell deutsch mit englischen Fachbegriffen, keine Sprachwahl.
- [ ] Gemeinsame Menüfunktion/IDs/Logik von den drei vollständigen String-Dateien trennen. Alle Menü-/Untermenü-/Popup-Texte inklusive Decoder-Bedienung und Web-UI fachlich prüfen und Displaybreiten/Umlaute/Akzente berücksichtigen. Je Build nur eine Sprachdatei einbinden, keine dreifache Funktionalität/Worker, getrennte Artefaktnamen, alle Builds nach bestehender Test-/Größengrenze. Erst später auf Nutzerauftrag umsetzen.
