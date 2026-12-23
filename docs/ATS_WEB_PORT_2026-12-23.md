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


## CI Paket 2 / Paket 3 – 23.12., 23:32 MEZ
- [x] #147 tatsächlich vollständig grün: Commit 158e4a81a9194a78a4cd772b535f1f7f4bea348b, Run 51451880601, BIN 2.444.544 / 3.670.016 Byte. Gerätetest weiterhin offen.
- [x] Web Config: originale Tabellenoptik, Zeitzone (alle 40 festen ATS-Zonen plus CET/CEST), Browser-Zeitzonenwahl und Theme (11 vorhandene), getrennt von WLAN-Save, keine Netzwerkunterbrechung für Anzeige-Einstellungen; UTC wird angezeigt, manuelles Setzen bleibt wegen bestehender Offline-Uhr-Regel am Radio bei WLAN aus. Kein UTC-Eingriff während Decoder/SNTP.
- [x] Aktuelles eingebettetes Splash-Bild read-only aus bereits vorhandenem Flash-Pointer, keine zweite Kopie des Images, kein Upload/Delete/Boot-Change.
- [x] ATS-artige Patches-Seite: drei vorhandene eingebettete Profile via vorhandene RadioCore-API, mit bestehendem Receiver-Lock, on-demand Worker-Retirement, Audio-Restore und tatsächlicher Request-/Completed-ID; keine Patch-Datenänderung, Upload oder Delete. Profilwahl nur bei freien Receiver-Ressourcen. Firmware-Update-Seite zeigt reale Version und externen Dualboot-Manager-Hinweis (OTA und Upload absichtlich nicht freigeschaltet).
- [x] Browser-Log-Download in <=64-KiB-Range-Antworten, Browser setzt Teile selbst zusammen; jeweils 768-B-Lesehappen. Keine langen unbeschränkten Dateitransfers im Receiver-Loop.
- [x] Web-Tune/Scan/Patch warten vor Start auf vorhandene FM-FFT- und Netzwerk-Worker-Retirement (max. 10 Sekunden), kein zusätzlicher Worker, keine Änderung der Decoder.
- [x] Gerätetest #145: Andre bestätigt deutlich schnellere native VHF-Spektrum-Messung, Peaks gut. Beim Peak-Wechsel war die Zwischenansicht unerwünscht. Gemeinsamer NativeSpectrumUi-Renderer zeigt den Graphen jetzt auch im Previewing-Zustand, ohne den Radio-Tuning-/Restore-Pfad zu ändern. Allband-Bestätigung noch offen.
- [x] Neuer Auftrag: FULL VHF 64–108 MHz als Standard. Bestehende EU/AU 87,5–108, US 87,9–107,9 und Japan 76–95 MHz weiterhin auswählbar. Gemeinsame FmRegionOptions-Tabelle, FULL ID 3, 100-kHz-Step, 50-µs-Deemphasis wie EU; neue NVS-Key fm_region_v2 (alte Schlüssel unverändert), alter EU-Standard/unset migriert einmalig auf FULL, US/Japan bleiben erhalten. Spätere bewusste Auswahl EU bleibt gespeichert. Bei AM/SSB Region für nächsten FM-Einstieg speichern ohne Moduswechsel.
- [x] Region im FM-Layout, RadioSnapshot, Band-Pop-up, Dreh-/Step-Funktion, Keypad (vor Bandwechsel prüfen), VFO-Validierung und VHF-Spektren durchgängig synchronisiert. UKW REGION Popup zeigt Profilname und tatsächliche Grenzen groß. Native VHF-Sweep und Browser VHF-Sweep mit max. 441 Punkten (64–108 bei 100 kHz) in PSRAM, native FULL voreingestellt; ALL-Band weiterhin max. 201. Web-Range-Validator und Standardwerte aus aktueller Region, kein stilles Ausschneiden bei 87,5 MHz oder FULL-Band; Browser Poll-Timeout auf 210 s für Worst-case erhöht. Physische Seek-/Scan-Pfade nutzen das korrigierte Snapshot-Profil.
- [ ] Automatische CI und Imagegröße überprüfen (max. 3,5 MiB). Gerätetest: Config-Themes, Zeitzone, Patch-Profilwechsel/Rollback, Splash-Preview, große FTX-Datei, FULL-VHF Default/Regionwechsel AM↔FM und Neustart, Keypad 64/108 und ungültige Werte, FM-Suchgrenzen. Native/Web VHF FULL von 64–108 MHz, tatsächliche Dauer, Peak-Wechsel und Rückkehr. ALL Band Graph ebenfalls auf Peak-Vorschau prüfen.
- [ ] Bewusst außen vor / kein Fake: interne OTA/Firmware-Uploads, beliebige DSP-Patch-Dateien, Splash-Upload/Delete (Bootbild geschützt); manuelles UTC nur bei WLAN aus am Gerät; zuvor entfernte Zoom/Scroll/Schlaf/AVC und nicht vorhanden gewesener Half-Step-Encoder-Schalter bleiben unverändert. Kein Eingriff in Boot, Flash 8MB, Partitionsschema, Dualboot, Decoder-DSP/Audio-Capture/Slot-Lifecycle oder ATS MiniDev.

Paket 3 geänderte bisherige Blobs:
- `firmware/galaxy-os/galaxy-os.ino` – `aa792cb033894a175da17e75e9cd48c4937a25f1`
- `firmware/galaxy-os/src/display/DisplayDriver.cpp` – `180f4c20d6c3abb6d3779478ba3664fefde25938`
- `firmware/galaxy-os/src/input/FrequencyKeypad.cpp` – `add1e1362bbf791ab6ddb4528ed9526815917188`
- `firmware/galaxy-os/src/menus/MenuModelCatalog.h` – `3d086e9748328e1dc4c19c17379e89e108d64c10`
- `firmware/galaxy-os/src/network/GalaxyWebPages.h` – `a1b6fcac4cc51919614b22db5a000ad7a07d1c85`
- `firmware/galaxy-os/src/network/WebReceiver.h` – `62235b46575fcf1639f5d0510da60baf965b36f9`
- `firmware/galaxy-os/src/network/WifiClient.cpp` – `8c2e46aaa4bbbed5b8d3b70bd7a592717b7048d7`
- `firmware/galaxy-os/src/network/WifiClient.h` – `6b133f0a142a50ff0c24480c18bb4bdc7a620cd8`
- `firmware/galaxy-os/src/programmes/NativeSpectrumService.h` – `95ed2f73487d3c75e07853c503597a2d94511d00`
- `firmware/galaxy-os/src/programmes/NativeSpectrumUi.h` – `5b9826eca7681be943c15fe0d38586919e24debb`
- `firmware/galaxy-os/src/programmes/SpectrumPlan.h` – `f9cbc06ea6e0e73c19235a80690983e38836e56a`
- `firmware/galaxy-os/src/programmes/VfoRecord.h` – `fff8db390c16eb955654d6bb72df528d617f6c0c`
- `firmware/galaxy-os/src/radio/RadioCore.cpp` – `9b6bff2491dbd7ce8161f18f1ac2b3506f6c5f28`
- `firmware/galaxy-os/src/radio/RadioSnapshot.h` – `5406cc52365d4532f7a2a96213b5192fa48206af`
- `firmware/galaxy-os/src/settings/SettingsStore.cpp` – `c3b5a19d7524f6453f65c8dd072db11d5249bcce`
- `firmware/galaxy-os/src/settings/SettingsStore.h` – `2629a4e84027871e3e290dda7375cccedae76fc4`
- `firmware/galaxy-os/src/tuner/TunerDriver.cpp` – `7dbbe601839bf9b5a163ca613ab09e931cef8960`
- `firmware/galaxy-os/src/tuner/TunerDriver.h` – `830b19b0d9b9ba8d139a30288e8689044d70e95a`
Neu: `firmware/galaxy-os/src/radio/FmRegionOptions.h`

### CI-Korrektur nach #148
- [x] Run 51454677816 scheiterte vor Firmware-Kompilierung am alten Host-Test (Zeile 69): EU 87,5–108 MHz mit 206 Punkten sollte bisher wegen 201-Punkte-Limit abgelehnt werden. Nach Erweiterung ist das absichtlich gültig; den Test anpassen, nicht die Firmware zurücksetzen.
- [x] Regressionstests für EU 206, FULL 441 inkl. beider Endpunkte, ungültige Grenzen, Schrittweite, Default und Menüauswahl ergänzt. AM-Limit 201 bleibt getestet und unverändert. Nur Testdatei (Blob 9d6ebd5d2dfbba7c21b4a109500c3a362795137f) und diese Dokumentation geändert. Basis dc7a9efe5ade08cbd928ef758838ed14a9f6c09a.
- [ ] Automatisch ausgelöste CI erneut verifizieren; keine manuell gestarteten Builds oder Gerätetests.

### Gerätetest #149: VHF-Peaks um 100 kHz versetzt (23.12.2026)
- [x] Andre meldet im Geräte- und Web-Spektrum: 107,9 → 108,0; 100,0 → 100,1; 95,4 → 95,5 MHz. Beide Sweep-Pfade berechnen die Frequenz korrekt aus Start + Index × Schritt und teilen TunerDriver::readSpectrumPoint. Kein pauschales Abziehen von 100 kHz.
- [x] ATS MiniDev Referenz `f018c5181657a5199d897a88bc505a9ba48509d3`, `ats-mini/SpectrumScanner.cpp` und `ats-mini/Scan.cpp`: nach STC separate RSQ-Abfrage. Galaxy hatte bisher nur TUNE_STATUS-RSSI/SNR genutzt. Potenziell veraltete Signalmetriken können dadurch einem späteren Messpunkt zugeordnet sein. Beide Pfade nutzen ab jetzt bei FM ausschließlich frische FM_RSQ_STATUS-Metriken nach bestätigter tatsächlicher Frequenz und STC, kein ungeprüfter Cache. Bounded I2C (CTS/ERR/Längen geprüft, INTACK=0), vorhandene 350-ms-Pollfrist, fehlgeschlagene Messung bleibt Lücke/GAP. AM/SSB, Peak-Algorithmus, Frequenzraster, Speicher und Worker unverändert. Basis 1c80f699bbe5847818e58d7222175dca579fdee5, Blobs faafbdc6117751a643e1de640a5fa5995ccb300b, 070249bf56501b98c36c216369811dd31c8f5db9.
- [ ] Automatische CI und Gerätetest: dieselben drei Sender im Web und nativ, einschließlich Randbereich 107,9/108,0. Wenn weiterhin Versatz besteht, reale RSSI/SNR-Nachbarwerte und mögliche FM-RSSI-Plateaus untersuchen. Nicht ohne Gerätetest als behoben behaupten.

### 24.12.2026 – Web-Livebedienung ohne Seitenreload
- [x] Gerätetest: Tune/Peak funktioniert, danach sprang der Browser nach oben. In GalaxyWebPages.h sechs aktive bzw. ein inaktiver `location.reload()`-Pfad (Quick Memories, Frequency Guide, Radio Tune, Step, Keypad, VHF Peak, alter Moduswechsel) gefunden; alle entfernt. Vorhandener POST/Bestätigungs-Poll bleibt unverändert. Bedienknöpfe werden wieder freigegeben, Abstimmbestätigung bleibt im jeweiligen Abschnitt; beide Graphen, Formulare, auf-/zugeklappte Bereiche bleiben im DOM.
- [x] Bestehende RDS-Abfrage (2s, ohne zusätzliche Timer/Worker) liefert kompakte aktuelle Radio-Felder (Frequenz, Modus, Band, Stereo, RSSI/SNR, Lautstärke); nur betroffene DOM-Elemente aktualisieren, LED-SVG nur bei geändertem Wert, keine Eingabeentwürfe überschreiben. Bestätigung aktualisiert unmittelbar und fordert frische RDS-Daten an. Keine gesamte Seitenanforderung, keine Scroll-Neupositionierung.
- [x] Netzwerk-/Display-Konfigurationsformulare ebenfalls asynchron, Inline-Status; WIFI-Neuverbindung bleibt notwendig, bei neuer Adresse/Login manuelle Verbindung; kleine Textantworten statt kompletter Seite, normaler HTTP-Fallback bei deaktiviertem JS. Memory-/Patch-Editor bereits asynchron. Gewollte Navigation zwischen Radio/Config/Memory etc. bleibt.
- [ ] Automatische CI und Browsertest auf S22: mehrfach VHF/ALL Peak, manuelle Frequenz, Steps, Quick Memories, Guide, Volume, Display-Config sowie WiFi-Save; aktuelle Position, Live-Header, Status, Buttons und Eingaben prüfen. Keine Watchdog-/Boot-/Decoder-Änderung. Basis 7ce07f2aebb6790af01ea291d0243efea83960ab; Blobs cefa5fead35ef7f77aa0fa82f231d79f2a542de6, b8c72d9891f854dadcdcfe4820fd6dcb6f1b96b8, c3a4306889c920969229b731a6313b8b826db7e4.
- [x] Statische JS-Syntaxprüfung aller fünf Script-Blöcke nach Ersetzen der Template-Felder erfolgreich; echter Browsertest weiterhin offen.

### 24.12.2026 – AM/SSB-Spektrum: getrennte frische Signalqualität
- [x] #150 (2.458.544 Byte, CI grün) Gerätetest durch Andre 00:11: VHF-Peakauswahl 1A, 95,4 und 107,9 stimmen; kein pauschaler Frequenzoffset notwendig. #151 Web-Livebedienung CI grün (2.462.560 Byte), Browsertest offen.
- [x] Wie besprochen dasselbe Messprinzip auf AM/USB/LSB erweitert. ATS MiniDev Scan.cpp ruft für AM/SSB ebenfalls RSQ separat auf; PU2CLR SI4735 2.1.8 `getCurrentReceivedSignalQuality(0)`: FM_RSQ_STATUS 8 Byte, AM_RSQ_STATUS 6 Byte, RSSI/SNR RESP4/5. Gemeinsamer begrenzter TunerDriver-Pfad prüft weiterhin STC/READFREQ, CTS/ERR/Länge, INTACK=0; bei Fehler keine alten Messwerte, Zeitlimit und Lücken bleiben erhalten. FM-Verhalten unverändert. Kein Eingriff in BFO/SSB-Patch/Decoder, Speicher/Lifecycle/Worker, Boot/Partition/Flash/Dualboot. Basis 6556377a3eb2192968bc7c02bfe0868c0d90257c, Blobs 8bd9b9ac3c4cc38132fa9530caf842617530a814, 794f9447d472373d2389ad98a5a73d433601b9a4.
- [ ] Automatische CI; AM/USB/LSB-Gerätetest auf mehreren Bereichen (LW/MW/KW) nativ und Web, Frequenz und Empfang bestätigen. Nicht als hardwaregetestet ausgeben.

### Nächste getrennte Vorhaben (geplant)
- [ ] Decoder nach Freigabe und Spektrumtests einzeln vollständig aus ATS MiniDev ersetzen, 1:1 Funktionen, Styles, Fonts, UI-Layouts und Untermenüs, alt nur nach sauberer Integration entfernen; vorhandene Galaxy-OS-Speicherverwaltung und Worker-Lifecycle/Watchdog-Stabilität besonders prüfen. Keine blinde Kopie und keine Änderungen an Dualboot/Partition/Flashsize 8 MB, Image max. 3,5 MiB. 
- [ ] Danach eigener JS8-Empfangsdecoder (kein TX, ATS Mini ist Empfänger) unter MIT: Funktionsbeschreibung/öffentliches Protokoll und lizenzkompatible Komponenten als Grundlage, kein bloßes Umschreiben/Übernehmen von GPLv3-Quellcode. Lizenzprüfung insbesondere Daten/Tabellen und Testaufnahmen; offizielle JS8-Guide https://js8call.com/JS8Call-improved/d6/d14/md_docs_2user__guide_2JS8Call__User__Guide.html. Zunächst NORMAL, danach weitere Modi. WAV-Testmodus mit zulässigen originalen JS8-Aufnahmen, gleiche Decoder-Pipeline wie Live-Empfang und dekodierte Nachrichten sichtbar auf Display. Testdaten möglichst außerhalb Produktionsimage/Test-only, 3,5 MiB-Limit/PSRAM/Worker beachten. Noch nicht mit Implementierung beginnen.
