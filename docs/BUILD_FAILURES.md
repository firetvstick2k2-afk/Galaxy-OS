# Build-Fehlerprotokoll

Dieses Dokument hält fehlgeschlagene manuelle Compile-Runs, ihre nachgewiesenen Ursachen, Korrekturen und die noch ausstehenden Prüfungen fest.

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

**Wichtig:** Die Include-Korrektur ist committed, aber noch nicht durch einen erneuten Build verifiziert. Es wird kein Build und keine GitHub Action automatisch gestartet.


## 2026-12-21 – Workflow auf Commit-Push umgestellt

- [x] Nutzer hat ausdrücklich freigegeben, dass Firmware-Commits auf diesem Arbeitsbranch automatisch einen Compile-Run starten dürfen.
- [x] Workflow bleibt zusätzlich manuell über `workflow_dispatch` startbar.
- [x] Automatischer Trigger ist auf `dev/first-build-preparation` begrenzt.
- [x] Pfadfilter beschränken automatische Runs auf Änderungen unter `firmware/ats-mini-os/**` oder am Workflow selbst; reine Dokumentations-Commits starten keinen Build.
- [x] Kein Push-Trigger für `main` und keine Änderung am ATS-Referenzrepository.
- [ ] Ersten automatisch ausgelösten Run nach diesem Workflow-Commit auswerten.

**Hinweis:** Der Commit der Workflow-Datei selbst löst wegen des Pfadfilters einen Compile-Run aus. Weitere Firmware-Commits auf diesem Branch lösen ebenfalls einen Run aus. Dokumentations-Commits allein lösen keinen Run aus.
