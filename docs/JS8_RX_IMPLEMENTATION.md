# Galaxy OS – eigenständiger JS8-Empfangsdecoder (RX only)

Stand 24.12.2026. Nur Entwicklung `dev/first-build-preparation`. Main und Release v1.0 unverändert.

## Lizenzgrenze und Wiederherstellung

Auf Nutzerauftrag alte eigene Entwicklung aus ATS-MiniDev-Historie geprüft. Am 24.11.2026 wurde explizit ein GPL-LDPC-Port eingebaut (ab6f9f92521cc31be658008bb37ff27b160ef787) und entfernt (b1a3303fc9e42c7af615885f54000efc53ab2e3f). Die unabhängigen JS8-Komponenten wurden am 29.11.2026 (ab 9a0f25f534f3ae8ab0f1c37e56a4db7942010031) wieder aufgebaut, u.a. f4066fb19cc2ce23acfcaf88cf508e7c05c5dbcf für Soft-Demodulation und generische LDPC. Verwendeter MIT-Quellstand `cc9e9a04a0babd9ef23484e9aa9084d7b2907dcd`, MIT-Lizenz-Blob c8ec716e772f2373d3910cd32f4332bcaaea8576. Das spätere Backup vor Background-Optimierung enthält dieselben unabhängig entwickelten Bausteine mit vorübergehendem Buildschalter. Keine GPL-Datei, kein daraus mechanisch erzeugter Datenblock und keine private Handoff-Datei importiert.

Quellen für gewöhnliche JS8-Empfangsparameter:
- [Offizieller JS8Call User Guide, Technical Implementation](https://js8call.com/JS8Call-improved/d6/d14/md_docs_2user__guide_2JS8Call__User__Guide.html)
- [IETF Internet-Draft draft-pesce-ndas-js8-00, Abschnitte 3 und 5.1](https://datatracker.ietf.org/doc/html/draft-pesce-ndas-js8-00) (Entwurf, kein verabschiedeter Standard; keine NDAS- oder Sendefunktionen).

NORMAL: 15 s Zeitfenster; 79 Symbole à 160 ms; 8 Töne mit 6,25 Hz Abstand, drei Pilotblöcke (Positionen 0–6, 36–42, 72–78). 58 Datensymbole ergeben 174 Kanalbits. Systematische Information: 75 Nutzbits (72 Nachrichtenbits, drei Flags), gefolgt von CRC-12 (0xC06, XOR 42, augm. über 88 gepackte Bits); LDPC(174,87) mit eigener exakter Paritätsmatrix. **Andere LDPC-Matrizen sind nicht interoperabel.** Die wiederhergestellte generische Min-Sum-Engine enthält keine solche Matrix; sie wird nicht als JS8-FEC ausgegeben. Kein GPL-Port, keine gesendeten Daten, keinerlei PTT/CAT-Sendepfad. Nur die nachweislich eigene MIT-Basis wird in die Galaxy-OS-Entwicklung übernommen, MIT-Hinweis erhalten.

## Erster Baustein (wiederhergestellt und gehärtet)

- [x] Isolierte 4-kHz Costas-Synchronisation / begrenzte Zeit-Frequenz-Kandidatensuche, Soft-Demodulation (positive LLR = Bit 0), CRC-Prüfung, generische LDPC-Sparse-Engine.
- [x] Bounds, Frequenz-/Finite-Prüfungen, Pilotenergie-Konzentrationsgrenze und Graph-Validierung (keine doppelten Kanten, keine NaN-LLRs) ergänzt.
- [x] Eigene RX-Pipeline aus den portierten Funktionen, ausschließlich Diagnose-Rohbits nach harter Symbolentscheidung, **keine Nutzertext-Ausgabe oder verifizierte Nachricht ohne FEC**. Die älteren, noch nicht vollständig interoperabel gesicherten Callsign- und Nachrichten-Parser bleiben vorerst draußen.
- [x] Sämtliche CPPs sind in diesem Paket bei regulärer Firmware-Kompilierung deaktiviert (`GALAXY_JS8_RX_HOST_TEST` nur Host-CI); keine Änderung an FT8/FT4, CW, RTTY, NAVTEX, WEFAX, AudioCaptureService, Tuner, UI, Partition, Main oder bestehendem Release.

### Provenienz der übernommenen unabhängigen Bausteine

- `ats-mini/src/js8/Js8NormalAcquire.cpp` beba3d9b34c90d01ca50db627e483bf411b84248
- `ats-mini/src/js8/Js8NormalAcquire.h` 6834526ab5ec49cf3ddf83c50fe297ef0bcfdd94
- `ats-mini/src/js8/Js8NormalCrc12.cpp` e2f17dea07750583ef28658c38f8758fe8b1901b
- `ats-mini/src/js8/Js8NormalCrc12.h` 2f4dc551017db1114b0e96e0599342e8e00ee70f
- `ats-mini/src/js8/Js8NormalDemod.cpp` 55db935bf8cbe1638f8ac4646ded3737423abc2f
- `ats-mini/src/js8/Js8NormalDemod.h` 465b6d62fd7c7cf48297ca3c6c9936fa7b001877
- `ats-mini/src/js8/Js8NormalSync.cpp` 49517f3d61a6167816ec60246ce61aeec572a3c5
- `ats-mini/src/js8/Js8NormalSync.h` 82c40738c21a3877c4ec8bbf2bf9c2c0c03dd4e7
- `ats-mini/src/js8/Js8SparseLdpc.cpp` 6bc021d0277475d336ba1f4ad10c240c12b7c613
- `ats-mini/src/js8/Js8SparseLdpc.h` b67d873b9749ce020d69ede6d194edfdee31d935

### Unabhängige Interoperabilitätsprüfung mit echter Originalaufnahme

Die offiziellen Test-WAVs befinden sich unter [media/tests im JS8Call-Repository](https://github.com/js8call/js8call/tree/a7ff1be0b389d287fdc56e2ea0d06962aa68127d/media/tests). `A_1_4.wav` ist 12 kHz PCM16 mono, 15 s; Git-Blob `69363b1f7fc899d07de67b6ccd8b98697f1504a6`. Die upstream README bezeichnet die drei Namenskomponenten als Modus, Dekodiertiefe, erwartete Anzahl (4). Diese Aufnahme ist **nur externes Testmaterial**; kein GPL-Quellcode wird ausgeführt oder eingebunden, keine Audiodatei im MIT-Repository oder im Firmware-Image verteilt. CI lädt sie zum Test aus fest gepinntem Upstream-Commit und prüft den Blob-Hash. Eine FIR-Tiefpass-Dezimierung analysiert die echte Aufnahme bei 4 kHz; keine künstlich erzeugte Nachricht.

Eigene numerische Analyse der Originalaufnahme: Stärkster synchronisierter Kandidat im Fenster um 0,64 s, ca. 521,5 Hz erster Ton, 21/21 Costas-Piloten, CRC 910 dezimal, genau dieser 75-Bit-Rohpayload:
`011100010100101001101111110110010001011100010111111010111101110100010001011`
Transportflags 3. Das Ergebnis ist **noch keine vollständige Nutzernachricht**, und die 87 Paritätsbits werden noch nicht unabhängig verifiziert bzw. korrigiert. Zwei weitere Kandidaten wurden in der Spektralanalyse erkannt, aber bei der harten Entscheidung CRC-abgewiesen. Der neue Hosttest prüft reproduzierbar denselben starken Originalrahmen mit begrenzter Zeit-Frequenz-Suche, exakt 75 Rohbits / CRC, Bitfehler-Rejection, Stille und unvollständiges Fenster. Die mathematische generische LDPC-Testgrafik ist ausdrücklich ein kleiner Toy-Code, nicht die JS8-Parität.

- [x] Automatisch ausgelöste CI #170 (Run 51504442951) bestätigt den Original-WAV-Test; Firmware-Build ebenfalls erfolgreich (2514352 / 3670016 Byte). FT8 Pflichtprüfungen erfolgreich, bekannte FT4-Diagnose separat nicht blockierend. Kein manueller Build oder Flash. Für vollständige Funkdekodierung fehlen noch die rechtlich sauber bezogene genaue LDPC-Matrix und vollständige Nachrichtenebene (insb. JSC-Wörterbuch, Callsign-/Directed-/Huffman-Mapping).
- [ ] Als nächstes breite DSP-Akquisition statt bekannter Frequenzfenster, genaue Paritätskonstruktion aus einer unabhängig nutzbaren Quelle oder rein mathematisch aus legalen Black-Box-Referenzvektoren verifizieren; keine GPL-Tabelle importieren oder beliebige LDPC-Matrix als kompatibel ausgeben.
- [ ] Danach separate JS8-Worker-/PSRAM-Integration, echter WAV-Testmodus aus Nutzerdatei bzw. lizenzgeklärten externen Aufnahmen, monotone Zeit-/Frequenzbehandlung, Anzeige nur nach FEC/CRC. Reiner Empfang, NORMAL zuerst, kein FT8-Codeumbau. Spätere Submodi erst nach Validierung.

Basis Galaxy OS Dev `257405d246d93387c7f5a9a668ea6f287c054993`, Main `415750dc5d4ff0d31a4214b726518b41b9230691`. Geänderte vorhandene Blobs:
- `.github/workflows/galaxy-os-first-compile.yml`: 1fcc535e85f1ba27ffa8cabffb56fe44bfef87eb
- `docs/GALAXY_OS_NEXT_FEATURES.md`: 4306681a5cf83e80f0a2deda167cd13c955a2557
- `docs/DECODER_MIGRATION_PLAN.md`: 7926efbd7c683b5fffd4336367a02aee26dd3d11

## Zweiter Baustein: MIT-Nachrichtenschicht (RX, Diagnose)

- [x] Offizielles [js8call/jsc](https://github.com/js8call/jsc/tree/657a6eceb7af9aca816d1350aac12a473fbf0343) geprüft: Commit 657a6eceb7af9aca816d1350aac12a473fbf0343, ursprüngliche MIT-Neulizenzierung durch die Rechteinhaber (2018 Jordan Sherer / 2026 JS8Call Official). Lizenz vollständig als `JSC-MIT.LICENSE.txt` übernommen, LICENSE-Blob bb8eef256ab660455fe196995c9c90bde8939d7c, Varicode-Blob 9b58648396bb2df83b1f12e8d6e16724dfd48fbd.
- [x] Directed-Frames, Callsign-Mixed-Radix, Gruppenkennungen und numerische Zusatzwerte als feste, kleine C++-RX-Strukturen portiert; null Heap, keine Qt-Abhängigkeit, keine Befehlsausführung, kein TX. Nicht importiert: CRC++ (BSD), große JSC-Wörterbücher (262144 Einträge), Huffman/Compound/Data-Framing. Keine unbestätigten Zeichen ausgeben.
- [x] Fest gepinnte Originalaufnahme A_1_4.wav: erwarteter Directed-Diagnoseinhalt aus dem echten CRC-gültigen Nutzpayload: KG9B -> KN4CRD, HEARTBEAT SNR -14, Flags 3. Hosttest prüft dieses Resultat und weist ungültige Länge, Bits und Data-Flags ab. Noch kein vollständig FEC-validierter Funkrahmen.
- [x] Automatisch ausgelöste CI #171 (Run 51505466947) bestätigt KG9B -> KN4CRD, HEARTBEAT SNR -14, alle Pflichtprüfungen und 2514352 Byte Firmware-Build; bekannte FT4-Diagnose separat nicht blockierend. Firmware weiterhin ohne aktiven JS8-Decoder. Keine Auswirkung auf FT8 oder Main.
- [ ] Vollständige, unabhängig nutzbare LDPC-Paritätsmatrix, weitere Frames und mehrere unabhängige echte Aufnahmen; anschließend begrenzte DSP-Suche, Speicher-/Worker-Messung am ESP32, erst dann Menü/Live-RX. Wörterbuch falls erforderlich platzsparend und getrennt vom DBFM-Image halten.

Basis 5e68f431791390fa0eef740b0735a98e060e99f7; geprüfte bestehende Blobs: 3294f7a563f48eeb8be58f6aa80fdf6d2576bdf8 (Hosttest), 6710862d8c719769c110650f3d05c39ea7f49989 (Testscript), 3d94da7831f90da1a05747fe93dd93bfbbb98bf4 (Dokumentation).

## Dritter Baustein: unabhängige breite Kandidatensuche

- [x] Eigenständige 2048-Punkt-FFT (Hann-Fenster 640 Samples, 160-Sample-Hop, 4 kHz), quantisierte Zeitspektren, 3,125-Hz-Suchraster, Costas-Korrelation über alle drei Pilotblöcke, feste Top-8-Kandidaten mit Zeit-/Frequenz-Deduplikation. Suchbereich derzeit 200 bis knapp 1900 Hz (4-kHz-Hardwaregrenze), kein vorgegebener Sender. Aufwand fest begrenzt auf 15-s-Slot; Workspace <280 kB vom Aufrufer, noch keine Firmware-Allokation. Für ESP32 später PSRAM/inkrementelle Zeilenberechnung und Worker-Laufzeit messen.
- [x] Unabhängige numerische Analyse der echten Aufnahmen: `A_1_4.wav` stärkster Kandidat 521,875 Hz, Start 2560 Samples, 21/21 Piloten; `A_2_1.wav` stärkster Kandidat 556,25 Hz, Start 2560, 19/21 Piloten. Letzterer ist noch **kein CRC-bestätigter Rahmen**. Blob A_2_1.wav d986a4e5a9cc654dffbfadae73ec35cc9cea1d83, upstream Commit a7ff1be0b389d287fdc56e2ea0d06962aa68127d, kein WAV-Import ins Repo.
- [x] Hosttest verwendet die automatisch gefundene erste Frequenz/Startzeit zur Feinsuche in A_1_4 statt bekannter Hints; Zweitfixture dient zunächst zur unabhängigen Akquisitionsprüfung. Stille und unvollständiges Fenster werden abgewiesen. Keine Deklaration als FEC-validierte Nachricht.
- [x] #172 Run 51506521719 grün; A_1_4 automatisch 521,875 Hz, A_2_1 556,250 Hz gefunden; vollständiger A_1_4-Rohpayload/CRC und Directed-Diagnose bestätigt. Firmware 2514352 Byte, FT8-Pflichtprüfungen erfolgreich. Bekannte FT4-Diagnose separat nicht blockierend. Danach FEC-Paritätsmatrix lizenzklar besorgen bzw. mathematisch aus geeigneten unabhängig nutzbaren Referenzvektoren bestimmen; spätere Funk- und Gerätemessung. Keine GPL-Daten aus Quellcode extrahieren.

Basis 4cc9a81ba693fb3a79beef404825a83bd283a189; geprüfte bestehende Blobs: e51b9ce142ea721046d1ac0b05b9e12207305ef6 (Hosttest), 614aa43c2e4451471a67a21e0149a0b51d48bd5e (Script).

## Vierter Baustein: unabhängige mathematische Rekonstruktion des LDPC-Prüfgraphen

**Keine GPL-Quelltext-/Konstantentabellen-Übernahme.** Die hier benötigte Relation ist ein mathematisches Interoperabilitätsmerkmal des Funkformats. Zwei getrennte Black-Box-Experimente mit normalen numerischen Ein-/Ausgaben vorhandener Referenzprogramme wurden lokal in einer getrennten Arbeitsumgebung ausgeführt; keine fremden Programmteile gelinkt oder im Repository/DBFM-Image verteilt. Kein Sound erzeugt, kein Funkgerät verbunden, keinerlei TX. Die eigenständige Implementierung und das Herleitungsverfahren bleiben MIT; dies ist keine juristische Garantie bezüglich fremder Rechte.

1. Offizielles archiviertes [WSJT-X 1.9.1](https://sourceforge.net/projects/wsjt/files/wsjtx-1.9.1/) (K1JT, K9AN), vorgefertigtes Debian-Paket SHA256 `fcd670b444707349df070a601e91314f19d3b8a89290f85b47b40ec89867e2d4`. Ausschließlich vorgesehenes Konsolenutility ft8code für 309 unterschiedliche Testnachrichten genutzt, normal ausgegebene 79 Tonnummern in 174 Kanalbits übersetzt; keine Binär-/Quelltextextraktion. Rang der beobachteten Codewörter 73 (drei stets null beobachtete Spalten 159,160,173), Rekonstruktion der projizierten sparsamen Paritätsrelationen aus XOR-Signaturen: 87 Zeilen, Grad 3 in allen 171 beobachteten Spalten.
2. Separater [afu.tools JS8](https://afu.tools/digi/js8) (GPL-3-Protokollport, Referenz JS8Call von Jordan Sherer). Öffentliche numerische Schnittstellen `encodeTones(frame,flags,0)` und `encode174(messageBits)` in einer isolierten JS-VM ohne Netzwerk, nur 128 numerische Normal-Tonfolgen über alle 8 Flags und 129 beliebige 87-Bit-Datenvektoren, keine Audio-/Sendefunktion aufgerufen. Dateien SHA256: js8-modem.js `99c6442d6effcd4162b5e2ae47264e2483518652a57afa0ca4f36cb6e59e5c09`, js8-ldpc.js `9c80b9eec096ef183863718007a2d66c2a1a7121b6c5d0e371714ec7e3ac9a71`, js8-fft.js `c93adc703093905dc8782dbc374d49968ba28fa56488df82f9a2d8f8d7ca4767`. Kein JS-Code im Galaxy-OS-Repository. Flag-/Prüfbit-Syndrome vervollständigen die drei fehlenden Spalten. Zweite unabhängige Herleitung **nur** aus 129 Vollrang-Codewörtern ergibt exakt dieselben 87 lexikografisch sortierten Prüfzeilen (Rang 87, Grad 3 für alle 174 Spalten, 522 Kanten; 4 Zeilen Gewicht 5, 79 Gewicht 6, 4 Gewicht 7). Keine statische Tabelle aus Referenzquellcode gelesen/kopiert. Numerische Herleitung mit Meet-in-the-middle über XOR-Signaturen, Prüfung sämtlicher Codewortbeobachtungen.
3. Die 566 numerischen Codewörter (keine Nachrichten-/Rufzeichentexte, kein fremder Programmcode) liegen als Prüfdatensätze in `firmware/galaxy-os/tests/fixtures/js8_ldpc_observed_codewords.txt`. `python firmware/galaxy-os/tests/infer_js8_ldpc_from_observations.py firmware/galaxy-os/tests/fixtures/js8_ldpc_observed_codewords.txt inferred.json` (NumPy, nur optionales Offline-Rechenverfahren) reproduziert den gesamten Prüfgraphen aus den ersten 129 Beobachtungen und verifiziert 437 Holdouts. Der ESP32-unabhängige C++-Hosttest prüft alle 566 Codewörter und jeden einzelnen Bitfehler (immer drei fehlerhafte Checks). Keine der Referenzanwendungen ist Bestandteil der CI oder Firmware.
4. **Echte unabhängige Funkaufnahmen:** A_1_4.WAV (CRC 910, 011), A_2_6.WAV (CRC 1302, 000) sowie mehrere weitere empfangene Kandidaten aus A_2_3/A_2_6/A_2_9 haben in der unabhängigen numerischen Prüfung jeweils null unbefriedigte Paritätschecks. Zwei CRC-kandidaten wurden trotz CRC verworfen, weil sie 42 bzw. 15 Paritätschecks verletzen. A_2_6.wav Blob `8c694e51789bb15df05bef7248fc4bae803f1317`, upstream Commit a7ff1be0b389d287fdc56e2ea0d06962aa68127d. Kein WAV in der Firmware.

- [x] Neue host-only RX-FEC verbindet die eigenständige generische Min-Sum-Engine mit mathematisch hergeleitetem Prüfgraphen; 30 Iterationen maximal, begrenzte LLR, caller-owned Workspace. Ausgabe nur nach **Parität UND CRC**; harte Entscheidung ohne Iterationen zulässig nur wenn beide Bedingungen stimmen. Keine Ausgabe aus dem alten Diagnosepfad als verifizierter Funkrahmen.
- [x] Hosttests erweitert: 566 beobachtete Codewörter, jeder absichtlich verfälschte Bitcheck, echter starker A_1_4-Rahmen und zwei bewusst verfälschte Kanalbits (Korrektur, unveränderter echter Payload), zusätzlich A_2_6 mit gesuchtem CRC 1302. Stille-/NaN-Checks. MIT JSC Directed-Parser auch auf FEC-verifiziertem Payload geprüft.
- [ ] Automatisch ausgelöste CI muss vollständige FEC- und Korrekturprüfung bestätigen. Weitere MIT-Nachrichtentypen einschließlich Huffman/JSC-Kompression, danach PSRAM/Worker-Integration und Gerätetest. Main, andere Decoder, Firmware-Laufzeit weiter unverändert.

Basis b97260f8e6bd6fd44bba6d806b80f474fb9101c6. Geprüfte Blobs: 366ba471ad3940b9d8b0f9b2d4dea4074cde8d81, b5b845696f348fb3e84849d39f0bfdb67f39f27d, 546985ab763944e4f940886f486a63865eaa21ea.
