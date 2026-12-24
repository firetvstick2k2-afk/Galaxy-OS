# Repository Identity Guard – Galaxy-OS

**Stand:** 22.12.2026  
**Gültig für:** alle künftigen Arbeiten an Galaxy-OS und allen verknüpften Referenzprojekten.

## 1. Verbindliche Projektidentität

| Rolle | Repository | Branch / Referenz | Schreibregel |
|---|---|---|---|
| Aktives Zielprojekt | `firetvstick2k2-afk/Galaxy-OS` | `dev/first-build-preparation` | Änderungen ausschließlich hier |
| Geschütztes Referenzsystem | `firetvstick2k2-afk/ats-mini-dev` | `development` | Nur lesen; keinerlei Änderungen |
| Geschützter Branch | Galaxy-OS | `main` | Nie ändern, außer nach ausdrücklichem „Please Main überschreiben“ |

**Wichtig:** Der ähnlich klingende Projektname oder ein passender Dateipfad ist kein Identitätsnachweis. Entscheidend sind immer Repository-Owner, Repository-Name, vollständige URL und der tatsächlich ausgewählte Branch.

## 2. ATS Mini Dev – Schreibsperre

`ats-mini-dev` ist ein funktionierendes Referenzsystem und bleibt unverändert. Es darf bei Galaxy-OS-Arbeiten ausschließlich lesend zum Vergleich herangezogen werden.

- [x] Sauberer Referenzstand auf `development`: `f018c5181657a5199d897a88bc505a9ba48509d3`.
- [x] Sicherheitskopie der vorherigen Branch-Spitze: `backup/pre-galaxy-os-cleanup-2026-12-22`.
- [x] Gesicherte vorherige Branch-Spitze: `98dc7ed5be8c7d0ef94253e1b8da93182fa1bde3`.
- [x] `development` wurde mit erwarteter SHA-Prüfung auf den sauberen Stand zurückgesetzt.
- [x] Backup-Branch und sauberer Branch wurden nach dem Rollback kontrolliert.
- [ ] GitHub-seitige zusätzliche Schreibsperre/Ruleset für ATS Mini Dev separat prüfen und, falls verfügbar, einrichten.

**Nicht erlaubt:** Commits, Dateiänderungen, Cherry-Picks, Branch-Resets oder sonstige Schreiboperationen in `ats-mini-dev`. Die vorhandene Sicherung ist nur für lesenden Vergleich und Wiederherstellung gedacht.

## 3. Inventar der versehentlichen Galaxy-OS-Arbeiten in ATS Mini Dev

Die folgenden Commits sind anhand der Bereinigungsdokumentation auf dem Backup-Branch und der jeweiligen Commit-Diffs identifiziert. Sie sind eine gezielte Inventarliste der fehlzugeordneten WLAN-/NTP-Arbeiten – keine Aufforderung, sie in ATS Mini Dev wiederherzustellen oder ungeprüft nach Galaxy-OS zu übernehmen.

### WLAN-Lifecycle

| Commit | Datei | Inhalt |
|---|---|---|
| `b00b4c1cd2bc744d4aac7f44cc14cf8c62405a9d` | `ats-mini/Network.cpp` | Nicht-blockierenden WLAN-Verbindungs-Lifecycle ergänzt; `WiFiMulti`-Pfad entfernt und Verbindungszustände/Timeouts eingeführt. |
| `ec8f5bd087ba936abe108762db0bb4f9e699e9bc` | `ats-mini/Network.cpp` | Alten blockierenden `WiFiMulti`-Connector entfernt. |
| `ca21bb73f703c7013a749f94235c620739dea2b4` | `DEVELOPMENT_HANDOFF.md` | WLAN-Lifecycle-Arbeitsstand dokumentiert. |
| `934cb63560062ebe2065b5bd42621255dd95def0` | `DEVELOPMENT_HANDOFF.md` | WLAN-Connector-Bereinigung und Prüfstatus dokumentiert. |

### NTP-Lifecycle

| Commit | Datei | Inhalt |
|---|---|---|
| `16efa57f0720cce7da68bbbb465620f6b8343a98` | `DEVELOPMENT_HANDOFF.md` | Galaxy-OS-NTP-Lifecycle als Übergabe dokumentiert. |
| `b6b3fdb735464ce3b5de080d213bdb0fe36d8dd6` | `ats-mini/Network.cpp` | Asynchronen NTP-/SNTP-Lifecycle ergänzt und blockierenden NTPClient-Pfad ersetzt. |
| `1fb7cbb2ebb47ad9c6b789716096538a8c55ee5b` | `ats-mini/ats-mini.ino` | NTP-Lifecycle-Polling in den Netzwerk-Tick verlagert. |
| `9de1093502d1c906a43da28c53984f5988d9a94c` | `ats-mini/Network.cpp` | Begrenzte NTP-Wiederholungen und Vier-Stunden-Folgeabgleich ergänzt. |
| `0363b88ab36f1a026ea8e6fdde031740d417a478` | `ats-mini/Network.cpp` | WLAN-Statusanzeige vor NTP-Fortschrittsanzeige erhalten. |
| `f1767034141401b0e9cedaf792f6d06642f67c68` | `DEVELOPMENT_HANDOFF.md` | Umgesetzten Galaxy-OS-SNTP-Lifecycle und offene Build-/Geräteprüfungen dokumentiert. |

### Abgleich nach dem Rollback

- [x] Die Bereinigungsnotiz `docs/REPOSITORY_CLEANUP_2026-12-22.md` ist auf dem Backup-Branch vorhanden.
- [x] Der GitHub-Commitvergleich zwischen sauberem Stand `f018c518...` und Backup-Spitze `98dc7ed5...` meldete 47 Commits Vorsprung, keinen Rückstand und als abschließenden Tree-Unterschied nur die hinzugefügte Bereinigungsnotiz.
- [x] Die dokumentierten WLAN-/NTP-Änderungen wurden somit nicht als aktiver Firmware-Endzustand auf `development` belassen; der Branch wurde auf den sauberen Referenzstand zurückgesetzt.
- [ ] Vor einer eventuellen Übernahme einzelner Ideen nach Galaxy-OS jeden Punkt technisch neu bewerten und ausschließlich im Galaxy-OS-Zielbranch implementieren.

## 4. Pflichtprüfung zu Beginn jeder GitHub-Sitzung

Vor dem Öffnen/Lesen von Quelldateien und zwingend erneut vor jedem Schreibzugriff:

1. Repository-Metadaten abrufen und Owner/Name mit der Projektzuordnung vergleichen.
2. Vollständige Repository-URL gegen die kanonische URL prüfen.
3. Vorhandensein und exakten Namen des erlaubten Arbeitsbranches prüfen.
4. Sicherstellen, dass kein Schreibzugriff auf `ats-mini-dev` oder Galaxy-OS-`main` vorbereitet wird.
5. Bei jeder Abweichung **sofort abbrechen**. Keine Dateien lesen oder ändern, bis die Projektzuordnung geklärt ist.
6. Erst nach bestandener Identitätsprüfung relevante Dateien lesen.
7. Vor jeder Dateiänderung den aktuellen Dateiinhalt und Blob-SHA frisch abrufen; mit genau diesem SHA aktualisieren.
8. Nach dem Commit Repository, Branch, Commit-SHA und geänderte Dateien erneut verifizieren.

### Verbindliche Identitätsausgabe

Vor einem Arbeitspaket intern festhalten:

- Repository: `owner/name`
- Canonical URL
- Arbeitsbranch
- erwartete Branch-Regel
- Schreibziel
- geschützte Referenzen

Ein bloßes „wir sind in Galaxy-OS“ ohne erneuten Abgleich zählt nicht als Prüfung.

## 5. Lokale automatische Prüfung beim Öffnen in VS Code

- [x] Ein Repo-Guard-Skript prüft die lokale Git-Remote-URL und den aktiven Branch.
- [x] Eine VS-Code-Aufgabe startet die Prüfung beim Öffnen des Workspace (`runOn: folderOpen`).
- [ ] Workspace-Vertrauen in VS Code muss vom Nutzer freigegeben sein, damit die automatische Aufgabe laufen darf.
- [ ] Nach dem Einrichten einmal bewusst testen, dass ein falsches Repository und ein falscher Branch mit Fehler abbrechen.

**Grenze:** Diese lokale Aufgabe läuft in VS Code/kompatiblen Workspaces, nicht beim bloßen Öffnen der GitHub-Webseite und nicht automatisch innerhalb einer ChatGPT-Connector-Sitzung. Deshalb bleibt die Pflichtprüfung aus Abschnitt 4 für jede ChatGPT-GitHub-Arbeit zusätzlich verbindlich.

## 6. Arbeitsregeln

- Nur `dev/first-build-preparation` für Galaxy-OS-Schreibarbeiten.
- `main` bleibt unangetastet, bis ausdrücklich „Please Main überschreiben“ gesagt wird.
- Änderungen in sinnvollen Paketen committen.
- Alle erledigten Punkte mit [x], offenen Punkte mit [ ] und neue Ideen in Markdown dokumentieren.
- Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests durch den Assistenten starten.
- Keine Tests oder Builds als erfolgreich bezeichnen, solange sie nicht tatsächlich geprüft wurden.
- Keine Inhalte aus dem ATS-Backup ungeprüft übernehmen.
