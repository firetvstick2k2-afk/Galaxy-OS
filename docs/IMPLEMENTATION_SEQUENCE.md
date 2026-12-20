# Mini_OS – verbindliche nächste Arbeitsschritte

**Projekt:** `firetvstick2k2-afk/Mini_OS`  
**Branch:** `dev/first-build-preparation`  
**Status:** Reihenfolge vom Nutzer bestätigt; Umsetzung noch nicht begonnen.

## Aktuell gültige Reihenfolge

- [ ] **1. Vollständige Modul-Inventur (läuft):** Alle bisher nicht geprüften Mini_OS-Module auf eigene FreeRTOS-Tasks, Timer, Software-Timer, Callbacks, asynchrone Worker und dynamisch gehaltene Ressourcen untersuchen. Dazu insbesondere FM-Panorama, WiFiScanner, TcpRemoteService, FileManager und weitere noch nicht geprüfte Module. Fundstellen, Start-/Stop-Pfade und Datei-SHAs dokumentieren.
- [ ] **2. Audio-Capture:** Den AudioCaptureService nach dem bewährten Lifecycle-Prinzip aus ATS Mini Dev umbauen: bedarfsgerechter Start beim ersten Subscriber und kontrollierte Selbstbeendigung, wenn keine Subscriber mehr vorhanden sind. Race Conditions beim gleichzeitigen Subscribe/Shutdown absichern.
- [ ] **3. FTX:** FTX-Worker mit kooperativem Stop-Request, Queue-Wakeup, Completion-Synchronisation und sicherer Ressourcenfreigabe versehen. Ressourcen bei nicht bestätigtem Worker-Ende nicht voreilig löschen.
- [ ] **4. Weather und News:** Beide Worker mit kontrolliertem Shutdown und sicherer Wiederstartbarkeit ausstatten. WLAN-Suspend/Resume und die tatsächliche Abhängigkeit der Dienste berücksichtigen.
- [ ] **5. Speicher- und Stack-Messungen:** Task-Stack-High-Water-Marks, Task-Anzahl, Lifecycle-Ereignisse sowie internen Heap, Largest Block und PSRAM vor/nach Start und Stop erfassen.

## Zwischeninfo für die spätere Decoder-Arbeit

Der Nutzer hat zusätzlich klargestellt: Die Decoder in Mini_OS sollen später durch die bereits überarbeiteten Decoder aus `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, möglichst vollständig 1:1 ersetzt werden. Dazu gehören die jeweilige Decoderlogik, Hilfsdateien, Worker-Lifecycle-Implementierung und Ressourcenverwaltung. Notwendige Anpassungen sollen auf die Mini_OS-Integrationsschicht begrenzt und dokumentiert werden.

**Diese Decoder-Austauschaktion ist ausdrücklich nicht der nächste Arbeitsschritt.** Sie wird erst nach der oben festgelegten Stabilitätsarbeit und nach gesonderter Datei-/Abhängigkeits-Gegenüberstellung angegangen.

## Arbeitsregeln

- Ausschließlich auf `dev/first-build-preparation` arbeiten; `main` nicht anfassen.
- Vor jeder Codeänderung vollständigen aktuellen Dateiinhalt und Blob-SHA abrufen.
- Änderungen klein und nachvollziehbar gruppieren; Dokumentation bei jedem Schritt aktualisieren.
- Keine GitHub Actions und keine Builds starten. Builds und Hardwaretests führt der Nutzer selbst durch.
- Keine Stabilität oder erfolgreiche Tests behaupten, bevor diese tatsächlich durch Nutzer-Build und Gerätetest bestätigt sind.

## Inventur-Zwischenstand (2026-12-21)\n\n- [x] Zentrale Hauptschleife und bisher bekannte Worker-Services als Ausgangsbasis geprüft.\n- [x] FM-Audio-FFT, FM-Panorama, Live-Panorama, WiFiScanner, TcpRemoteService, FileManager, StorageDiscovery und EiBiService auf eigene Tasks/Timer bzw. Loop-Verarbeitung geprüft.\n- [x] Zusätzlichen kurzlebigen Task `stationLogo` in StationLogoClient entdeckt und im Lifecycle-Audit ergänzt.\n- [ ] Übrige Module/Quell- und Headerdateien vollständig auf weitere Task-Erzeugung, Timer, Callback-Lebensdauer und asynchrone Ressourcen prüfen.\n- [ ] StationLogoClient-Task auf Objektlebensdauer, parallele Starts und Fehler-/Ressourcenpfade vertieft prüfen.\n\n## Fortschrittsprotokoll

- [x] Reihenfolge der nächsten Arbeiten vom Nutzer bestätigt.
- [x] Decoder-1:1-Austausch als spätere Zielvorgabe festgehalten, ohne die aktuelle Reihenfolge zu ändern.
- [ ] Modul-Inventur abgeschlossen.
- [ ] Audio-Capture-Lifecycle umgesetzt.
- [ ] FTX-Shutdown umgesetzt.
- [ ] Weather-/News-Shutdown umgesetzt.
- [ ] Speicher-/Stack-Messungen ergänzt.
- [ ] Nutzer-Build und Hardwaretests ausgewertet.

**Aktueller technischer Stand:** Noch keine Codeänderungen aus dieser Arbeitsreihenfolge. Kein Build, keine Actions, kein Flash.
