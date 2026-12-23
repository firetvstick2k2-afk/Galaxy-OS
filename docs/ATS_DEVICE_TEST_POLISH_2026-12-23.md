# Galaxy OS – Gerätetest #143: Feinschliff (23.12.2026)

Basis: `a314ba3b9d176581f3037ae44306ed1c085f9b01` / `dev/first-build-preparation`.
Referenz ausschließlich lesend: ATS MiniDev `f018c5181657a5199d897a88bc505a9ba48509d3`.
Andre bestätigte am Gerät: alle übrigen getesteten Funktionen funktionieren 1A. Die folgenden Punkte sind überwiegend Komfort-/Optikverbesserungen, keine generelle Stabilitätsstörung.

## Implementiert (Quellcode, noch nicht als Gerätetest bestätigt)

- [x] 1 – Altes grünes/gelbes Step/BW/AGC/Vol-Infofenster aus allen Layouts entfernt (Renderer-Hook ohne Ausgabe). Frequenzeditor/Bedienung unverändert.
- [x] 2 – LADE EiBi: zentrierter neonblauer Status über dem Radio mit Vorbereitung, Download-Fortschritt (nur wenn bekannt) und echtem Ergebnis. Vor HTTP-Start 150 ms Vorlauf zur sichtbaren Meldung; keine zusätzliche Task.
- [x] 3 – VHF-Spektrum: ATS-Referenz `SpectrumScanner.cpp`: Keypad, Rahmen/Farben, grüne Frequenz, Raster, Peak-Marker, Achsen und Cursor übernommen; bestehende sichere Eingabe, Abbruch, Auswahl und Restore bleiben.
- [x] 4 – Allband-Spektrum: ATS-Referenz `AllBandSpectrum.cpp`: Keypad/Modus/STEP, Graphposition und Farbe; bestehende validierte Grenzen (max. 1000 kHz, max. 201 Punkte), AM/USB/LSB und PSRAM-Speicher beibehalten.
- [x] 3/4 – Messung: bisher 560 ms pauschale Wartezeit für regulären 500-ms-RSQ-Poll. Jetzt scan-exklusiver RadioCore/Driver-Aufruf, alte STC quittieren, standardmäßige SI4735-Abstimmung mit temporären 60 ms Tuning-Delay, danach alle >=10 ms ein einzelner geprüfter TUNE_STATUS-Vorgang (max. 350 ms nach Abstimmung). Tatsächliche Frequenz und STC/CTS/ERR prüfen; RSSI/SNR stammen aus der TUNE_STATUS-Antwort bei abgeschlossenem Tuning, keine synthetischen/stale Punkte. Bei Timeout Messlücke. Kein zusätzlicher Worker, keine Änderung an regulärem Decoder-/DSP-/Aufnahme-Pfad. Reguläres RadioCore-Update nur während aktiven Spectrum-Sampling aussetzen, danach normal weiter. Rückkehr und Audio-Restore wie vorher.
- [x] 5 – Band-Dialog: unnötiges BAND-Label weg, Bandname nach oben, Bereich Font4 mit Fit-Fallback, keine Änderung der Bandgrenzen.
- [x] 6 – HF-Bandmonitor: keine zusätzliche BACK-Seite; Rotation nur über Datenseiten; Klick aktualisiert, Long-Press verlässt. Übrige Menü-Rückwege unverändert.
- [x] 7 – EiBi ON AIR: fehlender V2-Sendeplan wird bei vorhandener WLAN-Verbindung und erlaubten Datendiensten einmal bei Öffnen geladen, kein automatisches Wiederholen nach Fehler; vorhandene gültige CSV bleibt nutzbar. Overlay über Browser; nach Erfolg normales Einlesen über bestehende OnAir-Logik. Ohne WLAN vorhandener Hinweis; kein Wechsel des WLAN-Modus für Auto-Download.
- [x] 8 – Mond: Mittelpunkt (63,73), Radius 34, freie Fläche zwischen Kopf/Folgemonddaten. Schatten auf Mondkreis begrenzt, verhindert Übermalen weiterer Texte.
- [x] 9 – Wetter: Icons höher bzw. nach Form positioniert, Regen/Fog/Blitz passen über Karten; Blitzspitze verkürzt; Vorschau-Karten mit angepasstem Symbol-/Temperaturabstand.

## Erhalt / Grenzen
- [x] Keine Änderungen an ATS MiniDev, main, Workflow, Dualboot, Partitionen, Flashgröße 8 MB, Boot-/Recovery-Dateien, Decoder-DSP/Audio-Capture/Slot-Lifecycle.
- [x] Keine Erhöhung des Image-Limits von 3,5 MiB. Bestehende Speicher-/Restore-Architektur beibehalten. Die native SI4735-Library-Tunefunktion bleibt unverändert; explizite Status-Abfrage vermeidet deren unbeschränkte getStatus-ERR-Wiederholschleife. Neue Hardware-Pfade müssen real geprüft werden.
- [x] Quellcode/Blob-SHAs mit unverändertem Entwicklungs-HEAD abgeglichen.
- [ ] Automatisch ausgelösten CI-Run nach Commit prüfen; keine manuell gestarteten Builds/Flash-/Hardwaretests.
- [ ] Gerätetest: alle 11 Layouts, Frequenzziffer drehen/klicken; BAND lange Bereiche; HF-Bandmonitor Seitenwechsel / halten; Mondphasen und Wetter inkl. Regen/Gewitter; EiBi manueller und automatischer Download (online/offline/Fehler/bestehende CSV); VHF- und Allband-Sweep Zeit messen, Messwerte, Abbruch/Peak-Vorschau/Accept/Restore und normale Abstimmung prüfen. Tatsächliche Sweep-Dauer, Hardware-Fallback und Watchdog-Verhalten erst damit verifiziert.
- [ ] Decoder bleiben nach ausdrücklicher Absprache separat.

Geänderte Dateien (vorherige Blob-SHAs):
- `firmware/galaxy-os/galaxy-os.ino` – `59edcb4c9394393933cafe747a03b8bc9819804e`
- `firmware/galaxy-os/src/display/DisplayDriver.cpp` – `c88b38af8ee4b9634ba8d80f5eb509e035c44cba`
- `firmware/galaxy-os/src/display/DisplayDriver.h` – `068dd88ea7d04f6a10fb6bd9363868f545b58b44`
- `firmware/galaxy-os/src/display/ats/AtsLayoutRenderer.h` – `cfe1cab8a06c1a01c523cd312c075a11fe40ff43`
- `firmware/galaxy-os/src/programmes/NativeSpectrumService.h` – `5305d47918195bcd789c45279b997f142199f759`
- `firmware/galaxy-os/src/programmes/NativeSpectrumUi.h` – `124f36cad9b1c260e63675f56c6e8d595c022f2f`
- `firmware/galaxy-os/src/radio/BandOpeningUi.h` – `feca94bd37c2dd738a10e0fffe792a35c134cce0`
- `firmware/galaxy-os/src/radio/RadioCore.cpp` – `bc8f5c9ccbd97979573ca034f7e8b189cf02ed76`
- `firmware/galaxy-os/src/radio/RadioCore.h` – `869ea1e45fe2102bf806e435cc22144b26e5db7c`
- `firmware/galaxy-os/src/tuner/TunerDriver.cpp` – `5fdf5987283d739ac864363bd5ce57cb85954f3a`
- `firmware/galaxy-os/src/tuner/TunerDriver.h` – `495976df7ac70a52bc509a61f7ba9d47b0d96d32`

## CI-Nachtrag #144 (rot, 22:46 MEZ)
- Menü-/WLAN-Katalogprüfung erfolgreich; Firmware-Kompilierung fehlgeschlagen: Bei beiden neu positionierten Wetter-Icons fehlte das Argument `code` (`drawWeatherIcon` benötigt Canvas, x, y, Wettercode, Skalierung). Die beiden Aufrufe übergeben jetzt wieder den tatsächlichen Wettercode, Position und Skalierung bleiben unverändert. Sonst keine Compilerfehler im verfügbaren Log. Folge-Push zur automatischen CI-Prüfung; kein manueller Build oder Flash.
