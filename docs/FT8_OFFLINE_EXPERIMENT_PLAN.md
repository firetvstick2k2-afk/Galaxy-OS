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
