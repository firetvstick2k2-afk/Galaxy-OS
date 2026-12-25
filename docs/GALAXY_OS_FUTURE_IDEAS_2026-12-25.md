# Galaxy OS – Ideensammlung Weihnachten 2026

Stand: 25.12.2026. Nutzerauftrag: sämtliche Rechercheideen dokumentieren, noch nicht implementieren.
Recherchebasis: Dev-Commit a26a712d537c9d988dbe82c565d200c070b9572d.
Alle folgenden offenen Punkte sind unverbindliche Ideen, keine Entwicklungsfreigabe. Prioritäten sind Vorschläge.

## DX und Empfang

- [ ] DX-Explorer (hohe vorgeschlagene Priorität): automatische Suche, RSSI/SNR-basierte Qualitätsrangfolge, fünf beste tatsächlich empfangbare unterschiedliche Stationen, Tageszeitprofile, separate temporäre Speicher, EiBi ON AIR mit Länder-/Sprachfiltern, Empfangshistorie, direkte Abstimmung. EiBi-Zuordnung als Kandidat, nicht als Empfangsnachweis. Beispielansicht: große Frequenz, Senderliste mit Signalbalken, SCAN/FILTER/LOGBUCH. Vorbild Tecsun ETM+. Bestehenden Scanner und EiBi wiederverwenden; Tuner exklusiv, Abbruch und Wiederherstellung des VFO.
- [ ] DX-Logbuch (hoch): Frequenz, UTC, Land, Rufzeichen/Sender, Betriebsart, RSSI/SNR und Notizen; CSV-Export per Weboberfläche. Unbekannte Werte ausdrücklich kennzeichnen.
- [ ] Grayline-Weltkarte (hoch): Tag-/Nachtgrenze, Sonnenauf-/untergang am konfigurierten Standort; offline mit gültiger Uhrzeit und Koordinaten berechnen. Keine Empfangsgarantie.
- [ ] Live-DX-Radar: Reverse Beacon Network bzw. geeignete DX-Spots, Frequenz/Rufzeichen/Zeit, Auswahl zum Abstimmen; Netzwerkdaten als Fremdbeobachtungen kennzeichnen, Cache und Quellenbedingungen prüfen.
- [ ] RDS-Analyzer: PI, PS, PTY, RT und CT vorhandener Basis ergänzen um AF, TP/TA, ECC, RT+ und Empfangsqualität, soweit verfügbar. Nur koordinierter FIFO-Leser; siehe NETWORK_DATA_SOURCES.md und RadioDNS-Planung.
- [ ] SSTV-Bildergalerie: vorhandene Bildspeicherung prüfen und wiederverwenden; Bilder am Gerät ansehen, blättern und per Web herunterladen, begrenzte Vorschauen und Speicherbudget.
- [ ] CAT-Fernsteuerung: Kenwood-TS-2000-kompatiblen RX-Befehlssatz für FLRig/FLDigi prüfen, bestehende USB/TCP-Fernsteuerung nutzen; keine TX-Funktion vortäuschen.

## Kleinere Erweiterungen

- [ ] Antennenvergleich: manueller Antennenwechsel, vergleichbare RSSI/SNR-Messfenster; keine zweite Empfangskette voraussetzen.
- [ ] BFO-Kalibrierung pro Band: vorhandene Kalibrierungsplanung abgleichen, reproduzierbare Referenzmessung.
- [ ] Empfangsprofile: Filter, AGC, Dämpfung und weitere sinnvolle Parameter pro Profil speichern.
- [ ] Prioritäts-Scanner: Lieblingsfrequenzen regelmäßig prüfen; Empfangsunterbrechungen bei einem Tuner berücksichtigen.
- [ ] Squelch-gesteuerte Audioaufnahme: nur bei Signal, begrenzte Aufnahmedauer/Dateigröße; Audio-Capture-Eigentümerschaft und Flash-Schreiblast prüfen.
- [ ] Nacht-/Low-Noise-Modus: Display und optionale Funkverbindungen abschalten, Eigenstörungen messen; keine Verbesserung versprechen.
- [ ] Schlaf-Timer: einstellbare Zeit, sichere Rückkehr aus Schlafmodus.
- [ ] RDS-Zeitsynchronisation: vollständige validierte CT-Daten inklusive Datum und UTC prüfen; nicht ungeprüft als FT8-Zeitreferenz einsetzen.

## Weitere Decoder (später)

- [ ] JT65
- [ ] JT9
- [ ] FST4 / FST4W (insbesondere LF/MF, tatsächliche Tuner- und Zeitgrenzen prüfen)
- [ ] JTTY (genaue Betriebsart/Referenz erst klären)
- [ ] MFSK16 / MFSK32
- [ ] SSTV Scottie S1 / S2
- [ ] RSID zur Erkennung entsprechend gekennzeichneter Digitalmodi; mit vorhandenem Decoder-Scanner/Detecting-Assistenten abgleichen.

## Referenzen zur weiteren Prüfung

- Tecsun ETM+: https://www.tecsun-radios.com/
- Reverse Beacon Network: https://www.reversebeacon.net/
- ATS MiniDev: https://github.com/13HN2709/ats-mini-dev
- WSJT-X: https://wsjt.sourceforge.io/
- FLDigi/FLRig: https://www.w1hkj.org/
- Bestehende Projektplanung: [GALAXY_OS_NEXT_FEATURES.md](GALAXY_OS_NEXT_FEATURES.md), [DECODER_ROADMAP.md](DECODER_ROADMAP.md), [NETWORK_DATA_SOURCES.md](NETWORK_DATA_SOURCES.md).
- Geprüfte Quellcodebasis: MenuModelDefinitions.h, RadioCore.h, RadioSnapshot.h, TunerDriver.h, ProgrammeMonitors.h, BandOpeningService.h, EiBiOnAir.h, FileManager.h, VfoRecord.h.

## Grenzen und Übergabe

- [x] Ideen gesammelt und dokumentiert; neue Datei war im geprüften docs-Verzeichnis nicht vorhanden (kein alter Blob-SHA).
- [ ] Vor Umsetzung: vorhandene Funktionen erneut abgleichen, Machbarkeit, Lizenzen, Hardwaregrenzen und Ressourcen prüfen; Nutzerfreigabe einholen.
- [ ] Zuerst laufende V4-Stabilitäts- und Decodertests abschließen.
- DBFM-App-Slot 3,5 MiB und bestehende Recovery-Reserve schützen; keine Partitionsänderung. Begrenzte RAM/PSRAM/Flash-Budgets, keine unnötigen Hintergrundworker. Geschützte Decoder-DSP-, Sampling-, Audio-Capture- und Slot-Lifecycle-Pfade unangetastet lassen.
- Nur Dokumentation im Dev-Branch. Main, Firmware, Release und Workflows unverändert. Kein manueller Build, keine Actions-Auslösung, kein Flash oder Hardwaretest. Commit mit skip-ci-Hinweis; tatsächliches CI-Verhalten nicht behauptet.
