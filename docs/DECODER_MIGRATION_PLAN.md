# Decoder-Migration: ATS Mini Dev nach Mini_OS

**Zielprojekt:** `firetvstick2k2-afk/Mini_OS`  
**Zielbranch:** `dev/first-build-preparation`  
**Referenzprojekt:** `firetvstick2k2-afk/ats-mini-dev`  
**Referenzbranch:** `development`  
**Status:** Vorgabe dokumentiert; Bestandsaufnahme und Portierung noch offen.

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
- [ ] Für jeden Decoder eine Zuordnung erstellen: ATS-Quelldateien, Mini_OS-Gegenstücke, zusätzliche Header/Quellen, Bibliotheken und Ressourcen.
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
- [ ] Vollständige Decoder-Liste beider Repositories erstellt.
- [ ] Datei-für-Datei-Mapping inklusive Blob-SHAs erstellt.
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
