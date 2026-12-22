# Galaxy OS – Menüfundament: Arbeitsstand

**Arbeitsrepository:** `firetvstick2k2-afk/Galaxy-OS`  
**Arbeitsbranch:** `dev/first-build-preparation`  
**ATS-Referenz:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development` (read-only)  
**Stand:** 22.12.2026

## 1. Verbindliche Nutzerentscheidung und Ziel

- [x] Das frühere Galaxy-OS-Fullscreen-Menü wurde bewusst durch das scrollbare Listenmenü aus ATS Mini Dev ersetzt.
- [x] Das Listenmenü bleibt die Zieloberfläche. Keine Rückkehr zum alten Galaxy-OS-Fullscreen-Menü.
- [x] Ziel ist zunächst ein vollständiger, bedienbarer Menübaum. Jede Funktion soll über den normalen Menüweg erreichbar sein.
- [x] Funktionen, die in Galaxy OS noch nicht existieren oder noch nicht angebunden sind, bleiben als sichtbare Einträge erhalten und werden mit `*` markiert.
- [x] Ein Klick auf einen solchen Eintrag soll eine eindeutige Rückmeldung geben, dass die Funktion noch nicht implementiert ist. Kein stilles Ignorieren und keine vorgetäuschte Funktion.
- [x] Die vom Nutzer geschätzten 60–80 % bisher nicht reagierender Menüaktionen sind eine qualitative Einschätzung, keine gemessene Quote.
- [x] Erst nach dem Menüfundament und den grundlegenden Bedien-/Funktionstests folgt die nächste große Phase: systematisches Memory Management / Speicherhaushalt.
- [x] Die Menüstruktur ist notwendige Testinfrastruktur und wird nicht als Ursache des historischen Watchdog-Ereignisses behandelt.

## 2. Bedeutung der Sternchen – zwei getrennte Fälle

### Normale Menüfunktionen

Ein Stern kennzeichnet eine Funktion, die noch fehlt, noch nicht angebunden ist oder bewusst als späterer Arbeitspunkt vorgesehen ist. Der Menüeintrag bleibt sichtbar und soll beim Anklicken eine klare Statusmeldung ausgeben.

### Decoder

Die Sternchen an den Decoder-Einträgen haben eine eigene Bedeutung und dürfen nicht mit normalen offenen Menüports gleichgesetzt werden:

- FT8 Original bleibt erhalten.
- FT8 Waterfall (Amberwave) bleibt erhalten.
- Alle anderen Decoder sind für einen späteren eins-zu-eins-Austausch vorgesehen.
- Diese Decoder werden im aktuellen Menüfundament-Arbeitspaket nicht angefasst. Keine Reparatur-, Portierungs- oder Umbauversuche an diesen Decoder-Implementierungen.

## 3. Bereits vorhandene Menü-Arbeitsgrundlagen

Die vorhandenen Dokumente bleiben die maßgebliche Detailbasis; keine konkurrierende zweite Menü-Matrix anlegen:

- `docs/ATS_MENU_MATRIX.md` – ATS-Menübaum und erster ATS↔Galaxy-Abgleich.
- `docs/ATS_MENU_MIGRATION_PLAN.md` – Phasen und bisherige Migrationsschritte.
- `docs/LEGACY_MENU_ADAPTER_MATRIX.md` – bisherige Galaxy-Legacy-Seiten, Eingabe- und Rückkehrpfade.
- `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md` – Radio-Menüverhalten und ATS-Referenz.
- `docs/DECODER_MATRIX.md` / `docs/DECODER_MIGRATION_PLAN.md` – Decoder-Bestand und spätere Austauschplanung.

## 4. Aktueller statischer Quellbefund

Vor der Prüfung wurden Repository und Branch bestätigt. Gelesene aktuelle Blob-SHAs:

| Datei | Blob-SHA |
|---|---|
| `firmware/galaxy-os/galaxy-os.ino` | `b913c3f2a2ffba8c47cbaff130e82e14e1fb54b7` |
| `firmware/galaxy-os/src/menus/MenuModelDefinitions.h` | `e1bbcf9c597e1c5d7000c27bd9774f20d8b84ab5` |
| `firmware/galaxy-os/src/menus/MenuModelIds.h` | `8f0e758d5a4bbb2fc6112d8a81d2ee307bf2f891` |
| `firmware/galaxy-os/src/menus/MenuModelCatalog.h` | `b1cf1d1c5f50f0ca0c3cdd441771a66d7cff11f9` |
| `firmware/galaxy-os/src/display/DisplayDriver.cpp` | `a778693c7ad602fe1a0fc8da589367aa90d5e51d` |
| `firmware/galaxy-os/src/display/DisplayDriver.h` | `bd8ccbe37715c3b2440a15894a0c80aead4b1fd0` |

Erste Befunde:

- [x] Die deklarativen Menüdefinitionen enthalten den ATS-Hauptmenübaum mit 23 Einträgen.
- [x] Programme (9 Einträge), Decoder (7 Einträge), RF-Monitor (4 Einträge), Spektrum, UI-Layouts und Settings sind als getrennte Menüdefinitionen vorhanden.
- [x] Die beiden FT8-Menüeinträge sind als implementiert deklariert.
- [x] Noch nicht portierte normale Funktionen besitzen teilweise bereits `PortPending`-Status und Sternchen im Label.
- [x] `MenuModelCatalog.h` hält `PortPending`-Einträge derzeit ausdrücklich nicht für routbar.
- [x] `MenuModelDefinitions.h` beschreibt die Definitionsebene selbst als deklarativ; sie dispatcht keine Aktionen und rendert keine UI.
- [x] Im Hauptsketch ist weiterhin umfangreiche Legacy-Navigation über numerische `menuPage`-Werte und direkte Encoder-Handler vorhanden.
- [x] Der Legacy-Hauptmenüpfad protokolliert bei einem nicht implementierten Ziel (`targetPage == 255`) derzeit eine Meldung über Serial. Eine für den Nutzer sichtbare Display-Rückmeldung ist in diesem geprüften Pfad noch nicht belegt.
- [ ] Vollständige Verbindung der ATS-Menüdefinitionen mit Renderer, Encoder-Dispatcher und konkreten Galaxy-Funktionen nachweisen.
- [ ] Für jeden sichtbaren Eintrag den tatsächlichen Klickpfad und den Rückweg prüfen.
- [ ] Prüfen, ob Sternchen bei allen normalen offenen Einträgen konsistent sichtbar sind und Decoder-Sternchen korrekt als Austauschstatus dokumentiert sind.

## 5. Arbeitsreihenfolge

1. [ ] Bestehende Menü-Matrix und Legacy-Adapter-Matrix vollständig weiterverwenden und aktualisieren.
2. [ ] Menüs und Einträge hierarchisch durchgehen: Hauptmenü, Radiofunktionen, Programme, Decoder-Menü (nur Navigation/Status; Decoder außer FT8 nicht anfassen), RF-Monitor, Spektrum, UI-Layouts und Settings samt Untermenüs.
3. [ ] Für jeden Eintrag Rotation, Klick, sichtbare Reaktion, Rückkehr und Seiteneffekte erfassen.
4. [ ] Vorhandene Funktionen korrekt an die Zielmenüeinträge anbinden.
5. [ ] Noch fehlende Funktionen sichtbar mit `*` kennzeichnen und beim Anklicken eine eindeutige Nicht-implementiert-Rückmeldung anzeigen.
6. [ ] Menüführung und Rücksprungverhalten vollständig statisch prüfen.
7. [ ] Erst danach grundlegende Gerätetests durch den Nutzer.
8. [ ] Anschließend Memory Management / Speicherhaushalt als eigenes Arbeitspaket wieder aufnehmen.

## 6. Schutzgrenzen

- Ausschließlich `dev/first-build-preparation`.
- `main` bleibt unangetastet.
- ATS Mini Dev bleibt read-only.
- Vor jeder Codeänderung Repository, Branch, aktuellen Dateiinhalt und Blob-SHA erneut abrufen.
- Menügrundlage nicht zurückrollen und nicht durch das alte Galaxy-OS-Fullscreen-Menü ersetzen.
- Keine Decoder außer FT8 Original und FT8 Waterfall (Amberwave) in diesem Arbeitspaket ändern.
- Keine GitHub Actions, Builds, Flash-Vorgänge oder Hardwaretests durch den Assistenten starten.
- Statische Quellprüfung klar von Build- und Gerätetests unterscheiden.

## 7. Sitzungsprotokoll

- [x] Nutzerklärung zur Menüherkunft und zum bewussten Wechsel auf die ATS-Listenansicht aufgenommen.
- [x] Nutzerklärung zur Schätzung von 60–80 % nicht reagierenden Menüaktionen aufgenommen.
- [x] Unterschiedliche Bedeutung der normalen Funktionssternchen und Decoder-Sternchen aufgenommen.
- [x] Erste statische Bestandsaufnahme der Menüdefinitionen, des Katalogs und des Legacy-Dispatchs durchgeführt.
- [ ] Vollständige Menüpunkt-für-Menüpunkt-Inventur fortsetzen.
- [ ] Erst nach der Inventur eine konkrete, möglichst zusammenhängende Implementierung planen.

**Verifikationsgrenze:** Bisher nur statische Quellprüfung. In diesem Arbeitsschritt wurden keine Firmwaredateien geändert und keine Builds, Actions, Flash-Vorgänge oder Gerätetests ausgeführt.
