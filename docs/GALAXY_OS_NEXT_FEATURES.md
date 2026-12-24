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


## 24.12.2026 – LIVE WATERFALL TEST implementiert

- [x] Zweites Video https://www.facebook.com/share/v/19FgNaFASt/ zeigt CW um 7.002 MHz, BW 1,0 kHz, Step 100 Hz, sichtbare Audioachse mit 1–4 kHz-Markierungen und schnell reagierende Strukturen. Andre will zuerst Testlayout, normale Frequenzabstimmung sichtbar und bedienbar, kein Vollbild ohne Frequenz. Eigenes Layout ID 11 hinter Phys1cs, alle 11 alten IDs und Default bleiben. Kein Fremdcode.
- [x] Echte Audio-FFT der bereits bestehenden unabhängigen Visualisierungsschnittstelle, 4 kHz (ehrlich 0–2 kHz), 512 Sample Hann FFT, 128 Spektralspalten (max benachbarter Messbins, keine künstlichen Daten), 120-Sample Hop = Ziel 33,3 Zeilen/s, tatsächliche Messrate auf Display. Keine 220ms Einfrierpause bei Retune in Live-Modus; keine künstlichen Zeilen, Verarbeitung höchstens eines echten Fensters je Loop. Altes NeonBars-Verhalten/Smoothing und 333-ADC-Hop bleibt gleich. ADC-Kopieren unter kurzem Lock, Hann/FFT außerhalb. Dynamische Noise-Floor-Quartilschätzung und direkte Peak-Reaktion, Blau/Cyan/Gelb/Weiß-Palette, echtes 64-Zeilen-History-Array (ca. 8 KiB) exklusiv bei Bedarf in PSRAM, bei Exit/Fault freigegeben. Keine neue Task; 240MHz nur bei laufender Live-Visualisierung, alte 160MHz und Nutzerprofil unverändert. TFT-Zeilen bulk RGB565, begrenzte 30ms Frame-Intervalle (50ms bei Direct-Fallback).
- [x] Normaler VFO, große Frequenz und bestehender Zifferncursor, Modus/BW/Step/Vol/RSSI, Audioachse und Wasserfall. Keine RF-Abstimmung durch Darstellung. Vorhandenes FT8-Wasserfall-Design/Decoder-Kerne und Audio-Capture selbst bleiben unberührt.
- [x] Host-Test echte 550/1100Hz-Töne mit identischem Fenster/FFT/Kontrastpfad, Peaks an richtiger Position, Ringwrap, Stille bleibt dunkel, Palette-Endpunkte. Gerätetest muss Geschwindigkeit, Sichtbarkeit, Abstimmung, Layout-/Decoderwechsel/Stabilität bestätigen. Main bleibt #163.
- Basis `02294279788e6c56df83f83046e41866f24f4830`, alte geänderte Blobs: `firmware/galaxy-os/src/audio/FmAudioFftService.h` b3dee54b8d685d689851bb9d722b2e3ff5ef2c3b; `firmware/galaxy-os/src/audio/FmAudioFftService.cpp` 8434d65a76ca209dc470f75e2d8fdc20fd37a609; `firmware/galaxy-os/src/system/PerformanceManager.h` 42f00a952fbf73ce2154d7d193a8bf6590e8021a; `firmware/galaxy-os/src/system/PerformanceManager.cpp` fe7a158b571ab33632991c0dc98aac9bfa5476f0; `firmware/galaxy-os/galaxy-os.ino` 674a7dcb04220b8d709faac468b4a8fff64166d5; `firmware/galaxy-os/src/display/DisplayDriver.cpp` ec5715dbca4fc52c65c438746f97a3587b45bd2d; `firmware/galaxy-os/src/display/ats/AtsLayoutRenderer.h` 66291fb89a5404fcf533a0266fb0d238801bf01b; `firmware/galaxy-os/src/display/ats/AtsLayoutCatalog.h` 127b555001024f0b3d55382d235eb19f14f78353; `firmware/galaxy-os/src/menus/MenuModelCatalog.h` bb04b05e7e3d2db9630f8282466e6de9aadfaa32; `firmware/galaxy-os/tests/menu_model_host_tests.cpp` b5408f8787f3c2d0e0c52faeade9592e30d017fb; `docs/GALAXY_OS_NEXT_FEATURES.md` 507a94d8e382d977348668aaf0edfd44d12acadf.

Historischer Abgleich 24.12.: Andre erinnerte sich an den bereits besprochenen flüssigen Wasserfall vom Oktober. NewWater ist der damalige Arbeitstitel; unveränderte alte Layouts und getrennte Audio-Visualisierung bleiben die vereinbarte Grenze. Keine vertrauliche Referenzdokumentation kopiert. Der Prototyp heißt zunächst LIVE WATERFALL TEST.


## 24.12.2026 – #164 Gerätetest: Farbe, schmale Spuren, Tuning-Stabilität

- [x] User bestätigt real 32 R/S, flüssige Darstellung. Foto FM 95,40 zeigt grün/überhell. Nutzer möchte Neonblau, schmalere Signalspur mit sichtbarer Ruhefläche links/rechts. Ein Reset bei langem schnellen Drehen, anschließend stabil; Ursache ohne Reset-Log nicht bestätigt. Bestehende 240MHz bleiben zunächst für Vergleich aktiv.
- [x] Genaue Codeursache der Empfangsverzögerung: gewöhnliche Encoder-Tuning-Warteschlange wartet bis 2.000ms nach der letzten Drehung. **Nur LIVE WATERFALL TEST** erhält pro 80ms höchstens einen zusammengefassten echten Tune (erster unmittelbar), keine Logflut pro Raster. Direkt nach Tune 25ms keine Visual-FFT-Verarbeitung; ADC-History bleibt aktiv, keine Beendigung/Wiedereröffnung des Workers für jede Frequenz. Display max. ~25 fps, während Drehung ~16,7, Direct-Fallback 12,5; erzeugte neue FFT-Zeilen bleiben unabhängig. Akkumessung im Live-Test nur ca. einmal/s, kein ADC-Lese-Burst pro Frame. CPU-Takt unverändert 240MHz nur bei aktivem Live-Test.
- [x] Ursache der grünen Pixel: LovyanGFX uint16_t pushImage interpretiert bei default swap=false als swap565_t, RGB565 0x001F kann grün erscheinen. Expliziter Typ lgfx::rgb565_t, ohne globalen Swap-Flag-Eingriff. Neue reine Dunkelblau/Blau/Cyan/Weiß-Palette, Median-Noise-Floor, weniger Aggressivität. 256 echte FFT-Bins (vorher je zwei zusammengefasst) schmalere Spur. Sichtbarer Bereich bleibt 0–2 kHz; keine Veränderung des geteilten 4-kHz-ADC-Pfads. Live-Scratch real/imag sowie Kontrast/History nur bei Bedarf in PSRAM, ca. 21 KiB, entlastet den Loop-Stack. Keine DSP/Decoder-/AudioCaptureService-/Tuner-/Partition-/Main-Änderung. 
- [ ] Neuer Build, echter Geräte-Stresstest häufiger schneller Encoderwechsel, tatsächliche Rate und Farbe im Foto, Reset-Grund/Log falls wieder auftritt. Basis `69566aac09d21ad334f431c06474ee85603cc874`, alte geänderte Blob-SHAs: `firmware/galaxy-os/galaxy-os.ino` c22a22b95a19e07cecf1b91d872c9a339587ee74; `firmware/galaxy-os/src/audio/LiveWaterfallModel.h` 2afdf1cabf577096ae0648b8232096ef32d38c4e; `firmware/galaxy-os/src/audio/FmAudioFftService.cpp` 4be4e464f7e1b4b132f2babe7837aba0dbef4dff; `firmware/galaxy-os/src/audio/FmAudioFftService.h` 0f99b974c571167740f648e3f2e9f5a993a48956; `firmware/galaxy-os/src/display/ats/AtsLayoutState.h` 3ff7275c7f5c5be9b021acb79327574529abe1b5; `firmware/galaxy-os/src/display/ats/AtsSharedDrawing.h` 908522c6d0b0570a92a25882d8d6c48b72c05a8a; `firmware/galaxy-os/src/display/ats/Layout-LiveWaterfallTest.h` 6739384da7830a0bb21462f6c1cf3f5f1860ba1d; `firmware/galaxy-os/src/display/DisplayDriver.cpp` 78074f5d0e43c53a045e96f138d1efd81c990585; `firmware/galaxy-os/tests/menu_model_host_tests.cpp` f3f1603d7e76b352591c0853971dbd8a5ac66f73; `docs/GALAXY_OS_NEXT_FEATURES.md` 98045bc6465c09ef3a9296d8c53d9459a7be6fb6.


## 24.12.2026 – #165 Gerätetest: schwache Signale und 160-MHz-Vergleich

- [x] #165 vom Nutzer getestet: Neonblau, sofortige Encoder-Abstimmung, Foto zeigt 31 echte Zeilen/s. Schwächere Audioanteile noch zu wenig sichtbar. Kein neuer Reset berichtet; längerer Stresstest bleibt offen.
- [x] Nur der Live-Wasserfall erhält einen empfindlicheren Kontrast: 40. statt 50. Perzentil, Rauschabstand 1 statt 5 dB, Dynamikbereich 34 statt 43 dB, tiefblauer Ruhehintergrund und früher sichtbare Cyan-Anteile. Keine künstlichen Daten, keine Verbreiterung, keine Änderungen an ADC, FFT-Größe, Abtastfrequenz, Decoder, Tuning oder Display-Intervall. Host-Test ergänzt schwache und starke Messbins über dem Hintergrund, Stille und echte Tonwechsel bleiben geprüft.
- [x] Auf Nutzerwunsch Live-Test-Kernclock 160 statt 240 MHz; bestehende Profile und andere Layouts bleiben unverändert. Tatsächlicher Durchsatz wird weiterhin gemessen, keine garantierte FPS-Zahl. Main bleibt #163.
- [ ] Automatisch ausgelöste CI und Gerätetest: Vergleich R/S, Empfangsreaktion, Kontrast, Stabilität bei 160 MHz. Basis `d969ca78c38eadd84b36e14b66636907657e8070`; alte Blob-SHAs: `firmware/galaxy-os/src/audio/LiveWaterfallModel.h` d259b28456fca1103fe6b4f85581e38eb7fcb01f; `firmware/galaxy-os/src/display/ats/Layout-LiveWaterfallTest.h` 9d237b83556f6f3706ba85c35219731b650efbcb; `firmware/galaxy-os/tests/menu_model_host_tests.cpp` b4a63eab7408c5241a752cde452e8af30511902c; `firmware/galaxy-os/src/system/PerformanceManager.cpp` d45e3e019bbfa856f209e75e6804c4d329a5113e; `docs/GALAXY_OS_NEXT_FEATURES.md` 46eefd00e206c3fa2e3081ccb2c9f582050065cf.


## 24.12.2026 – Live-Wasserfall-Farbskala und zweiter Layoutversuch

- [x] Nutzer wünscht deutlich erkennbare gelbe und kräftigste weiße Spuren. Neue Blau/Cyan/Pastellcyan/Gelb/Weiß-Palette für reale Messwerte, dunkle Ruhefläche bleibt. Keine Änderung der #166 Kontrastmessung, FFT, 160-MHz-Testtakt, Frequenzsteuerung oder Decoder.
- [x] Große Frequenz im Live-Test linksbündig über dynamischen Textbreitenanker, bestehendes Ziffern-Editing/Einheiten beibehalten. Bei FM gültiger RDS-PS mittig im freien Feld rechts neben der Frequenz, Textoberkante auf Höhe der Ziffern; bei schmalem Feld automatisch kleinere Schrift, begrenzter Clipbereich. Einheit darunter. Kein Eingriff in andere Layouts oder RDS-Logik.
- [ ] Gerätetest mit kurzen/langen PS-Namen, FM 64/95/108 MHz, AM/SSB und Ziffernauswahl; echte R/S/Spurkontrast mit #166 vergleichen. Automatische CI noch offen. Basis `104ea28312367713cfd5324e8c8e43692f4a838b`; alte Blob-SHAs: `firmware/galaxy-os/src/audio/LiveWaterfallModel.h` 7656e8e8bdda23af94118eaab97717bc4bcc7e24; `firmware/galaxy-os/src/display/ats/Layout-LiveWaterfallTest.h` 1dd2c5622d9fb84ec74b3513aee697551bde4f80; `firmware/galaxy-os/tests/menu_model_host_tests.cpp` 7b1f14d835e95d525f44a603dc9570c9b4c99fe7; `docs/GALAXY_OS_NEXT_FEATURES.md` 5eaf96410ea92a460e6359869b030ef3d3541a18.


## 24.12.2026 – Wasserfall-Schnellmenü: drei Taktstufen

- [x] #166 am Gerät: 23–24 R/S bei 160 MHz; #165 31–32 R/S bei 240 MHz. #167 erfolgreich kompiliert, neue Palette/Anordnung am Gerät noch zu prüfen. Beide Builds haben erforderliche Live-FFT- und FT8-Hostprüfungen bestanden; alte nichtblockierende FT4-Diagnose unverändert.
- [x] User-Idee: eigener Quick-Menüpunkt WASSERFALL ausschließlich während das Live-Testlayout aktiv ist. Nach Wunsch jetzt 80/160/240 MHz (Eco/Normal/Turbo) auswählbar, Standard 160 MHz, eigener NVS-Schlüssel live_wf_clk mit validiertem Fallback. BACK führt zur Quick-Menü-Auswahl; Klick bestätigt ohne Neustart des Audio-Workers. Keine zusätzlichen Worker, kein Eingriff in gemeinsamen Audio-ADC oder Decoder, System-CPU-Profil unverändert. Andere Layouts behalten exakt sieben Punkte. Beim Verlassen des Live-Wasserfalls gilt wieder bisherige Performance-Policy.
- [ ] Gerätetest: Quick-Menü sichtbar ausschließlich im Live-Wasserfall; alle drei Takte, R/S und Abstimmung vergleichen; 80-MHz-Stabilität (noch nicht bestätigt), Wechsel/Neustart und Systemprofil prüfen. Weitere Anzeigeoptionen erst nach Nutzerfeedback. Main bleibt #163. Basis `8b85f08fc5e0837c37ab460503889480b29bbf1a`; geänderte alte Blob-SHAs: `firmware/galaxy-os/src/menus/MenuModelCatalog.h` aed14a811e482b02033779f2df96bf7b4f797743; `firmware/galaxy-os/src/system/PerformanceManager.h` 9ff44a1cd09144015d23f160ab41e3f13095223b; `firmware/galaxy-os/src/system/PerformanceManager.cpp` afdf946c9c12500b93b2d69ddd58f2ab4b7a49b7; `firmware/galaxy-os/src/settings/SettingsStore.h` ff164ab0fefe6908154206240d798e56cf87c16d; `firmware/galaxy-os/src/settings/SettingsStore.cpp` abfe7dcdc778586c8339fc895897c56733859417; `firmware/galaxy-os/src/display/ats/AtsLayoutState.h` a7ff627ff9237dd4478e34e878f3cb240c1fe166; `firmware/galaxy-os/galaxy-os.ino` 8ee602d7e63fa54d664c878ea496eb7660b74c18; `firmware/galaxy-os/src/display/DisplayDriver.cpp` 356fc1b8e50e0d76a30f3caced83504841f171b5; `firmware/galaxy-os/tests/menu_model_host_tests.cpp` e3162ec71140378c68afdd2ea899307123ffd2b2; `docs/GALAXY_OS_NEXT_FEATURES.md` 78b6ad2ced74526996cb671762c8fd26d642170e.


## 24.12.2026 – Robo Rocky Waterfall

- [x] #167 FM-Gerätefoto und Nutzerfeedback: links 107,90 MHz, RDS 1LIVE rechts, 23 R/S, optisch ausdrücklich bestätigt. #166 FM und MW zeigten 23–24 R/S bei 160 MHz. Weitere Bänder werden vom Nutzer getestet.
- [x] Andre benennt das neue Layout **Robo Rocky Waterfall** offiziell, ohne Test-Zusatz. Ausschließlich sichtbares Menülabel und dazugehörige Host-Assertion ändern; Layout-ID 11 sowie gespeicherte Layout-Auswahl, Takt, FFT, Decoder und Main bleiben unverändert. Basis `493788ef03229c406f18a1f5ad5a369d6f89e613`; alte Blobs `firmware/galaxy-os/src/menus/MenuModelCatalog.h` da4a679dc71514f53f69903375113cbb6752016a; `firmware/galaxy-os/tests/menu_model_host_tests.cpp` bac0f4141ea243e74cf51b4da9b3d2bc60074c76; `docs/GALAXY_OS_NEXT_FEATURES.md` 22ec1b680c35a9d8b9f1bf9872e55dc92379353e.
- [ ] CI und Gerätetest auf anderen Bändern, Quick-Menü-Takte aus #168 und endgültige Stabilität prüfen.


## 24.12.2026 – Vorstellung Galaxy OS 1.0

- [x] #169 erfolgreich: Run 51497714318, BIN 2.514.352 Byte; Dev `9214df372b320872cc0ac3c3646aea669662426e` und Main `7cfe9bced0ea2fc4b95d347e81f4669242a83db8` mit identischem Firmware-/Git-Tree `e7ed282b4e92e1a1149786adfc7e43bd3bb9ab83`. Main #163 ist in `backup/main-before-robo-rocky-169-2026-12-24` gesichert. Nutzer hat Main-Übernahme ausdrücklich freigegeben.
- [x] Root-README auf Wunsch vollständig durch verständliche Projektvorstellung zur geplanten 1.0 ersetzt. Implementierte Menüs, Empfang, 12 Layouts, Robo Rocky Waterfall, Decoder, Web/Remote, Programme, Code-Module und tatsächlicher Buildstatus beschrieben. Kein Release-Tag erstellt, kein Firmware-Code, Partitionen oder Buildprofil geändert.
- [x] Danksagung überprüft: Phys1csGamez r0.13 als tatsächliche Grafik-/Designquelle, lsongdev/tinyradio als Layout-Inspiration (keine Behauptung direkten Quellcodeports aus TinyRadio), ATS-/Amberwave-Quellen und vorhandene Lizenzhinweise separat verlinkt. Keine privaten Referenzdokumente oder Nutzerfotos veröffentlicht.
- [ ] Spätere Idee vom Nutzer: separates Layout mit dem eigenen animierten Robo-Rocky-Roboterbild; begrenzte Frames, Takt und Speicherbedarf, Empfang/Encoder weiterhin priorisieren. Noch nicht umsetzen, bis ein konkreter Auftrag vorliegt.
- Dokumentationsänderung: alte Blob-SHAs README.md `3f9ac0528814484968001e4a17dab150814445f6`, diese Datei `baa4795dd323dbdcdcb4d5e21e44418d54647f28`. Identischer Dokumentationsstand in Dev/Main; keine automatische Firmware-CI durch docs-only Änderungen erwartet.


- [x] Nach Nutzerfeedback zur README (24.12.2026, 04:32 MEZ) Entstehungsgeschichte ergänzt: eigenständiges leeres Projekt, zuerst modularer Systemkern und Stabilitätstests am ATS Mini, danach schrittweise eigene Erweiterungen und gezielte Ports/Integration von Community-Komponenten. Keine pauschale Behauptung, alle Treiber, Decoder und Designs seien neu geschrieben. Nur Dokumentation; vorherige README-Blob-SHA `6176e36957144b85b82156d22675de4c13e60480`, Doku-Blob `41cbc49f922b48257088e5ec5a5e76550f29f5fc`.

- [x] Nutzerkorrektur 24.12.2026, 04:34 MEZ: Eigenentwicklung direkt unter dem README-Titel hervorgehoben; eigenes ATS MiniDev-Repo nicht mehr als externer Danksagungs-Empfänger genannt. Max Arnold (R9UCL), Marat Fayzullin, ursprüngliches ATS-Mini-Projekt und geprüfte Lizenzverweise ausdrücklich erhalten. Alte README-Blob-SHA `e2b1241007151d85dbb3d3bc930cd38c9f2f5885`, Doku-Blob `f6cc6e3c92550f02b8b8f758fe44a4493c0f0c39`. Nur Dokumentation.


## 24.12.2026 – Erster offizieller Galaxy OS 1.0 Release

- Nutzerauftrag 04:38 MEZ: offiziellen Release unter Main mit Asset `Galaxy-OS_v1.0.bin` veröffentlichen. Keine Neukompilierung: #169 Run 51497714318 war erfolgreich, Quell-Commit `9214df372b320872cc0ac3c3646aea669662426e`. Main `0f56160a99a03bad2f2725bd134f880bdcfb10b3` und #169 haben exakt denselben Firmware-Unterbaum `42222af30cc8475610181f8ec2fc4142c9eed0f8`. Originalasset `Galaxy-OS_.169.bin`, 2.514.352 Byte, SHA-256 `52f2c5d04001d98b9a1db5e12649f796bc76c62f928071e942aca46e8a5f75dc`.
- [x] Einmaliger automatischer Release-Publikationsworkflow auf Dev: ausschließlich vorhandenes Artefakt herunterladen, Größe und SHA-256 prüfen, Main/CI/Firmware-Baum bestätigen, neues Tag v1.0 auf exakt freigegebenem Main erstellen und als regulären Latest-Release mit umbenannter BIN veröffentlichen. Kein Build, kein manueller Actions-Start, kein Flash, keine Änderung des Firmwarecodes, keine externen Secrets, kein Überschreiben bereits vorhandener Releases/Tags. Direkter Release-Schreibendpunkt der GitHub-Anbindung fehlt; Browser/CLI ohne angemeldete GitHub-Sitzung. GitHub-eigener Release-Job nutzt nur Standard-Workflow-Token.
- [x] Release-Job 51502513682, Job 159164307039 vollständig erfolgreich. Reguläres **Latest** v1.0 veröffentlicht, Tag verweist genau auf Main `0f56160a99a03bad2f2725bd134f880bdcfb10b3`, Asset `Galaxy-OS_v1.0.bin` (2.514.352 Byte, SHA-256 `52f2c5d04001d98b9a1db5e12649f796bc76c62f928071e942aca46e8a5f75dc`) identisch zu #169, REST-geprüft. [Offizieller Release](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/v1.0). README-Status/Downloadlink aktualisiert, einmaligen Workflow aus dem aktiven Dev-Baum entfernt. Dev/Main anschließend identischer Dokumentations- und Firmwarestand; Release-Tag unverändert. Kein neuer Firmware-Build. Basis `185fc1d1215bb89408922d539a5a785436ba644c`, vorheriger Doku-Blob `48926a64bfe447ae834302a78a63896143dcdb16`.


- [x] Nutzerhinweis 24.12.2026 04:43 MEZ: Galaxy OS v1.0 ausdrücklich für GNBD DBFM DualBoot Firmware Manager optimiertes App-Image, insbesondere wegen der Dateigröße 2.514.352 Byte (ca. 2,40 MiB), zulässiger DBFM-App-Slot 3.670.016 Byte (3,5 MiB). Anleitung und Sicherheitswarnung in Root-README ergänzt; DBFM v4.2.2 DES, N16R8/OPI, Firmware → Upload/OTA, ausgewählten Slot prüfen, alten funktionierenden Slot behalten; keine unbekannten Flash-Adressen, Full-Flash-/Merged-Images oder Boot-/Partitionsänderungen. Andere Flashmöglichkeiten ausdrücklich ohne Gewähr. Originalquelle geprüft: https://github.com/GNBD/ats-mini-dualboot/tree/v4.2.2-dualboot. GNBD als Danksagung ergänzt. Nur Dokumentation; Release-Tag v1.0 und veröffentlichte BIN nicht geändert. Alte README-Blob-SHA `0f16a0b065bf1b5a64b44dfe8da8a2b3864ce284`, Doku-Blob `5504ff883509c89644a7857c16a7ec9e3f31e7ed`.


## 24.12.2026 – JS8 RX, eigene MIT-Grundlage wiederhergestellt

- [x] Nutzerauftrag und historische selbst entwickelte Bausteine aus der MIT-Phase vom 29.11.2026 identifiziert. Offizielle Originalaufnahme A_1_4.wav mit echtem 75-Bit-Rohpayload und CRC analysiert. Isolierter host-only RX-Pfad, kein GPL-Import, keine UI/Decoder/Capture- oder Main-Änderung. Siehe [JS8 RX Entwicklung](JS8_RX_IMPLEMENTATION.md).
- [ ] CI, vollständige exakte LDPC-Konstruktion und Nachrichtenparser; danach kontrollierte Geräteintegration.

- [x] JS8: offizielle MIT-Neulizenzierung der JSC-Nachrichtenschicht gefunden; erste RX-only Directed-Interpretation als Hosttest ergänzt. [JS8-Plan](JS8_RX_IMPLEMENTATION.md). Keine aktive Gerätefunktion, Main unverändert.

- [x] Packet Radio / AX.25 auf CB verworfen: SI4735 unterstützt kein Schmalband-FM auf 27 MHz; Nutzer hat die Idee zurückgenommen. JS8 RX bleibt im Fokus.

- [ ] Zukunftsideen (nicht beauftragt): JT65/JT9, WSPR und PSK31 als mögliche weitere RX-Decoder. Keine Entwicklung vor JS8-Abschluss.

- [x] JS8: unabhängig mathematisch rekonstruierte vollständige LDPC-Paritätsrelation (87 Prüfungen, 522 Kanten), 566 numerische Referenzcodewörter und mehrere echte WAVs geprüft; RX-FEC host-only. Weitere Nachrichtenarten und Hardware-Integration offen.

- [x] JS8 vollständiges MIT JSC-Wörterbuch (262144 Einträge) als separates 1.123.572-Byte-Datenpaket und Host-Textparser; keine Firmware-Einbettung. [Paket](../assets/js8/README.md)
- [ ] JS8 Quick-/Actions-Menü: offizielle, vom ATS empfangbare Frequenzen plus CB 24/25, direkt auf USB abstimmen. Einmaliger LittleFS-Download des Wörterbuchs mit Freiplatz/SHA256/atomarer Übernahme; anschließend offline. Keine Partitionsänderung. Nutzerwunsch 24.12.2026.

- [x] JS8 Quick-Presets als feste Liste; LittleFS-Dictionary-Backend mit permanentem /js8.jsc, SHA-256 und 3,5 MiB Recovery-Reserve + 128 KiB Schreibmarge. Nutzer hat Datei bereits hochgeladen, 4,5 MB frei.
- [ ] JS8-Gerätesession/Worker/Quick-Menü noch aktiv verbinden und testen. DBFM-Reserve soll auch bei anderen LittleFS-Schreibfunktionen stets unangetastet bleiben: EiBi, Logos, sonstige persistente Dateien prüfen und nötigenfalls budgetieren; kein Format, keine Partitionsänderung, kein FT8-DSP-Umbau.

- [x] JS8 NORMAL als eigener RX-Decoder mit PSRAM-Worker, Preset-Actions, UTC/Offline-Phasensuche, LittleFS-Wörterbuch vor Audioaufnahme. Erster Firmware-Geräte-Build noch zu verifizieren; Hardwaretest danach. Weitere JS8-Modi, Fragment-Zusammenbau und lokaler Original-WAV-Testmodus später.

- [x] SLOW (30 s) als zweiter JS8-RX-Modus implementiert, Auswahl im Actions-Menü MODE. NORMAL bleibt Standard. CI/Gerätetest ausstehend; [Details](JS8_RX_IMPLEMENTATION.md).
- [ ] Danach FAST, TURBO, ULTRA (experimentell), AUTO – jeweils zuerst Referenztests und begrenzte gemeinsame Ressourcen. AUTO nicht als verfügbar anzeigen, bevor verifiziert.
- [ ] Nutzer 24.12.2026 16:34 MEZ: Nach JS8 direkt drei vollständige Sprachen DE/EN/IT für das gesamte Menü, in drei Builds, ohne Main vor Freigabe.

- [x] #180 SLOW CI grün (KN4CRD: TEST), FAST als dritter Modus vorbereitet. Hardwaretests aller JS8-Modi gemeinsam am Ende.
- [ ] Präzisierung Nutzerwunsch 24.12.2026 16:43–16:45 MEZ: statt separater DE/EN/IT-Builds bevorzugt **eine** mehrsprachige Firmware, sofern DBFM-3,5-MiB-Grenze eingehalten: Sprachwahl bei erstem Start, danach jederzeit Einstellungen → Sprache, persistente Auswahl. Zentrale Text-IDs und je Sprache eigene Übersetzungsdatei, neue Sprachen leicht ergänzbar; Umfang weiterer Sprachen mit Nutzer entscheiden. Keine Empfangs-/Decoderlogik verändern, Zeichenumfang/Schrift und UI-Textbreiten prüfen. Erst nach JS8 beginnen.

- [x] #181 FAST CI grün (umgerechnete SLOW-Referenz), TURBO als vierter Modus im nächsten Paket. Gemeinsame RX-Ressourcen, keine Partitionsänderung.

- [x] #182 TURBO CI grün (umgerechnete SLOW-Referenz), ULTRA als experimenteller fünfter Modus vorbereitet. AUTO als nächster Baustein.

- [x] #183 alle fünf Einzelmodi CI grün (ULTRA experimentell); AUTO als begrenzter sechster Modus mit gemeinsamer sequenzieller, FEC/CRC-bestätigter Signalprüfung implementiert. CI und gemeinsame Hardwaretests ausstehend; [Details](JS8_RX_IMPLEMENTATION.md).

## 24.12.2026 17:44 MEZ – Sprachentwicklung
- [x] Nutzer hat Einzelimages für DE/EN/IT/RU ausdrücklich gewählt (vorherige Laufzeit-Sprachwahl überholt). Gleiche universelle Funktionen, regionale Einstellungen unabhängig vom Sprach-Build, weltweites Wetter. Vollständige README-Sprachleiste gewünscht. Sprachentwicklung darf auf Development beginnen; JS8 #184 reale Gerätetests bleiben offen. [Plan und Arbeitspakete](LOCALIZATION_PLAN.md). Main bleibt unverändert.
