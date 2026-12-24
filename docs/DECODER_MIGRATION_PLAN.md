# Decoder-Migration: ATS Mini Dev nach Mini_OS

**Zielprojekt:** `firetvstick2k2-afk/Mini_OS`  
**Zielbranch:** `dev/first-build-preparation`  
**Referenzprojekt:** `firetvstick2k2-afk/ats-mini-dev`  
**Referenzbranch:** `development`  
**Status:** Gesamtmigration beschlossen; FT8/FTX ist der erste aktive Port. Vollständige Datei-Inventur siehe `docs/FT8_PORT_STATUS.md`.

## Verbindliche Zielvorgabe

Die Decoder in Mini_OS sollen durch die bereits überarbeiteten Decoder aus ATS Mini Dev ersetzt werden. Ziel ist eine möglichst vollständige 1:1-Übernahme der ATS-Mini-Dev-Implementierungen – nicht nur eine punktuelle Anpassung der alten Mini_OS-Worker.

Die alten Mini_OS-Decoder gelten damit als zu ersetzender Bestand. Maßgeblich sind die aktuellen Decoder-Implementierungen auf dem Branch `development` von `ats-mini-dev`.

## Was „1:1“ bei der Übernahme bedeutet

- Decoder-Algorithmen und Decoder-Verhalten aus ATS Mini Dev übernehmen.
- Zugehörige Worker- und Task-Lifecycle-Implementierungen übernehmen.
- Stop-Request, Queue-Wakeup, Completion-Synchronisation und sichere Selbstbeendigung übernehmen, sofern Bestandteil des jeweiligen ATS-Decoders.
- Zugehörige Queues, Mutexes, Semaphore, Pufferverwaltung und Fehler-/Timeout-Behandlung mit übernehmen.
- Erforderliche Decoder-Hilfsdateien und interne Abhängigkeiten ebenfalls berücksichtigen.
- Keine alte Mini_OS-Decoderlogik parallel weiterbetreiben oder unbemerkt als Fallback verwenden.

**Begrenzte Anpassungen:** Nur die Integrationsschicht darf angepasst werden, wenn Mini_OS andere Hardware-Abstraktionen, Audioquellen, Pins, Display-/Menü-Anbindungen, Konfigurationen oder zentrale Service-Schnittstellen besitzt. Solche Anpassungen müssen klar abgegrenzt und dokumentiert werden. Die ATS-Decoderlogik darf dadurch nicht stillschweigend verändert werden.

## Vorgehen

- [x] Vollständige Decoder-Inventur in ATS Mini Dev auf `development` erstellen (siehe `docs/DECODER_MATRIX.md`).
- [x] Vollständige Decoder-Inventur in Mini_OS auf `dev/first-build-preparation` erstellen (siehe `docs/DECODER_MATRIX.md`).
- [x] Für FT8/FTX eine vollständige Zuordnung erstellen: ATS-Quelldateien, Mini_OS-Gegenstücke, Bibliotheken und Ressourcen (siehe `docs/FT8_PORT_STATUS.md`).
- [ ] Für CW und RTTY jeweils dieselbe Datei-für-Datei-Zuordnung erstellen, sobald FT8 abgeschlossen ist.
- [ ] Abhängigkeiten und Integrationsunterschiede ermitteln (Audio-Capture, Hardwarezugriff, PSRAM, Menüs/UI, Konfiguration, zentrale Schleife).
- [ ] Vor jeder Änderung den aktuellen vollständigen Dateiinhalt und Blob-SHA aus dem Zielbranch abrufen.
- [ ] Decoder einzeln bzw. in logisch zusammengehörigen Gruppen vollständig portieren.
- [ ] Alte Mini_OS-Implementierungen erst entfernen, wenn die ATS-Version samt Abhängigkeiten vollständig integriert ist.
- [ ] Nach jeder Portierungsgruppe Dokumentation und Checkliste aktualisieren.
- [ ] Der Nutzer führt Builds und Hardwaretests selbst aus; keine GitHub Actions oder Builds durch den Assistenten starten.
- [ ] Erst nach erfolgreichem Nutzer-Build und Gerätetest den jeweiligen Decoder als verifiziert markieren.

## Qualitäts- und Sicherheitsregeln

- Ziel ist die bewährte ATS-Mini-Dev-Version, nicht eine Neuimplementierung nach eigener Interpretation.
- Keine Decoder-Funktionen auslassen, nur weil sie im Mini_OS-Menü aktuell nicht sichtbar sind.
- Keine Task-Ressourcen freigeben, bevor das Ende des Workers bestätigt wurde.
- Bei Stop-Timeout gemeinsam genutzte Ressourcen nicht voreilig löschen.
- Wiederholtes Starten/Stoppen und schnelles Umschalten müssen berücksichtigt werden.
- Package-/Board-Konfigurationen und nicht betroffene Mini_OS-Funktionen nicht unnötig verändern.
- Jede notwendige Abweichung vom ATS-Quellstand mit Grund und betroffenen Dateien festhalten.

## Dokumentations-Checkliste

- [x] Nutzerentscheidung festgehalten: alle Decoder aus ATS Mini Dev sollen die alten Mini_OS-Decoder möglichst 1:1 ersetzen.
- [x] Ziel- und Referenzbranches festgehalten.
- [x] Vollständige Decoder-Liste beider Repositories erstellt.
- [x] FT8/FTX-Datei-Mapping inklusive ATS Blob-SHAs erstellt; CW/RTTY-Mapping bleibt offen.
- [ ] Integrationsabweichungen dokumentiert und abgestimmt.
- [ ] Decoder-Portierungen abgeschlossen.
- [ ] Nutzer-Build erfolgreich gemeldet.
- [ ] Hardwaretests erfolgreich gemeldet.

## Aktueller Stand

Es wurden durch diese Dokumentation noch keine Decoder-Code-Dateien verändert. Es wurde kein Build und keine GitHub Action gestartet und kein Gerät geflasht.


## Decoder-Matrix – Bestandsaufnahme (2026-12-21)

Die detaillierte Gegenüberstellung liegt in `docs/DECODER_MATRIX.md`.

- [x] Aktuellen Mini_OS-Bestand erfasst: CW, FT8/FT4 (FTX), RTTY-DSP-Kern.
- [x] ATS-Mini-Dev-Bestand erfasst: CW, FT8/FT4 (FTX), RTTY, NAVTEX und WEFAX.
- [x] CW, FTX und RTTY als gemeinsame Migrationskandidaten festgelegt.
- [x] NAVTEX/WEFAX als ATS-only-Bestand markiert.
- [x] Im geprüften Mini_OS-Quellbaum keinen Mini_OS-exklusiven Decoder gefunden.
- [ ] Aktive ATS-CW-Backend-Verknüpfung und RTTY-Service-/Audiointegration beim späteren Mapping abschließend verifizieren.
- [ ] Datei-für-Datei-Mapping samt vollständigen Blob-SHAs und Abhängigkeiten erst vor der tatsächlichen Migration erstellen.

Die Decoder-Matrix ist eine Bestandsaufnahme, noch keine Portierung. Die bisherige Reihenfolge der Stabilitätsarbeit bleibt bestehen; die allgemeine Phase-1-Inventur wird jetzt außerhalb der gemeinsamen Decoder-Altimplementierungen fortgesetzt.


## FT8/FTX – Portauftrag des Nutzers (2026-12-21)

- [x] Nutzer hat ausdrücklich den vollständigen 1:1-Port der ATS-Mini-Dev-Decoder inklusive Design/UI und Memory-Balance beauftragt.
- [x] Beide ATS-FT8-Engines sind Bestandteil: Original `FtxDecoder` und Experimental/Amberwave `ExperimentalFtxDecoder`.
- [x] FT8/FT4-Betriebsarten, gemeinsamer FTX-Service, Offline-Sync, Waterfall-/DSP-Pfade und beide UI-Präsentationen sind im Umfang enthalten.
- [x] Nutzer hat die Entfernung der alten Mini_OS-Decoder grundsätzlich freigegeben; Löschung erfolgt erst nach vollständiger Integration und Abhängigkeitsprüfung, nicht vorzeitig.
- [x] Erstes Portpaket: beide Engine-Kerne, DSP-Unterbauten, AudioCapture-Lifecycle und sichere FTX-Worker-Verwaltung in den aktiven Baum übernommen; Hardwaretest offen.
- [x] Zweites Portpaket begonnen: beide Monitor-Allokationspfade und Offline-Sync sind an Mini_OS-MemoryManager angebunden; Laufzeit-Stack-/Queue-Watermarks und reale Heapbilanz bleiben offen.
- [ ] Drittes Portpaket: beide ATS-UI-Designs auf die vorhandenen Mini_OS-Display-/Input-/Storage-APIs übertragen; Referenzdateien und Integrationsplan sind vorhanden.
- [ ] Danach alte FTX-Implementierung und ungenutzte Dateien entfernen; nur nach Referenz-/Abhängigkeitsprüfung.
- [ ] Anschließend CW, danach RTTY; jeweils Datei-für-Datei und vollständig.

**Port-Status:** Inventur abgeschlossen, aktive Firmware-Portierung noch nicht abgeschlossen. Kein Build, keine Actions, kein Flash.


## UI-Analyse-Fortschritt (2026-12-21)

- [x] Die zehn ATS-UI-Dateien liegen als Referenzkopien unter `firmware/ats-mini-os/reference/ats-mini-dev/ftx/`.
- [x] Aktive Mini_OS-Anknüpfungspunkte und nicht vorhandene ATS-Globals dokumentiert.
- [x] `docs/FT8_UI_INTEGRATION.md` erstellt.
- [ ] Als nächster Code-Schritt: Canvas-basiertes DecoderMenuUi und Amberwave-Layout; danach Aktionen und Haupt-FTX-UI.


## FT8 UI – erster aktiver Baustein (2026-12-21)

- [x] ATS `DecoderMenuUi.h` als Canvas-Template nach `src/digital/ftx/DecoderMenuUi.h` portiert; globales `spr` entfernt.
- [ ] In die aktive FT8-Menü-/Aktionsnavigation integrieren.
- [ ] Amberwave Split/Waterfall/Log/Map adaptieren.
- [ ] Haupt-FTX-UI mit Flaggen, Distanz, Logging und Presets portieren.


## Amberwave Layout (2026-12-21)

- [x] Split, Waterfall, Log und Map als aktives Canvas-Layout portiert.
- [x] Waterfall-Inner-Loop unverändert; statischer Normalisierungsvergleich exakt.
- [x] Flaggenzeichnung unverändert; Map-Bitmap byte-identisch.
- [x] DisplayDriver-Menüseite 41 mit vier Ansichten verknüpft.
- [ ] Actions-Overlay, QTH, Presets und Audio-/Lautstärkeaktionen portieren.
- [ ] Runtime-Bildrate mit ATS Mini Dev auf Hardware vergleichen.


## Amberwave Actions – Controller-Mapping (2026-12-21)

- [x] ATS-Referenz-Controller vollständig gelesen und Bedienfunktionen inventarisiert.
- [x] Actions-/Preset-/Volume-/QTH-Seiten direkt im Sketch-Loop verdrahtet; kein separater `FtxUiController` als eigenständige Klasse erforderlich.
- [x] FT8-/FT4-Preset-Vorschau mit 2-Sekunden-Idle-Delay, Übernahme per Klick und VFO-/BFO-Restore per Long-Press implementiert (Code-Commit `c3ebdd40dc4c5abcaefb77ce9018d484a9721847`).
- [x] QTH-Locator laden/speichern über SettingsStore.
- [ ] QTH-Validierung und schnelle/ungültige Bedienfolgen vollständig gegen ATS prüfen.
- [ ] Start/Stop-Sequenz mit Netzwerk-/UTC-/Speakerzustand integrieren.
- [ ] ATS-Waterfall-Refresh-/Draw-Pfad unverändert halten.


## ATS-Preset-Preview und VFO/BFO-Restore – Implementierungsschritt (2026-12-21)

Ausgangsstand vor diesem Schritt: Mini_OS-Branch-HEAD `e6e1dd0dc361be8d24d023456ffefb9711e0e9e5`; ATS-Referenzbranch `development` bei `f018c5181657a5199d897a88bc505a9ba48509d3` (nur gelesen).

- [x] ATS-Referenzverhalten geprüft: 2-Sekunden-Preview nach Encoder-Ruhe, Preset-Frequenz/Modulation/Filter setzen, Klick übernimmt, Long-Press bricht ab.
- [x] Mini_OS-Originalzustand für Band, Modulation, Frequenz, BFO, Bandbreite und Step vor der Vorschau erfassen.
- [x] Bei Presetwechsel vor einer neuen Vorschau den ursprünglichen Radiozustand wiederherstellen.
- [x] Engstes passendes Mini_OS-Band wie im ATS-Prinzip wählen; bei Frequenzen ohne passendes Teilband auf ALL zurückfallen.
- [x] BFO für die FT8-/FT4-Presetvorschau auf 0 Hz setzen und beim Abbruch den vorherigen Wert wiederherstellen.
- [x] Klick übernimmt die ausgewählte Vorschau; Long-Press stellt den ursprünglichen VFO-/BFO-Zustand wieder her.
- [x] Vorschauzustand und Statusanzeige in FTX-Presetseite ergänzt.
- [ ] Nutzerseitiger Build und Hardwaretest von Preview, schnellem Drehen, Klick-Übernahme und Long-Press-Restore.

**Implementierungsgrenze:** Nur RadioCore-/BandManager-APIs und FTX-Menü-State verwendet. Keine Änderungen an Decoderkern, DSP, Waterfall-Renderpfad, Netzwerkstart/-stop oder Audioverstärker. Kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest durch den Assistenten.


**Code-Commit:** `c3ebdd40dc4c5abcaefb77ce9018d484a9721847` (FTX-Preset-Preview/VFO-Restore). Quellcode ist implementiert, aber nicht gebaut oder auf Hardware getestet.


## Nächste Decoder-Testbasis – CW und RTTY vollständig ergänzen (Idee/Plan 2026-12-21)

**Ziel:** Mini_OS soll als vollständige, alltagstaugliche Decoder-Testbasis dienen. Neben dem bereits laufenden FT8/FT4-Port sollen die restlichen gemeinsam vorhandenen Decoder aus ATS Mini Dev übernommen werden, damit Logging, Speicher-/Task-Messungen und Bedienung unter einer gemeinsamen Firmware geprüft werden können.

### Vorgehensentscheidung

- [x] Nutzeridee festgehalten: restliche Decoder aus ATS Mini Dev möglichst 1:1 in Mini_OS übernehmen und die bisherigen Mini_OS-Decoder nach vollständiger Integration ersetzen.
- [x] Decoder-Kern, DSP, zugehörige Worker-/Lifecycle-Logik, Ressourcenverwaltung und Fehlerbehandlung als zusammengehöriges Portpaket behandeln.
- [x] Keine parallelen alten und neuen Decoder im aktiven Laufzeitpfad und kein stiller Fallback.
- [x] ATS-Referenzrepository bleibt read-only; Änderungen erfolgen ausschließlich im Mini_OS-Zielbranch.
- [ ] CW als nächste Portierungsgruppe vollständig inventarisieren und Datei-für-Datei mit ATS `development` abgleichen.
- [ ] CW-Backend, Audioquelle, Capture/Fan-out, UI und Start-/Stop-Lifecycle nachweisen; keine zweite konkurrierende Audio-Capture-Instanz erzeugen.
- [ ] RTTY anschließend vollständig inventarisieren und Decoder, RTTY-Service, Audioanbindung, UI und Lifecycle gemeinsam portieren.
- [ ] Vor Entfernung eines bisherigen Mini_OS-Decoders alle Referenzen, Includes, Menüpfade und Ressourcenbesitzer prüfen; erst nach vollständiger Integration ersetzen.
- [ ] Einheitliche Diagnosepunkte für Start/Stop, Decoderzustand, Queue-Auslastung, Fehler/Timeouts, freie Heap-/PSRAM-Blöcke und Stack-High-Water-Marks vorsehen, ohne zeitkritische DSP-/Waterfall-Schleifen zu belasten.
- [ ] Nach jeder Decodergruppe Nutzer-Build und Gerätetest abwarten; keine Builds oder GitHub Actions durch den Assistenten starten.

### Vollständiger ATS-Decoderumfang

Die Übernahme umfasst ausdrücklich **alle aktiven Decoder aus ATS Mini Dev**, nicht nur die Decoder, für die Mini_OS bereits einen Altbestand hat:

- [ ] CW vollständig inklusive ATS-Backend, Capture-/Audioanbindung, Funktionen und vollständiger CW-UI.
- [ ] RTTY vollständig inklusive Decoder, RTTY-Service, Audioverarbeitung, Funktionen und vollständiger RTTY-UI.
- [ ] NAVTEX vollständig inklusive Decoder, Service, Signalverarbeitung, Funktionen und vollständiger UI.
- [ ] WEFAX vollständig inklusive Decoder, Service, Signalverarbeitung, Funktionen und vollständiger UI.
- [x] FT8/FT4 bleibt der bereits begonnene Referenz-Port mit beiden ATS-Engines und beiden UI-Designs; offene UI-Integrationspunkte bleiben Teil dieses Gesamtziels.

**1:1-Anforderung – verbindlich:** Funktionen, Signal-/Audioverarbeitung, Decoderlogik, Bedienabläufe, Menüs, Anzeigen, Design, UI und Layout sollen dem aktiven ATS-Mini-Dev-Stand entsprechen. Eine reine Übernahme des DSP-Kerns mit vereinfachter Mini_OS-Oberfläche erfüllt den Auftrag ausdrücklich nicht.

**Integrationsgrenze:** Anpassungen sind nur dort zulässig, wo Mini_OS andere Hardware-, Display-, Input-, Audio- oder zentrale Service-APIs besitzt. Diese Anpassungen müssen das ATS-Verhalten und die visuelle Gestaltung erhalten und einzeln dokumentiert werden. ATS Mini Dev bleibt read-only.

**Austauschregel:** Bei CW und RTTY werden die vorhandenen Mini_OS-Altimplementierungen erst entfernt, nachdem die vollständige ATS-Version einschließlich UI, Menüs, Audio-/Servicepfaden und Abhängigkeiten integriert ist. NAVTEX/WEFAX werden als neue vollständige Decoder ergänzt. Keine parallelen Alt-/Neupfade, kein stiller Fallback.

**Nächste Reihenfolge:** FT8/FT4-Port einschließlich beider UI-Pfade vervollständigen; danach CW, RTTY, NAVTEX und WEFAX jeweils als vollständige, abgeschlossene Portpakete. Nach jedem Paket Dokumentation aktualisieren und Nutzer-Build/-Gerätetest abwarten. Der Assistent startet keine Builds oder GitHub Actions.

**Aktueller Status:** Umfang und verbindliche 1:1-Design-/Funktionsanforderung dokumentiert. Noch keine CW-/RTTY-/NAVTEX-/WEFAX-Codeänderung aufgrund dieser Entscheidung.

## 24.12.2026 – CW-Port aus ATS MiniDev (erster Decoder)
- [x] Andre hat CW ausdrücklich freigegeben, Reihenfolge danach frei; FT8 ORIGINAL und FFT absolut unverändert lassen. FT4 ebenfalls kein unnötiger Eingriff. CW, RTTY, NAVTEX als getrennte Pakete; JS8 RX-only danach eigenständig, siehe ATS_WEB_PORT_2026-12-23.md.
- [x] Referenz ATS MiniDev Entwicklung `f018c5181657a5199d897a88bc505a9ba48509d3`, MIT `LICENSE` Blob c8ec716e772f2373d3910cd32f4332bcaaea8576. Original NewCWDecoder.h/.cpp unverändert (Amberwave-derived 6 kHz, auto pitch 400–1000 Hz, Goertzel, Morse timing and word decoding); MIT-Nachweis zusätzlich im CW-Verzeichnis. Bisheriger 4-kHz-CwDecoder.h nach Anschluss entfernt. Kein Shared-Audio-/FTX-/Patch-/Slot-Code geändert.
- [x] Dedizierte CW-Audioerfassung an GPIO11, 6 kHz/30 Sample-Blöcke wie Referenz; vorhandene 4kHz AudioCaptureService bleibt unangetastet. Nur CW on-demand: zuerst WLAN suspend und vorhandene FFT-/Audio-/Netz-Worker retiren, aktive FT8 wird nicht unterbrochen; 4096-Stack, periodischer Yield, kooperatives Stop/Retire, Decoder/Spektrumpuffer in PSRAM, Mutex und Puffer erst nach Worker-Ende freigeben. Kein permanent wartender CW-Task. Vorherigen Volume-Wert nach Exit wiederherstellen, temporären CW-Pegel ≥50 nicht speichern. Fehler bei Eintritt/Restore sichtbar. Spectrum nur bei Auswahl berechnen, Hann-Window explizit initialisiert, Nyquist-Grenze beachtet; CPU-Boost nur über bestehenden PerformanceManager.
- [x] ATS CW-Ansicht und Action-Menü (Orbitron_Light_24, Font2, Font0, FreeSansBold9pt7b, Original-Farben/Geometrie, WPM, SEARCH/CW, TXT, 37 Audiosegmente, 32 Spectrum-Bins, 4 wortweise scrollende Zeilen, BFO ±10 Hz, kurzer Klick ACTIONS, langer Klick EXIT). Alle 7 Actions (Frequenzen, Volume, Clear Text, Reset Decoder, Spectrum, Back, Exit) angeschlossen. Frequenzliste enthält die neun originalen CW-Frequenzen, Galaxy bereits korrekt gemappter 500-Hz-Filter (Choice 0 / Hardware Property 4); Preview nach 2s, mute während Wechsel, hörbare Preview, bestätigen oder CURRENT/Exit restaurieren. Galaxy verwendet bewusst bestehendes ALL-Band und ManualTuning::Apply (eine Mutation pro Tick, statt ATS direkter Bandtabellenänderungen). Andere Decoder-Menüs unverändert. Kein Stern am CW-Menüeintrag erst mit funktionaler Route.
- [x] ATS synthetischer 700-Hz/20-WPM-Regressionstest CQ TEST 123 in bestehenden automatischen Host-Test eingefügt, Menüroute geprüft. Referenz-TestBlob ad1a3111eb1992e357cdfc5015a70bbde385ed9d. Noch keine manuellen Tests ausgeführt.
- [ ] Automatische CI; Gerätetest: CW via Menü und Preset öffnen, WPM/empfangene Morsezeichen, CW-Actions alle, 2s Preview/Commit/CURRENT/LongExit, BFO, Volume-Rückstellung, Spectrum, mehrfaches Öffnen/Schließen, WiFi wiederhergestellt, Watchdog/Heap-Log. FT8 ORIGINAL/FFT Regression nur durch Nutzer bei Bedarf. Bei Fehlschlag gezielt korrigieren, erst nach CW-Gerätetest weitere Decoder. Boot-/Dualboot-/Flashsize 8 MB/Partitionsschema und 3,5 MiB-Limit unangetastet. Basis f9386d70053b06c4fb40888bbae89415b9a24a4e (#152 grün 2.462.576 Byte).
- Vorherige Galaxy-Blobs: `firmware/galaxy-os/galaxy-os.ino` 1aab63475076b5865147fc7e339dd3bdae802acb; `firmware/galaxy-os/src/display/DisplayDriver.h` eb1e7011b663eeb555b38156938547136f35f5eb; `firmware/galaxy-os/src/display/DisplayDriver.cpp` 6b28331c83488fae8d248ce2b77bb13e85486b15; `firmware/galaxy-os/src/menus/MenuModelDefinitions.h` aad081635676dea5df9c1443cc7ae7abbc5db871; `firmware/galaxy-os/tests/menu_model_host_tests.cpp` d5989b4b1dd8f4cb83790e2117d31bea23bb4669; `firmware/galaxy-os/src/cw/CwDecoderService.h` 30af4436dc8ef5705db17d9848014885b2886b73; `firmware/galaxy-os/src/cw/CwDecoderService.cpp` 8a2c29ae72cf38473fe214bd5a26d2fce9093dc9; entfernter alter CW-Header 924bc6c6c38bf6eaa9eccc738b159b921cac7ab6.

## 24.12.2026 – RTTY-Port, zweiter Decoder
- [x] #153 CW Gerätetest durch Andre 00:46 MEZ: "Keine Resets, nix". Bewährter CW-Kern und CW-Worker unangetastet; FT8 ORIGINAL/FFT ausdrücklich geschützt, auch FT4-Kern unverändert.
- [x] ATS MiniDev Referenz `f018c5181657a5199d897a88bc505a9ba48509d3`: `ats-mini/src/rtty/RttyDecoder.h/.cpp` byteidentisch übernommen (Amberwave-derived MIT), Original-Lizenz separat beigelegt; alter unverbundener joaquimorg-RTTY-Kern im bestehenden RTTY-Pfad ersetzt. Bestehende joaquimorg-Lizenz aus Vorsicht erhalten. 6 kHz, auto tone pair FFT, matched filters, ITA2, polarity. Original ATS RTTY-UI/Service/Presets als Referenz. 
- [x] Dedizierter 6kHz/30-Sample RTTY-Worker nach geprüftem CW-Lifecycle, keine gemeinsame GPIO11 Nutzung: CW/FTX/FFT/shared capture inaktiv und WLAN/NetworkWorkers retired, PSRAM für Decoder und Spectrum, on-demand mutex/worker, stop/retire vor Freigabe/WLAN-Rückkehr. Periodischer Idle-Yield; Spectrum nur auf Wunsch, Hann/Nyquist berücksichtigt, Auto-CPU über bestehenden PerformanceManager. Keine Änderung an CW/FTX-Sampling/DSP oder shared AudioCapture. 
- [x] RTTY-Ansicht und 10 ATS-Actions vollständig angeschlossen: BFO AUTO (2210 Hz Ziel, ±250 Hz um Startwert, 18 Hz Totzone, 8 Hz/500 ms) und MANUAL (5 Hz), 45,45 Bd/170 Hz Amateur sowie 50 Bd/450 Hz DWD, NORMAL/REVERSE, Volume, Clear, Reset, Spectrum, Back, Exit. Vorherigen Volume/BFO nach Exit restaurieren; temporäres Volume nicht in NVS speichern. Original Fonts/Geometrie via bereits importierten CW/RTTY-Layout-Renderer, keine CW-Rendereränderung. Tonfrequenzen unter gewählter Polarität werden korrekt angezeigt.
- [x] Zehn Original-RTTY-Presets: fünf Amateur und fünf DWD-KW, 2s hörbare Preview, staged receiver apply/restore nach Galaxy-Ownership. ATS Bandwidth-Index 4 = 3,0 kHz (beide Tabellen identisch), DWD 50 Bd; 147 kHz bleibt wie ATS receiver-only. Expliziter BACK als letzter Preset-Eintrag, damit wie vom Nutzer verlangt jeder Dialog einen Rückweg hat, ohne kompletten Decoder zu verlassen. Direktstart aus Decoder-Menü, globaler Frequenzliste bzw. passender Frequenz wie bisher; FT4/FT8 Priorität bei doppelt belegtem 14080 unverändert, RTTY explizit erreichbar. Galaxy ALL-Band und bestehende Labels/Kategorien/FTX-Preset-Werte unverändert. Hinweis: Der bereits vom Nutzer getestete CW-Preset-Filter ist in Galaxy Choice 0 (500 Hz), während ATS Preset-Index 4 (3 kHz) lautet; nicht unbemerkt am funktionierenden CW ändern.
- [x] ATS RTTY-Testdatei im Referenzrepo nutzt noch die alte 8-kHz-API, daher neue synthetische ITA2 Host-Vektoren für realen 6-kHz-Kern erzeugt: 45,45/170 und 50/450 jeweils beide Polaritäten, RY-Preamble + TEST; in bestehende automatische Hostprüfung eingefügt, CW-Test bleibt bestehen. Kein manueller Build/Test.
- [ ] Automatische CI und Gerätetest: RTTY-Menüs, DWD-/Amateur-Profile, Polarität, BFO, Preview/Back/Commit, Spectrum und mehrfacher Ein-/Ausstieg ohne Resets, WLAN/Volume/BFO zurück; echte Empfangssignale prüfen. Danach NAVTEX. JS8 RX-only danach nach Plan.
- [ ] **Main-Freigabe vom 24.12. 00:48**: Andre möchte nach vollständiger Decoder-Portierung und bestätigten stabilen Gerätetests den Entwicklungsbranch 1:1 nach main übernehmen. Bis diese Bedingungen erfüllt sind, bleibt main ausdrücklich unverändert. Erst dann aktuellen HEAD beider Branches prüfen und die gewünschte 1:1 Übernahme nachvollziehbar sichern/ausführen.
- Basis `0cdb879713009dfa30dc4f94a4f84b5bc43f031a`. Geänderte bisherigen Blobs: `firmware/galaxy-os/galaxy-os.ino` f670edaa66fe3f5235940035ca22d87156f3c061; `firmware/galaxy-os/src/display/DisplayDriver.h` 08a942d185972a609d6f48373b254b9a2a11dcfb; `firmware/galaxy-os/src/display/DisplayDriver.cpp` 47efd5ab39bda9c8048682dd7b8474c5a65059d7; `firmware/galaxy-os/src/menus/MenuModelDefinitions.h` 4b6fcf21b5be5151a01a438d29322774ad3b59e6; `firmware/galaxy-os/src/radio/DecoderFrequencyList.h` c39cb863e531eaf1cc8749d522d46c114711c8a7; `firmware/galaxy-os/tests/menu_model_host_tests.cpp` f77e19ac79910c6d6c60447d083d280fc423b37b; `firmware/galaxy-os/src/digital/rtty/RttyDecoder.cpp` 42ecfc4bf975f81c074b3f92b665b8c3aa725d53; `firmware/galaxy-os/src/digital/rtty/RttyDecoder.h` c72893b1d0f239a09a379da4eeb5ad8f6f90ecf4. ATS Kern: 335c7668c84a65d417b04c957655922d1cdb6f9b, 24b3ff43831bdc919cacb60a037acd42f3194fb4.

## 24.12.2026 – NAVTEX-Port, dritter Decoder
- [x] #154 RTTY-Gerätetest Andre 01:08 MEZ: ebenfalls stabil. Alle vier RTTY-Host-Vektoren sowie CW grün; BIN 2.483.648 Byte. Bestehende CW/RTTY/FTX-Kerne und ihre audio workers unverändert erhalten. 
- [x] ATS MiniDev Referenz `f018c5181657a5199d897a88bc505a9ba48509d3`: `NavtexDecoder.h/.cpp` byteidentisch übernommen (SITOR-B, CCIR 476, 100 Bd, 170 Hz, Soft-Bit-FEC, automatische Polarität/SYNC, Header B1/B2/B3/B4). Original MIT-Lizenz separat beigelegt; vorhandener portierter RTTY-Kern wird nur als Soft-Demodulator instanziiert, keine RTTY-Codeänderung. Dedizierter 6-kHz/GPIO11 Worker nach CW/RTTY-Vorbild: Decoder/512-Zeichen-Textpuffer in PSRAM, bounded lock, vorher Shared-Audio/FFT/Netzworker retirement, kein WLAN parallel, Task stop/retire vor Ressourcendeallokation, zuvor erfasster Amp/Mute-Zustand und WLAN nach Exit wiederhergestellt.
- [x] ATS NAVTEX UI/Fonts/Geometrie, SEARCH/SIGNAL/SYNC/Station/Typ/Serial, fünf Actions Frequenzen / Clear / Reset / Back / Exit, drei Referenzfrequenzen, 2-s-Audiopreview und Commit/Restore. Expliziter BACK im Preset-Dialog nach Andres allgemeiner Rückweganforderung. Globaler Preset-Klick startet NAVTEX; normale HF-Preset-Vorschau bleibt. 
- [x] Besonderheit MF 490/518: ATS USB-Dial 489/517 kHz benötigt echte USB-Demodulation, bisherige Galaxy-Allgemein-SSB-Untergrenze 1800 kHz ist absichtlich unangetastet. Enge separate API RadioCore::tuneNavtexMfUsb ausschließlich exakt 489/517, bestehende SI4735 setBand/SSB-Patch-Methode, keine Patch-/FTX-/TunerDriver-Änderung. Erlaubnis nur während NAVTEX-Ownership; unterhalb 1800 kHz keine generische Vorschau außerhalb des Decoders. Direkte Auswahl öffnet Decoder und stimmt scoped ab. MF Geräte-Empfang noch zu testen. Beim Verlassen von MF muss der letzte gültige normale Radiozustand per ManualTuning::Apply wiederhergestellt sein, bevor weitere Besitzer/WLAN zugelassen werden; HF-Commit darf wie ATS erhalten bleiben. Kein dauerhaftes MF-SSB im normalen Radio, kein willkürliches AM-Label, keine Erweiterung der übrigen SSB-Regeln. Normale Band-/VFO-/Keypad-/FTX-Pfade unverändert. 
- [x] Host-Test aus ATS tools/navtex_test.cpp auf drei deterministische Vektoren reduziert/adaptiert: 20 dB normal, 5 dB invertiert, 0 dB normal, tatsächlicher RTTY-Softdemod + NAVTEX-FEC in gleicher Konfiguration wie Firmware. Header XE42 / NNNN und Nachricht vollständig prüfen. In bestehende automatische Hostprüfung eingebunden; keine manuell gestarteten Tests. 
- [ ] Automatische CI und physischer NAVTEX-Test: UI, alle drei Presets, 489/517 USB wirklich hörbar und 4209 HF, Start/Stop/Preview/Back/Commit und Rückkehr in gültigen normalen Radiozustand, Amp/WLAN, keine Resets, echte SITOR-B-Empfangssignale wenn on air. Falls MF Hardware/Patch nicht mitspielt, anhand Gerätetest gezielt korrigieren, nicht über Dekodierung spekulieren.
- [ ] Nach NAVTEX-Test weitere noch vorhandene ATS-Decoder wie WEFAX separat abgleichen; kein FT8 ORIGINAL/FFT Eingriff. Main erst nach vollständiger vereinbarter Decoder-Portierung und Nutzer-Stabilitätstest, nicht jetzt. JS8 RX-only danach eigenständig MIT.
- Basis `69f74b97fc827a44330b8f81aeaef209902e8654`. Geänderte bisherigen Blobs: `firmware/galaxy-os/galaxy-os.ino` d864f2266c523bc19af706fcb3bef9a8f5f71c88; `firmware/galaxy-os/src/display/DisplayDriver.h` 96e841e62ea93de42f24a10a5601b35ed74cfce5; `firmware/galaxy-os/src/display/DisplayDriver.cpp` a91221321c4f2a79aa11d7a3e526eeb5e45e5032; `firmware/galaxy-os/src/menus/MenuModelDefinitions.h` 11de6a0815572614178dded83f6578272e5686bf; `firmware/galaxy-os/src/radio/DecoderFrequencyList.h` 63264050c972866766aeca745fd994711804912e; `firmware/galaxy-os/tests/menu_model_host_tests.cpp` 5473afee8d64d3f6886bbddcf8db115187e7f0cb; `firmware/galaxy-os/src/radio/RadioCore.cpp` 6135bb693b1328beb3da3a0ff5023b184cfffd42; `firmware/galaxy-os/src/radio/RadioCore.h` ae598aa22e42c3c7075fbe084d5c590592015a8b. ATS Kern 1eb4bb8735a458b56483cdcf9958b4c2ee60914b, c7ebb598660343ab22657d975964d65b1be600b8; Referenz-Hosttest a1dc6ec19a31ab4738f91bdeb45e23706cda167a.

### 24.12.2026 – NAVTEX optischer Feinschliff nach #155
- [x] #155 Gerätetest Andre 01:28: keine Probleme, Foto belegt 0.489 USB-Decoderansicht und überlappende Kopfzeile (kHz / SEARCH SITOR-B 100 Bd / TXT). Echter on-air Empfang noch nicht bestätigt; Bedienung stabil. 
- [x] NAVTEX eigene zweizeilige Kopfzeile: unveränderte große Orbitron-Frequenz, kleinere kHz-Einheit, Status links/rechts neben TXT 000, SITOR-B/Baud bzw. Stations-/Typ-/Serieninfo in zweiter Reihe. Textbreite anhand Fonts gemessen, Font2 bevorzugt, Font0 falls nötig, lange Typnamen innerhalb der Spalte begrenzt. Keine Überlagerung mit Zähler, keine Änderung an Decoder/Worker/Tuner. Gemeinsamer Seitenrenderer erhält optionalen Header-Schalter, Default unverändert für CW und RTTY.
- [ ] Automatische CI und Sichttest (auch längere Stationskennung/Typ). Basis a2c4c84a14f17b5dbc199fa2e434423e0ff8b224 ; Blobs 623d7a29d0967276c53987f88dcba2434703cff3, 43e085763ac4a6a7d0a787dda92e97b1bdebf112. Main vor vollständiger vereinbarter Decoder-Portierung/Tests nicht anfassen.
- [x] Andre 01:29: SEARCH neben kHz entfällt vollständig; WAITING FOR NAVTEX SIGNAL bleibt, SIGNAL/SYNC nur wenn tatsächlicher Empfang/Sync erkannt ist. SITOR-B und 100 Bd als getrennte Zeilen.

## 24.12.2026 – WEFAX (vor Main) und Phys1cs-Korrekturen
- [x] #156 NAVTEX UI CI grün (2.494.176 Byte). Andre 01:31–01:32: WEFAX zusätzlich freigegeben, aber nur wenn Code schlüssig und echte Dekodierung plausibel/prüfbar. Kein bloßer Menüpunkt. Main bleibt bis Abschluss und Nutzer-Gerätetest unverändert. 
- [x] ATS MiniDev Referenz `f018c5181657a5199d897a88bc505a9ba48509d3`: `WefaxDecoder.cpp/.h` und `FmDemod.h` byteidentisch MIT (Quadratur-FM, 6 kHz, IOC 576/120 LPM, 1500/2300 Hz Schwarz/Weiß, automatische 300/450-Hz Start/Stop-Töne, Phasing/Slant, 904-Pixel-Raster, zwei Scanlines pro Zeile, 2400 Zeilen Maximalbild). MIT-Lizenz separat beigelegt. Keine FTX/CW/RTTY/NAVTEX-Kern- oder shared Audio-Änderung.
- [x] Resource-Konzept vor Implementierung geprüft: decoder hält nur Ring/Zeilen (~20 KiB), Service hält exakt ATS 1200×904 Graustufen (1.084.800 Byte) ausschließlich in PSRAM, zusätzlich 256 KiB freie Reserve und Largest-Free-Block-Check. Keine interne RAM-Fallbackallokation, bei Fehler sofort vollständig aufräumen. MemoryManager tracked PSRAM, 8192-Byte 6kHz-Worker nur im WEFAX-Session-Owner nach Retirement anderer Audio/Netzworker, bounded Mutex für einzelne Bildzeilen, UI bounded copy, kein unendliches portMAX_DELAY. Stop/retire vor Ressourcendeallokation/WLAN/Amp-Restore; keine permanente Aufgabe. UI erhält reale Zeilen, Ring begrenzt, fehlende Zeilen gezählt, Stop-Tone-Rows via onEnd trimmen ohne ältere überschriebenen Zeilen zu reaktivieren. Slant-Prefs im eigenen Namespace beim Bestätigen/Exit statt bei jedem Encoderimpuls speichern. CPU über bestehenden PerformanceManager.
- [x] ATS-Ansicht (Orbitron, Font2/Font0, 280×104 Bildfenster, 10-Zeilen-Scroll, Zeilen/Offset/Slant, Status, sichere Header-/Footer-Position), 6 Original-Actions Frequenzen, START FROM HERE, STOP RECEIVING, CLEAR IMAGE, SLANT CORRECTION (±25 ppm), EXIT WEFAX plus BACK gemäß Andres allgemeiner Rückweganforderung. 16 originale WEFAX-USB-Presets inkl. BFO-Offsets und exakte Labels, bestehende Kategorie-Offsets/andere Presets unangetastet. 2s Preview/Commit/Rollback via ManualTuning; bei Frequenzwechsel aktuelle Fax-Aufzeichnung stoppen, voriges Bild erhalten bis Commit, dann Clear. Neuen echten WEFAX-Menüeintrag hinzugefügt, FT8-IDs/Reihenfolge/Pfade unverändert.
- [x] Synthetische WEFAX-Hosttests erstellt, da Referenz tools/wefax_test.cpp nicht im Baum gefunden: FM-Audio 6 kHz mit vier bekannten Graustufen (1500–2300 Hz), echte Decoderzeilen prüfen (Sollwerte 0/85/170/255), zusätzlich automatische Starttone/Phasing/Image/Stop und Bildkontrast. In bestehende automatische Hostprüfung eingefügt, Gerätetest nicht behaupten. 
- [x] Andres Phys1cs-Bilder 01:34–01:38: alte Sidebar-Komprimierung bei Ziffernedit aus, große Frequenz/Position und FREQUENCY konstant, Ziffernhighlight bleibt. Phys1csText alignment 1 = rechtsbündig, Footer dadurch links rausgezeichnet; 0 = mittig, 306px Text-Grenze bleibt. Titel MINI-OS → GALAXY OS. kDefault Phys1cs für frische Installation und ungültige Auswahl, bestehende gültige saved layout IDs bleiben, alte erkannte Migrationen unverändert. Host-Test neue Default/normalize-Logik. Sonstige Layouts und decoder engines unverändert.
- [ ] Automatische CI (echte Bildrekonstruktion nachweisen; bei Testfehler Ursache untersuchen, keinen Fake-Test), WEFAX-Gerätetest: öffnen/mehrfach schließen, PSRAM-Guard, Presets, Scroll, Start/Stop/Clear/Slant, Audio/WLAN-Restore, echter Faxempfang später; Phys1cs-Auswahl/Footertitel/Default Sichttest. Wenn WEFAX nicht schlüssig/stabil, nicht blind ausrollen, Blocker melden. Main erst nach bestätigten vollständigen Gerätetests. Kein Boot/8 MB/Partition/3,5 MiB-Limit/FT8 ORIGINAL/FFT Änderung. JS8 RX-only danach eigener Plan. 
- Basis b119cf7ee951b23951359cc558b2ad5f19e9e45f. Geänderte vorhandene Blobs: `firmware/galaxy-os/galaxy-os.ino` c1d1c6f5b64fa623efeaa95eca23a205157095f6; `firmware/galaxy-os/src/display/DisplayDriver.h` a956e081a896f6e476af3d30902c6e2be104d177; `firmware/galaxy-os/src/display/DisplayDriver.cpp` 955282d000874adec1dec3b7d6c3853ed5a2c912; `firmware/galaxy-os/src/menus/MenuModelDefinitions.h` d978c0d8a72c73b06fe0747db990ef8714cdb873; `firmware/galaxy-os/src/menus/MenuModelIds.h` 605b0c08290e385a301849e89c86f49b7d71e17d; `firmware/galaxy-os/src/radio/DecoderFrequencyList.h` 1059c229aa797fdb94024c0f20b838deffc51395; `firmware/galaxy-os/tests/menu_model_host_tests.cpp` 6116bd6e5b48ca7539bf507cd3727334767794ad; `firmware/galaxy-os/src/display/ats/Layout-Phys1cs.h` 8585288dc3cfe467127102e768da47c7a889e1c3; `firmware/galaxy-os/src/display/ats/AtsLayoutCatalog.h` 8d8fcbe57228983cf5aa9357ef797ff52f4669f2. ATS Kern 9f267cf84e392d09a7d1916c3bc3a5858aba8d8b, 746da702d470e96dc9107b022eb58e0d83d8bb1f, 6d3c63b0df4dea9b3bfd6e6537aa0c1aefc54df9.

- [x] #157 Run 51475173138 rot vor Host-Test-Ausführung: veralteter static_assert Menügröße 7 (jetzt 8 durch ausdrücklich gewünschten WEFAX-Eintrag). Nur Assertion auf tatsächliche Menügröße angepasst; eigentlicher DSP-Test unverändert. Basis 5f317b81d28d1c02f69c8b441db5fe65ff867c35, MenuModelDefinitions Blob 2c151e2f100f85157e86519b574e795aeb890de7.


## 24.12.2026 – Decoder-Lautstärke ohne erzwungenen Sprung

- [x] Nutzer-Härtetest meldet laute Starts. Tatsächlicher Codepfad CW und RTTY setzte jede Lautstärke unter 50 zwangsweise auf 50/63. Entfernt; der aktuelle Systemwert bleibt beim Start unverändert, auch bei 0. Bewusste temporäre Lautstärkeanpassung im Actions-Menü und Restore des Einstiegswerts bleiben erhalten.
- [x] NAVTEX/WEFAX änderten den Lautstärkewert schon nicht, erzwangen aber Entstummen. Wie bestehender FT8-Pfad wird der Verstärker für die Session bereitgestellt, dabei der vorherige Stumm-/Hörzustand respektiert. CW/RTTY/NAVTEX/WEFAX Preview stellt ursprünglichen Audioausgabezustand statt zwangsweise Entstummen wieder her. Kein Start-/Preview-Boost, kein neuer Worker, kein Eingriff in ADC/Decoder/DSP/FT8 oder Tuner-Treibercode. Die Dekodierleistung bei sehr leiser Lautstärke ist am Gerät zu prüfen, keine künstliche Verstärkung hinzugefügt.
- [ ] Automatischer Build und Gerätetest: Start mit niedrigem Lautstärkewert, alle sechs Decoder/Presets, keine Pegelsprünge oder unerwartetes Entstummen; manuelle Lautstärke und Restore. Basis 68518c30ca5f51746389e649950ee788b1fb77b4. Vorherige Blobs: `firmware/galaxy-os/src/cw/CwSession.h` bd2cddf3952bff24852bed3f586a89ddd0e4a51a; `firmware/galaxy-os/src/digital/rtty/RttySession.h` 2350a44563ef5dabc40630c10e9651e2869b238e; `firmware/galaxy-os/src/digital/navtex/NavtexSession.h` 423588a2133f9bb0cb42d554cb8e1ea1d789e845; `firmware/galaxy-os/src/digital/wefax/WefaxSession.h` 3dee9ee1c1408b81114cbe8384b3221aa83dd2eb; `firmware/galaxy-os/galaxy-os.ino` 8d05017b4f87b292c9ea2fb419ce71d7b8db4e58; `docs/DECODER_MIGRATION_PLAN.md` 5aa3f33a0dfb79f39fa84356e8dd6673fe634b48.


## 24.12.2026 – JS8 RX begonnen (separat)

- [x] Nutzer möchte reinen JS8-Empfang. MIT-Basis wiederhergestellt und host-only Test an offizieller Aufnahme eingerichtet, noch keine produktive JS8-Anzeige. Lizenzgrenze und tatsächlicher Status: [JS8_RX_IMPLEMENTATION.md](JS8_RX_IMPLEMENTATION.md). FT8/FT4 und alle übrigen Decoder unangetastet.

- [x] JS8 RX: separater host-only Directed-Parser aus offiziell MIT-neulizenziertem JSC (Lizenz unverändert mitgeliefert). Original-WAV-Test auf Rufzeichen, Command und SNR erweitert; FEC und Firmware-Integration bleiben offen. Details: [JS8_RX_IMPLEMENTATION.md](JS8_RX_IMPLEMENTATION.md).

- [x] JS8 RX: eigene breite FFT-Kandidatensuche mit fester Workspace-Obergrenze und zweiter offizieller WAV-Referenz hinzugefügt. Nur Hosttest, kein Hardware-Worker. [Details](JS8_RX_IMPLEMENTATION.md).

- [x] JS8 RX: mathematisch rekonstruierte vollständige LDPC-Relation, unabhängige Black-Box-Ausgaben als Testvektoren, echte FEC+CRC-Prüfung und Fehlerkorrektur im Hosttest ergänzt. Kein GPL-Code eingebunden, keine aktive Firmwarefunktion. [Provenienz und Tests](JS8_RX_IMPLEMENTATION.md).

- [x] JS8 RX: MIT-Kompressions-/Huffman-Parser mit vollständigem getrenntem Wörterbuchpaket. Hosttest verifiziert komprimierten Klartext aus Original-WAV. LittleFS-/Worker-Integration und zusätzliche Framearten noch offen.

- [x] JS8: gemeinsamer RX-Pipeline und HB/CQ/Compound, LittleFS-Adapter mit Recovery-Speicherreserve, Preset-Liste; Kerne für ESP32 mitkompiliert. Decoder noch nicht im Menü instanziiert. Geräte-Worker und UI folgen nach CI.

- [x] JS8 NORMAL RX-Gerätesession, eigener Worker, unveränderter gemeinsamer AudioCaptureService, Presets und Wörterbuch-Backend verbunden. CI und Hardwaretest noch offen, keine TX-Funktion. [Details](JS8_RX_IMPLEMENTATION.md).

- [x] JS8 NORMAL #177 CI grün, Gerätefoto bestätigt JSC READY. Empfang noch unbestätigt. Gerätefeedback: Header-Feinschliff und 2-s-Actions-Frequenzvorschau als nächstes Dev-Paket; Details in [JS8 RX](JS8_RX_IMPLEMENTATION.md). Keine Änderung an FT8/anderen Decodern.

- [x] #178 CI grün; JS8 SLOW und MODE-Untermenü als nächstes Testpaket. Keine Änderung der anderen Decoder. Siehe [JS8 RX](JS8_RX_IMPLEMENTATION.md).
