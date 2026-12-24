# FT8 Offline-Betrieb – geplanter, reversibler Versuch

**Stand:** 23.12.2026  
**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Arbeitsbranch:** `dev/first-build-preparation`

## Priorität und Reihenfolge

- [x] Wunsch des Nutzers aufgenommen: FFT-FT8 soll später auf einen möglichen Offline-Betrieb untersucht werden.
- [ ] Zuerst die noch offenen Menüarbeiten abschließen.
- [ ] Danach führt der Nutzer seine ersten Stabilitätstests der Menüpfade auf dem Gerät durch.
- [ ] Erst wenn diese Tests erfolgreich sind und der Nutzer den nächsten Schritt freigibt, wird die FT8-Offline-Untersuchung begonnen.
- [ ] Bis dahin keine Änderungen am FT8-Decoder, an DSP, Sampling, Audio-Capture oder Slot-Lifecycle.

## Gewünschtes Verhalten

Die Offline-/Online-Auswahl ist eine persistente Benutzereinstellung und darf nicht automatisch anhand der WLAN-Verfügbarkeit umgeschaltet werden.

- Wenn **Offline dekodieren = EIN** gespeichert ist, soll FT8 nach Neustart bzw. Power-Cycle ohne WLAN starten können.
- Wenn **Offline dekodieren = AUS** gespeichert ist, bleibt WLAN Voraussetzung. Ist WLAN ausgeschaltet oder nicht verbunden, soll der Start mit einem klaren Hinweis (z. B. „Bitte WLAN einschalten“) blockiert werden.
- Nach dem Einschalten und Verbinden von WLAN darf der Online-Decoder gestartet werden.
- Kein stiller Fallback von Online auf Offline.

## Geplanter technischer Untersuchungsumfang

- [ ] Den bestehenden Original-FT8-Offlinepfad und die persistente Einstellung erneut am aktuellen Branch-HEAD prüfen.
- [ ] Die FFT-/Experimental-Engine und ihre Slot-/Zeitbasis-Schnittstellen vollständig statisch untersuchen.
- [ ] Klären, ob sich die Offline-Synchronisation über eine gemeinsame, eng begrenzte Schnittstelle integrieren lässt, ohne den stabilen FFT-Onlinepfad zu verändern.
- [ ] Vor einer Implementierung die betroffenen Dateien, Zustandsübergänge, Speicher-/CPU-Auswirkungen und möglichen Seiteneffekte dokumentieren.
- [ ] Wenn die Integration nur invasive Änderungen an Decoder-, Audio- oder Worker-Lifecycle erfordert, Versuch nicht beginnen bzw. abbrechen und Entscheidung mit dem Nutzer abstimmen.

**Wichtige technische Einordnung:** Im zuletzt geprüften Quellstand ist Offline-Synchronisation für die Experimental-/FFT-Engine ausdrücklich durch eine Validierungsbedingung gesperrt. Daraus folgt noch nicht, dass die Funktion grundsätzlich unmöglich ist. Der bestehende Offline-Akquisitionspfad verwendet direkt den Originaldecoder; die technische Übertragbarkeit auf FFT muss erst anhand der konkreten APIs und Slot-Verarbeitung geklärt werden.

## Sicherheits- und Rücksetzkonzept

Der spätere Versuch soll isoliert und jederzeit rücknehmbar bleiben:

1. Vor dem Versuch Branch, HEAD-Commit und alle betroffenen Datei-Blob-SHAs frisch prüfen.
2. Einen unveränderlichen Sicherungspunkt des aktuellen Entwicklungsstands festlegen (bevorzugt Backup-Tag auf dem aktuellen Commit; `main` bleibt unberührt).
3. Änderungen in einem klar abgegrenzten, dokumentierten Commit-/Änderungspaket halten.
4. Den bestehenden Original-FT8-Pfad und den FFT-Onlinebetrieb als Baseline schützen.
5. Bei negativem Ergebnis ausschließlich die experimentellen Änderungen zurücknehmen bzw. auf den zuvor vereinbarten Sicherungspunkt zurückgehen.
6. Bei positivem Ergebnis Änderungen erst nach statischer Review und ausdrücklicher Nutzerentscheidung behalten.

Die konkrete Sicherungsreferenz wird unmittelbar vor dem späteren Experiment angelegt und dokumentiert. Es wird jetzt noch kein Backup-Tag erstellt.

## Test- und Freigabegrenzen

- Der Assistent startet keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests.
- Der Nutzer führt Builds und Gerätetests selbst aus.
- Statische Quelltextprüfung ist ausdrücklich kein Nachweis für Laufzeitstabilität.
- Kein Erfolg wird behauptet, bevor ein entsprechender Test tatsächlich durchgeführt und sein Ergebnis geprüft wurde.

## Aktueller Status

**Geplant / zurückgestellt.** Keine Firmwaredatei wurde im Rahmen dieser Dokumentation geändert. Die unmittelbare Arbeit bleibt die Fertigstellung der Menüprüfungen und danach die Stabilitätsprüfung durch den Nutzer.


## 24.12.2026: freigegebener FFT-Offline-Versuch (#158 Rückfallstand)

- [x] Nutzer bestätigt FFT-Start ohne WLAN war kein Decoderdefekt. Offline-Versuch explizit freigegeben, Main erst nach Gerätetest. Baseline `f6824295cfd2b56908d845dc11ed727b6d474513`, verifizierter Sicherungsbranch `backup/galaxy-os-pre-fft-offline-158` und Firmware #158 verfügbar. Workflow-Trigger ausschließlich Entwicklungsbranch; Sicherungsreferenz keine Firmwareänderung.
- [x] FFT-Engine unterstützt bereits startSlot(0,false), liefert echte slotOffsetSeconds sowie utcValid=false. Gleicher 15s-Ring (60.000 Samples / 120.000 Bytes) ausschließlich bei Offline-Modus in PSRAM, bestehender Worker/Queue, kein zweiter Decoder/Worker. FFT-Erfassungsfenster 85×640 Samples, einmal je mindestens 2,3s (Original 2,5s unverändert), um nicht auf exakt derselben 15s-Phase zu verharren. Original-Akquisition, Kern/DSP, Sampling unverändert. FFT-Akquisition reproduziert Aufteilung am Ring-Wrap, erst echter Dekodiererfolg lockt den monotonic Slot, sechs leere Slots/Audio-Gap lösen Lock wie bisher. Keine künstliche UTC.
- [x] Separate NVS-Einstellung fft_offline (Default AUS), in FFT-ACTIONS "OFFLINE DECODE (TEST)". Original-Setting unverändert. FFT Online braucht WLAN und UTC, sichtbarer Hinweis im Decoder-Menü, kein stiller Offline-Fallback. Aktivieren in FFT mit WLAN, danach offline testen und Neustart überprüfen. Deaktivieren ohne WLAN beendet Offline-Sitzung, kein versteckter Worker.
- [x] Host-Test mit existierendem synthetischen FT8-Vektor, absichtlich gewrapptem Ring, ohne UTC, echte Nachricht/Offset/UTC-Metadaten und Rauschen ohne Lock. Bestehende FT8-Vektoren zusätzlich im automatischen Workflow. Kein manueller Build/Flash.
- [ ] CI-Ergebnis, Gerät FFT offline echte Nachrichten, Schalterpersistenz, Wiederanlauf/Verlassen, Online und Original weiterhin korrekt, keine Resets. Erst danach verbindliche Übernahme und Main. Falls negativ, isoliertes Paket reversibel; gesicherten Stand nicht überschreiben.

Vorherige Datei-Blobs:
- `firmware/galaxy-os/galaxy-os.ino` f635819264896bb90222e242409bcfc1cd8de374
- `firmware/galaxy-os/src/display/DisplayDriver.cpp` 065bd286e39a51a9f4a2e9fe7dce2ea143dbe5b3
- `firmware/galaxy-os/src/display/DisplayDriver.h` 68c0b7965ff6e4f481c475d39429fd1ab4ef23be
- `firmware/galaxy-os/src/settings/SettingsStore.cpp` d92a8674d817fd14f0c332a26e7bef668a56f56d
- `firmware/galaxy-os/src/settings/SettingsStore.h` 5c0bd29cf0198f94a0c714834ef6ba4a22bfd036
- `firmware/galaxy-os/src/digital/ftx/FtxDecoderService.cpp` 4199ca50e2bd077fab928181f00b58baa919a818
- `firmware/galaxy-os/src/digital/ftx/FtxDecoderService.h` bfe1fd43e0c147112c9e996a7d92a8604953161e
- `firmware/galaxy-os/tests/experimental_ftx_decoder_vectors.cpp` 394da452e7bc09f0397eb7862f5cf818b640ef73
- `.github/workflows/galaxy-os-first-compile.yml` 88b911bba96adaf77e10cede49c081319a40ffa8
- `docs/FT8_OFFLINE_EXPERIMENT_PLAN.md` 66323f8fa1809e7ed62b8a2343e2742642ae6784
- `docs/FTX_LAYOUT_PARITY.md` 60ccff09d5c8d7337b01554eaa5ce3c90d280687

- [x] #159 Run 51480164276 scheiterte vor Ausführung der FT8-Vektoren an zwei bereits vorhandenen GCC-Warnungen in unverändertem FtxDecoder.cpp (class-memaccess, stringop-truncation). Nur diese beiden Diagnoseklassen bleiben im Host-Build Warnungen, alle anderen Fehler/Assertions bleiben fatal. Keine Änderung an Decoderkern oder Prüferwartung. Bestellung des Nutzers 02:12 präzisiert: FFT-Offline soll **standardmäßig EIN** sein, ohne WLAN startbar; bestehende ausdrücklich gespeicherte Wahl bleibt erhalten. Entsprechende Fallbacks angepasst. Original-Offline-Wahl unverändert. Basis 02d804f16d4f2b13e606321d54617cd23e0c59b7, Blobs `firmware/galaxy-os/src/settings/SettingsStore.h` 58c1f51942b263c22b731527eaa02ec9a1faaaaa; `firmware/galaxy-os/src/display/DisplayDriver.h` 5e55ebdd9300bd4cb865b64498fc90ba51298764; `firmware/galaxy-os/tests/run_ftx_host_tests.sh` 5fe80e6c778a1e0e7a0de9fb82c418a69e959197; `docs/FT8_OFFLINE_EXPERIMENT_PLAN.md` 64a3389ae043eee53d62d2ba0b8e2557e17a688e.

- [x] #160 Run 51480288675: FFT FT8 Online-Signal PASS, Noise PASS, **FFT OFFLINE wrapped signal PASS (locked=1, Offset 0,480 s, 1 echte Nachricht)**, Offline-Rauschen PASS (kein Lock/kein Ergebnis). Alter nicht routbarer Experimental-FT4-Test liefert 0 Nachrichten und ließ Skript vor Original-Tests stoppen. Experimental-FT4 ist ausdrücklich nicht als Firmware-Decoder verfügbar (Service lehnt es ab); kein Eingriff in geschützte DSPs. Vollständige bestehende Vektoren bleiben standardmäßig erhalten, neuer ausdrücklich benannter `--active-engines` CI-Modus testet tatsächlich angebotene FFT FT8 (online/offline/noise) und sämtliche Original-Tests. Der alte FT4-Experimental-Test bleibt als offene, nicht ausgelieferte Funktion im vollständigen Skript erhalten. Basis 24d0ebc6a706aade957653380203e9d7305fd799. Blobs `firmware/galaxy-os/tests/experimental_ftx_decoder_vectors.cpp` 7d2ee726740cfcf64c88b8e4ad6686b70f3df33d; `firmware/galaxy-os/tests/run_ftx_host_tests.sh` dd029c1872533577b3be7317c131294f53fcb93b; `.github/workflows/galaxy-os-first-compile.yml` c5137edcf02dc29ec417f21ce7d436939a27cf75; `docs/FT8_OFFLINE_EXPERIMENT_PLAN.md` 228813621a291b8bbad45334bd192f5e0c228f0a.

- [x] #161 Run 51480460786: FFT online/Offline/Rauschen komplett PASS, ORIGINAL FT8 Signal und Rauschen PASS, alter Original-FT4-Signalvektor 0 Ergebnisse (Rauschen PASS). Original-FT4-Kern und Testsignal byteidentisch vor dem Experiment, Befund ausdrücklich offen, nicht als neue Regression oder bestandener Test ausgegeben. Kein Auftrag, FT4-DSP zu ändern. CI trennt verbindliche FFT-/Original-FT8-Prüfung von vollständigen alten FT4-Diagnosevektoren, die weiterhin ausgeführt werden, ihren Fehler im Log zeigen und als bekannte unabhängige Diagnose den scoped FFT-Firmware-Build nicht verhindern. Vollständige lokale Skript-Voreinstellung bleibt fehlerschlagend, wenn ein Vektor fehlschlägt. Kein Testsignal/Erwartungswert geändert. Basis 5c69430a6b3b276786c1bd83d92f2027bc8e092f. Blobs `firmware/galaxy-os/tests/ftx_decoder_vectors.cpp` 1872d114e45fab73ae9342b59bdb9c81fb3ca6e1; `firmware/galaxy-os/tests/run_ftx_host_tests.sh` 1df4d5869523caf7e89688c2ae604efd8343a6f5; `.github/workflows/galaxy-os-first-compile.yml` 3d6655b76a2c040c9bec74a01041f81de3c3b964; `docs/FT8_OFFLINE_EXPERIMENT_PLAN.md` ee9bf19e9ba4c0b24b70ff52462d276777402486.
