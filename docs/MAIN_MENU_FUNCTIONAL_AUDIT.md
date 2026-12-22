# Galaxy OS – Hauptmenü- und Settings-Funktionsaudit

**Status:** Geplant – noch nicht begonnen  
**Stand:** 22.12.2026  
**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Arbeitsbranch:** `dev/first-build-preparation`

## Anlass und Nutzerbericht

Der Nutzer berichtet, dass deutlich mehr als die Hälfte und geschätzt über 80 %, möglicherweise 80–90 %, der sichtbaren Hauptmenüfunktionen nicht reagieren. Das betrifft ausdrücklich auch das Einstellungsmenü. Bei vielen Einträgen erscheinen die dahinter erwarteten Anwendungen oder Unterseiten überhaupt nicht.

Diese Prozentangabe ist eine Nutzereinschätzung und noch keine durch einen systematischen Eintrag-für-Eintrag-Test bestätigte Messung.

## Verbindliche Reihenfolge

- [ ] FT8 ORIGINAL vollständig nach ATS Mini Dev portieren und prüfen.
- [ ] FT8-FFT / AmberWave vollständig nach ATS Mini Dev portieren und prüfen.
- [ ] Automatische Compile-Runs und Nutzer-Hardwaretest für beide Decoder abschließen.
- [ ] Erst danach den vollständigen Hauptmenü-/Settings-Audit beginnen.

## Audit-Methode

Jeder sichtbare Menüpunkt wird einzeln verfolgt – vom gerenderten Eintrag bis zur tatsächlichen Anwendung:

1. Menüeintrag und sichtbarer Titel erfassen.
2. Zugehörige Menü-ID, Index-/Enum-Zuordnung und Auswahlzustand bestimmen.
3. Encoder-Drehung und Auswahlwechsel prüfen.
4. Klick-/Bestätigungsereignis bis zum konkreten Handler verfolgen.
5. Prüfen, ob der erwartete Dispatch-Zweig erreichbar ist.
6. Prüfen, ob Zielseite/-anwendung initialisiert und angezeigt wird.
7. Rücknavigation und Rückkehr ins Menü prüfen.
8. Fehlerursache und Reproduktionsschritte dokumentieren.

## Gesonderter Settings-Audit

- [ ] Alle Einstellungsgruppen und Einträge inventarisieren.
- [ ] Öffnen und Anzeigen jeder Einstellungsseite prüfen.
- [ ] Jede Option auf Änderbarkeit prüfen.
- [ ] Speichern und Persistenz prüfen.
- [ ] Wiederherstellung nach Neustart prüfen.
- [ ] Nicht reagierende Optionen von nur visuell nicht aktualisierten Optionen unterscheiden.

## Fehlerklassen

- Fehlender oder nicht verbundener Event-Handler.
- Falsche Menü-ID, Index- oder Enum-Zuordnung.
- Nicht erreichbarer Dispatch-Zweig.
- Fehlende Initialisierung oder Service-Abhängigkeit.
- Nicht implementiertes Ziel.
- Fehler beim Rendern oder bei der Navigation.
- Aktion wird ausgeführt, aber Zustand/Anzeige nicht aktualisiert.
- Einstellung wird angezeigt, aber nicht gespeichert oder geladen.

## Funktionsmatrix

Die Matrix wird beim Audit mit konkreten Menüeinträgen gefüllt. Noch nicht geprüfte Einträge werden ausdrücklich als „offen“ markiert und nicht als funktionierend oder defekt ausgegeben.

| Menübereich / Eintrag | Öffnet | Handler / Ziel geprüft | Ergebnis | Nächster Schritt |
|---|---|---|---|---|
| Hauptmenü – Inventar ausstehend | Offen | Offen | Nicht geprüft | Einträge inventarisieren |
| Einstellungen – Inventar ausstehend | Offen | Offen | Nicht geprüft | Einträge inventarisieren |

## Reparaturregeln

- Keine pauschale Neuschreibung des Menüs vor dem Audit.
- Bestehende funktionierende Radio-, Audio- und Decoderpfade schützen.
- Jeden Defekt bis zur konkreten Ursache zurückverfolgen.
- Reparaturen in logisch zusammengehörigen, überschaubaren Paketen durchführen.
- Keine Funktionen nur wegen eines fehlenden Handlers aus der Oberfläche entfernen.
- Vor jeder Codeänderung aktuelle Dateien und Blob-SHAs aus GitHub abrufen.
- Ausschließlich `dev/first-build-preparation`; `main` bleibt unangetastet.
- Keine GitHub Actions manuell starten.
- Compile-Ergebnisse nur nach tatsächlicher Prüfung als erfolgreich markieren.
- Jeden erledigten Schritt, jeden offenen Punkt und neue Nutzerideen in Markdown dokumentieren.

## Abnahmekriterien

- [ ] Jeder sichtbare Menüpunkt hat ein dokumentiertes erwartetes Ziel.
- [ ] Jeder Menüpunkt reagiert auf Auswahl und Bestätigung wie vorgesehen.
- [ ] Jede erwartete Anwendung/Unterseite öffnet zuverlässig.
- [ ] Rücknavigation funktioniert.
- [ ] Jede Einstellung lässt sich bedienen und wird korrekt gespeichert/wiederhergestellt.
- [ ] Keine Regression in zuvor funktionierenden Radio-/Decoderfunktionen.
- [ ] Automatische Compile-Prüfung abgeschlossen und Ergebnis dokumentiert.
- [ ] Nutzer-Hardwaretest abgeschlossen.

**Wichtig:** Dieses Dokument ist ein vorgemerkter Auditplan. Es behauptet nicht, dass die Hauptmenüprüfung bereits durchgeführt wurde.
