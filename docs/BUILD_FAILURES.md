# Build-Fehlerprotokoll

Dieses Dokument hält fehlgeschlagene Compile-Runs, ihre nachgewiesenen Ursachen, Korrekturen und die noch ausstehenden Prüfungen fest.

## 2026-12-21 – ATS Mini OS First Compile, Run #104

- **Repository:** `firetvstick2k2-afk/Mini_OS`
- **Branch:** `dev/first-build-preparation`
- **Commit des Runs:** `09d607574c74fd36237533933aa8e44063d923fa`
- **Workflow:** ATS Mini OS - First Compile (manual only)
- **Run:** [GitHub Actions #104](https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50737423464)
- **Ergebnis:** fehlgeschlagen beim Schritt `Compile ATS Mini OS scaffold`.
- **Fehler:** `src/digital/ftx/FtxDecoderService.h:9: fatal error: ../audio/AudioCaptureService.h: No such file or directory`.

### Nachgewiesene Ursache

`FtxDecoderService.h` liegt unter `src/digital/ftx/`. Der bisherige relative Include-Pfad `../audio/AudioCaptureService.h` löste daher auf `src/digital/audio/` auf. Die tatsächlich vorhandene Datei liegt unter `src/audio/AudioCaptureService.h`.

### Korrektur

- [x] Aktuellen Header vor Änderung abgerufen; ursprünglicher Blob-SHA: `9b0f8791ebf590edfd4832cca8f152c01a99bac2`.
- [x] Include-Pfad auf `../../audio/AudioCaptureService.h` korrigiert.
- [x] Änderung auf dem Branch `dev/first-build-preparation` committed: `c2c1b6f67803a2f3bd0085145a1d5728b58e05f9`.
- [x] Keine Änderung an ATS-Referenzrepository, `main`, Radio-Logik oder Menü-Routing vorgenommen.

### Noch offen

- [ ] Nächsten automatisch durch einen Firmware-Push ausgelösten Compile-Run auswerten.
- [ ] Ergebnis und gegebenenfalls nächste Compilerfehlermeldung prüfen.
- [ ] Erst nach erfolgreichem Compile weitere Menü-Routing-Piloten ausbauen.

**Wichtig:** Die Include-Korrektur ist committed, aber noch nicht durch einen erneuten Build verifiziert. Firmware-Commits auf diesem Arbeitsbranch starten gemäß der dokumentierten Freigabe automatisch einen Compile-Run.


## 2026-12-21 – Workflow auf Commit-Push umgestellt

- [x] Nutzer hat ausdrücklich freigegeben, dass Firmware-Commits auf diesem Arbeitsbranch automatisch einen Compile-Run starten dürfen.
- [x] Workflow bleibt zusätzlich manuell über `workflow_dispatch` startbar.
- [x] Automatischer Trigger ist auf `dev/first-build-preparation` begrenzt.
- [x] Pfadfilter beschränken automatische Runs auf Änderungen unter `firmware/ats-mini-os/**` oder am Workflow selbst; reine Dokumentations-Commits starten keinen Build.
- [x] Kein Push-Trigger für `main` und keine Änderung am ATS-Referenzrepository.
- [ ] Ersten automatisch ausgelösten Run nach diesem Workflow-Commit auswerten.

**Hinweis:** Der Commit der Workflow-Datei selbst löst wegen des Pfadfilters einen Compile-Run aus. Weitere Firmware-Commits auf diesem Branch lösen ebenfalls einen Run aus. Dokumentations-Commits allein lösen keinen Run aus.


## 2026-12-21 – ATS Mini OS First Compile, Run #105

- **Repository:** `firetvstick2k2-afk/Mini_OS`
- **Branch:** `dev/first-build-preparation`
- **Commit des Runs:** `d62942385c814d140a8c4bc841d73c9c26621945`
- **Workflow:** ATS Mini OS - First Compile (commit + manual)
- **Run:** [GitHub Actions #105](https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50748236389)
- **Ergebnis:** fehlgeschlagen beim Schritt `Compile ATS Mini OS scaffold`; Setup, Checkout, ESP32-Core-Installation und Bibliotheksprüfungen waren erfolgreich.

### Nachgewiesene Compilerfehler

- `FtxDecoderService.cpp`: `BootDiagnostics` war nicht deklariert, obwohl `BootDiagnostics.h` unter `src/system/` vorhanden ist. Es fehlte der relative Include `../../system/BootDiagnostics.h`.
- `AmberwaveFtxLayout.cpp`: Zwei Aufrufe von `drawFitText()` übergaben vier Argumente; die Template-Funktion erwartet zusätzlich das Canvas-Objekt als erstes Argument.

### Korrekturen

- [x] Aktuellen Stand und Blob-SHA von `FtxDecoderService.cpp` vor Änderung abgerufen: `5bb8a67ce8a692fbb0ff52d3c5b4dd38ae9adf32`.
- [x] Fehlenden Include für `BootDiagnostics.h` ergänzt.
- [x] Aktuellen Stand und Blob-SHA von `AmberwaveFtxLayout.cpp` vor Änderung abgerufen: `9e54ea16492c0ace1d0072f49fcdcf834f26c004`.
- [x] Beide Aufrufe um das fehlende `canvas`-Argument ergänzt.
- [ ] Nächsten automatisch ausgelösten Compile-Run auswerten; die Korrekturen sind noch nicht durch einen Build bestätigt.

### Nebenbefunde

- Warnungen zu veralteten `volatile`-Inkrementen und Format-Spezifizierern sind vorhanden, waren aber nicht die Ursache für den Abbruch.
- Keine Änderung an `main`, dem ATS-Referenzrepository oder der Menü-Routing-Logik.


## 2026-12-21 – ATS Mini OS First Compile, Run #107

- **Branch:** `dev/first-build-preparation`
- **Commit des Runs:** `bd4adf33b4fadc7aee4342398a41f40bd529988d`
- **Run:** [GitHub Actions #107](https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50749088869)
- **Ergebnis:** Setup, Checkout, ESP32-Core 3.3.12, SI4735, LovyanGFX und ArduinoJson erfolgreich; Compile-Schritt fehlgeschlagen.

### Nachgewiesene Compilerfehler

1. `DisplayDriver.cpp`: `drawAmberwaveFtxLayout(lgfx::LGFX_Device&)` akzeptierte kein `lgfx::LGFX_Sprite`. Der generische Displaypfad instanziiert den FTX-Bildschirm sowohl für Sprite als auch Device.
2. `WifiClient.cpp`: `String::trim()` wurde durch `#define trim experimental_trim` aus `ExperimentalSymbols.h` umgeschrieben. Das Makro gelangte über `FtxDecoderService.h` in fremde Produktions-TUs und erzeugte den Fehler `String has no member named experimental_trim`.

### Korrekturen

- [x] Vor Änderungen aktuelle Blob-SHAs aller betroffenen Quell- und Dokumentationsdateien abgerufen.
- [ ] Renderer-Einstieg für `LGFX_Device` und `LGFX_Sprite` über eine gemeinsame interne Template-Implementierung bereitstellen.
- [ ] Das `trim`-Makro beim Einbinden des experimentellen Decoders in `FtxDecoderService.h` per `push_macro/pop_macro` lokal isolieren.
- [ ] Folge-Run nach dem gemeinsamen Commit auswerten.

### Einordnung

Die vorherigen Korrekturen aus Run #105 wurden vom Compiler passiert: die vorherigen `BootDiagnostics`- und `drawFitText`-Fehler erscheinen nicht mehr als Fehler. Warnungen zu Format-Spezifizierern, `volatile` und IRAM-Attributen bleiben Nebenbefunde und waren nicht der Abbruchgrund dieses Runs.

## 2026-12-21 – Memorymanagement Stack-Diagnose, Run #147

- **Commit des Runs:** `26c4e8d07a07069aca3f9a091e15c80fd7a5c99d`
- **Run:** https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50904159749
- **Ergebnis:** fehlgeschlagen im Compile-Schritt.

### Nachgewiesener Compilerfehler

`firmware/ats-mini-os/src/logo/StationLogoClient.cpp:270`:
`error: 'BootDiagnostics' has not been declared`

Die neue StationLogo-Stackdiagnose rief `BootDiagnostics::printf()` auf, ohne die Deklaration einzubinden.

### Korrektur

- [x] Vollständigen aktuellen Quelltext und Blob-SHA vor der Änderung abgerufen.
- [x] Fehlenden direkten Include `#include "../system/BootDiagnostics.h"` ergänzt.
- [x] Korrektur committed: `d6e9629fec00eb4934979b987af88b298e9dacc6`.
- [ ] Automatisch ausgelösten Run #148 prüfen: https://github.com/firetvstick2k2-afk/Mini_OS/actions/runs/50906670989
- [ ] Compile-Erfolg erst nach tatsächlichem Abschluss des Runs bestätigen.

**Einordnung:** Die Korrektur ergänzt nur einen fehlenden Header-Include. Keine Worker-Lifecycle-, Stackgrößen-, Decoder-, Audio- oder DSP-Änderung.
