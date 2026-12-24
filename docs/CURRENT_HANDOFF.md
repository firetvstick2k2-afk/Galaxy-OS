> **Aktualitätshinweis (22.12.2026):** Dieses Dokument enthält historische Mini_OS-/Actions-/Commit-Angaben und ist nicht mehr die maßgebliche Einstiegshilfe. Für den aktuellen Repository- und Arbeitsstand gilt ausschließlich [NEXT_SESSION_HANDOFF.md](NEXT_SESSION_HANDOFF.md). Der verifizierte Arbeitsbranch ist `dev/first-build-preparation` im Repository `firetvstick2k2-afk/Galaxy-OS`; vor jeder Änderung HEAD und Datei-SHAs erneut abrufen. Historische Abschnitte darunter bleiben als Verlauf erhalten und dürfen nicht als aktueller Build- oder Branchstatus interpretiert werden.

# Aktuelle Übergabe – Mini_OS Memorymanagement & Startup-Audit

**Stand:** 22.12.2026 (aktualisiert nach Run #168)  
**Repository:** https://github.com/firetvstick2k2-afk/Galaxy-OS  
**Arbeitsbranch:** `dev/first-build-preparation`  
**Letzter GALAXY-OS-Code-Commit:** `963bb9d51d5719221d7dbe6b201affc7742bba47`  
**Commit:** `fix(ftx-ui): enlarge decoder action menu typography`  
**Letzter Dokumentations-Commit vor dieser Aktualisierung:** `33de9944cf7c331a4216b3277ceec14b663e8cc1`

> Dieses Dokument ist die aktuelle Einstiegshilfe für einen neuen Chat. Bei Abweichungen zwischen älteren Übergaben und diesem Dokument gilt der neuere, durch GitHub verifizierte Stand. Vor jeder weiteren Änderung Branch, HEAD, Dateiinhalt und Blob-SHA erneut abrufen.

---

## 1. Verbindliche Arbeitsregeln

- [x] Ausschließlich Branch `dev/first-build-preparation` bearbeiten.
- [x] `main` niemals verändern, außer der Nutzer sagt ausdrücklich: **„Please Main überschreiben“**.
- [x] Vor jeder Dateiänderung den vollständigen aktuellen Dateiinhalt und den aktuellen Blob-SHA von GitHub abrufen.
- [x] Änderungen mit genau diesem aktuellen Blob-SHA durchführen.
- [x] Jeden erledigten Schritt, offene Aufgaben, Fehler, Korrekturen und neue Ideen in passenden `.md`-Dateien dokumentieren.
- [x] Erledigte Punkte mit `[x]`, offene Punkte mit `[ ]` markieren.
- [x] Kleine, logisch getrennte Commits verwenden.
- [x] Ausschließlich das primäre GitHub-Konto `firetvstick2k2-afk` verwenden (Link-ID `link_6af0594eadd081918bb824402ed84c2a`). Konto `13HN2709` nicht verwenden.
- [x] ATS-Referenzrepository `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, nur lesend verwenden.
- [x] GitHub Actions/Builds niemals manuell starten oder dispatchen. Firmware-Pushes lösen den eingerichteten automatischen Workflow aus; reine Dokumentations-Commits lösen laut Workflow-Pfadfilter keinen Compile-Run aus.
- [x] Keine Build-, Test- oder Hardware-Erfolge behaupten, ohne den konkreten Run bzw. Test tatsächlich geprüft zu haben.
- [x] Kein Flashen durch den Assistenten. Nutzer führt eigene Builds und Hardwaretests aus.

## 2. Projektziel und aktueller Fokus

Aktueller Fokus ist die kontrollierte Vorbereitung des ATS Mini / Mini_OS durch **Memorymanagement, RAM-/PSRAM-/Heap-/Stack-Optimierung und sicheren Lebenszyklus nicht zeitkritischer Hintergrunddienste**.

Leitgedanke des Nutzers:

> Beim Start keine Worker, Dienste oder Ressourcen unnötig im RAM reservieren. Optionale Funktionen sollen möglichst erst bei tatsächlichem Bedarf aktiviert werden und nach Ende des Bedarfs sicher freigeben, sofern keine begründete Notwendigkeit für residenten Zustand besteht.

Dabei gilt:
- Stabilität und nachvollziehbare Lebenszyklen vor maximaler RAM-Ersparnis.
- Keine spekulativen Optimierungen ohne konkreten Befund.
- Keine Task-Stack-Größen reduzieren, bevor echte High-Water-Messwerte vorliegen.
- Decoder-Portierung und geschützte Echtzeitpfade sind nicht Teil dieses Startup-/Memory-Abschluss-Gates.
- Hardwaretests erst anfordern, wenn die übrige statische Prüfung abgeschlossen und der relevante Compile-Stand erfolgreich verifiziert ist.

## 3. Harte Schutzbereiche – nicht verändern

### Decoder / Audio / DSP
Keine Änderungen an:
- FT8/FT4 (FTX), CW, RTTY und zukünftigen NAVTEX-/WEFAX-Decodern.
- Shared AudioCaptureService, Decoder-Queues, Mutexen, Completion-Synchronisierung und DSP-/PSRAM-Allokationen.
- Timing-sensitiven Signal-, FFT- und Waterfall-Pfaden.
- Decoder-Worker-Instrumentierung oder Decoder-Stackgrößen.

FT8 und FT4 sind bereits integriert. CW/RTTY und spätere Decoder-Portierungen bleiben eigenständige, nachgelagerte Themen und blockieren nicht den Abschluss des nicht-decoderbezogenen Startup-Audits.

### Boot / Partition / DualBoot
- Keine Änderungen an Bootloader, Recovery, DualBoot-Manager, Partitionstabelle, Flash-Offsets, Slotgrößen oder Flash-Konfiguration.
- `FlashSize=8M` bleibt unverändert.
- App-Slot-Grenze bleibt 3.670.016 Byte (3584 KB).
- Die bestehende Partitionierung wird als Nutzerentscheidung akzeptiert und nicht erneut umgebaut.

## 4. Aktueller Actions-Stand

Actions-Übersicht des Branches:
https://github.com/firetvstick2k2-afk/Mini_OS/actions?query=branch%3Adev%2Ffirst-build-preparation

**Immer die Übersicht öffnen und den neuesten Run oben prüfen.** Branch, Commit-SHA, Commit-Nachricht, Workflow-/Job-Ergebnis und Compile-/Artifact-Schritte kontrollieren. Bei mehreren Runs für denselben Commit den neuesten relevanten abgeschlossenen Run nennen und ältere Zwischenfehler unterscheiden.

### Letzter bekannter Stand

- **Run #148** – https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50906670989
  - Commit: `d6e9629fec00eb4934979b987af88b298e9dacc6`
  - Nachricht: `fix(build): include BootDiagnostics in StationLogo worker`
  - Status: **completed / success** (am 21.12.2026 verifiziert).
  - Job `Compile-only / esp32s3-ospi`: **success**.
  - Schritte `Compile Galaxy OS scaffold`, App-Slot-Limitprüfung, Firmware-Binary-Vorbereitung und Artifact-Upload: **success**.
  - Es wurde kein Flashvorgang ausgeführt.
- **Run #147** – https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50904159749
  - Commit: `26c4e8d07a07069aca3f9a091e15c80fd7a5c99d`
  - Ergebnis: **failure**.
  - Nachgewiesener Compilerfehler in `StationLogoClient.cpp`: `BootDiagnostics has not been declared` beim neuen Stack-Watermark-Log.
- **Run #146** – https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50903893018
  - Commit: `2ab0354cc04574bbb09675ecc9336c198e2ec368`
  - Ergebnis: **failure**. Der konkrete Fehler wurde im aktuellen Ablauf durch den nachfolgenden Run #147-Log genauer eingegrenzt; nicht pauschal als zusätzlicher unabhängiger Fehler werten.
- **Run #145** – https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50903885194
  - Weather-Stackdiagnose, **success**.
- **Run #144** – https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50903878191
  - News-Stackdiagnose, **success**.

### Korrektur zu Run #147

- [x] Vollständiges Log von Run #147 geprüft.
- [x] Fehlerursache festgestellt: `StationLogoClient.cpp` verwendete `BootDiagnostics::printf()`, ohne `../system/BootDiagnostics.h` einzubinden.
- [x] Aktuellen vollständigen Quelltext und Blob-SHA vor Änderung abgerufen.
- [x] Fehlenden direkten Include ergänzt.
- [x] Korrektur committed als `d6e9629fec00eb4934979b987af88b298e9dacc6`.
- [x] Run #148 vollständig geprüft: `completed / success`.
- [x] Compile-Job, Sketch-Compile, App-Slot-Limitprüfung, Firmware-Binary-Vorbereitung und Artifact-Upload erfolgreich.
- [x] MEM-16/MEM-17 Compile-Verifikation nach Run #148 abgeschlossen.
- [ ] Hardwaremesswerte für Stack-High-Water und RAM-Verhalten erfassen, sobald das statische Audit abgeschlossen ist.

**Wichtig:** Die Korrektur ändert keinen Task-Lifecycle, keine Stackgröße und keine Decoder-/Audiofunktion. Sie ergänzt ausschließlich die fehlende Deklaration.

## 5. Memorymanagement – erledigte Arbeiten

### MEM-08 – StationLogo-Mutex lazy
- [x] Eager `stationLogoClient.begin()` aus Setup entfernt.
- [x] Mutex wird bei tatsächlicher Aktivierung des Logo-Layouts angelegt.
- [x] Fehler bei Mutex-Allokation führt zu sicherem Nicht-Aktivieren und späterem Retry.
- [x] Nicht mehr benötigter Logo-RAM wird beim Deaktivieren freigegeben.
- [x] Run #137 war erfolgreich.
- [x] In `MEMORY_MANAGEMENT_AUDIT.md` und `BACKGROUND_TASK_AUDIT.md` dokumentiert.

### MEM-09 – Weather-/News-HTTP-Speicher
- [x] Weather-HTTP-Antworten begrenzt, auch bei unbekannter/chunked Content-Length.
- [x] Abbruch bei Überschreiten der Grenze von 65.535 Byte.
- [x] News-RSS-Verarbeitung nutzt bereits begrenzteren Stream-/Parser-Pfad.
- [x] Compilerproblem um `String::capacity()` durch eigenes `reservedCapacity_`-Tracking behoben.
- [ ] Laufzeitmessungen auf Hardware auswerten.

### MEM-10 – Worker Completion Synchronization
- [x] WeatherService und NewsService besitzen kooperative Stop-Anforderung und Completion-Wartepfad.
- [x] Beide Worker erhalten Stop-Anforderung, danach wird auf tatsächliches Ende gewartet.
- [x] Kein erzwungenes externes Task-Löschen.
- [x] Run #122 war erfolgreich.
- [ ] Auf Hardware DNS-/TLS-/HTTP-Stop-Latenz und Suspend/Resume testen.

### MEM-11 – News-Konfiguration nur einmal halten
- [x] Doppelte persistente URL-Konfiguration in WifiClient entfernt.
- [x] NewsService ist zentrale Konfigurationsquelle.
- [x] Web-Einstellungen lesen Snapshot bei Bedarf und schreiben direkt in den Service.
- [x] Run #139 erfolgreich.

### MEM-12 – FileManager Entry-Tabelle lazy
- [x] Globale feste Entry-Tabelle durch nullable Pointer ersetzt.
- [x] Tabelle wird erst beim Öffnen des FileManagers über MemoryManager allokiert.
- [x] Beim Verlassen der Seite nach dem Rendern freigegeben.
- [x] Fehlerpfad und leere Anzeige bei Allokationsfehler abgesichert.
- [x] Run #140 erfolgreich.
- [ ] Tatsächliche ABI-Größe und Heap-Differenz auf Zielhardware messen.

### MEM-13 – News Snapshot lazy
- [x] Snapshot wird erst beim Start des NewsService dynamisch allokiert.
- [x] Snapshot bleibt über kooperative Worker-Stopps erhalten, um Headlines als stale anzeigen zu können.
- [x] Bei Task-Erstellungsfehler nach frischer Allokation wird der Speicher freigegeben.
- [x] Run #143 erfolgreich.
- [ ] Laufzeitwerte und tatsächlichen RAM-Vorteil auf Hardware erfassen.

### MEM-14 – MemoryManager Diagnose-Footprint
- [x] Tracker verwendet feste statische Tabellen (64 Allocation Records, 12 Module Records).
- [x] Keine zusätzliche Heap-Allokation oder Task-Erzeugung für diese Tabellen beim Boot.
- [x] Bei vollem Tracker wird eine neue Allokation nicht ungetrackt weitergegeben.
- [ ] Exakten statischen Footprint mit Zieltoolchain messen.
- [ ] Tracker-Peaks/Overflow auf Hardware beobachten; Tabellen nicht ohne Messdaten verkleinern.

### MEM-15 – Weather Snapshot
- [x] Snapshot bleibt bewusst eingebettet: kleiner Zustand mit aktuellen Werten und fünf Tagesübersichten.
- [x] Weather-Worker startet nur bei gültiger Konfiguration und verfügbaren Datendiensten.
- [x] Dynamische Allokation wäre für die kleine Struktur zusätzliche Lifetime-/Fehlerkomplexität.
- [ ] ABI-Größe und Stack-High-Water auf Hardware messen.

### MEM-16 – Worker Stack High-Water Diagnostik
- [x] News-Worker misst Stack-High-Water nach Aktualisierungszyklus und beim kooperativen Stop.
- [x] Weather-Worker misst nach vollständigem Abruf und beim Stop.
- [x] StationLogo misst nach Lookup.
- [x] Messungen erfolgen im jeweiligen Worker-Kontext.
- [x] Rohwert wird als `high_water_raw` ausgegeben; Einheiten nicht ungeprüft als Bytes interpretieren.
- [x] News Run #144 erfolgreich.
- [x] Weather Run #145 erfolgreich.
- [x] StationLogo-Diagnostik und Gesamt-Compile-Stand durch Run #148 verifiziert.
- [ ] Auf Hardware echte High-Water-Rohwerte unter repräsentativer Last erfassen.
- [ ] Erst echte Messwerte sammeln, dann mögliche Stackgrößen bewerten.

### MEM-17 – BootDiagnostics Mutex lazy
- [x] `begin(false)` legt keinen persistenten Logging-Mutex mehr an.
- [x] Späteres `setEnabled(true)` legt den Mutex bei Bedarf an und kann nach Allokationsfehler erneut versuchen.
- [x] Deaktivieren ohne zuvor erzeugten Mutex ist sicher.
- [x] Bestehender Mutex wird nicht während möglicher paralleler Nutzung gelöscht.
- [x] Compile-Verifikation nach Korrektur in Run #148 erfolgreich.
- [ ] Auf Hardware deaktivierten Start und späteres Aktivieren des persistenten Logs testen.

### MEM-18 – Weather No-Location Gate
- [x] Geprüft: `hasConfiguredLocation()` wird vor Semaphore- und Task-Allokation ausgewertet.
- [x] Ohne Postleitzahl wird kein Weather-Worker und kein 12.288-Byte-Task-Stack erzeugt.
- [x] Gültige Einstellungen setzen den Gate-Status zurück und ermöglichen späteren Start.
- [x] Kein Quellcodeeingriff erforderlich; anfängliche Vermutung wurde durch Call-Path-Prüfung widerlegt.

## 6. Aktueller Startup-/Worker-Befund

- [x] Wi-Fi startet nicht unconditionally beim Setup; `ensureStarted()` wird erst durch Bedarf/Funktion aufgerufen.
- [x] News und Weather starten nur bei verbundenem Netzwerk, freigegebenen Datendiensten und gültiger Konfiguration.
- [x] TCP-Remote-Listener und mDNS sind bedarfs-/netzwerkabhängig; keine eigene permanente Anwendungstask für den Listener gefunden.
- [x] EiBi-Download nur bei expliziter Anforderung.
- [x] SNTP wird über ClockService bei verfügbarem Netzwerk gesteuert, nicht als eigener Setup-Worker.
- [x] StationLogo ist eine One-shot-Task, kein dauerhafter Worker; Remote-Lookup nur bei bestehender Wi-Fi-Verbindung.
- [x] FileManager-Tabelle und News-Snapshot werden bedarfsabhängig allokiert.
- [ ] Weitere nicht-decoderbezogene globale Puffer und Startup-Ressourcen mit konkretem Nutzen-/Lebensdauerbefund prüfen.
- [ ] Für jeden verbleibenden optionalen Worker festhalten: Startgrund, Zeitpunkt, Dependencies, Stack-/Queue-/RAM-Bedarf, Stop-Bedingung, Freigabe und Restart-Verhalten.

## 7. Nächste konkrete Schritte im neuen Chat

1. [x] Run #148 geprüft: Branch, Commit-SHA, Status, Compile-Job und relevante Compile-/Artifact-Schritte sind erfolgreich.
2. [x] MEM-16/MEM-17 Compile-Verifikation in den Audit-Dokumenten aktualisiert.
3. [ ] Nicht-decoderbezogene Startup-Allokationen und globale Puffer weiter statisch prüfen; in kleinen Batches vorgehen.
4. [ ] Keine Änderungen ohne konkreten Befund. Keine Stackreduktion ohne echte Messwerte.
5. [ ] Wenn die statische Prüfung vollständig ist, eine geordnete Hardware-Test-Checkliste vorbereiten. Nutzer führt Tests selbst durch.
6. [ ] Alle Ergebnisse, offenen Punkte und neue Ideen unmittelbar in den passenden Markdown-Dateien festhalten.

### Hardwaretest-Gate

Der kontrollierte Kaltstart-/Idle-Basistest ist nach dem dokumentierten Startup-Review und Run #148 freigegeben. Weitergehende Last-, Decoder-, Netzwerk- und Stacktests bleiben bis zur Auswertung des Baseline-Logs gestaffelt.

## 8. Relevante Dokumente

- `docs/CURRENT_HANDOFF.md` – diese aktuelle Übergabe.
- `docs/MEMORY_MANAGEMENT_AUDIT.md` – MEM-01 bis MEM-18 und RAM-/Heap-Befunde.
- `docs/BACKGROUND_TASK_AUDIT.md` – Worker-Inventar, Lifecycle und Startup-Gates.
- `docs/BUILD_FAILURES.md` – historische Compilefehler und Korrekturen.
- `docs/COMPILE_AND_FLASH_SAFETY.md` – Build-/Flash-Schutzregeln.
- `docs/PARTITIONS_AND_BOOT.md` – unveränderte Partition-/Boot-Vorgaben.
- `docs/PHASE1_HANDOVER.md` – ältere Projekt-/FTX-Übergabe; ältere Abschnitte nicht als aktuellen Memory-Audit-Status missverstehen.
- `docs/IMPLEMENTATION_SEQUENCE.md` – übergeordnete Reihenfolge der Implementierung.

## 9. Verbindlicher Arbeitsstil

Der Nutzer möchte in kleinen, nachvollziehbaren Schritten gemeinsam entwickeln. Bei GitHub-Arbeiten wird jeder Schritt dokumentiert; erledigte Punkte werden abgehakt, offene Aufgaben bleiben sichtbar und neue Ideen werden ebenfalls festgehalten. Keine unnötigen Rückfragen zu bereits dokumentierten Regeln. Qualität und Stabilität stehen vor Tempo.

**Leitsatz:** „Das Bessere gewinnt.“


## 10. Hardwaretest – Baseline-Boot freigegeben (21.12.2026)

### Statischer Abschlussblock vor dem ersten Gerätetest

- [x] Aktuellen Branch und die maßgeblichen Audit-Dokumente erneut von GitHub gelesen.
- [x] Hauptsketch galaxy-os.ino auf oberster Ebene inventarisiert (globale Service-Objekte, feste Zustände und Puffer); Setup-/Loop-Einstieg geprüft.
- [x] Setup-Reihenfolge geprüft: Storage/Settings, BootDiagnostics, MemoryManager, EiBi/FileManager, Display, Radio, danach verdrahtete und zunächst deaktivierte WLAN-Dienste.
- [x] WLAN-Bootpfad geprüft: WifiClient::begin() lädt Konfiguration und registriert Events, hält started_ = false; WLAN/AP/Webserver/mDNS werden erst bei Bedarf aktiviert.
- [x] Clock/SNTP bleibt bis zur verfügbaren WLAN-Verbindung aus; EiBi-Download wird nur explizit angefordert.
- [x] FileManager-Entry-Tabelle bleibt lazy und wird beim Verlassen freigegeben.
- [x] Verbliebene feste Puffer/Objekte klassifiziert. Keine weitere sichere, evidenzbasierte Änderung vor dem Basistest gefunden.
- [x] Keine Quellcodeänderung vorgenommen. Keine Decoder-, Audio-, DSP-, FFT-/Waterfall-, Boot-, Partition- oder Flash-Konfiguration verändert.

### Bewusste Resident-Ressourcen – derzeit nicht anfassen

- FmAudioFftService: feste Sample-Ring-/Waterfall-/Smoothing-Puffer; funktional und zeitkritisch. Nicht für einen schnellen Vorabtest umbauen.
- DisplayDriver: eigener 64×64 FFT-Renderpuffer sowie LovyanGFX-Geräte-/Sprite-Zustand; Rendering-/Timing-Risiko bei einer Lazy-Allokationsänderung.
- FtxUiState und Decoderzustände: Decoderbereich bleibt außerhalb dieses Optimierungsblocks.
- WifiClient, TcpRemoteService und EiBiService: begrenzte feste Konfigurations-/Zeilenpuffer und Framework-Objekte; Dienste werden bereits bedarfsabhängig gestartet. Kein belegter Vorteil, der das Risiko einer Objekt-Lifetime-Änderung rechtfertigt.
- Radio, Display, Encoder und grundlegende UI-Modelle sind Kernfunktionen und bleiben resident.

### Hardwaretest-Gate

Der erste Hardwaretest darf jetzt als kontrollierter Boot-/Idle-Basistest stattfinden. Er ist ausdrücklich noch kein vollständiger Stabilitäts-, Decoder- oder Lasttest.

1. [ ] Nutzer erstellt/flasht den eigenen Build; Assistent führt keinen Flashvorgang aus.
2. [ ] Seriellen Monitor mit 115200 Baud öffnen und vollständigen Kaltstart ab Beginn mitschneiden.
3. [ ] Bootmeldungen sichern: Reset-Grund, Storage-/Settings-Status, Display-/Radio-Initialisierung, MEM-Snapshots und setup complete.
4. [ ] Nach dem Start mindestens 30–60 Sekunden im Radio-Hauptbildschirm im Leerlauf beobachten.
5. [ ] Freien Heap, größten freien Block und Minimum-Free aus Boot-/15-Sekunden-Logs notieren; TRACKED ausdrücklich nicht als gesamten RAM-Verbrauch interpretieren.
6. [ ] Prüfen, ob Radio und Display bereit sind, ob unerwartete Neustarts/Watchdogs auftreten und ob WLAN beim Boot tatsächlich deferred bleibt.
7. [ ] Log hier bereitstellen; erst danach gezielte WLAN-/Suspend-/Resume- und Funktionsprüfungen planen.

Wichtig: Für den Basistest keine Stackgrößen reduzieren und keine Decoder-/FTX-/FFT-Last erzwingen. Offene Runtime-Messungen (Stack-HWM, Netzwerk-Stop-Latenz, Heap-Peaks und reale Taskliste) bleiben offen und werden anhand echter Gerätelogdaten ausgewertet.

### Dokumentationsregel für den Gerätetest

Jeder Testlauf erhält Datum/Uhrzeit, Build-/Commit-SHA, Board-/Hardwarevariante, Testschritte, vollständiges Log, beobachtetes Ergebnis und offene Auffälligkeiten. Neue Ideen aus dem Test werden als eigene offene Punkte notiert, nicht nebenbei ungeprüft umgesetzt.


## GALAXY OS – Bootbranding und Splash-Vorbereitung (21.12.2026)

- [x] Projektname und Bootbranding festgelegt: **GALAXY OS**.
- [x] Claim festgelegt: **Born from Zero. Built for the Future.**
- [x] Visuelle Richtung festgelegt: Deep Space, Satellitenschüsseln, Electric Royal Blue/Neonblau, keine Cyan-/Türkis-Akzente.
- [x] Bootgrafik für das ATS-Mini-Panel auf 320 × 170 Pixel vorbereitet; PNG-Original und RGB565 Little Endian Export lokal bereitgestellt.
- [x] Zielverzeichnis in korrekter Kleinschreibung angelegt: `firmware/galaxy-os/assets/` (über `.gitkeep`, da Git leere Verzeichnisse nicht versioniert).
- [x] Nutzer-Upload geprüft: `firmware/galaxy-os/assets/galaxy_os_boot_320x170_rgb565_le.bin` liegt auf `dev/first-build-preparation`; Dateigröße exakt 108.800 Bytes (320 × 170 RGB565, 2 Bytes/Pixel). Blob-SHA: `5a227b9c5457f2454b1a4d4892f7ff69ad749c49`.
- [x] Upload-Pfad und Dateigröße geprüft.
- [x] RGB565-Bild in `src/display/GalaxyOsBootImage.h` als konstante Firmware-Ressource eingebettet (320 × 170, 54.400 RGB565-Pixel, 108.800 Byte); keine Laufzeitdatei aus LittleFS und keine Heap-Kopie.
- [x] `DisplayDriver::showBootSplash()` ergänzt: Bild wird direkt auf das 320 × 170 Panel gezeichnet, `CLICK TO START` erscheint mittig am unteren Rand.
- [x] Bootpause am Ende von `setup()` aktiviert, nachdem Storage, Display, Radio und die bestehenden Dienste initialisiert wurden.
- [x] Encoder-ShortPress als Startsignal integriert; Drehbewegungen während der Bootpause werden verworfen.
- [x] Haupt-UI-Rendering bleibt während der Bootpause ausgesetzt; der reguläre `loop()` läuft weiter, einschließlich Speicher-, WLAN-, News-, Wetter-, Uhr- und EiBi-Service-Updates.
- [x] Kein automatischer Timeout; der Splash bleibt bis zum bewussten kurzen Encoder-Klick sichtbar.
- [ ] Build/Link-Verifikation und Flash-Größenprüfung durch den regulären, commit-getriggerten Workflow abwarten; keine Actions manuell starten.
- [ ] Auf Hardware prüfen: Bildausrichtung/Farben, Lesbarkeit und Position von `CLICK TO START`, ShortPress-Erkennung und Übergang zur Hauptoberfläche.
- [ ] Sicherstellen, dass der Dual-Boot-Manager weiterhin `GALAXY OS` / `1.0` anzeigt.

**Sicherheits-/Scope-Hinweis:** Die Originaldatei bleibt unter `assets/` erhalten; die Firmware verwendet die konstante Header-Ressource. Die bestehende Verzeichnisstruktur `firmware/galaxy-os/Assets/` (Großschreibung) wurde nicht verändert. Bootloader, Partitionen, Slot-Offsets und Flash-Konfiguration bleiben unangetastet. Der Code ist committed, aber noch nicht build- oder hardwareverifiziert.

- [x] Nutzer-Upload geprüft: `firmware/galaxy-os/assets/galaxy_os_boot_320x170_rgb565_le.bin` liegt auf `dev/first-build-preparation`; Dateigröße exakt 108.800 Bytes (320 × 170 RGB565, 2 Bytes/Pixel). Blob-SHA: `5a227b9c5457f2454b1a4d4892f7ff69ad749c49`.


### Dual-Boot-Kennung – GALAXY OS 1.0 (21.12.2026)

- [x] ATS-Referenzprojekt `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, lesend geprüft.
- [x] Referenzmechanismus identifiziert: Der GNBD ATS Mini Dual-Boot-Manager liest `project_name` und `version` aus dem ESP-IDF-App-Deskriptor `esp_app_desc_t`; die interne Radio-Firmware-Konstante `VER_APP` ist dafür nicht maßgeblich.
- [x] Referenzdatei `ats-mini/mini_os_app_desc.cpp` geprüft. Sie definiert ein starkes Symbol `esp_app_desc` im Abschnitt `.rodata_desc`, das den schwachen Arduino-ESP32-Standarddeskriptor überschreibt.
- [x] Entsprechende Datei für GALAXY OS erstellt: `firmware/galaxy-os/galaxy_os_app_desc.cpp`.
- [x] Deskriptorwerte festgelegt: `project_name = "GALAXY OS"`, `version = "1.0"`.
- [x] ESP-IDF-Kompatibilitätsfelder (Magic Word, IDF-Version, eFuse-Revisionsgrenzen und MMU-Page-Size) nach Referenz beibehalten.
- [x] Commit: `a851fda4292678621d6dec517f3acfcf35cd3a64` – `feat(boot): identify GALAXY OS 1.0 in dual-boot manager`.
- [ ] Prüfen, ob der Dual-Boot-Manager GALAXY OS / 1.0 nach einem Nutzer-Build im APP-Slot korrekt anzeigt.
- [ ] Build/Link-Verifikation durch den eingerichteten Workflow abwarten; keine Actions manuell starten.
- [x] BootSplash-Modul, Anzeigeintegration und Encoder-gesteuerten Startdialog implementiert (Commit-Batch siehe GALAXY OS Bootbranding oben).
- [ ] Kaltstart, Anzeige der Versionskennung und CLICK TO START auf Hardware prüfen.

**Wichtig:** Der App-Deskriptor ändert weder Partitionen noch Bootloader, Slot-Offsets oder Dual-Boot-Manager. Die Änderung ist auf die Identität des App-Images begrenzt. Build- und Hardwarewirkung sind noch nicht verifiziert.


## GALAXY OS – erster Hardware-UI-Feinschliff (22.12.2026)

### Vom Nutzer gemeldete Hardware-Beobachtungen

- [x] Schneller und stabiler Start auf dem ATS Mini wurde vom Nutzer bestätigt.
- [ ] Bootlogo wirkt auf dem Panel stark verfälscht (Farben/Details); RGB565-Quelle, Byte-Reihenfolge, Panel-Farbformat und Bildskalierung prüfen.
- [ ] Encoder-Reaktion vorerst beobachten; Nutzer vermutet Hintergrundinitialisierung/Ladevorgänge. Keine Codeänderung oder aktive Fehlersuche, bis das Verhalten nach längerer Laufzeit erneut bewertet wird.
- [ ] Quickmenü flackert deutlich; Redraw-/Sprite-Pfad und unnötige Vollbild-Neuzeichnungen untersuchen.
- [ ] FT8-Menü hatte doppelte Engine-Auswahl; EmberWave war irreführend als Experimental bezeichnet und hatte abweichend kleine Typografie.
- [ ] Decoder-Start/Status und tatsächliche Laufzeit auf Hardware prüfen.
- [ ] Einfache Einstellungen sollen kompakte Overlays über dem sichtbaren Radio-Layout sein, keine Menü-Kaskaden.
- [ ] Menüs insgesamt kompakter gestalten; Fußzeilen kleiner, sauber ausgerichtet und mit vollständiger deutscher Zeichendarstellung (Ä/Ö/Ü/ß).
- [ ] Bandauswahl: Bandname groß, Frequenzbereich kleiner darunter, aktuelle Frequenz optional klein; keine überdimensionierten Frequenzzahlen.

### Bereits umgesetzte Quellcode-Anpassungen

- [x] PROGRAMME > DECODER > FT8 ORIGINAL startet den Original-FT8-Engine direkt.
- [x] PROGRAMME > DECODER > EMBERWAVE startet den Experimental/EmberWave-Engine direkt; die redundante zusätzliche Engine-Auswahlseite wird für diese beiden Programme umgangen.
- [x] Anzeigeeintrag von FT8 WATERFALL (AMBERWAVE) auf EMBERWAVE vereinheitlicht.
- [x] Hauptmenü-Eintrag LAUTSTÄRKE öffnet unmittelbar die aktive Einstellung statt zuerst die Audio-Untermenüseite zu verlangen.
- [x] Slider-Rendering erhält bei aktiver Lautstärke-/Helligkeitsanpassung den vorherigen Bildinhalt und zeichnet den Dialog als Overlay; Hardwareprüfung auf erhaltenes Radio-Hintergrundlayout und Artefakte steht aus.
- [x] Slider-Zahl verkleinert; Bedienhinweise in der Slider-Ansicht auf Font0 reduziert.
- [x] Bandauswahl-Frequenzbereich von Orbitron 24 auf kleinere FreeSans 9pt umgestellt; Bandname bleibt die primäre Information.
- [x] Fußzeile der Bandauswahl verkleinert und auf kurze, besser passende Bedienhinweise umgestellt.

### Commits

- [x] 815119a517ac112519371ba37b1c61138cef14ad – fix(ui): launch FT8 engines directly and simplify volume entry.
- [x] 0b1fdb68da8b7ce3035829c047bec176c8745a08 – fix(ui): compact band selector and preserve radio backdrop for sliders.
- [ ] Commit-getriggerte Compile-Workflows der beiden UI-Commits prüfen; keine Actions manuell starten.
- [ ] Nutzer-Hardwaretest für Lautstärke-Overlay, Bandauswahl, FT8 Original und EmberWave durchführen.

### Noch offene gemeinsame UI-Arbeit

- [ ] Quickmenü-Flackern beseitigen; Redraw nur bei tatsächlichen Zustandsänderungen, Sprite-/Overlay-Lifecycle prüfen.
- [ ] Encoder-Reaktion nur erneut untersuchen, falls das Verhalten nach abgeschlossener Hintergrundinitialisierung weiterhin auffällt.
- [ ] Einheitliche kompakte Typografie für alle Menüseiten und Decoder; EmberWave an FT8-Original angleichen.
- [ ] Deutsche Umlaute in sämtlichen Menüs/Fußzeilen prüfen; Font-Glyph-Abdeckung und UTF-8/Source-Encoding verifizieren.
- [ ] Alle einfachen Einstellungen (z. B. Helligkeit, Bandbreite, Modulation) auf ATS-typische kleine Pop-ups ohne unnötige Untermenüs überprüfen.
- [ ] Quickmenu-Lautstärke und Einstiegsweg aus dem Quickmenü auf korrektes Hintergrund-Rendering prüfen.
- [ ] Bandname/Frequenz/aktuelle Frequenz auf dem echten 320×170 Panel hinsichtlich Ausrichtung und Schriftgrößen prüfen.
- [ ] Bootlogo-Farbproblem untersuchen, ohne die bestätigte schnelle Bootsequenz zu beeinträchtigen.

Scope: Änderungen ausschließlich auf dev/first-build-preparation. main bleibt unangetastet. ATS Mini Dev bleibt Referenz und wird nicht verändert. Build- und Hardwarewirkung der neuen Commits sind noch nicht bestätigt.


### Zweiter UI-Feinschliff (22.12.2026)

- [x] Normale Menüeinträge verwenden nun kompakte FreeSans-Bold-9pt statt der überdimensionierten Orbitron-24-Schrift; die Bandauswahl behält den großen Bandnamen als bewusste Ausnahme.
- [x] Decoder-Menü: Überschrift kompakt, Zeilen/Nummern/Zähler in Font0, Fußzeilen standardmäßig deutsch und kurz (DREHEN: WÄHLEN / KLICK: ÖFFNEN).
- [x] Encoder-Latenz/Doppelklick aus dem aktiven Fixumfang herausgenommen; nur beobachten, da Hintergrundinitialisierung als mögliche Ursache vermutet wird.
- [ ] Quickmenü-Flackern gezielt beheben; Rendering-Pfad noch nicht geändert, da Overlay derzeit nach dem Radio-Layout direkt auf das physische Display gezeichnet wird und der Sprite-/Refresh-Ablauf weiter geprüft werden muss.
- [ ] Deutsche Umlaute auf dem echten Panel verifizieren; Decoder-Fußzeilen verwenden UTF-8-Strings und FreeSans/Font0, aber die Glyphendarstellung ist noch nicht hardwarebestätigt.
- [ ] EmberWave-Fenster und weitere Decoder-Seiten auf dieselbe kompakte Typografie umstellen; der Decoder-Menü-Adapter ist angepasst, die laufende FT8-Oberfläche noch nicht vollständig.
- [ ] Bootlogo-Farbproblem untersuchen (RGB565 Byte-/Farbformat), ohne die Bootsequenz zu verändern.

Commits:
- [x] 3996fffa9966ae7d7671486fd8bc9166e21472fe – fix(ui): reduce ordinary menu typography while keeping band names prominent.
- [x] c19d41a2ecd9da1a197105d59953f0da3f8e5c14 – fix(decoder-ui): compact typography and localize encoder hints.


### Dritter UI-Feinschliff – EmberWave-Angleichung (22.12.2026)

- [x] EmberWave-Spezialansicht geprüft: Sie verwendet eine eigene Layout-Datei und war damit unabhängig von der bereits kompaktierten Original-FT8-Oberfläche.
- [x] Vorherige Änderung an `AmberwaveFtxLayout.cpp` anhand des Commit-Diffs identifiziert.
- [x] Die versehentliche Änderung der EmberWave-Spezialansicht vollständig auf Font2 und den ursprünglichen Cyan-Farbwert zurückgesetzt; Datenlayout und Originalfarben sind wiederhergestellt.
- [ ] Quickmenü-Flackern: Ursache weiter eingegrenzt. Der Radio-Renderer überträgt zunächst das vollständige Sprite auf das Panel; unmittelbar danach wird das Quickmenü separat direkt auf das physische Display gezeichnet. Diese zwei getrennten Display-Schreibvorgänge können sichtbares Flackern erzeugen. Eine saubere Ein-Pass-Komposition ist noch offen; keine riskante Änderung am Renderpfad ohne vollständige Prüfung.
- [ ] Quickmenü als gemeinsames Sprite-Frame komponieren und erst danach einmal übertragen; alle Layoutvarianten (Standard, HJB, FFT/Waterfall, Decoder) berücksichtigen.
- [ ] EmberWave-Spezialansicht auf dem Gerät gegen FT8 Original prüfen; Frequenzanzeige und Datenlayout bleiben hardwareseitig zu bestätigen.
- [ ] Encoder-Latenz bleibt ausdrücklich zurückgestellt und wird in diesem Batch nicht verändert.

Commit:
- [x] c9fab977310921728f75bcced4de217787aa2d43 – fix(ftx-ui): align EmberWave typography and blue palette.


### Korrektur nach Gerätefoto – Decoder-Menüschrift (22.12.2026)

- [x] Nutzerfoto ausgewertet: Im Menü DECODER war der Eintrag „FT8 WATERFALL (AMBERWAVE)“ deutlich kleiner als „FT8 ORIGINAL“.
- [x] Ursache im Renderer gefunden: `DisplayDriver.cpp` verwendete für Menüzeilen über 238 Pixel Breite automatisch `Font0` statt FreeSans Bold 9pt. Der lange EmberWave-Text löste genau diesen Fallback aus.
- [x] Für Seite 47 (DECODER) den kleinen Font-Fallback deaktiviert; Decoder-Einträge behalten die gemeinsame FreeSans-Bold-9pt-Schrift.
- [x] Der Decoder-Eintrag ist im aktuellen Quelltext bereits auf „EMBERWAVE“ verkürzt; damit passt er in die einheitliche Menüschrift.
- [x] Rechte Fußzeile „KLICK: ÖFFNEN“ ebenfalls auf Font0 verkleinert, passend zur linken Bedienhilfe.
- [x] EmberWave-Spezialansicht auf Originalzustand zurückgesetzt; nur die Decoder-Menüanzeige wurde angepasst.
- [ ] Commit-getriggerte Compile-Workflows abwarten/prüfen; keine Actions manuell starten.
- [ ] Nutzer testet nach eigenem Build: EmberWave-Menüeintrag muss dieselbe Schriftgröße wie FT8 ORIGINAL haben; laufende EmberWave-Oberfläche muss wieder dem ursprünglichen Layout entsprechen.
- [ ] Hardwareprüfung der Bedienhilfe und Zeilenbreite auf dem 320×170-Panel.

Commits:
- [x] `e7e001478b456406f286c4b7480c46d15c4b3db1` – Restore des ursprünglichen EmberWave-Layouts.
- [x] `cece9c83079170080d9483243e6230909215322c` – einheitliche Menüschrift und kompakter rechter Footer.


## Repository-Umbenennung und Compile-Fehlerbehebung (22.12.2026)

- [x] Repository wurde vom Nutzer in `firetvstick2k2-afk/Galaxy-OS` umbenannt.
- [x] Arbeitsbranch bleibt unverändert: `dev/first-build-preparation`; `main` wurde nicht bearbeitet.
- [x] Neue Repository-URL und Actions-Runs unter `Galaxy-OS` verifiziert.
- [x] Run #162 (`50928718019`) und Run #163 (`50928727098`) geprüft; beide schlagen im Compile-Schritt fehl.
- [x] Beide Logs zeigen denselben Compilerfehler in `src/display/DisplayDriver.cpp`: `showBandRange was not declared in this scope` bei der Auswahl der Menüschrift.
- [x] Ursache: `showBandRange` wurde in `drawMenu()` erst nach seiner ersten Verwendung deklariert.
- [x] Deklaration vor die erste Verwendung verschoben; sonstige Menülogik unverändert.
- [x] Fix committed: `f1616f704cfcd09a3794a154e12e9022442ad2a5` – `fix(build): declare band range state before menu font selection`.
- [ ] Automatisch durch den Commit ausgelösten Compile-Run abwarten und prüfen; keine Actions manuell starten.
- [ ] Bei erfolgreichem Compile App-Slot-Limitprüfung und Firmware-Binary-Vorbereitung ebenfalls verifizieren.
- [ ] Nutzer erstellt anschließend den eigenen Build und prüft Decoder-Menüschrift sowie EmberWave-Originaldarstellung auf Hardware.

Hinweis: Der Repository-Name war nicht die Ursache des roten Builds. Die Compile-Fehlerstelle war eine Reihenfolge-/Scope-Ungenauigkeit in `drawMenu()`. Warnungen aus EmberWave (`snprintf`-Formattypen) und Encoder-IRAM-Attributen sind im Log vorhanden, waren aber nicht der build-stoppende Fehler dieses Runs und werden getrennt bewertet.


### Menü-Typografie und Bedienhinweise nach Bandwahl-Foto (22.12.2026)

- [x] Nutzerfoto geprüft: Bandname „ALL“ und Frequenzbereich sind nun gut lesbar; diese Darstellung bleibt unverändert.
- [x] Kopfzeilen-Hierarchie in den ATS-Popup-Menüs angepasst: Abschnittsname „MENÜ“ bzw. „EINSTELLUNGEN“ bleibt groß (FreeSans Bold 9pt), der konkrete Seitentitel wie „BAND WÄHLEN“ wird kleiner (Font0), damit beide Begriffe nicht zusammenkleben.
- [x] Bedienhinweise der Popup-Seiten vereinheitlicht: „DREHEN: ÄNDERN“ und „KLICK: OK“ verwenden nun beide Font0.
- [x] Bedienhinweise in Listen-/Auswahlseiten ebenfalls auf dieselbe untere Grundlinie verschoben (y=160); links drehen, rechts klicken.
- [x] Legacy-Menüfußzeilen auf die gleiche untere Position angepasst.
- [x] Die Änderung gilt zentral für die gemeinsam genutzten Menü-Renderer und damit auch für weitere Menüseiten, nicht nur für die Bandauswahl.
- [x] Große Bandnamen, Frequenzbereiche und Frequenzanzeige nicht verändert.
- [ ] Hardwareprüfung: Abstand zwischen MENÜ und Seitentitel auf mehreren Menüseiten kontrollieren.
- [ ] Hardwareprüfung: Fußzeilen auf dem 320×170-Panel auf vollständige Sichtbarkeit und gleiche optische Größe kontrollieren.
- [ ] Compile-Run nach Commit prüfen; keine Actions manuell starten.

Commit:
- [x] `75d5152ae8a024686d69b5234396d0ab944047e8` – fix(ui): unify compact menu headers and footer alignment.


### FT8-Decoder: neue Bezeichnung und Startdiagnose (22.12.2026)

- [x] Nutzer-Hardwarefoto geprüft: Schriftgröße im DECODER-Menü ist passend.
- [x] Menüeintrag `EMBERWAVE` in `FT8-FFT DEKODER` umbenannt; interne Engine-ID bleibt vorerst `FtxEngine::Experimental`, damit keine unnötige Änderung am Decoderkern erfolgt.
- [x] Nutzer meldet: Weder `FT8 ORIGINAL` noch `FT8-FFT DEKODER` öffnen sich beim Anklicken sichtbar.
- [x] Klickpfad in `PROGRAMME > DECODER` geprüft: Menüauswahl 4/5 ruft den jeweiligen FT8-Engine-Start direkt auf. Bei fehlgeschlagenem Start blieb die UI bisher still auf der Liste stehen.
- [x] Startbedingungen in `FtxDecoderService::enter()` identifiziert: WLAN muss abgeschaltet sein; UTC muss synchronisiert sein oder beim Original-FT8 der unterstützte Offline-Sync aktiv sein. Experimental/FT8-FFT erlaubt derzeit keinen Offline-Sync.
- [x] Fehlerdiagnose ergänzt: blockierte Startbedingungen protokollieren WLAN-Status, UTC-Sync, Offline-Sync, Modus und Engine.
- [x] Fehlerdiagnose ergänzt für Audio-Capture-Initialisierung und Decoder-Worker-Initialisierung.
- [ ] Hardwaretest nach eigenem Build: beide Einträge anklicken und Boot-/Seriellog sichern.
- [ ] Anhand von `[FTX][START_BLOCKED]` oder `[FTX][START_FAIL]` den tatsächlichen Startabbruch bestimmen.
- [ ] Danach gezielt Startvoraussetzungen/Startablauf beheben, ohne Zeit-Synchronisationsschutz oder WLAN-Sicherheitslogik blind zu umgehen.
- [ ] Optional: verständliche Fehlermeldung direkt auf dem Display anzeigen, statt nur in den Diagnoselogs.
- [ ] Compile-Run der Commits prüfen; keine Actions manuell starten.

Commits:
- [x] `8b6f48a71003510b99a70fef55bfd9abee925396` – Menüeintrag in FT8-FFT DEKODER umbenannt.
- [x] `def5c99873165474c52e9209dcef2f7be0289951` – Startdiagnose für FT8-Decoder ergänzt.


### FT8-FFT / Decoder-Untermenüs – Vergleich und nächste Korrekturen (22.12.2026)

- [x] Aktuellen Stand im umbenannten Repository `firetvstick2k2-afk/Galaxy-OS` auf `dev/first-build-preparation` gelesen; `main` bleibt unangetastet.
- [x] Galaxy-OS-FTX-Menüadapter mit der mitgeführten ATS-Mini-Dev-Referenz verglichen.
- [x] Konkrete Abweichung gefunden: Die Referenz zeichnet die Decoder-Menüzeilen mit `FONT_SMALL`; der Galaxy-OS-Adapter setzt für Zeilennummern und Menüeinträge explizit `Font0`. Das erklärt die sichtbar kleinere Darstellung in Action-/Untermenüs.
- [x] Weitere strukturelle Abweichung notiert: Die ATS-Referenz-Actionliste hat sieben Einträge; Galaxy OS zeigt derzeit zwölf Aktionen. Das verändert Scrollverhalten und die visuelle Dichte. Nicht ungeprüft entfernen, sondern Funktionsumfang erhalten und die Darstellung passend skalieren.
- [x] Referenz-Wasserfall-Farbzuordnung geprüft: Die derzeitige lokale `waterfallColor()`-Funktion entspricht der mitgeführten ATS-Referenz. Das rosa-violette Flächenbild entsteht aus den mittleren Intensitätsstufen der bestehenden Farbkurve; die Korrektur soll nur diese Zuordnung betreffen, rote Signalspitzen behalten und den dunklen Originalblau-Hintergrund wiederherstellen.
- [x] Länder-/Flaggen-Seite geprüft: Überschrift `LAND` wird bei x-Position 9 gezeichnet, der Flaggen-/Ländertext beginnt bei x+26. Hardwarefoto zeigt eine Überlagerung/Fehlposition; Header- und Spaltenkoordinaten müssen gemeinsam angepasst werden.
- [ ] DecoderMenuUi-Zeilenschrift auf eine zum ATS-Referenzfont passende, gut lesbare Größe anheben; Zähler und Bedienfußzeilen bleiben bewusst kleiner.
- [ ] FT8-FFT-Wasserfall-Farbkurve überarbeiten: dunkles Originalblau als niedrige/mittlere Grundfläche, rote Signalanteile klar getrennt; FFT-Berechnung, Scrollrichtung und blockweiser Historienaufbau unangetastet lassen.
- [ ] LOG-/Länder-Seite: Spaltenbreiten und Header-Position so korrigieren, dass `LAND` vollständig links über Flagge/Ländername steht und nicht in die Frequenzanzeige hineinragt.
- [ ] Action-Menüs und weitere Decoder-Untermenüs systematisch mit ATS Mini Dev vergleichen (Schrift, Zeilenhöhe, Auswahlrahmen, Status, Footer, Scrollfenster); größere Menüschrift übernehmen, ohne Funktionen zu entfernen.
- [ ] Compile-Run der nachfolgenden Code-Commits prüfen; Actions nicht manuell starten. Nutzer führt anschließend Hardwaretest aus.

**Schutzumfang:** Keine Änderungen an FFT-/DSP-Berechnung, Decoder-Worker, Audio-Capture, MemoryManager, Task-Stacks oder Encoder-Reaktionslogik. Das bestätigte resetfreie Hardwareverhalten bleibt eine wichtige Regression-Schutzbedingung.

- [x] Erster gezielter Typografie-Fix committed: `firmware/galaxy-os/src/digital/ftx/DecoderMenuUi.h` zeichnet jetzt Menüeinträge und Werte in FreeSans Bold 9pt statt Font0; Nummern, Zähler und Footer bleiben kompakt.
- [ ] Hardwareprüfung: FT8-FFT-Action-Menü und Frequenz-Untermenüs gegen ATS Mini Dev vergleichen; bei Überbreite/Zeilenkollision Font oder Spaltenbreite feinjustieren.

Code-Commit: `963bb9d51d5719221d7dbe6b201affc7742bba47` – fix(ftx-ui): enlarge decoder action menu typography.


---

# AKTUELLE ÜBERGABE – FT8 / FT8-FFT Decoder-UI (22.12.2026)

> **Diese Sektion ist der maßgebliche aktuelle Einstiegspunkt.** Ältere Abschnitte dieses Dokuments enthalten historische Projektphasen und teils überholte Statusangaben. Für den nächsten Arbeitsschritt gilt ausschließlich der hier zusammengefasste Stand plus der jeweils erneut von GitHub gelesene Quellcode.

## Repository-Stand

- Repository: https://github.com/firetvstick2k2-afk/Galaxy-OS
- Arbeitsbranch: `dev/first-build-preparation`
- Verifizierter Branch-HEAD vor dieser Übergabe: `33de9944cf7c331a4216b3277ceec14b663e8cc1`
- Letzter Code-Commit: `963bb9d51d5719221d7dbe6b201affc7742bba47`
- Letzter Commit vor dieser Übergabe: `33de9944cf7c331a4216b3277ceec14b663e8cc1` (Dokumentation zum Decoder-Menüfont)
- `main` wurde nicht verändert.
- ATS-Referenz `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, bleibt ausschließlich lesend.
- GitHub Actions wurden von uns nicht manuell gestartet.

## Build-/Run-Status

- [x] **Run #168** erfolgreich: https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/50938641644
- [x] Branch im Run: `dev/first-build-preparation`
- [x] Getesteter Code-Commit: `963bb9d51d5719221d7dbe6b201affc7742bba47`
- [x] Job `Compile-only / esp32s3-ospi`: `completed / success`
- [x] Compile-Schritt, App-Slot-Limitprüfung und Firmware-Binary-Vorbereitung erfolgreich.
- [x] Run #167 ebenfalls erfolgreich: https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/50932964210
- [ ] Hardwaretest durch den Nutzer steht noch aus.

**Einordnung:** Run #168 bestätigt die Kompilierbarkeit des Code-Commits. Er bestätigt weder die Darstellung auf dem ATS-Mini-Display noch das reale Verhalten der Decoder.

## Zuletzt erledigt

- [x] FT8-Decoder-Menüeinträge auf die gewünschte Bezeichnung gebracht: `FT8 ORIGINAL` und `FT8-FFT DEKODER`.
- [x] Startdiagnostik für blockierte oder fehlgeschlagene Decoderstarts ergänzt. Relevante Logmarker: `[FTX][START_BLOCKED]` und `[FTX][START_FAIL]`.
- [x] Decoder-Aktionsmenü in `firmware/galaxy-os/src/digital/ftx/DecoderMenuUi.h` angepasst: Menüeinträge und Werte verwenden nun FreeSans Bold 9pt statt Font0; Nummern, Zähler und Footer bleiben bewusst kompakter.
- [x] Dokumentationsstand und Run #168 geprüft.
- [x] Nutzer hat bereits gemeldet, dass der Decoder-Log grundsätzlich Stationen dekodiert (u. a. DEC-Anzeige, SNR und Callsigns). Der Decoderkern ist daher nicht Gegenstand der nächsten UI-Korrekturen.

## Offene Decoder-UI-Korrekturen – Reihenfolge für den nächsten Chat

### 1. FT8-FFT-Ansicht korrekt aufrufen und eigene Darstellung erhalten
- [ ] Startpfad von `FT8 ORIGINAL` und `FT8-FFT DEKODER` erneut vollständig nachverfolgen.
- [ ] Sicherstellen, dass FT8-FFT unmittelbar seine eigene AmberWave/FFT-Ansicht verwendet und nicht versehentlich den gemeinsamen Original-Decoder-Renderer.
- [ ] Die eigenständige Drei-Seiten-Struktur der FT8-FFT-Ansicht erhalten.
- [ ] Keine zusätzliche Engine-Auswahlseite zwischen Menüeintrag und Decoderstart einführen.

### 2. FT8-FFT-Wasserfall-Farben
- [ ] Dunkles, sattes Originalblau für den Hintergrund bzw. die niedrigen und mittleren Intensitätsstufen wiederherstellen.
- [ ] Rote Signalspuren ausdrücklich erhalten; sie sollen sich klar vom blauen Hintergrund abheben.
- [ ] Nur die Farbzuordnung/Farbkurve anpassen.
- [ ] FFT-Berechnung, Signalzuordnung, Scrollrichtung und den bewährten Historienaufbau nicht verändern. Neue Samples erscheinen unten und wandern nach oben.

### 3. LOG-/Länderseite
- [ ] Header `LAND` vollständig und sauber über der Länder-/Flaggenspalte platzieren.
- [ ] Spaltenkoordinaten gemeinsam prüfen; die bisherige Position kollidierte optisch mit dem Frequenzbereich (auf dem Foto war nur ein Teil des Wortes sichtbar).
- [ ] Frequenzspalte, Flaggen und Ländertexte dürfen sich nicht überlagern.

### 4. Action-Menüs und Untermenüs im ATS-Vergleich
- [ ] Alle FT8-Action-Menüs und Frequenz-/Decoder-Untermenüs direkt mit ATS Mini Dev vergleichen.
- [ ] Schriftgröße, Zeilenabstand, Auswahlrahmen, Kopfzeile, Status-/Zählerdarstellung, Footer und Scrollfenster prüfen.
- [ ] Der bereits vergrößerte Menüfont aus Run #168 ist Ausgangspunkt; nicht blind erneut vergrößern.
- [ ] Galaxy OS hat derzeit mehr Action-Einträge als die ATS-Referenz. Keine Funktionen entfernen, nur um die gleiche Anzahl zu erreichen. Stattdessen lesbare, konsistente Darstellung für den vorhandenen Funktionsumfang herstellen.

## Verbindliche Schutzregeln für diesen Arbeitsblock

- Keine Änderungen am Decoderkern, DSP, FFT-Berechnung, Audio-Capture, Decoder-Queues oder Worker-Lifecycle.
- MemoryManager, Heap-/PSRAM-Strategie, Task-Stacks und Synchronisierung nicht anfassen.
- Encoder-Doppelklick/Latenz bleibt zurückgestellt; keine Änderungen daran.
- Wasserfall-Historie und Scrollverhalten bleiben unverändert.
- Keine Änderungen an Boot, Partitionen, Dual-Boot, Flash-Konfiguration oder `main`.
- Vor jeder Codeänderung die betroffenen Dateien vollständig von GitHub abrufen und den aktuellen Blob-SHA verwenden.
- Nach jedem sinnvollen Paket die Änderungen und offenen Punkte in Markdown dokumentieren.
- Keine Actions manuell starten. Commit-getriggerte Runs nur beobachten und tatsächlich verifizieren.
- Nutzer erstellt und flasht den eigenen Build und meldet das Hardwareergebnis.

## Hardware-/Stabilitätsrückmeldung

- [x] Nutzer berichtete nach den vorangegangenen Speicher-/Startup-Arbeiten von keinen Resets beim Navigieren und Öffnen der Decoder.
- [ ] Das ist ein positives erstes Praxissignal, aber noch kein Langzeit-Stabilitätsnachweis.
- [ ] Bei allen nächsten UI-Änderungen dieses Verhalten als Regression-Schutzbedingung berücksichtigen.

## Neue Idee – später vormerken

- [ ] **Antennenvergleich in GALAXY OS:** später eine Vergleichsansicht für Teleskopantenne und externe Antenne/Antennenkopplung prüfen. Mögliche Messgrößen: Rauschboden, SNR und Anzahl dekodierter Stationen unter möglichst gleichen Bedingungen. Noch nicht implementieren; zunächst Decoder-UI abschließen. Keine direkte elektrische Verbindung zu fremden Metallzäunen oder unbekannten Leitungen als Voraussetzung vorsehen.

## Nächster konkreter Einstieg

1. Zuerst die vier betroffenen UI-Bereiche anhand des aktuellen Branch-Quellcodes und der ATS-Referenz prüfen.
2. Mit dem FT8-FFT-Startpfad beginnen, danach Wasserfallfarben, Länder-Header und Menüvergleich.
3. Änderungen in einem zusammenhängenden, aber risikoarmen Paket durchführen und dieses Dokument direkt aktualisieren.
4. Danach den automatisch ausgelösten Compile-Run prüfen; anschließend Hardwaretest durch den Nutzer.

**Wichtig für den neuen Chat:** Nicht wieder beim Memorymanagement oder bei den allgemeinen Settings anfangen. Der Nutzer hat ausdrücklich festgelegt: zuerst die FT8-Decoder fertigstellen. Einstellungen und Encoder-Verhalten bleiben bis dahin zurückgestellt.


---

## Aktualisierung – FT8/FT8-FFT Layout-Parität mit ATS Mini Dev (22.12.2026)

- [x] Nutzer hat vier Hardwarefotos als verbindliche visuelle Referenz bereitgestellt: GALAXY-OS Original, ATS Original, GALAXY-OS AmberWave und ATS AmberWave.
- [x] Quellrenderer der ATS-Referenz und GALAXY OS verglichen.
- [x] Ursache der abweichenden AmberWave-Ansicht eingegrenzt: GALAXY OS zeigte bei `viewSelection == 0` noch den alten gemeinsamen FTX-Hauptbildschirm; die ATS-AmberWave-Ansicht beginnt dagegen mit SPLIT.
- [x] Engine-Routing korrigiert: Original-Engine verwendet den ATS-nahen Originalrenderer; Experimental-Engine startet direkt in AmberWave SPLIT.
- [x] Originalrenderer auf ATS-Kopfzeile, segmentierten Fortschrittsbalken und rahmenlose Nachrichtenzeilen umgestellt.
- [x] AmberWave-Navigation auf vier Referenzansichten SPLIT/WATERFALL/LOG/MAP angepasst.
- [x] Font0-Textbreitenmessung in AmberWave korrigiert.
- [x] Details und offene Hardware-/Compile-Prüfungen in `docs/FTX_LAYOUT_PARITY.md` dokumentiert.
- [ ] Automatische Compile-Runs prüfen; keine Actions manuell starten.
- [ ] Nutzer-Hardwaretest nach erfolgreichem Compile.

Code-Commits:
- `955dc857a2eec34d163ddf329d0d266e9e92de6e`
- `4b63fa1090fa1ff3b22015cafde71127cf68f605`
- `df96e38df3ddffbf93dd04550950e7dff3d6d592`
- `15bdb1498bb654ab1a90e8296ab684d24a6a1035`

**Hinweis:** Die Quellcode-Parität ist ein erster gezielter Portierungsschritt, noch keine bestätigte 100-%-Hardware-Parität. Insbesondere die Flaggen-/DX-Distanzdetails der Original-Nachrichtenzeilen und die Untermenüs benötigen noch den ATS-Vergleich.


### Compile-Run-Nachverfolgung – Layout-Portierung (22.12.2026)

- [x] Automatische Push-Runs zu den Code-Commits identifiziert; keine Actions manuell gestartet.
- [ ] Run #169: https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/50943553373 – `in_progress` beim letzten Abruf.
- [ ] Run #170: https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/50943559218 – `in_progress` beim letzten Abruf.
- [ ] Run #171: https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/50943578366 – `in_progress` beim letzten Abruf.
- [ ] Run #172: https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/50943596012 – `in_progress` beim letzten Abruf.
- [ ] Compile-Ergebnis und App-Slot-/Artifact-Schritte nach Abschluss verifizieren.


### ATS-Quellcodeprüfung – Flaggen und DX im Originaldecoder (22.12.2026)

- [x] ATS Mini Dev `ats-mini/src/ftx/FtxUi.cpp` geprüft: Originaldecoder besitzt `countryForCall()`, `extractMetadata()`, `drawFlag()` und `distanceFromQthKm()`.
- [x] Originaldecoder zeigt Länderflaggen und DX-Entfernung in den empfangenen Nachrichtenzeilen.
- [x] Locator-basierte Distanz hat Vorrang; ohne Locator wird bei bekannter Station eine ungefähre Länderzentrum-Distanz markiert.
- [x] Original-`drawFlag()` verwendet für nicht selbst gezeichnete Flaggen den gemeinsamen `amberwaveDrawFlag()`-Fallback.
- [x] AmberWave nutzt dieselbe ATS-Flaggenfamilie über `AmberwaveFtxFlags.h`, ergänzt um eigene Darstellung der Ländernamen und Distanz.
- [ ] Diese Originaldecoder-Metadaten in Galaxy OS vollständig nachziehen; keine neue Flaggenbibliothek erfinden.
- [ ] Details sind in `docs/FTX_LAYOUT_PARITY.md` dokumentiert.

### Nachgelagerte Hauptmenü-/Settings-Funktionsprüfung (vom Nutzer priorisiert, nach Decoderabschluss)

- [ ] Erst nach Abschluss und Hardwareprüfung beider FT8-Decoder eine vollständige Funktionsprüfung des gesamten Hauptmenüs beginnen.
- [ ] Nutzerbericht als Ausgangslage festhalten: geschätzt über 80 %, möglicherweise 80–90 % der Menüfunktionen reagieren nicht; auch das Einstellungsmenü ist betroffen und Anwendungen/Unterseiten öffnen sich häufig nicht.
- [ ] Jeden Menüeintrag einzeln erfassen: sichtbarer Eintrag, Encoder-Auswahl, Klick/Bestätigung, erwartetes Ziel, tatsächlicher Handler, tatsächlicher Seiten-/Anwendungsstart und Rückweg.
- [ ] Fehler nach Ursache klassifizieren: fehlender Event-Handler, falsche Menü-ID/Index-Zuordnung, nicht erreichbarer Dispatch-Zweig, fehlende Initialisierung/Service-Abhängigkeit, nicht implementiertes Ziel oder Rendering-/Navigationfehler.
- [ ] Einstellungen separat vollständig prüfen: jeder Eintrag, Änderbarkeit, Speichern/Persistenz und Wiederherstellung nach Neustart.
- [ ] Funktionsmatrix und priorisierte Reparaturliste in `docs/MAIN_MENU_FUNCTIONAL_AUDIT.md` pflegen.
- [ ] Erst nach Bestandsaufnahme in überschaubaren Paketen reparieren; bestehende Radio-/Decoder-Funktionen und stabile Bereiche nicht blind umbauen.
- [ ] Nach jedem Paket Markdown-Dokumentation aktualisieren, aktuellen Blob-SHA abrufen und automatisch gestartete Compile-Runs nur beobachten.

**Reihenfolge verbindlich:** FT8 ORIGINAL und AmberWave fertigstellen → Compile-/Hardwareprüfung → vollständiger Hauptmenü- und Settings-Audit → Reparaturpakete.


### Verbindliche Portierungsstrategie – ATS Mini Dev → Galaxy OS

- [x] Nutzerentscheidung dokumentiert: ATS Mini Dev ist die maßgebliche Referenz für Decoder und vorhandene Funktionen.
- [x] Sternchen-Regel festgelegt: bereits markierte Galaxy-OS-Funktionen/Decoder bleiben als offene Portierungs- oder Ersatzkandidaten gekennzeichnet; noch fehlende ATS-Funktionen werden ebenfalls mit `*` markiert und in der Matrix erfasst.
- [x] Eins-zu-eins-Portierung bedeutet vollständige Übernahme von Funktion, Farbgebung, Layout, Untermenüs, Bedienung und Datenanzeige – nicht nur ein optischer Nachbau.
- [x] Altdecoder bleiben während der Portierung erhalten. Erst nach vollständigem ATS-Paritätsvergleich, erfolgreichem Compile, Hardwaretest und Prüfung aller Abhängigkeiten wird der Altdecoder in einem separaten Schritt gelöscht.
- [x] Sternchen wird erst nach abgeschlossener Abnahme entfernt.
- [ ] Vollständiges Inventar aller Decoder, Sternchen-Einträge und ATS-Funktionen erstellen, die Galaxy OS noch fehlen.
- [ ] Pro Decoder Portierungs- und Abnahmematrix pflegen.
- [ ] Hauptmenü-/Settings-Audit nach Abschluss der Decoder-Portierungen durchführen.
- [ ] Neue Nutzerideen als eigene offene Anforderungen dokumentieren.

Details und Abnahmekriterien: `docs/MAIN_MENU_FUNCTIONAL_AUDIT.md`.


## ATS Mini Dev – Popup- und Overlay-Parität / Encoder-Quick-Menü

Neue verbindliche Nutzeranforderung (22.12.2026):

Galaxy OS soll die bereits in ATS Mini Dev vorhandenen Popup- und Overlay-Bedienmuster vollständig übernehmen. Es geht ausdrücklich nicht nur um die Funktion, sondern um das Verhalten über dem bestehenden Layout.

### Erwartetes Popup-Verhalten

- [ ] **Volume-Popup:** kleines Overlay mit Titel „Volume“ über dem weiterhin sichtbaren Radio-UI. Encoder-Drehung verändert die Lautstärke; Encoder-Klick schließt das Popup.
- [ ] **Brightness-Popup:** entsprechendes Overlay über dem bestehenden Layout; Encoder-Drehung verändert die Helligkeit; Encoder-Klick schließt es.
- [ ] **WLAN-Status-/Verbindungspopup:** kompakte Statusmeldung nach erfolgreicher Verbindung mit Netzwerk-/Verbindungsinformationen, IP-Adresse und Hostadresse `ats-mini.local`, soweit die Daten verfügbar sind.
- [ ] Alle weiteren in ATS Mini Dev vorhandenen Popups, Bestätigungsdialoge, Status- und Fehler-Overlays inventarisieren und einzeln portieren.
- [ ] Das darunterliegende Layout bleibt während eines Overlays sichtbar und wird nicht unnötig vollständig neu aufgebaut.
- [ ] Popup öffnen, Encoder-Bedienung, Bestätigung/Schließen, Timeout (falls ATS dies nutzt), Rückkehr und Aktualisierung des Hintergrundlayouts vergleichen.
- [ ] Popup-Farben, Rahmen, Typografie, Abstände, Positionierung und Texte anhand der ATS-Referenz übernehmen.

### Long-Press-Quick-Menü

- [ ] Long-Press des Encoders im Radio-UI öffnet das kompakte Quick-Menü mit den zentralen Radiofunktionen.
- [ ] Vorhandene Galaxy-OS-Portierung gegen ATS Mini Dev vergleichen: Inhalt, Reihenfolge, Darstellung, Auswahl, Encoder-Drehung, Klick, Long-Press und Schließen.
- [ ] Bekannten starken Flackerfehler reproduzieren und Ursache im Render-/Refresh-Pfad ermitteln.
- [ ] Prüfen, ob das gesamte Radio-Layout bei jedem Loop neu gezeichnet wird, ob Overlay und Hintergrund gegeneinander löschen, ob Dirty-Region-/Partial-Redraw fehlt oder ob Zustandswechsel unnötige Vollbild-Refreshes auslösen.
- [ ] Quick-Menü so stabilisieren, dass nur erforderliche Bereiche aktualisiert werden und kein sichtbares Flackern entsteht.
- [ ] Keine bloße Verzögerung/Verlangsamung als Flicker-Fix akzeptieren, wenn dadurch Encoder-Bedienung oder Reaktionszeit schlechter wird.
- [ ] Nach Compile-Prüfung Hardwaretest durch den Nutzer durchführen lassen.

### Portierungs- und Abnahmeregeln

- [ ] ATS-Mini-Dev-Referenzcode und Galaxy-OS-Code für jedes Popup/Overlay gegenüberstellen.
- [ ] Event- und Zustandslogik einschließlich Encoder-Short-/Long-Press nachvollziehen.
- [ ] Hintergrund-Rendering, Overlay-Layer, Refresh-Intervalle und Screen-Clear-Aufrufe prüfen.
- [ ] Erst nach Funktions-, Darstellungs- und Bedienparität als übernommen markieren.
- [ ] Neue Funktionen und noch nicht übernommene Overlays im Funktionsinventar mit `*` kennzeichnen.
- [ ] Vorhandene Implementierungen nicht vorschnell löschen oder vereinfachen.

Status: Anforderungen dokumentiert; systematischer Quellcodevergleich und Portierung stehen noch aus.


## Abschließende Phase – Vereinheitlichung der Radio-Layouts und Band-Kompatibilität

Neue Nutzeranforderung (22.12.2026), ausdrücklich als **allerletzte große UI-/Architekturphase** eingeordnet:

Galaxy OS und ATS Mini Dev organisieren Radio-Layouts derzeit unterschiedlich. Galaxy OS trennt bestimmte Layouts nach FM einerseits und MW/LW/KW andererseits; ATS Mini Dev arbeitet nach Nutzerbeobachtung deutlich einheitlicher und stellt Layouts bandübergreifend zur Verfügung.

Diese Abweichung soll nicht jetzt nebenbei umgebaut werden. Zuerst werden Decoder-/Funktionsparität, Popups/Overlays, Quick-Menü, Hauptmenü und Settings sowie Stabilität abgeschlossen. Danach erfolgt ein vollständiger Layout- und Band-Kompatibilitätsabgleich.

### Zielbild

- [ ] Alle Radio-Layouts und ihre aktuellen Band-/Modus-Beschränkungen in Galaxy OS inventarisieren.
- [ ] Entsprechende Layout-Auswahl und Bandlogik in ATS Mini Dev vollständig erfassen.
- [ ] Unterschiede zwischen FM und MW/LW/KW konkret anhand von Code und Geräteverhalten dokumentieren.
- [ ] Prüfen, welche Layouts tatsächlich bandunabhängig funktionieren können und welche nachvollziehbare technische Gründe für eine Einschränkung haben.
- [ ] Ziel ist eine möglichst einheitliche, bandübergreifende Layout-Auswahl und Bedienung wie in ATS Mini Dev.
- [ ] Layouts sollen überall dort funktionieren, wo ihre Datenquellen und Anzeigeelemente technisch sinnvoll verfügbar sind.
- [ ] Falls ein Layout einzelne bandabhängige Elemente benötigt, diese gezielt anpassen oder ausblenden, statt das gesamte Layout unnötig auf ein Band zu beschränken.
- [ ] Encoder-Bedienung, Statusanzeigen, Frequenz-/Modusinformationen, Farben, Schriftarten und Übergänge für alle relevanten Bänder prüfen.
- [ ] Nach jeder Umstellung alle betroffenen Bänder und Layoutkombinationen auf Regressionen testen.

### Reihenfolge / Sperre

Diese Vereinheitlichung ist ausdrücklich der letzte größere Schritt und beginnt erst nach den vorgelagerten Portierungs- und Stabilitätsarbeiten. Keine vorzeitige Layout-Zusammenlegung und keine Entfernung bestehender Varianten, bevor die ATS-Referenz und die technischen Abhängigkeiten geprüft sind.

Status: Idee und Zielbild dokumentiert; Analyse und Umsetzung bewusst zurückgestellt.


---

## Galaxy OS – Projektumbenennung und direkter Firmware-Download (22.12.2026)

- [x] Projektbranding in Root-README und Firmware-Dokumentation auf **Galaxy OS** vereinheitlicht.
- [x] Firmware-Verzeichnis von `firmware/ats-mini-os/` auf `firmware/galaxy-os/` umgestellt.
- [x] Arduino-Sketch passend zum Verzeichnis in `galaxy-os.ino` umbenannt.
- [x] Compile-Workflow und seine Pfadfilter auf `.github/workflows/galaxy-os-first-compile.yml` umgestellt.
- [x] Build-Ausgabe auf eine einzelne Firmwaredatei `Galaxy-OS_#<BUILDNUMBER>.bin` festgelegt.
- [x] Zusätzliche projekterzeugte ZIP-Datei entfällt.
- [x] Actions-Artefakt-Upload durch ein direktes GitHub-Release-Asset ersetzt; die BIN-Datei ist über Releases ohne manuelles Entpacken abrufbar.
- [x] Pro Workflow-Lauf wird ein eindeutig benanntes Pre-Release `galaxy-os-build-<BUILDNUMBER>` erstellt bzw. bei erneutem Lauf aktualisiert.
- [x] Workflow-Berechtigung `contents: write` für das Veröffentlichen des Release-Assets gesetzt.
- [x] ATS Mini Dev bleibt ausdrücklich die unveränderte, nur lesend verwendete Referenz.
- [ ] Nutzerseitigen Compile-Lauf nach der Umbenennung durchführen und Ergebnis kontrollieren.
- [ ] Nach dem ersten erfolgreichen Lauf den direkten Release-Download und Dateinamen kontrollieren.
- [ ] Tatsächliche Geräte-/Flash-Kompatibilität separat prüfen; ein erfolgreicher Compile ist keine Flash-Freigabe.

**Buildnummer:** GitHub Actions `github.run_number`; Beispiel: `Galaxy-OS_#133.bin`. Der Workflow wurde nicht manuell gestartet. GitHub kann ihn nach dem Push aufgrund des Branch-/Pfadfilters automatisch auslösen. Bei erfolgreichem Compile veröffentlicht der Workflow die BIN-Datei als direktes Asset im GitHub-Pre-Release.



## WLAN-Verhalten – keine automatischen Datenworker bei Verbindung (22.12.2026)

**Nutzeranforderung:** WLAN soll nach dem Verbinden eingeschaltet bleiben und auf die nächste bewusste Nutzeraktion warten. Die bloße Verbindung darf nicht News, Wetter oder andere optionale Datenabrufe starten.

### Quellcodebefund und Korrektur

- [x] `WifiClient::update()` als automatische Startstelle für News-/Weather-Worker identifiziert.
- [x] Automatischen Start allein aufgrund gespeicherter News-Konfiguration bzw. Wetter-Postleitzahl entfernt.
- [x] Explizite Anforderungsflags für News und Wetter in `WifiClient` ergänzt.
- [x] News-Worker wird erst nach Auswahl des FM-Newsfeed-Layouts angefordert.
- [x] Weather-Worker wird erst beim Öffnen des Wetterberichts angefordert.
- [x] Ein ausdrücklich gespeicherter Wetterstandort fordert den Wetterdienst ebenfalls an.
- [x] Nach WLAN-Reconnect werden nur zuvor ausdrücklich angeforderte Dienste wieder aufgenommen; es gibt keinen pauschalen Start aller konfigurierten Dienste.
- [x] Automatische WLAN-Aktivierung beim Boot allein wegen eines gespeicherten Newsfeed-Layouts entfernt.
- [ ] Compile-Ergebnis des Nutzers prüfen; es wurde kein Build/Actions-Run manuell gestartet.
- [ ] Gerätetest: WLAN verbinden, 60 Sekunden warten und prüfen, dass weder NewsFeed noch WeatherWorker starten.
- [ ] Danach Wetterbericht ausdrücklich öffnen und prüfen, dass nur WeatherWorker startet.
- [ ] Newsfeed ausdrücklich auswählen und prüfen, dass nur NewsFeed startet.
- [ ] WLAN-Verlust/Reconnect testen: nur zuvor angeforderte Dienste dürfen wieder anlaufen.

### Weitere automatische WLAN-Reaktionen – noch offen / bewusst getrennt

- [ ] **SNTP/ClockService:** `ClockService::update(wifi.connected())` startet derzeit die Zeitsynchronisierung automatisch bei WLAN-Verfügbarkeit. Prüfen, ob dies nur im expliziten `SYNC_ONLY`-Modus bzw. nach Nutzeranforderung erfolgen soll. Systemzeit-Abhängigkeiten (z. B. EiBi-Zeitzuordnung) vor Änderung berücksichtigen.
- [ ] **StationLogo:** Im aktiven FM-DAB-/Logo-Layout kann ein fehlendes lokales Logo `wifi.ensureStarted()` auslösen. Prüfen, ob Online-Logos nur nach separater Nutzerfreigabe geladen werden sollen.
- [x] **EiBi-Download:** Download wird über die Menüaktion ausdrücklich angefordert und nicht allein durch WLAN-Verbindung gestartet.
- [x] **EiBi-Lookup:** Der automatische Frequenz-/Zeit-Lookup liest die lokale Schedule-Datei; dies ist kein automatischer WLAN-Download.
- [x] **TCP-Remote:** Listener startet nur bei verfügbarer Netzwerkverbindung und gespeicherter Aktivierungseinstellung; keine eigene Anwendungstask.
- [x] **Webserver/mDNS/WLAN-Scan:** Bestandteil des explizit aktivierten WLAN-Modus bzw. der WLAN-Verwaltung, keine News-/Wetter-Datenworker.
- [ ] Alle verbleibenden `ensureStarted()`-Aufrufstellen gegen tatsächliche Nutzeraktionen prüfen; automatische Aufrufe aus Boot-/Layout-/Loop-Pfaden verhindern, sofern nicht ausdrücklich gewünscht.

### Fehlerbild aus dem Gerätelog – getrennt weiterverfolgen

- [x] Der erste beobachtete Reset war ein Task-Watchdog mit `CPU 0: WeatherWorker` und `CPU 1: loopTask`.
- [x] Die Worker-Starts nach WLAN-Verbindung sind im Log belegt und widersprechen der gewünschten On-Demand-Politik.
- [ ] Watchdog-Ursache separat analysieren; die Start-Gates sind keine bestätigte Behebung des Watchdog-Problems.
- [ ] Brownout-Meldung beim nachfolgenden Boot separat bewerten; nicht mit dem ersten Watchdog-Reset gleichsetzen.

**Schutzbereich:** Keine Änderungen an FT8/FT4, CW, AudioCapture, DSP, FFT-/Waterfall- oder Decoder-Timingpfaden.


## Dienstesteuerung, EiBi und automatische Uhrzeit (22.12.2026)

### Verbindliche Nutzerentscheidung

- [x] EiBi-Netzwerkdownload bleibt ausschließlich an die ausdrückliche Auswahl der EiBi-Downloadfunktion im Menü gebunden.
- [x] Eine zuvor ausdrücklich gestartete EiBi-Anforderung darf bei noch nicht verbundenem WLAN befristet auf die Verbindung warten; WLAN allein erzeugt keine EiBi-Anforderung.
- [x] Automatische Zeit-Synchronisierung bei bestehender WLAN-Verbindung ist ausdrücklich erwünscht und bleibt aktiv.
- [x] TCP-Remote und notwendige Netzwerk-/Zeitdienste werden nicht pauschal deaktiviert. Aktivierungsbedingungen und Ressourcenverbrauch werden einzeln geprüft.
- [ ] Zeit-/Datumsanzeige in den Einstellungen gegen die tatsächlich synchronisierte Systemzeit prüfen und korrigieren, falls die UI veraltet oder abweichend bleibt.
- [ ] Zeitzonenanzeige in den Einstellungen prüfen: Ziel ist Europe/Berlin mit automatischer Winterzeit CET (UTC+1) und Sommerzeit CEST (UTC+2).

### Quellcodebefunde zur Uhrzeit

- [x] `ClockService::begin()` setzt die POSIX-Zeitzonenregel `CET-1CEST,M3.5.0/2,M10.5.0/3` und ruft `tzset()` auf.
- [x] Die Systemzeit bleibt als UTC-Epoch gespeichert; lokale Zeitfunktionen verwenden die Europe/Berlin-Regel einschließlich automatischer Sommer-/Winterzeit.
- [x] `ClockService::update(wifi.connected())` startet SNTP automatisch bei WLAN-Verbindung und beendet es bei WLAN-Verlust.
- [x] Drei NTP-Server sind konfiguriert; das Synchronisationsintervall beträgt fünf Minuten.
- [ ] Prüfen, warum die Einstellungen die synchronisierte Uhrzeit bzw. das Datum derzeit offenbar nicht korrekt anzeigen/übernehmen. Die Backend-Zeitzonenregel ist vorhanden; daraus folgt noch nicht, dass die Settings-Oberfläche ihre Werte korrekt aktualisiert.

### Geplantes Dienstemanagement – Architekturarbeit, noch nicht implementiert

Ziel ist eine kontrollierte Startkoordination statt unkontrollierter Parallelstarts. Das ist keine pauschale Serialisierung sämtlicher Tasks: zeitkritische Audio-/Decoderpfade und notwendige Netzwerk-/Zeitdienste dürfen nicht durch einen generischen Scheduler blockiert werden.

- [ ] Zuerst alle Anwendungstasks und größeren asynchronen Vorgänge nach Klasse inventarisieren: kritisch/echtzeitnah, Systemdienst, nutzerangeforderter Hintergrunddienst, einmaliger Netzwerk-/Dateivorgang.
- [ ] Für jeden Dienst Startbedingungen, Ressourcenbedarf (interner SRAM/PSRAM), Laufzeit, Stop-Verhalten, Abhängigkeiten und Wiederholungsstrategie dokumentieren.
- [ ] Eine kleine Startwarteschlange für geeignete, nicht zeitkritische Hintergrunddienste entwerfen; nur ein ressourcenintensiver Startvorgang gleichzeitig.
- [ ] Dienstzustände definieren: angefordert, wartend, startend, aktiv, stop angefordert, beendet, fehlgeschlagen/Timeout.
- [ ] Prioritäten festlegen: Systemzeit und notwendige Netzwerkpflege erhalten Vorrang; explizite Benutzeraktionen werden fair abgearbeitet; optionale Dienste starten nur nach ausdrücklicher Anforderung.
- [ ] Speicher-/Fragmentierungsgrenzen und Task-Erstellungsfehler berücksichtigen; bei Ressourcenmangel kontrolliert warten und begrenzt erneut versuchen, nicht in einer Endlosschleife blockieren.
- [ ] Für lange Vorgänge Fortschritt/Status wie „Bitte warten“ anbieten, ohne den Radio-Hauptloop oder Encoder zu blockieren.
- [ ] Vor Implementierung prüfen, welche bestehenden Worker bereits kooperativ laufen und welche APIs nur im Hauptloop abgearbeitet werden.
- [ ] Erst nach Quellcodeentwurf gezielte Implementierung und anschließend Nutzer-Build-/Gerätetest.

**Wichtige Grenze:** Ein Scheduler kann Startspitzen und Speicherdruck reduzieren, aber keinen echten Deadlock, eine blockierende Bibliothek, einen Task-Watchdog-Fehler oder Brownout automatisch heilen. Diese Fehlerursachen müssen weiterhin separat diagnostiziert werden.

**Stand:** Anforderungen und erste Quellcodebefunde dokumentiert. Keine Scheduler-Implementierung, keine Änderung an Decoder-/Audio-Timingpfaden und kein Build/Actions-Run in diesem Schritt.


## ATS Mini Dev – Stabilitäts-/Architekturvergleich (22.12.2026)

Referenz: `firetvstick2k2-afk/ats-mini-dev`, Branch `development` (nur lesend geprüft). Geprüfte Quellstände: `ats-mini/ats-mini.ino` Blob `7e6080223c60184c54b2e540e22a1ad5b9d3bd80`; `ats-mini/sketch.yaml` Blob `36ff02e8ff01b07ac52f90b1873ea266eefd0ed1`; `README.md` Blob `db690af4b447a38e50462a9b3165f6fe10ae104b`.

### Bestätigte Beobachtungen aus ATS Mini Dev

- [x] Der geprüfte Hauptsketch ist stark loop-zentriert: Initialisierung in `setup()`, danach periodische/inkrementelle Arbeit im zentralen `loop()`.
- [x] Im geprüften `ats-mini.ino` wurden keine Aufrufe von `xTaskCreate`, `xTaskCreatePinnedToCore` oder eigene FreeRTOS-Task-Handles gefunden. Das ist ein Befund für diesen geprüften Sketch, keine Aussage über intern von Framework/Bibliotheken erzeugte Tasks.
- [x] Wetter- und Band-Opening-Services werden nur aktualisiert, wenn die jeweilige Ansicht aktiv ist (`currentCmd == CMD_WEATHER` bzw. `CMD_BAND_OPENING`).
- [x] NTP wird im Hauptloop zeitgesteuert geprüft (Intervallkonstante `NTP_CHECK_TIME = 60000`), statt im gezeigten Hauptsketch einen eigenen sichtbaren Worker-Task zu starten.
- [x] Der Sketch prüft beim Start explizit PSRAM-Verfügbarkeit und `memoriesInit()`; bei fehlender PSRAM wird ein sichtbarer Fehler angezeigt und der Start angehalten.
- [x] Die Firmware verwendet PSRAM gezielt für den großen Display-Sprite (`spr.setPsram(true)`) und validiert die PSRAM-/Memory-Initialisierung.
- [x] Buildprofile definieren ESP32-S3 mit PSRAM (OSPI/QSPI) und CPU 80 MHz.

### Bedeutung für Galaxy OS

Die bisherige Evidenz deutet auf einen wichtigen Architekturunterschied: ATS Mini Dev erledigt viele periodische und UI-gebundene Arbeiten kooperativ im Hauptloop und startet im geprüften Sketch nicht sichtbar zahlreiche eigene Hintergrundtasks. Galaxy OS besitzt dagegen mehrere getrennte Services/Worker, darunter im Fehlerlog den WeatherWorker. Mehr parallele Taskstarts können den Druck auf Stack, internen SRAM, Heap und Scheduler erhöhen.

Das beweist noch nicht, dass die Task-Anzahl allein die Reset-Ursache ist. Auch blockierende Netzwerk-/HTTP-Aufrufe, Task-Stackgrößen, PSRAM-Zugriffe, Heap-Fragmentierung, Bibliothekstasks und Race Conditions müssen verglichen werden.

### Nächste Vergleichsschritte

- [ ] Vollständige Task-/Worker-Inventur in Galaxy OS erstellen: Taskname, Erzeugungsstelle, Core, Priorität, Stackgröße, Lebensdauer, Startbedingung, Blockierstellen und Watchdog-Verhalten.
- [ ] ATS Mini Dev systematisch auf alle relevanten Module und Bibliotheken erweitern; nach Task-Erzeugung, Async-Callbacks, Timer, Netzwerkservern und dynamischen Allokationen suchen.
- [ ] Kritische Funktionen paarweise vergleichen: WLAN/NTP, Wetter, EiBi, Webserver/TCP, Display-Sprites, Decoder-/FFT-Puffer, PSRAM und Speicherinitialisierung.
- [ ] Unterschiede bei PSRAM-Heap, internem Heap, größtem freien Block, Task-Stacks und Task-Watchdog dokumentieren.
- [ ] Entscheiden, welche Galaxy-OS-Funktionen besser als kooperative, inkrementelle Loop-Services laufen können und welche zwingend eigene Tasks benötigen.
- [ ] Erst nach dem Vergleich Architekturänderung festlegen; keinen pauschalen Umbau in einen Scheduler vornehmen, bevor die tatsächlichen Ursachen und Abhängigkeiten bekannt sind.

**Wichtig:** ATS Mini Dev ist Referenz und bleibt unverändert. Kein Build, keine Actions und kein Hardwaretest wurden durch diese Analyse gestartet.


## 19. Arbeitsfokus neu priorisiert – Memorymanagement und Stabilität (22.12.2026)

Nutzerentscheidung: Optische Menükorrekturen und sonstige UI-Politur werden bis auf Weiteres zurückgestellt. Vorrang haben Memorymanagement, kontrollierte Dienststarts und reproduzierbare Stabilität. Der nächste Gerätetest wird erst nach Abschluss des statischen Audits und einer gezielten Codekorrektur-Freigabe angefordert.

### Verbindliche Qualitätsgrenze vor dem nächsten Gerätetest

- [x] UI-Korrekturen vorläufig eingefroren; keine optischen Änderungen in diesem Arbeitsblock.
- [x] News-/Weather-Start-Gating als bereits umgesetzte Grundlage erneut im Quellcode bestätigt.
- [x] News-/Weather-Task-Lifecycle und Stop-Pfade erneut geprüft.
- [ ] Alle Start-/Stop-/Reconnect-/Konfigurationspfade einschließlich Race Conditions vollständig auditieren.
- [ ] Blockierende HTTP-/TLS-Aufrufe und synchrones Warten aus dem WLAN-/Hauptloop entfernen oder belastbar begrenzen, sofern der vollständige Call-Path den Befund bestätigt.
- [ ] Task-Erzeugung, Stackgrößen, Core-/Prioritätswahl und Speicherpeaks vollständig inventarisieren.
- [ ] ATS-Mini-Dev-Referenzvergleich über den relevanten Quellbaum und Bibliotheksgrenzen erweitern.
- [ ] Architektur- und Codekorrekturen in zusammenhängenden, überprüfbaren Paketen umsetzen.
- [ ] Nach jeder Korrektur aktuellen Compile-Status anhand eines vom Nutzer gestarteten Runs prüfen; Assistent startet keine Actions/Builds.
- [ ] Erst nach statischer Abschlussprüfung und verifiziertem Compile-Stand den Nutzer um einen gestaffelten Gerätetest bitten.

**Freigaberegel:** Ein erfolgreicher Compile allein ist keine Stabilitätsfreigabe. Vor dem nächsten Gerätetest müssen die ungefragten News-/Weather-Starts ausgeschlossen, Worker-Ende/Neustart race-sicher, Stop-Pfade watchdog-tauglich und die relevanten Speicher-/Stack-Risiken statisch bewertet sein. Laufzeitstabilität kann anschließend nur der Gerätetest bestätigen; sie wird vorher nicht garantiert.


### Korrektur nach vertieftem ATS-Quellcodevergleich (22.12.2026)

Die erste Einordnung „ATS Mini Dev ist loop-zentriert“ war zu grob und wird hier präzisiert: Der Hauptsketch steuert die Ansichten und Service-Updates über den Loop, ATS Mini Dev verwendet aber sehr wohl eigene FreeRTOS-Worker.

- [x] ATS `WeatherService.cpp` geprüft: eigener `WeatherWorker`, Stackparameter 12288, Priorität 1, Core 0.
- [x] ATS Wetter-HTTP-Timeouts: 3 Sekunden für WiFiClientSecure und HTTPClient.
- [x] ATS `BandOpeningService.cpp` geprüft: eigener `BandOpenWorker`, Stackparameter 12288, Priorität 1, Core 0.
- [x] ATS AudioCaptureService und FTX-Decoder-Service geprüft: eigene Tasks für zeitkritische Audio-/Decoderpfade.
- [x] ATS Navtex- und Wefax-Dienste enthalten ebenfalls eigene Capture-Tasks.
- [ ] Noch zu prüfen: exakte UI-Start-/Stop-Aufrufstellen der ATS-Wetter- und Band-Opening-Worker sowie weitere Bibliotheks-/Framework-Tasks.

**Wichtige Vergleichskorrektur:** Die bloße Existenz eines Workers ist offenbar nicht der entscheidende Stabilitätsunterschied. Galaxy Weather verwendet ebenfalls Stackparameter 12288, Priorität 1 und Core 0, hat aber HTTP-/Client-Timeouts von 8 Sekunden statt 3 Sekunden im ATS-Wetterpfad. Beide Implementierungen warten beim Stop synchron auf eine Completion-Semaphore. Der Vergleich muss daher insbesondere Startzeitpunkt, Stop-Aufrufkontext, HTTP-Abbruchlatenz, Zahl der Requests pro Aktualisierung, Speicherpeaks und tatsächliche Laufzeitlast gegenüberstellen.


### UI-Lifecycle-Vergleich – Weather-Worker bleibt in Galaxy nach Verlassen aktiv (22.12.2026)

- [x] ATS `WeatherUi.cpp` geprüft: `begin()` beim Betreten der Wetteransicht, `stop()` beim Verlassen.
- [x] Galaxy Hauptsketch geprüft: Wetteranforderung beim Öffnen von Menüseite 18; kein entsprechender `releaseWeather()/stop()`-Aufruf beim Verlassen der Seite gefunden.
- [x] Galaxy `weatherRequested_` bleibt nach der ersten Anforderung gesetzt; Reconnect kann den Wetterworker daher auch später erneut starten.
- [x] Galaxy `newsRequested_` bleibt nach Layoutanforderung ebenfalls gesetzt; kein expliziter Release-Pfad beim Wechsel auf ein anderes Layout gefunden.
- [ ] UI-/State-Übergänge vollständig abbilden, damit Start und Freigabe nicht bei einzelnen Menürouten vergessen werden.
- [ ] Demand-basierte Lease-/Release-API entwerfen: Wetter nur solange die Wetteransicht aktiv ist; News nur solange das Newsfeed-Layout aktiv ist, sofern keine ausdrücklich festgelegte Hintergrundoption existiert.
- [ ] Beim Release kooperativ stoppen, ohne den Hauptloop synchron auf einen potenziell blockierten HTTP-Request warten zu lassen.
- [ ] Reconnect darf nur aktuell aktive Funktions-Leases fortsetzen; keine alten, längst verlassenen Anforderungen wiederbeleben.

**Befund:** Das ist ein klarer Lifecycle-Unterschied zur ATS-Referenz und ein konkreter Kandidat für unnötige Laufzeit und wiederholte Workerstarts. Noch kein Nachweis, dass er allein den früheren Watchdog-Reset verursacht hat.



### Ergänzung – WLAN-Worker-Lifecycle und Stop-Pfade (22.12.2026)

- [x] WifiClient::update() ruft bei Disconnect bzw. gesperrten Datendiensten stopDataWorkers() auf; die Funktion wartet aktuell synchron und unbeschränkt auf News und Weather.
- [x] Derselbe Stop-Pfad wird auch von suspend() und bestimmten WLAN-Moduswechseln genutzt.
- [x] Weather läuft nach Verlassen von Menüseite 18 weiter, weil kein Release erfolgt; die sticky Anforderung kann den Worker nach Reconnect erneut starten.
- [x] News-Anforderung bleibt nach Auswahl des Newsfeed-Layouts ebenfalls sticky; ein Release beim Wechsel des FM-Layouts fehlt.
- [x] Weather hat bis zu vier serielle HTTP-Phasen mit 8-s-Timeout-Konfiguration; News verarbeitet bis zu vier Feeds mit 5-s Connect-/Read-Timeout-Konfiguration.
- [x] News und Weather signalisieren Completion unmittelbar vor dem Selbstlöschen des Tasks; Restart-/Semaphore-Rennen werden noch formal geprüft.
- [ ] Zentrale Demand-Lease-/Release-Logik mit nicht-blockierendem Stop und sicher konsumierter Completion implementieren.
- [ ] Reconnect ausschließlich für aktive Funktions-Leases zulassen.
- [ ] Einmalige Refresh-Aktion aus Web-Konfiguration von dauerhaftem Ansichtsbedarf trennen.
- [ ] Task- und Speicherinventar einschließlich Audio-/FTX-/StationLogo-Pfaden abschließen, ohne diese Echtzeitpfade vorschnell umzubauen.
- [ ] Nach Korrektur Nutzer-Build abwarten; keine Actions durch den Assistenten starten.

**Aktueller Stand:** Statische Lifecycle-Risiken sind konkreter eingegrenzt. Noch keine Quellcodeänderung aus diesem Teil-Audit, kein neuer Build und kein Hardwaretest. UI-Politur bleibt zurückgestellt.


### Ergänzung – Inventur eigener Tasks (22.12.2026)

- [x] Eigene Projekt-Tasks identifiziert: audio-capture, ftx-decoder, NewsFeed, WeatherWorker und stationLogo.
- [x] Audio-Capture und FTX sind zeitkritische Pfade; sie bleiben außerhalb des Netzwerk-Worker-Refactors.
- [x] WifiScanner, TCP Remote, EiBi, ClockService und weitere geprüfte Loop-Services erzeugen in den geprüften Projektquellen keine eigenen Tasks.
- [ ] Framework-/Bibliotheks-Tasks und tatsächliche Laufzeit-Taskliste gesondert bewerten.
- [ ] Stack-HWM-Messungen für alle eigenen Tasks erst am Gerät erfassen.



### Nächster Umsetzungsschritt – UI-abgeleitete Demand-Leases

Die Worker-Freigabe wird zentral aus dem tatsächlichen UI-Zustand abgeleitet und nicht in einzelnen Menü-Back-Handlern verteilt:

- [x] Wetteransicht = Menüseite 18.
- [x] Newsfeed = FM-Layout 3.
- [x] Hauptloop kennt die aktiven Ansichts-/Modulationszustände.
- [ ] Demand-Update zentral im Hauptloop ergänzen: Weather nur bei aktiver Wetteransicht; News nur bei sichtbarem FM-Newsfeed.
- [ ] Beim Verlassen einer Ansicht Demand freigeben und Stop nur anfordern, nicht synchron abwarten.
- [ ] Worker-Completion im Loop nicht-blockierend einsammeln; Neustart erst nach sauberem Idle-Zustand.
- [ ] Reconnect startet nur aktuell aktive Demands neu.
- [ ] Web-Konfigurationsspeichern darf keinen versteckten Hintergrunddienst starten.
- [ ] Pro Loop höchstens einen neuen speicherintensiven Netzwerkworker starten.
- [ ] Audio-/FTX-Echtzeitpfade bleiben unangetastet.



### Ergänzung – Completion-Races und Reihenfolge im Hauptloop

- [x] News kann workerRunning=false setzen, bevor waitForStop() ausgeführt wird; dadurch kann die Completion-Semaphore un-konsumiert bleiben.
- [x] Weather hält taskHandle_ bis zum Completion-Take; die neue Poll-API muss Handle und Semaphore gemeinsam verwalten.
- [x] wifi.update() läuft vor newsService.update()/weatherService.update(); Encoder-Eingaben und Menüwechsel werden erst danach verarbeitet.
- [ ] Demand-Zustand deshalb nach den Eingabeereignissen zentral synchronisieren und vor dem Rendern/Loop-Ende an WifiClient übergeben.
- [ ] WifiClient verwaltet Completion-Polling, Disconnect-Stop und Startfreigabe; pro Loop höchstens einen neuen Netzwerkworker starten.
- [ ] Konfigurationsspeichern darf keinen Hintergrund-Demand erzeugen.
- [ ] Erst nach Umsetzung und Review des Zustandsautomaten Quellcodekorrekturen abschließen.


## Entscheidung – vollständige Entfernung des News-Features (22.12.2026)

Der Nutzer hat ausdrücklich bestätigt, dass News in Galaxy OS vollständig entfernt werden soll. Begründung: News wird auf dem ATS-Mini-Dev nicht mehr verwendet und ist auch im persönlichen Einsatz entbehrlich. Ziel ist nicht nur das Abschalten des Workers, sondern die Entfernung sämtlicher News-spezifischer Laufzeit-, UI-, Konfigurations- und Speicherpfade.

- [x] Umfang durch aktuellen Branch-Quellcode konkretisiert: `NewsService`, `WifiClient`-Anbindung, RSS-/Atom-Webkonfiguration (`/news/save`), NVS-Schlüssel (`newson`, `nmin`, `nurl1`–`nurl4`), Cache `/Extra/News`, News-Snapshot und Display-Renderer.
- [x] Alle aktiven Firmware-Referenzen in Hauptsketch, WLAN-Client, Display-Renderer und FM-Menümodell inventarisiert und entfernt.
- [x] Newsfeed-Layoutoption aus FM-Auswahl und Menümodell entfernt; DAB Style, TEF FM, Decoder und Live FFT bleiben erhalten.
- [x] News-Snapshot aus `DisplayDriver`-Schnittstellen und Hauptloop entfernt.
- [x] `NewsService.cpp` und `NewsService.h` gelöscht; News-Worker-/Semaphore-/Snapshot-Pfade entfernt.
- [x] News-Webformular, `/news/save`-Route, POST-Handler, RSS-/Atom-NVS-Konfiguration und `/Extra/News`-Cacheanlage entfernt.
- [x] Veraltete NVS-Schlüssel `newson`, `nmin` und `nurl1`–`nurl4` werden beim WLAN-Start entfernt.
- [x] Zentrale `.md`-Dokumente aktualisiert; historische Watchdog-Befunde bleiben als historische Befunde erhalten.
- [x] Restreferenzsuche in allen bearbeiteten aktiven Quelldateien: keine News-Service-, Request-, Webformular-, Feed-Konfigurations- oder Renderer-Referenzen mehr.
- [ ] Nutzer-Build und Hardwaretest stehen aus. Keine Actions manuell starten.

**Schutzumfang:** Weather, SNTP/ClockService, TCP Remote, EiBi, StationLogo, Audio-Capture, FTX/Decoder, DSP, FFT und WLAN-Grundbetrieb bleiben erhalten. Keine Änderungen an `main`; Arbeitsbranch bleibt `dev/first-build-preparation`.

**Verifizierter Ausgangsbefund:** `galaxy-os.ino` bindet `NewsService` ein, erzeugt den globalen Dienst, initialisiert ihn mit `WifiClient`, ruft `update()` im Hauptloop auf, legt `/Extra/News` an, fordert ihn beim FM-Layout 3 an und kopiert pro Loop einen News-Snapshot in den Display-Renderer. `WifiClient` enthält Workersteuerung, NVS-Konfiguration und ein RSS-/Atom-Webformular. `DisplayDriver` besitzt einen dedizierten TEF6686-Newsfeed-Renderer. Die vollständige Entfernung erfordert daher mehrere zusammenhängende Quelländerungen; sie ist mit diesem Dokumentationseintrag noch nicht implementiert.


**Code-Commits auf `dev/first-build-preparation`:**
- `e4d020d` – News-Worker-/Webkonfiguration aus `WifiClient` entfernt; alte NVS-Schlüssel werden bereinigt.
- `7cb0dac` – News-Schnittstellen und Member aus `WifiClient.h` entfernt.
- `671cd11` / `f3fe0e0` – Newsfeed-Renderer und News-Snapshot aus Display-API entfernt.
- `e5ad1de` / `32191b8` – Newsfeed-Menüeintrag und ID entfernt.
- `ba9f5db` – News-Service-Aufrufe, Snapshot und Layoutauswahl im Hauptsketch entfernt.
- `2a8c0b6` / `e45b8b4` – `NewsService.cpp` und `NewsService.h` gelöscht.

**Wichtige Einordnung:** News ist aus dem aktiven Code entfernt. Das beseitigt den News-Worker als möglichen Last-/WLAN-Auslöser, beweist aber nicht, dass der frühere Task-Watchdog-Reset ausschließlich durch News verursacht wurde. Weather-Lifecycle und der separate Brownout-Befund bleiben eigenständige Stabilitätsprüfpunkte.


## Übergabe für die nächste Sitzung – Stabilität vor Gerätetest (22.12.2026)

Die verbindliche, konsolidierte Arbeitsübergabe liegt in `docs/NEXT_SESSION_HANDOFF.md`. Sie beschreibt den bestätigten Weather-Lifecycle-Befund, den noch nicht implementierten Zustandsautomaten, die offenen Memory-/Task-Audits, Reset-/Brownout-Abgrenzung und die Testfreigaberegel.

- [x] Nutzerentscheidung dokumentiert: keine halben Sachen und kein vorschneller Gerätetest.
- [x] Logs werden erst angefordert, wenn nach statischer Prüfung eine konkrete Runtime-Frage verbleibt.
- [x] News-Entfernung als abgeschlossen und Weather-Lifecycle als weiterhin offen festgehalten.
- [ ] Weather-Aufrufpfade und UI-Übergänge vollständig prüfen.
- [ ] Weather-Worker-Zustandsautomat entwerfen und race-sicher implementieren.
- [ ] Weitere Nicht-Decoder-Memory-/Task-Prüfung abschließen.
- [ ] Buildstatus vom Nutzer abwarten; keine Actions/Builds durch den Assistenten.
- [ ] Gerätetest erst nach statischer Abschlussprüfung und verifiziertem Compile-Stand freigeben.

**Nächster Startpunkt:** Paket A aus `docs/NEXT_SESSION_HANDOFF.md` – vollständige Weather-Aufrufpfade und UI-Zustandsübergänge lesen. In diesem Übergabeschritt wurden keine Firmwaredateien geändert.
