# FT8 / FT8-FFT Layout-Parität mit ATS Mini Dev

**Stand:** 22.12.2026  
**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Arbeitsbranch:** `dev/first-build-preparation`  
**Referenz (nur lesend):** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`

## Ziel

Die beiden auf den Nutzerfotos gezeigten Decoder-Oberflächen sollen sich am tatsächlichen ATS-Mini-Dev-Renderer orientieren. Decoderkern, Audio-Capture, DSP, FFT-Berechnung und Worker-Lifecycle bleiben außerhalb dieses UI-Portierungsblocks.

## In diesem Paket erledigt

- [x] ATS-Referenz `ats-mini/src/ftx/FtxUi.cpp` geprüft. Der Original-FT8/FT4-Bildschirm verwendet eine kompakte Kopfzeile mit Frequenz, kHz, SPK ON, OK-Zähler, segmentiertem Fortschrittsbalken und vier rahmenlosen Nachrichtenzeilen.
- [x] Galaxy-OS-Originalrenderer in `firmware/ats-mini-os/src/display/DisplayDriver.cpp` auf diese ATS-Anordnung umgestellt.
- [x] Die bisherige Galaxy-Kopfzeile mit FT8-/Engine-Bezeichnung und die abweichenden farbigen Nachrichtenkästen aus dem Originalrenderer entfernt.
- [x] Renderer-Routing korrigiert: `FtxEngine::Original` nutzt den Original-FT8/FT4-Bildschirm; `FtxEngine::Experimental` nutzt direkt den eigenständigen AmberWave-Renderer.
- [x] AmberWave startet mit Ansicht 0 = SPLIT, statt zunächst die Galaxy-Originalansicht zu zeigen.
- [x] Ansichtsfolge an die ATS-Referenz angepasst: SPLIT, WATERFALL, LOG, MAP.
- [x] Auswahlfenster und NEXT-VIEW-Wechsel von fünf auf vier Ansichten angepasst.
- [x] AmberWave-Textbreitenmessung an die tatsächlich verwendete Font0-Schrift angepasst; vorher wurde Font2 zur Breitenmessung verwendet.
- [x] Änderungen ausschließlich auf `dev/first-build-preparation`; ATS-Referenz blieb unverändert.
- [x] Keine Actions manuell gestartet.

## Betroffene Dateien und Commits

- `firmware/ats-mini-os/src/display/DisplayDriver.cpp`
  - [x] ATS-nahe Original-FT8/FT4-Kopfzeile, Fortschrittsanzeige und rahmenlose Nachrichtenzeilen.
  - [x] Engine-abhängige Auswahl zwischen Original- und AmberWave-Renderer.
  - [x] Aktionsanzeige verwendet die vier ATS-Ansichten.
- `firmware/ats-mini-os/ats-mini-os.ino`
  - [x] Vier statt fünf AmberWave-Ansichten in Encoder-Navigation und NEXT VIEW.
- `firmware/ats-mini-os/src/digital/ftx/AmberwaveFtxLayout.cpp`
  - [x] Font0-Breitenmessung passend zur Font0-Nachrichtendarstellung.

Commits:
- [x] `955dc857a2eec34d163ddf329d0d266e9e92de6e` – erste Renderer-Anpassung.
- [x] `4b63fa1090fa1ff3b22015cafde71127cf68f605` – vier AmberWave-Ansichten in der Navigation.
- [x] `df96e38df3ddffbf93dd04550950e7dff3d6d592` – Aktionsoverlay auf der separaten Aktionsseite belassen.
- [x] `15bdb1498bb654ab1a90e8296ab684d24a6a1035` – ATS-konforme AmberWave-Textbreitenmessung.

## Noch offen – echte Parität verifizieren

- [ ] Automatische Compile-Runs prüfen; keine Actions manuell starten. Die Commit-getriggerten Runs wurden nur beobachtet:
  - [ ] Run #169 – https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/50943553373 – Commit `955dc857a2eec34d163ddf329d0d266e9e92de6e`.
  - [ ] Run #170 – https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/50943559218 – Commit `4b63fa1090fa1ff3b22015cafde71127cf68f605`.
  - [ ] Run #171 – https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/50943578366 – Commit `df96e38df3ddffbf93dd04550950e7dff3d6d592`.
  - [ ] Run #172 – https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/50943596012 – Commit `15bdb1498bb654ab1a90e8296ab684d24a6a1035`.
  - [ ] Letzter Abruf: alle vier Runs noch `in_progress`; Compile-Schritt noch nicht erreicht.
- [ ] Hardwarefoto des GALAXY-OS-Originaldecoders mit ATS-Referenz vergleichen.
- [ ] Hardwarefoto der AmberWave-SPLIT-Ansicht vergleichen.
- [ ] WATERFALL, LOG und MAP einzeln auf dem Panel kontrollieren.
- [ ] Nachrichtenzeilen bei echten Dekodierungen vergleichen; Flaggen-/DX-Distanzdarstellung der ATS-Originalansicht ist in diesem ersten Portierungsschritt noch nicht vollständig nachgezogen.
- [ ] Aktionsmenü und Frequenz-Untermenüs separat gegen ATS vergleichen; deren Funktionsumfang bleibt erhalten und wird nicht blind reduziert.
- [ ] Prüfen, ob die reale Darstellung und die drei-/vierseitige Bedienfolge ohne Regressionen funktionieren.

## Validierungsgrenzen

- [x] Quellcodeänderungen committed.
- [ ] Kein Build-Erfolg behauptet: Die automatischen Runs müssen noch geprüft werden.
- [ ] Keine Hardwaredarstellung bestätigt: Ein eigener Nutzer-Build und Paneltest stehen aus.
- [x] Keine Änderungen an Decoderkern, DSP, Audio-Capture, FFT-/Waterfall-Datenberechnung, MemoryManager, Task-Stacks, Boot, Partitionen oder `main`.

**Arbeitsregel:** Die ATS-Referenz bleibt lesend. Vor jeder weiteren Änderung erneut vollständigen aktuellen Quelltext und Blob-SHA aus GitHub abrufen.


## Ergänzende ATS-Referenzprüfung – Länderflaggen und DX (22.12.2026)

- [x] ATS-Originaldecoder `ats-mini/src/ftx/FtxUi.cpp` geprüft: `countryForCall()`, `extractMetadata()`, `drawFlag()` und `distanceFromQthKm()` sind vorhanden.
- [x] ATS-Originaldecoder zeigt Länderflaggen in den empfangenen Nachrichtenzeilen und berechnet DX-Distanzen anhand eines empfangenen Locators.
- [x] Wenn kein Locator vorhanden ist, kann der Originaldecoder die Distanz anhand eines ungefähren Länderzentrums schätzen; diese Distanz wird als geschätzt gekennzeichnet.
- [x] Original-`drawFlag()` enthält eigene Flaggenzeichnungen und delegiert fehlende Flaggen an `amberwaveDrawFlag()`.
- [x] AmberWave nutzt `AmberwaveFtxFlags.h` / `amberwaveCountryForCall()` und eine eigene Locator-/Länder-Distanzauflösung.
- [x] Damit ist bestätigt: Beide Decoder zeigen Flaggen und DX-Informationen; die Darstellung/Implementierung ist nicht komplett identisch, aber die ATS-Originalansicht besitzt diese Metadaten ebenfalls.
- [ ] Original-FT8/FT4-Nachrichtenzeilen in Galaxy OS um Ländererkennung, Flaggen, Locator und DX-Distanz nach ATS-Referenz ergänzen.
- [ ] Echte Locator-Distanz und geschätzte Länderzentrum-Distanz visuell unterscheidbar darstellen.
- [ ] Länderpräfix-Abdeckung und Flaggen-Fallback gegen ATS-Referenz vergleichen.

**Korrektur zur vorherigen Notiz:** Flaggen-/DX-Details sind kein AmberWave-exklusives Feature. Die ATS-Originalansicht enthält sie ebenfalls; die Galaxy-OS-Portierung ist dort noch unvollständig.


## FT8 ORIGINAL: ATS-Metadaten und Flaggenzeilen wiederhergestellt – 22.12.2026

- [x] Aktiven Original-Renderer in `firmware/galaxy-os/src/display/DisplayDriver.cpp` mit ATS-Referenz `reference/ats-mini-dev/ftx/FtxUi.cpp` verglichen.
- [x] Ursache eingegrenzt: Der aktive Galaxy-OS-Originalrenderer zeigte bisher nur den Nachrichtentext plus eine kleine Font0-SNR/Audiofrequenz-Zusatzanzeige. ATS-Original enthält dagegen Callsign-/Länderauflösung, Locator-Auswertung, DX-Distanz und Flaggen je Nachrichtenzeile.
- [x] ATS-kompatible Maidenhead-4-/6-Zeichen-Prüfung, Locator-Mittelpunkt und Großkreis-Distanz übernommen; QTH bleibt wie in der Referenz `JO31TV`.
- [x] Länderauflösung über die bereits vorhandene `amberwaveCountryForCall()` wiederverwendet; keine zweite Callsign-Präfixdatenbank angelegt.
- [x] Länderzentrum-Schätzung aus der ATS-Referenz übernommen, wenn kein Locator in der Nachricht vorhanden ist. Geschätzte Entfernungen erhalten wie im Original ein vorangestelltes `~`.
- [x] Flaggenzeichnung über den vorhandenen `amberwaveDrawFlag()`-Renderer wiederverwendet. Damit wird bei nicht auflösbaren Callsigns dessen bereits bewährte Piratenflagge gezeigt. Amberwave-Decoderlogik und Waterfall bleiben unverändert.
- [x] SNR-Wert wird als `%+.1f` direkt an die dekodierte Nachricht angehängt und in derselben `FreeSansBold9pt7b`-Schrift gezeichnet.
- [x] KM-/Distanzwert wird ebenfalls in `FreeSansBold9pt7b` gezeichnet; die drei sichtbaren Textbestandteile haben damit dieselbe Schriftgröße.
- [x] Originale kompakte Kopfzeile, 37-Segment-Fortschrittsbalken und vier Zeilenpositionen beibehalten.
- [ ] Nutzer-Build und Live-Panelprüfung; insbesondere Flaggen-Fallback, Textlängen, Locator-Distanz und SNR-/KM-Lesbarkeit.

**Code-Datei:** `firmware/galaxy-os/src/display/DisplayDriver.cpp`  
**Vorheriger Blob:** `1216624670038d0c66136dd3f712d8a82ad41ba4`  
**Neuer Blob:** `5f437d5d102bc439b6e0e520a5836d53502944c8`  
**Code-Commits:** `633ff67418b20faed9ee69fd4035bf757e2e11c2`, danach String-Terminator-Korrektur `220e258c6b4d5edcb851a9ca3863e5d09260a021`.

**Verifikationsgrenze:** Nach dem Commit wurde der aktuelle Quelltext erneut abgerufen und statisch auf die Renderer-Aufrufe, String-Terminatoren, Fontzuweisungen und unveränderte Amberwave-Aufrufstelle geprüft. Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest durch den Assistenten gestartet.


## Amberwave-Log: LAND-Spaltenkopf ausgerichtet – 22.12.2026

- [x] Ursache gefunden: drawHeader() hinterließ BR_DATUM; drawLog() zeichnete danach LAND ohne eigenes Textdatum. Dadurch wurde der Text rechts/unten am linken Startpunkt verankert und abgeschnitten (sichtbar blieb u. a. das D).
- [x] Vor dem Zeichnen von LAND explizit TL_DATUM setzen. Die übrigen Spalten behalten ihre eigenen Anker (TC_DATUM für DECODED, TR_DATUM für Hz/KM).
- [x] Nur die Header-Ausrichtung geändert. Keine Änderungen an Flaggen-/Piratenflaggenlogik, Länderauflösung, Nachrichtendaten, FFT oder Waterfall.
- [ ] Nutzer-Build und Live-Panelprüfung bleiben offen.

Code-Datei: firmware/galaxy-os/src/digital/ftx/AmberwaveFtxLayout.cpp
Vorheriger Blob: 95106051e96ed3101590ae817427fdf601f26ea9
Neuer Blob: 31f1f1f4836388fe7f30b23948eed74d7c4219ef
Code-Commit: bd6c4fa064d6f29640c3645b717177bce472737e

Verifikationsgrenze: Kein Build, keine Action, kein Flash und kein Hardwaretest durch den Assistenten gestartet.


## 24.12.2026 – Original-FT8 Zeilen optisch ausrichten

- [x] Nutzerfoto #158: Nachrichtentext höher als Flagge/Entfernung. Tatsächlich ML_DATUM bei Nachricht, TR_DATUM bei km mit identischem y+7; 14-Pixel-Flagge beginnt y+5. Nachricht ML / Entfernung MR beide y+12 = gemeinsame Mitte. Schriftgröße, Zeilenabstand, Farben, Flaggen und Daten unverändert. `DisplayDriver.cpp` Basisblob 065bd286e39a51a9f4a2e9fe7dce2ea143dbe5b3.
- [ ] Sichttest am Gerät.
