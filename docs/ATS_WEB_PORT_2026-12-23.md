# Galaxy OS – ATS MiniDev Web-Port (23.12.2026)

Basis `f6723c9cbaacfd10cb18156519bfccfa5e95f270` (#145), ausschließlich dev/first-build-preparation.
Referenz lesend: ATS MiniDev development `f018c5181657a5199d897a88bc505a9ba48509d3` (MIT, Lizenzverweis im Port).
Auftrag: Web-UI optisch/funktional möglichst 1:1, inkl. Farben und GALAXY OS; Speichermanagement/Watchdog priorisieren; Paketweise umsetzen. Keine Änderungen an Main, ATS, Boot/Dualboot, Partitionen, 8-MB-Flash, 3,5-MiB-Slotlimit, Decoder-DSP/Audio-Capture/Slot-Lifecycle.

## Paket 1 – Web-Grundlage / Radio
- [x] AP-SSID `GALAXY-OS-WEB`, mDNS `galaxy-os.local`, Web-Branding GALAXY OS.
- [x] ATS PageCommon/PageStatus-CSS, HTML, Browser-JS und frequenzbezogene SVG-Optik übernommen; dynamische kleine Werte sequenziell escaped; LED-Ziffern im Browser erzeugt. Web root ist echte Radio-Übersicht, /config enthält WLAN-Konfiguration. Frequenzführer, Schnell-Memory-Liste, RDS/PTY, Signalwerte, Uhr, MAC/IP, Version und Akku-Rohwert wie Referenz.
- [x] /radio/tune + tatsächlicher Request-/Completed-ID-Status, step, volume; Modulation und Frequenzgrenzen über Galaxy RadioCore/ManualTuning; bei Moduswechsel gesichert und kooperativ, Restore bei Fehler. Keine neuen Tuner-Register/DSP-Eingriffe.
- [x] Web-VHF- und ALL-Band-Sweeps mit separaten, bei Bedarf in PSRAM angelegten 256/201-Punkte-Buffern. Bestehende #145 TUNE_STATUS-API; kein zweiter Worker, kein geblockter 100-Punkte-Sweep. Restore inkl. Audio; Long-Press-Abbruch, Fehler-/Timeout-Lücken ohne erfundene Werte. Ergebnis-Buffer nach drei Minuten ohne Zugriff oder WLAN-Aus freigeben. Hardware-/Zeitmessung ausstehend; reale FM-Region gilt.
- [x] Receiver-Lock für lokale Eingaben, TCP/USB/BLE und temporäre Frequenz-Persistenz, keine konkurrierende native Scan-/Decoder-Nutzung; RDS/normaler RSQ-Poll nur beim aktiven Websample ausgesetzt. Keine neue Task; vorhandenes WebServer-Loop-Handling.
- [x] Konfiguration aus ATS-Design: 3 WLAN-Netze, versteckte SSIDs, TCP-Freigabe, PLZ, optional Web-Login (NVS, Passwort nicht zurückgesendet; gleiches lokales Origin), vorhandene /wifi/status, /wifi/save, /weather/save bleiben. Login ist optional, HTTP bleibt lokal und nicht verschlüsselt.
- [x] Browser-Log-Ansicht (Refresh/Copy/Clear, ausschließlich Browserdaten). Vorhandenes CW-Trainer-Code-Gateway bleibt geschützt.
- [x] HTML/CSS/JS aus Flash in max. 1024-Byte-Häppchen, keine komplette 67-KiB-Seite im internen RAM. Unter 18 KiB freiem Heap / 5 KiB größtem Block 503. Kleine JSON-Zeilen gestreamt, getrennte PSRAM-Messdaten nach Bedarf.

## Nächste Pakete
- [ ] Paket 2: ATS Memory-Seite 1:1 inkl. Bearbeiten, Sortieren, Speichern, Export/Import soweit kompatibel; transaktionale Validierung aller 99 Galaxy-Slots ohne blindes Überschreiben des NVS-Layouts; FT8/FT4-Log-Übersicht und begrenzte Dateidownloads; vollständiger Web-Log optisch.
- [ ] Paket 2/3: /config vorhandene UTC-Zonen, manuelle/browserbasierte UTC-Uhr nur mit gesperrtem Decoder und WLAN-Regel, Themes, unterstützte Einstellungen; bewusst entfernte Zoom/Scroll/Schlaf nicht reaktivieren. Web-Ansicht existierender DSP-Patch-Profile mit Auswahl nur per sicherer öffentlicher Schnittstelle.
- [ ] Schutzpunkte: Update-Tab informiert über Dualboot-Manager; Firmware-Upload/OTA bewusst nicht portieren bis ausdrücklicher neuer Auftrag. Splash-Upload/Bootbild, beliebige DSP-Patch-Uploads und -Löschung berühren geschützte Boot-/DSP-Pfade; keine Aktivierung ohne getrennte Zustimmung und Sicherheitsabgleich. Keine inaktiven Funktionen als fertig darstellen.
- [ ] Automatische CI (#146 erwartet), tatsächliche BIN-Größe prüfen, Folgepakete erst nach grün. Gerätetests für Browser (Android), WLAN AP/Router/mDNS, optionale Login-/Konfigspeicherung, RDS/PTY, Lautstärke/Frequenz/Step/Modulation, Scans (Zeit, Messwerte, Restore, gleichzeitig lokale Eingabe, WLAN-Verlust, Heap), CW. Kein manueller Build/Flash/Hardwaretest.

Veränderte bestehende Blobs:
- `firmware/galaxy-os/galaxy-os.ino`: `4ab83f052ac98d8306dde424c96a48eb4b096a9d`
- `firmware/galaxy-os/src/network/WifiClient.cpp`: `247dd57e50d84d0c5304b59cc5addd70e1fb0ab4`
- `firmware/galaxy-os/src/network/WifiClient.h`: `ba68f8e976e149faceb984d55751b923b2aadd12`
Neue Dateien:
- `firmware/galaxy-os/src/network/WebReceiver.h`
- `firmware/galaxy-os/src/network/GalaxyWebPages.h`
- `firmware/galaxy-os/src/network/GalaxyWebRender.h`


## CI Paket 1 / Paket 2 – 23.12., 23:19 MEZ
- [x] #146 tatsächlich vollständig grün: Commit fa44ab7bf3b87357cbe823255e964c7f06826742, Run 51449885275, Job 158988393095, BIN 2.425.648 / 3.670.016 Byte. Gerätetest weiterhin offen.
- [x] Memory: originale ATS-Tabellen-CSS, Toolbar, kHz/MHz, Up/Down, Export/Import JSON und Save. Browser erzeugt 99 Zeilen aus gestreamtem /memory/data.json statt 99*Bandoptionen im ESP-Heap. Längere bestehende Galaxy-Namen bis 15 ASCII-Zeichen, Ganz-kHz-Speicher; FM 10-kHz-Raster. Export mit Bandname plus Index, Import mit Frequenz-/Modusauflösung (doppelte 15M-Bänder). 99-Slot-Limit; fehlerhaftes/inkompatibles Importfile verändert nichts am Receiver.
- [x] POST /memory sendet ein kompaktes tab-/newline-getrenntes Formularfeld (max. 6000 Bytes) statt 396 einzelner Felder. FNV-Revision verhindert Überschreiben parallel lokal geänderter Memories; vollständige Validierung vor NVS-Writes, PSRAM-Kandidat nur während Save. Neue Replace-API bewahrt die drei bestehenden 33-Slot-NVS-Blöcke und schreibt nur geänderte Blöcke; Live-Store erst bei Erfolg ändern. Bei fehlgeschlagenem Write betroffene Blöcke aus unverändertem Live-Store zurückschreiben; unverifizierbaren Rollback explizit melden. Keine Behauptung vollständiger Stromausfall-Atomizität.
- [x] Browser-Log-Tab mit FT8/FT4-Empfangslogs. Nur bereits vorhandener Galaxy-LittleFS-Pfad /FTX/FTX_YYYYMMDD_HHMMSS.log bzw. FTX_session.log. Paging 40 Dateien, read-only, strict filename whitelist, keine Pfadtraversierung / Löschung / Formatierung. Download speicherschonend in 768-B-Häppchen, mit Scheduler-Yield und Busy-Gate (kein aktiver Decoder/Scan); USB-Logging bleibt USB-only, keine neue persistente Logger-Task.
- [ ] #147 nach automatischem Push prüfen. Gerätetest Memory-Import/-Export, Move, Save, Revisionskonflikt, ungültige Daten, FTX-Logs (Liste, Download), normaler Receiver-Betrieb.
- [ ] Paket 3: vorhandene Theme-/UTC-Zonen, Uhr-Regeln, DSP-Auswahl, restliche sichere Konfiguration abgleichen. Geschützte Firmware-/Patch-Uploads / Bootbild nicht verändern.

Paket 2 Quell-Blobs:
- `firmware/galaxy-os/src/network/WifiClient.cpp` – `15ba8f5e03b5e877e950d78ec42848e26eda16a5`
- `firmware/galaxy-os/src/network/WifiClient.h` – `dfedffa27089949e2425ec35cf68cd62be2aa0a3`
- `firmware/galaxy-os/src/network/GalaxyWebPages.h` – `af7ecbdac84bf25905c5bc1a7b2f0b28ac394ed2`
- `firmware/galaxy-os/src/radio/MemoryService.cpp` – `d51d7b08ed330e0341060cfdf5ced47e71efaa5a`
- `firmware/galaxy-os/src/radio/MemoryService.h` – `d8b1559cde093d2963f75303c7fa0a708d56a5a3`
