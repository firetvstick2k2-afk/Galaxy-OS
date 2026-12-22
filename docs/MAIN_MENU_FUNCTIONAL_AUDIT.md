# Galaxy OS – Hauptmenü- und Settings-Funktionsaudit

**Status:** In Arbeit – statische Quellprüfung läuft; Reparaturpaket noch nicht freigegeben  
**Stand:** 22.12.2026  
**Repository:** `firetvstick2k2-afk/Galaxy-OS`  
**Arbeitsbranch:** `dev/first-build-preparation`  
**Aktueller geprüfter HEAD:** `98c529fd505de3abf7f49b5155722be6bf30b64e`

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


## ATS Mini Dev – vollständige Funktionsparität und Sternchen-Markierung

### Grundprinzip: erst portieren, dann ersetzen

- [ ] Galaxy OS und ATS Mini Dev vollständig inventarisieren und Menüeinträge/Funktionen einander zuordnen.
- [ ] Alle Decoder und Menüfunktionen aus Galaxy OS, die mit einem kleinen Sternchen (`*`) markiert sind, als noch nicht final bzw. als Portierungs-/Ersatzkandidaten erfassen. Die genaue Bedeutung jedes vorhandenen Sternchens wird beim Inventar anhand des Quellcodes geprüft.
- [ ] Alle in Galaxy OS noch fehlenden, aber in ATS Mini Dev vorhandenen Funktionen ebenfalls in der Funktionsmatrix erfassen und im Galaxy-OS-Menü mit einem kleinen `*` als „noch zu portieren“ markieren.
- [ ] Das Sternchen ist ein transparenter Arbeitsstatus und darf nicht fälschlich als „funktioniert“ oder „fertig“ verstanden werden.
- [ ] Für jeden Decoder die ATS-Mini-Dev-Referenz vollständig erfassen: Decoderkern/Anbindung, UI, Farben, Schriftarten, Layouts, Untermenüs, Bedienlogik, Encoder-/Tastenaktionen, Statusanzeigen und Rücknavigation.
- [ ] Decoder möglichst originalgetreu und vollständig eins zu eins aus ATS Mini Dev nach Galaxy OS portieren. Keine bloße optische Nachbildung und keine eigenmächtigen Funktionsvereinfachungen.
- [ ] Den vorhandenen Galaxy-OS-Altdecoder während der Portierung zunächst behalten. Er wird bis zum vollständigen Abschluss nicht gelöscht und nicht vorzeitig durch einen halbfertigen Port ersetzt.
- [ ] Den neuen ATS-Port zunächst parallel bzw. isoliert integrieren, soweit die Architektur dies erlaubt, und ihn vollständig gegen die ATS-Referenz prüfen.
- [ ] Erst nach bestätigter Funktions- und UI-Parität, erfolgreichem Compile und Hardwaretest den überholten Galaxy-OS-Altdecoder entfernen.
- [ ] Vor dem Löschen sicherstellen, dass keine anderen Menüs, Anwendungen oder gemeinsamen Bibliotheken den Altdecoder noch verwenden.
- [ ] Löschung und Umschaltung separat dokumentieren und in einem eigenen Commit durchführen; keine Altimplementierung vorzeitig entfernen.
- [ ] Nach erfolgreicher Übernahme das Sternchen am betreffenden Menüeintrag entfernen und den Portierungsstatus in der Matrix auf erledigt setzen.

### Portierungs-Abnahmekriterien je Decoder

| Prüffeld | Muss vor Entfernung des Altdecoders erfüllt sein |
|---|---|
| Funktionsumfang | Alle ATS-Funktionen und Decoderzustände portiert |
| Darstellung | Farben, Schriften, Abstände, Symbole und Layouts abgeglichen |
| Untermenüs | Alle Seiten, Optionen und Aktionen vorhanden |
| Bedienung | Encoder, Tasten, Bestätigung und Zurück funktionieren |
| Daten | Empfang, Dekodierung, Metadaten und Status korrekt |
| Stabilität | Compile erfolgreich; keine Regressionen |
| Hardware | Nutzer bestätigt den Test am echten Gerät |
| Abhängigkeiten | Keine verbleibenden Aufrufer des Altdecoders |

### Funktionsabgleich Hauptmenü

- [ ] Nicht vorhandene ATS-Funktionen im Galaxy OS werden nicht vergessen: Jede erhält einen Eintrag in der Portierungsmatrix und bis zur Umsetzung eine sichtbare `*`-Markierung.
- [ ] Vorhandene Sternchen werden nicht pauschal entfernt. Erst nach vollständigem Port und Abnahme wird das jeweilige Sternchen entfernt.
- [ ] Neue Ideen des Nutzers werden ebenfalls als offene Anforderungen dokumentiert und eindeutig von ATS-Paritätsaufgaben getrennt.
- [ ] ATS Mini Dev bleibt Referenzquelle; Galaxy OS wird auf dem festgelegten Arbeitsbranch weiterentwickelt.

**Verbindliche Sicherheitsregel:** Kein alter Decoder wird gelöscht, bevor sein ATS-Nachfolger vollständig portiert, geprüft und auf dem Gerät bestätigt wurde. „Sieht ähnlich aus“ genügt ausdrücklich nicht.


## Zusätzlicher Auditbereich: ATS-Popups, Overlays und Quick-Menü

Die vom Nutzer beschriebenen ATS-Mini-Dev-Interaktionen werden als eigener Prüfbereich aufgenommen. Der bisherige Hauptmenü-/Settings-Audit allein deckt diese UI-Verhaltensweisen nicht ausreichend ab.

### Popup-/Overlay-Inventar

| Funktion | ATS-Referenzverhalten | Galaxy-OS-Status | Nächster Schritt |
|---|---|---|---|
| Volume | Kleines „Volume“-Overlay über sichtbarem Radio-Layout; Drehung ändert Wert; Encoder-Klick schließt | Noch nicht verifiziert | ATS- und Galaxy-Code vergleichen |
| Brightness | Overlay über sichtbarem Layout; Drehung ändert Helligkeit; Encoder-Klick schließt | Noch nicht verifiziert | ATS- und Galaxy-Code vergleichen |
| WLAN-Verbindung | Statuspopup mit Verbindungsdaten, IP und `ats-mini.local` | Noch nicht verifiziert | ATS-Dialog und Datenquellen inventarisieren |
| Weitere ATS-Popups | Sämtliche Status-, Bestätigungs- und Fehler-Overlays | Noch nicht inventarisiert | Vollständiges ATS-Inventar erstellen |

### Long-Press-Quick-Menü – bekannter Fehler

- [ ] ATS-Referenzverhalten und Menüinhalt vollständig erfassen.
- [ ] Galaxy-OS-Portierung und aktuellen Renderpfad untersuchen.
- [ ] Starkes Flackern reproduzieren und konkrete Ursache dokumentieren.
- [ ] Prüfen: unnötiges Vollbild-Löschen/-Neuzeichnen, konkurrierende Hintergrund- und Overlay-Renderzyklen, Refresh-Frequenz, Dirty-Region-Handling und Encoder-Zustandswechsel.
- [ ] Flackerfreie Darstellung bei unverändert guter Reaktionsfähigkeit erreichen.
- [ ] Hardwareabnahme durch den Nutzer.

### Technische Abnahmekriterien für Overlays

- [ ] Das Hintergrundlayout bleibt sichtbar und wird nicht durch einen Seitenwechsel ersetzt.
- [ ] Das Overlay wird ohne sichtbares Flackern aktualisiert.
- [ ] Encoder-Drehung verändert ausschließlich den vorgesehenen Wert bzw. die Auswahl.
- [ ] Encoder-Klick schließt das Overlay wie in ATS Mini Dev.
- [ ] Nach dem Schließen ist das darunterliegende Layout vollständig und korrekt.
- [ ] Keine Eingabe wird versehentlich gleichzeitig vom Popup und vom Hintergrund verarbeitet.
- [ ] Statusmeldungen zeigen nur tatsächlich verfügbare und aktuelle Verbindungsdaten.
- [ ] Farben, Schriften, Positionen, Abstände und Texte sind mit der ATS-Referenz abgeglichen.

Die Anforderungen sind aufgenommen, aber noch nicht als implementiert oder getestet markiert. Der Quellcodevergleich erfolgt vor Änderungen; für jede Änderung werden die aktuellen Dateien und Blob-SHAs erneut abgerufen.


## Letzte große UI-Phase: Radio-Layouts über alle Bänder vereinheitlichen

Der Nutzer hat eine grundlegende Architektur-/UX-Abweichung festgestellt:

- Galaxy OS trennt derzeit bestimmte Layouts nach FM und MW/LW/KW.
- ATS Mini Dev bietet nach Nutzerbeobachtung eine deutlich einheitlichere, bandübergreifende Layout-Nutzung.
- Diese Unterschiede sollen nicht während der laufenden Portierungsarbeiten vermischt oder voreilig umgebaut werden.

### Geplante Abschlussaufgabe

- [ ] Layout-Inventar für Galaxy OS erstellen: Welche Layouts sind FM-only, MW/LW/KW-only oder bereits bandübergreifend?
- [ ] ATS-Mini-Dev-Layout- und Bandlogik vollständig als Referenz erfassen.
- [ ] Für jedes Layout prüfen, welche Daten/Bedienelemente bandabhängig sind und welche universell funktionieren können.
- [ ] Einheitliche Layout-Auswahl und Bedienung über FM, MW, LW und KW herstellen, soweit technisch sinnvoll.
- [ ] Bandabhängige Anzeigen gezielt adaptieren, statt unnötig ganze Layouts zu sperren.
- [ ] Alle Layouts auf allen relevanten Bändern testen; Umschalten zwischen Bändern und Layouts darf keine falschen Zustände oder Anzeigeelemente hinterlassen.
- [ ] Farben, Schriften, Statusanzeigen, Frequenzdarstellung, Encoder-Bedienung und Übergänge gegen ATS Mini Dev abgleichen.

### Verbindliche Priorität

**Diese Aufgabe kommt ganz zum Schluss.** Vorher werden die ATS-Funktionen und Decoder, Popups/Overlays, Quick-Menü, Hauptmenü/Settings und die Stabilitätsprobleme abgearbeitet. Die Layout-Vereinheitlichung ist eine abschließende Gesamtintegration, keine kurzfristige Zwischenänderung.

Abnahmekriterium: Die Radio-Layouts verhalten sich möglichst einheitlich und bandübergreifend wie in ATS Mini Dev; jede technisch begründete Ausnahme ist dokumentiert und auf das notwendige Minimum beschränkt.

Status: Anforderung dokumentiert; bewusst zurückgestellt.


## Aktueller Quell-Audit-Checkpoint – 22.12.2026

### Verifizierte aktuelle Quellstände

| Datei | Blob-SHA |
|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | `60793053ed7d2319f4ee9b4f4c591539a9ea22fd` |
| `firmware/galaxy-os/src/menus/MenuModelIds.h` | `8f0e758d5a4bbb2fc6112d8a81d2ee307bf2f891` |
| `firmware/galaxy-os/src/menus/MenuModelDefinitions.h` | `e1bbcf9c597e1c5d7000c27bd9774f20d8b84ab5` |
| `firmware/galaxy-os/src/menus/MenuModelCatalog.h` | `b1cf1d1c5f50f0ca0c3cdd441771a66d7cff11f9` |
| `firmware/galaxy-os/src/display/DisplayDriver.cpp` | `43a6874ec4e2dcd0eb0dc5530e1c0604fa98072d` |
| `firmware/galaxy-os/src/display/DisplayDriver.h` | `dbdc660d9f959f175cd0a65e71107429f1fe5879` |

### Bestätigte Architektur

- [x] Sichtbares ATS-Menü läuft weiterhin über Legacy-Seitenzahlen (`menuPage`) und direkte Encoder-Short-/Long-Press-Verzweigungen.
- [x] Typisierte `MenuId`/`MenuEntryId`-Definitionen sind teilweise integriert; Settings-Seite 49 verwendet stabile IDs und Catalog-Routability.
- [x] Der Menü-Katalog ist nicht alleiniger Laufzeit-Dispatcher. Für Hauptmenü, Programme, Decoder und Unterseiten bleiben separate Legacy-Adapter maßgeblich.
- [x] PortPending-Einträge werden in mehreren Bereichen aktuell nur über Serial protokolliert. Eine einheitliche sichtbare UI-Statusmeldung ist nicht durchgängig nachgewiesen.
- [x] Main-Menü-Routing über `targetPages[23]` enthält `255`-Ziele für noch nicht angebundene Funktionen. Diese Klicks ändern die Seite nicht; es erfolgt nur eine Serial-Meldung.
- [x] Settings-Seite 49 enthält 27 Positionen: 22 ATS-Einträge und fünf Galaxy-Kategorien. PortPending-/Conditional-Einträge werden durch den Catalog-Check blockiert; routbare Einträge besitzen explizite Adapter.
- [x] Programme-Seite 46 öffnet Decoder, RF-Monitor, Wetter und Mondkalender; weitere Einträge melden aktuell PortPending nur auf Serial.
- [x] Decoder-Seite 47 erhält FT8 Original und FT8 Experimental. Andere Decoder bleiben gemäß Nutzerentscheidung unangetastet.
- [x] RF-Monitor-Seite 48 enthält aktuell PortPending-Einträge; die Rücknavigation ist separat implementiert.
- [ ] Vollständige Eintrag-für-Eintrag-Prüfung aller Radio-Seiten, Unterseiten, Rückwege und Settings-Unterseiten fortsetzen.
- [ ] Auswahlgrenzen auf jeder Seite gegen die tatsächlich gerenderten Arrays abgleichen.
- [ ] Long-Press-Verhalten und Rückkehrpositionen für alle Menübereiche gegen ATS Mini Dev abgleichen.
- [ ] Sichtbare Rückmeldung für PortPending-Einträge als gemeinsames Status-Overlay planen; erst nach vollständiger Routenmatrix implementieren.
- [ ] Popup-/Overlay-Verhalten, Quick-Menü-Flackern und Hintergrund-Redraw getrennt untersuchen.
- [ ] Erst nach statischem Abschluss ein zusammenhängendes Reparaturpaket festlegen.

### Konkrete Beobachtung – Auswahl- und Routingpfad

Der Hauptmenü-Dispatcher greift bei `menuPage == 0` auf `targetPages[menuSelection]` zu. Die Auswahlanzahl wird im Rotationspfad auf 23 gesetzt. Für `targetPage == 255` wird nur `Serial.printf` ausgeführt. Solche Einträge öffnen keine Seite; das ist kein stiller Absturz, aber für den Nutzer derzeit ohne sichtbare Erklärung.

Die Settings-Seite 49 nutzt dagegen die typisierte ID-Tabelle, sucht den Eintrag im Catalog und prüft `isMenuEntryRoutable()`. Der Katalog blockiert PortPending/Conditional-Einträge. Das ist ein anderer Dispatchmechanismus als im Hauptmenü.

### Verbindliche nächste Prüfschritte

1. [ ] Sichtbare Texte/Positionen aus `DisplayDriver.cpp` vollständig in eine geordnete Matrix übernehmen.
2. [ ] Für jede Auswahl im `galaxy-os.ino` Short-Press-Zweig, Zielseite, Initialisierung und Rückweg zuordnen.
3. [ ] Alle `menuPage`-Werte gegen Renderer-Branches und Rotations-ItemCounts abgleichen.
4. [ ] Long-Press-, Abbruch- und Overlay-Verhalten für jeden Untermenütyp ergänzen.
5. [ ] ATS-Referenzverhalten nur anhand ATS-Quellcode vergleichen; ATS bleibt read-only.
6. [ ] Erst danach Fehlerursachen priorisieren und Code ändern.

**Verifikationsgrenze:** Ausschließlich statische Quellprüfung. Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest gestartet.

## Nutzerentscheidung 22.12.2026 – Sternchen nur für echte Portierungs-/Fehlstellen

- [x] Verbindliche Kennzeichnungsregel präzisiert: Ein Sternchen (`*`) bleibt nur an Menüeinträgen, deren Funktion/Programm tatsächlich noch fehlt und grundsätzlich portiert oder neu implementiert werden muss.
- [x] Bereits vorhandene Funktionen erhalten kein Sternchen allein deshalb, weil ihre Menüroute, ihr Handler oder eine Teilintegration noch angeschlossen bzw. vervollständigt werden muss.
- [x] Vorhandene Handler und Teilimplementierungen werden zuerst geprüft; sie sind keine automatische PortPending-Einstufung.
- [x] Decoder-Sternchen bleiben als gesonderte, bereits dokumentierte Austausch-/Roadmap-Kennzeichnung unangetastet. Decoder-Implementierungen werden in diesem Menüpaket nicht verändert.
- [ ] Alle bisherigen `PortPending`-Einträge gegen den tatsächlichen Funktionsbestand prüfen und zwischen „vorhanden, nur anzubinden“ und „fehlt/zu portieren“ neu klassifizieren.
- [ ] Renderer-Labels anschließend aus dieser geprüften Klassifikation ableiten; keine pauschale Sternchenvergabe allein aus einem noch offenen Integrationsschritt.
- [ ] Für echte PortPending-Einträge eine sichtbare Statusmeldung vorsehen; reine Serial-Meldungen reichen für die Bedienoberfläche nicht aus.

**Konkreter Prüfhinweis:** Die fünf Hauptmenüeinträge FREQUENZ-LINE, DUAL RX, VFO A/B, VHF SPEKTRUM und ALL BAND SPEKTRUM sind im aktuellen `MenuModelDefinitions.h` als `PortPending` definiert. Vor einer Kennzeichnung im Renderer muss für jeden Eintrag der tatsächliche Galaxy-Funktionsbestand und der ATS-Referenzumfang einzeln gegengeprüft werden. Insbesondere darf ein vorhandener Galaxy-Handler nicht fälschlich als vollständig fehlende Funktion eingestuft werden.

**Verifikationsgrenze:** Dokumentationsupdate auf Basis statischer Quellprüfung. Keine Firmwaredatei geändert; kein Build, keine Action und kein Hardwaretest gestartet.


## Nutzerentscheidung 22.12.2026 – Spektrum-Menüpunkte vorerst Port Pending

- [x] **VHF-SPEKTRUM** bleibt bis zur späteren Funktionsprüfung als `Port Pending *` markiert.
- [x] **ALL BAND SPEKTRUM** bleibt bis zur späteren Funktionsprüfung als `Port Pending *` markiert.
- [x] Vorhandene Bausteine wie Spectrum Scan mit Messpunkten/Peak-Auswahl werden nicht verworfen oder doppelt implementiert.
- [ ] Im späteren Funktionstest klären, ob der vorhandene Spectrum Scan bereits ganz oder teilweise den gewünschten VHF-/Allband-Umfang abdeckt.
- [ ] Erst nach diesem Test entscheiden, ob nur Menüanbindung/Routing fehlt oder eine eigenständige Portierung/Erweiterung erforderlich ist.

**Arbeitsreihenfolge:** Zunächst das Menü insgesamt bereinigen und die offenen Menüpunkte abarbeiten. Die fachliche Spektrumprüfung folgt danach. Bis dahin bleibt die Kennzeichnung ausdrücklich vorläufig und wird nicht als Beweis gewertet, dass keinerlei Spektrumfunktion vorhanden ist.

**Verifikationsgrenze:** Nutzerentscheidung dokumentiert. Keine Firmwaredatei geändert; kein Build, keine Action und kein Hardwaretest gestartet.

## Nutzerentscheidung 22.12.2026 – Einheitliche EXIT-Regel für Menüs und Anwendungen

- [x] Verbindliche Bedienregel präzisiert: **Jede Menüebene** erhält einen eigenen Menüpunkt `EXIT`. Das gilt ausdrücklich für das Hauptmenü, das Quick-Menü und sämtliche Untermenüs – einschließlich **PROGRAMME** und **EINSTELLUNGEN**.
- [x] Die Auswahl von `EXIT` beendet die Menü-Navigation vollständig und kehrt direkt zum normalen Radio-Layout zurück.
- [x] Die Regel gilt für Menücontainer und Untermenüs, nicht nur für die beiden obersten Menüs.
- [x] **Long Press** ist für die eigentlichen Anwendungen, Funktionen und Programme vorgesehen: Damit wird die aktuell geöffnete Anwendung/Funktion verlassen und zum Radio-Layout zurückgekehrt.
- [x] Normale Menü-Navigation und EXIT bleiben getrennte Aktionen. Ein Long Press wird nicht pauschal als Ersatz für den sichtbaren EXIT-Menüpunkt in Menüs verwendet.
- [ ] Alle Menü-Renderer und Auswahl-Dispatcher auf einen sichtbaren `EXIT`-Eintrag pro Menüebene prüfen.
- [ ] Für jeden Menü-EXIT den Rücksprung zum Radio-Layout prüfen; Auswahlgrenzen und Menü-Item-Counts passend aktualisieren.
- [ ] Long-Press-Verhalten innerhalb der einzelnen Anwendungen/Funktionen/Programme gegen die vereinbarte Rückkehrlogik prüfen.
- [ ] Quick-Menü-EXIT auf sichtbare Beschriftung und tatsächlichen Rücksprung verifizieren; vorhandene korrekte Implementierung beibehalten, keinen doppelten Eintrag erzeugen.

**Abgrenzung:** Diese Regel betrifft nicht das pauschale Hinzufügen von EXIT zu jeder einzelnen Funktion innerhalb einer Anwendung. Innerhalb von Menüs wird über den sichtbaren Menüpunkt EXIT ausgestiegen; innerhalb einer geöffneten Anwendung/Funktion dient Long Press als Ausstieg.

**Verifikationsgrenze:** Nutzerentscheidung dokumentiert. Die Umsetzung in Renderer und Handler ist noch offen; keine Firmwaredatei geändert, kein Build, keine Action und kein Hardwaretest gestartet.


## Nutzerentscheidung 22.12.2026 – EXIT auf jeder Menüebene, Long Press in Anwendungen

- [x] Die EXIT-Regel gilt **für jede Menüoberfläche**, nicht nur für die beiden Root-Menüs: Hauptmenü, Quick-Menü und sämtliche Untermenüs – ausdrücklich auch PROGRAMME, DECODER, RF-MONITOR, EINSTELLUNGEN und alle Einstellungs-Unterseiten.
- [x] Jede Menüoberfläche erhält einen eigenen, sichtbaren Menüpunkt **EXIT**. Seine Aktion führt direkt und vollständig zurück zum normalen Radio-Layout.
- [x] Ein vorhandener Eintrag „ZURÜCK“ bleibt davon getrennt, sofern er zur Navigation in die übergeordnete Menüebene benötigt wird. EXIT ersetzt nicht pauschal die normale Zurück-Navigation.
- [x] Das Quick-Menü besitzt im aktuellen Quellstand bereits einen sichtbaren Eintrag „Exit“; der Auswahlpfad schließt das Overlay und lässt das Radio-Layout sichtbar. Diese bestehende Funktion ist zu erhalten.
- [x] Die eigentlichen Anwendungen/Funktionen/Programme behalten ihr anwendungsspezifisches **Long-Press-Verhalten** zum Verlassen der Anwendung. Die neue Menü-EXIT-Regel darf diese Bedienpfade nicht überschreiben.
- [ ] Vollständige Liste aller gerenderten Menüseiten und dynamischen Untermenüs erfassen; für jede Seite prüfen, ob EXIT sichtbar ist und ob der Klickpfad direkt `closeMenuToRadio()` bzw. eine gleichwertige sichere Rückkehr ausführt.
- [ ] Auswahlanzahlen und Renderer-Arrays gemeinsam mit den Auswahl-Dispatchern anpassen, sobald EXIT-Zeilen ergänzt werden; keine Indexverschiebung ohne korrespondierende Handlerkorrektur.
- [ ] EXIT bei Seiten mit aktiven Transaktionen/Anwendungen (z. B. Dateimanager, Decoder-Preset-Vorschau, Scanner, CW/FTX) auf notwendige Stop-, Save-, Rollback- und WLAN-Wiederherstellungsschritte prüfen. Keine laufenden Ressourcen durch einen generischen Menü-Exit zurücklassen.
- [ ] Nach der vollständigen Routenmatrix ein zusammenhängendes Firmware-Paket für Menü-EXIT erstellen und anschließend statisch auf Seiteneffekte prüfen.

### Bereits verifizierter Ausgangspunkt

- Quick-Menü-Renderer in `DisplayDriver.cpp`: sieben Einträge, letzter Eintrag `Exit`.
- Quick-Menü-Auswahl in `galaxy-os.ino`: letzter Index schließt das Quick-Menü; das Radio-Layout bleibt darunter aktiv.
- Hauptmenü-Renderer: 23 Einträge, letzter Eintrag derzeit `ZURÜCK`.
- Hauptmenü-Dispatcher: Index 22 validiert aktuell den typisierten `MainBack`-Eintrag und ruft `closeMenuToRadio()` auf. Dieser Eintrag kann in der späteren Umsetzung als sichtbares `EXIT` bezeichnet werden; die Auswahlanzahl bleibt dabei unverändert.
- PROGRAMME (Seite 46), DECODER (47), RF-MONITOR (48) sowie EINSTELLUNGEN (49) und deren Unterseiten (50–54) besitzen derzeit teils einen „ZURÜCK“-Eintrag, aber noch keinen separaten EXIT-Eintrag.
- Diese Befunde stammen aus statischer Quellprüfung der am 22.12.2026 erneut abgerufenen Dateien. Es wurden noch keine Firmwaredateien geändert.

**Verifikationsgrenze:** Dokumentationsfortschreibung und statische Quellprüfung. Kein Build, keine GitHub Action, kein Flash und kein Hardwaretest gestartet.


## Nutzerentscheidung 22.12.2026 – Reihenfolge der Menüarbeiten korrigiert

Die Reihenfolge der Umsetzung wird gegenüber der vorherigen EXIT-Planung ausdrücklich geändert:

1. **Zuerst vorhandene Funktionen anbinden:** Alle Menüpunkte, deren Funktion bereits existiert oder teilweise existiert, müssen über Encoder-Klick zuverlässig den passenden Handler bzw. die passende Anwendung erreichen. PortPending-Einträge bleiben davon getrennt und werden nicht künstlich als vorhandene Funktion verdrahtet.
2. **Danach EXIT ergänzen:** Erst wenn die vorhandenen Funktionen erreichbar sind, erhalten alle Menüebenen ihren eigenen sichtbaren EXIT-Menüpunkt. Die normale Zurück-Navigation bleibt bestehen.
3. **Danach übrige offene Dokumentationspunkte:** Die noch offenen Punkte der Gesamtdokumentation werden systematisch abgearbeitet.
4. **Zum Schluss Hardwaretest:** Erst nach Abschluss der offenen Arbeiten erfolgt der umfassende Gerätetest durch den Nutzer.

### Erste Befunde für Phase 1 – Encoder-Klick / Funktionsanbindung

- [x] Hauptmenü-Zielseiten und aktuelle Auswahlroute erneut geprüft: `targetPages[23]` enthält mehrere `255`-Einträge. Für die betroffenen Einträge ist vor einer Änderung zu unterscheiden, ob die Funktion bereits existiert, teilweise existiert oder tatsächlich fehlt.
- [x] PROGRAMME (Seite 46): DECODER und RF-MONITOR öffnen ihre Untermenüs; WETTERBERICHT und MONDKALENDER besitzen direkte Auswahlpfade. Die als PortPending markierten Einträge bleiben blockiert.
- [x] DECODER (Seite 47): Frequenzkategorien sowie FT8 ORIGINAL und FT8-FFT DEKODER besitzen Auswahlpfade; CW, RTTY und NAVTEX sind derzeit als PortPending blockiert.
- [x] RF-MONITOR (Seite 48): Die sichtbaren Funktionszeilen sind PortPending; der Zurück-Eintrag führt zurück zu PROGRAMME.
- [x] EINSTELLUNGEN (Seite 49): Es existiert bereits ein typed-ID-Dispatcher für 27 Auswahlpositionen. Für jeden Eintrag muss geprüft werden, ob die Modellverfügbarkeit und der tatsächliche Handler zusammenpassen; ein vorhandener Dispatcher allein beweist noch keine funktionsfähige Aktion.
- [ ] Vollständige Zuordnungstabelle erstellen: Menüseite/Index → sichtbare Beschriftung → Modell-ID/Availability → vorhandener Dienst/Handler → Encoder-Klick-Ergebnis → Status (funktioniert / Adapter fehlt / tatsächlich PortPending).
- [ ] Hauptmenü-Einträge mit `255` gegen vorhandene Services und bestehende Seiten prüfen, bevor sie als fehlend klassifiziert oder neu implementiert werden.
- [ ] Alle Einstellungen- und Einstellungs-Unterseiten mit den Renderer-Arrays, Auswahl-Counts und tatsächlichen Click-Handlern abgleichen.
- [ ] Dynamische und ältere Menüseiten außerhalb der ATS-Hauptstruktur auf dieselbe Weise prüfen.
- [ ] Erst nach Abschluss dieser Bestandsaufnahme die vorhandenen Funktionen in einem zusammenhängenden, risikoarmen Firmware-Paket anbinden.

**Wichtige Abgrenzung:** Diese Reihenfolge setzt die vorherige EXIT-Planung für die aktuelle Arbeitsphase aus. Es werden jetzt noch keine EXIT-Zeilen ergänzt. Die EXIT-Regel bleibt verbindlich und wird in Phase 2 umgesetzt.

**Verifikationsgrenze:** Erneute statische Quellprüfung am 22.12.2026. Keine Firmwaredatei geändert; kein Build, keine GitHub Action, kein Flash und kein Hardwaretest gestartet.
