# ATS Mini Dev ↔ Mini_OS – Best-of-both Vergleich

**Repositories**
- Mini_OS: `firetvstick2k2-afk/Mini_OS`, Branch `dev/first-build-preparation`
- Referenz: `firetvstick2k2-afk/ats-mini-dev`, Branch `development`

## Verbindliche Entscheidungsregel

Nicht pauschal ATS Mini Dev kopieren. Für jeden Bereich beide Implementierungen und ihre Zielumgebung vergleichen:
1. Bewährtes Radio-, Decoder- und Layoutverhalten aus ATS Mini Dev als Referenz nutzen.
2. Nachweislich bessere Mini_OS-Lösungen für Speicherverwaltung, RAM/PSRAM, Synchronisation, Ressourcenfreigabe und Stabilität behalten.
3. Die technisch bessere, sichere und messbare Lösung wählen – unabhängig vom Ursprung.
4. Abweichungen, Gründe, Risiken und offene Messungen dokumentieren.
5. Decoder-Worker und AudioCapture bleiben im aktuellen allgemeinen Memory-Optimierungsschritt unangetastet.

## StationLogoClient – Quellvergleich

### Gemeinsames Verhalten
- Beide Implementierungen halten einen geladenen Senderlogo-Block im RAM.
- Allokation bevorzugt PSRAM; bei Fehlschlag wird interner RAM versucht.
- Ein alter Logo-Block wird beim erfolgreichen Ersetzen durch einen neuen Block freigegeben.
- Der Lookup läuft als kurzlebiger Task; die Logo-Daten und der Mutex bleiben unabhängig davon erhalten.
- In den geprüften Client-/Layout-Dateien gibt es keinen expliziten Freigabepfad beim Verlassen des DAB-Layouts.

### Mini_OS-Vorteil
- Die retained Logo-Kopie wird über `MemoryManager::allocate/deallocate` verwaltet und ist damit in die vorhandene Modul-/Region-Bilanzierung eingebunden.
- ATS verwendet an dieser Stelle direkte `heap_caps_malloc/heap_caps_free`-Aufrufe.
- Diese Mini_OS-Speicherintegration bleibt erhalten; ein Rückbau auf rohe Heap-Aufrufe wäre kein Fortschritt.

### Layout-Lebenszyklus in Mini_OS
- `DisplayDriver::setFmLayout()` setzt aktuell nur die Layout-ID und invalidiert das Redraw-Generation-Flag.
- Der Renderer sperrt/verwendet das Logo nur bei `fmLayout_ == 0` und FM-Modulation.
- Die Logo-Allokation wird beim Verlassen des Layouts derzeit nicht ausdrücklich freigegeben.
- Ein laufender Lookup kann nach einer Freigabe noch fertig werden und erneut ein Logo installieren. Eine sichere Lösung muss diesen Race-Fall berücksichtigen.

## Zielverhalten (Nutzerentscheidung 2026-12-21)

- Logo bleibt im RAM, solange das DAB-/FM-Standardlayout aktiv ist und es benötigt wird.
- Beim Wechsel auf ein anderes Layout wird der nicht mehr benötigte Logo-Block freigegeben.
- Beim erneuten Wechsel zurück muss der Lookup wieder möglich sein.
- Freigabe, Renderer-Lock und spätere Installation werden race-sicher über den bestehenden Mutex koordiniert.
- Keine Änderungen an Decoder-Workern oder AudioCaptureService.

## Offene Arbeit

- [ ] Freigabe-/Retention-API für StationLogoClient entwerfen.
- [ ] Laufenden Lookup gegen spätere Installation nach Layoutwechsel absichern.
- [ ] Retry-/Request-Gating beim Wiedereintritt ins DAB-Layout zurücksetzen bzw. korrekt neu bewerten.
- [ ] Zentrale Layoutwechselpfade vollständig erfassen und Freigabe dort zuverlässig auslösen.
- [ ] Heap-/PSRAM-Messwerte vor, während und nach Layoutwechsel auf Hardware vergleichen.
- [ ] Quellvergleich nach Umsetzung wiederholen; ATS-Verhalten nicht ungeprüft überschreiben.

## Prüfstand

Statische Quellprüfung am 2026-12-21. Keine Firmware-Datei geändert, kein Build/Actions/Flash gestartet und keine Hardwaremessung durchgeführt.


## MEM-08 – Umsetzung im Mini_OS (2026-12-21)

- [x] Mini_OS MemoryManager-Allokation beibehalten; kein Wechsel zu rohen Heap-Aufrufen aus ATS.
- [x] Layoutwechsel-Freigabe in Mini_OS ergänzt, da sie im geprüften ATS-Logo-Client nicht vorhanden war.
- [x] Laufende Lookups über Generationstoken gegen verspätete Installation nach Layoutwechsel abgesichert.
- [x] Renderer-/Freigabe-Synchronisation über den vorhandenen Logo-Mutex beibehalten.
- [x] DAB-Logo bleibt bei bloßem Öffnen eines Menüs erhalten; Freigabe bei anderem FM-Layout bzw. Wegwechsel von FM.
- [ ] Build- und Hardwareverifikation.
