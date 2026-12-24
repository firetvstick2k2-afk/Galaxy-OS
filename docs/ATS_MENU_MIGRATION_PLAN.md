# ATS Mini Dev – vollständige Menü-Migration nach Mini_OS

**Projekt:** `firetvstick2k2-afk/Mini_OS`  
**Arbeitsbranch:** `dev/first-build-preparation`  
**Referenz:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development` (ausschließlich lesend)  
**Priorität:** Vom Nutzer am 2026-12-21 bestätigt – vor der weiteren Decoder-Portierung zuerst das vollständige ATS-Menüsystem angleichen.

## Ziel

Mini_OS erhält zuerst die vollständige Menüstruktur und Menüführung des ATS Mini Dev. Das Ergebnis soll hinsichtlich Inhalt und Verhalten so nah wie technisch möglich 1:1 sein: Hauptmenü, Reihenfolge, Untermenüs, Programmemenü, Decoder-Kategorien, RF-Monitor-Untermenüs, Einstellungsmenüs, Ordner-/Listenstruktur, Navigation, Auswahlzustände, Rücksprungverhalten, Beschriftungen, Schriftarten, Farben, Icons und Bildschirmaufbau.

Die bereits vorhandenen Mini_OS-Menüs werden nicht einfach zusätzlich neben die ATS-Menüs gestellt. Ziel ist ein konsistentes Menüsystem ohne doppelte Einträge, konkurrierende Navigation oder ungenutzte Alt-Menüpfade.

## Verifizierte ATS-Referenzbasis

Referenzbranch-Head zum Audit: `f018c5181657a5199d897a88bc505a9ba48509d3`.

- `ats-mini/Menu.h` – Menü-Command-IDs und Seiten-/Menümodi. Blob: `2f96e589f4d90e98795c3f3f4bd938650ef6e00b`.
- `ats-mini/Menu_german.cpp.src` – deutsche Menütexte, Hauptmenü-Reihenfolge, Einstellungsmenü, Programme-Menü, Decoder-Kategorien und Auswahlzustände. Blob: `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- `ats-mini/XXLMenuIcons.h` – Menü-Icon-Bitmapdaten und Zuordnung. Blob: `05faec25d8e249e1530c50eac2ba49e9310340b7`.
- `ats-mini/Display.h` – ATS-Display-/Canvas-Grundlage. Blob: `c26f839c645fd073aa461d563d0be41899754e3a`.
- `ats-mini/src/DecoderMenuUi.h` – Decoder-Menü-UI-Baustein; zusätzlich zur allgemeinen Menüführung relevant.

Im ATS sind unter anderem eigene Menükommandos für Decoder-Frequenzen, FT8/FT4, RTTY, CW, Decoder-Untermenü, Programme, RF-Monitor, Amberwave-FTX, WEFAX, NAVTEX, EiBi On Air, Wetter und Mondkalender definiert. Das Programmemenü enthält derzeit DECODER, RF-MONITOR, CW TRAINER, HF BANDMONITOR, FM-DX, EiBi ON AIR, WETTERBERICHT und MONDKALENDER. Die vollständigen Listen und Zustände müssen direkt aus dem Referenzstand übernommen und während der Migration erneut abgeglichen werden; diese Zusammenfassung ersetzt keinen vollständigen Quellvergleich.

## Ausgangslage Mini_OS

- `firmware/ats-mini-os/src/display/DisplayDriver.cpp` enthält bereits ein Full-Screen-Menü mit schwarzem Hintergrund, blauem Rahmen, cyanfarbener Schrift und großer Orbitron-Schrift.
- Das ist jedoch nicht gleichbedeutend mit vollständiger ATS-Menüparität: Die aktuelle Mini_OS-Hauptmenüliste, Seiten-IDs, Auswahl-/Navigationslogik und Untermenüstruktur sind weiterhin eigenständig.
- Die Mini_OS-Hauptmenüliste enthält derzeit eigene Einträge und Platzhalter (z. B. mit Stern markierte spätere Funktionen). Diese müssen mit dem ATS-Referenzmenü abgeglichen werden, nicht blind übernommen oder ungeprüft entfernt werden.
- Die FT8/FT4-Menüoberflächen sind bereits integriert und gelten laut Nutzer als fertig. Sie werden bei der Menü-Migration nicht neu begonnen; ihre Einbindung wird nur auf die neue gemeinsame Menüführung abgestimmt.

## Verbindliche Reihenfolge

### Phase A – Referenzaufnahme und Menü-Matrix
- [ ] Vollständigen ATS-Menübaum aus `Menu.h`, `Menu_german.cpp.src`, den zugehörigen Draw-/Display-Funktionen und Navigation-Handlern erfassen.
- [ ] Hauptmenü exakt in ATS-Reihenfolge dokumentieren.
- [ ] Alle Untermenüs und deren Reihenfolge erfassen: Radio, Einstellungen, UI-Layouts, Programme, Decoder, Decoder-Frequenzkategorien, RF-Monitor, Spektrum und weitere vorhandene Seiten.
- [ ] Für jeden Menüpunkt Command-ID, Auswahlzustand, Encoder-Drehung, Klick, Long-Press/Zurück, Seiteneintritt und Seitenaustritt dokumentieren.
- [ ] ATS-Optik vollständig erfassen: Schriftdateien/-familien, Größen, Farben, Rahmen, Icons, Abstände, Zeilenfenster, Auswahlmarkierung, Scrollverhalten, Status-/Footerbereiche und Vollbild-/Popup-Typen.
- [ ] Eine Gegenüberstellung ATS ↔ Mini_OS mit Status `identisch`, `abweichend`, `fehlt`, `hardwareabhängig` erstellen.

### Phase B – Mini_OS-Menüarchitektur vorbereiten
- [ ] ATS-Menümodell und Zustandsführung in die Mini_OS-Architektur übertragen.
- [ ] ATS-Command-IDs/Seitenlogik so abbilden, dass keine Kollision mit bestehenden Mini_OS-Seiten entsteht.
- [ ] Bestehende Mini_OS-Services und Hardwareadapter weiterverwenden, wo sie technisch besser oder erforderlich sind.
- [ ] Keine ATS-Globals, Pins, Hardwareinitialisierung oder Netzwerk-/Audio-Nebenwirkungen ungeprüft übernehmen.
- [ ] Navigation und Darstellung von fachlicher Menüaktion trennen, damit Decoder später ohne Sondermenüs an ihre ATS-Positionen angebunden werden können.

### Phase C – Menüdarstellung und Navigation
- [ ] ATS-Hauptmenü inklusive vollständiger Reihenfolge und Texte übernehmen.
- [ ] Sämtliche Untermenüs inklusive Reihenfolge, Auswahlfenster und Rücksprungverhalten übernehmen.
- [ ] Programmemenü und seine Untermenüs vollständig übernehmen.
- [ ] Decoder-Menü und Decoder-Kategorien vollständig übernehmen; FT8/FT4 bleibt funktional erhalten.
- [ ] Schriftarten, Größen, Farben, Rahmen, Icons und Layoutdetails so originalgetreu wie möglich übernehmen.
- [ ] Vollbildseiten und Popup-Menüs entsprechend ihrem ATS-Verhalten unterscheiden; nicht pauschal jede ATS-Seite in ein Full-Screen-Menü umwandeln.
- [ ] Bedienabläufe mit dem Mini_OS-Encoder und vorhandenen Eingabe-APIs verbinden.

### Phase D – Integration und Bereinigung
- [ ] Jeden ATS-Menüpunkt mit einer konkreten Mini_OS-Aktion oder einem bewusst dokumentierten Status verbinden.
- [ ] Nicht unterstützte Funktionen sichtbar und ehrlich als nicht verfügbar kennzeichnen; keine toten oder irreführenden Menüpunkte.
- [ ] Doppelte Mini_OS-Menüpfade und veraltete Platzhalter erst entfernen, wenn die ATS-Entsprechung vollständig integriert und geprüft ist.
- [ ] Bestehende Mini_OS-Funktionen, die im ATS-Menü nicht vorkommen, nur nach bewusster Entscheidung in eine passende Kategorie übernehmen; keine Funktion stillschweigend verlieren.
- [ ] Decoder-Ports erst nach abgeschlossenem Menüfundament weiterführen: CW → RTTY → NAVTEX → WEFAX. FT8/FT4 nicht erneut portieren.

### Phase E – Verifikation
- [ ] Statischer Abgleich aller ATS-Menüeinträge und Untermenüs gegen die Mini_OS-Menü-Matrix.
- [ ] Statischer Abgleich der Menü-Command-IDs, Navigation und Handler.
- [ ] Prüfen, dass jede sichtbare Auswahl eine definierte Aktion hat oder eindeutig als nicht verfügbar markiert ist.
- [ ] Nutzerseitiger Build und Hardwaretest von Hauptmenü, allen Untermenüs, Encoder-Drehung, Klick, Zurück/Long-Press und Displaydarstellung.
- [ ] Abweichungen und Restarbeiten in dieser Datei abhaken und dokumentieren.

## Abgrenzungen und Schutzregeln

- ATS-Referenzrepository bleibt vollständig read-only.
- Änderungen ausschließlich in `firetvstick2k2-afk/Mini_OS`, Branch `dev/first-build-preparation`.
- Vor jeder Codeänderung vollständigen aktuellen Dateiinhalt und Blob-SHA abrufen.
- Vorhandene bessere Mini_OS-Lösungen bleiben erhalten; ATS ist Referenz, kein Grund für unnötige Regressionen.
- Keine Änderung an Package/Application-ID, Lizenzsystem, Bootloader, Recovery, Partitionen, Slots, Offsets oder `FlashSize=8M`.
- Decoderkern, DSP, FFT-/Waterfall-Renderpfad, Audio-/Radio-Hardwarepfade und Netzwerk-Lifecycle nicht im Zuge der reinen Menüangleichung verändern.
- Keine GitHub Actions, keine Builds, kein Flash und keine Hardwaretests durch ChatGPT. Der Nutzer führt Builds und Gerätetests selbst aus.
- Keine Build- oder Test-Erfolge behaupten, solange sie nicht vom Nutzer bestätigt wurden.

## Fortschrittsprotokoll

- [x] Nutzerentscheidung dokumentiert: vollständiges ATS-Menüsystem zuerst, Decoder-Portierung danach.
- [x] ATS-Menü-Command-Header, deutsche Menüdefinitionen und Icon-Mapping als Referenz identifiziert.
- [x] Mini_OS-Ausgangslage bestätigt: bereits ATS-inspirierte Full-Screen-Darstellung, aber eigene Menüstruktur und Navigation.
- [ ] Vollständige Menü-Matrix ATS ↔ Mini_OS erstellt.
- [ ] Menüarchitektur und Command-Mapping umgesetzt.
- [ ] Hauptmenü und alle Untermenüs 1:1 angeglichen.
- [ ] Programme-/Decoder-/RF-Monitor-Menü vollständig angeglichen.
- [ ] Statische Prüfung abgeschlossen.
- [ ] Nutzerseitiger Build und Hardwaretest bestätigt.

**Aktueller Status:** Plan und Priorität dokumentiert. Noch keine Menü-Codeänderung. Kein Build, keine GitHub Actions, kein Flash.

## Projektweite Grundlage für weitere ATS-Portierungen – Nutzerentscheidung (2026-12-21)

Der Menüumbau ist nicht nur eine Vorarbeit für die aktuell geplanten Decoder. Er ist die gemeinsame Navigations- und UI-Grundlage für weitere zukünftige Programm-Portierungen aus ATS Mini Dev. Neue ATS-Programme sollen nach ihrer vollständigen Integration an ihrer bereits vorgesehenen ATS-Menüposition erscheinen, statt nachträglich eine neue Mini_OS-Menüstruktur zu erhalten.

- [x] Nutzer bestätigt: Menüsystem zuerst, weitere Decoder-Portierungen pausieren.
- [x] Nutzer stellt klar: Es werden künftig noch weitere Programme aus ATS Mini Dev portiert; die Menüstruktur soll als dauerhaftes Fundament dienen.
- [ ] Künftige ATS-Portierungen in einer Erweiterungsliste dieses Plans aufnehmen und die passende ATS-Menüposition vor der Portierung dokumentieren.
- [ ] Menümodell so gestalten, dass spätere Programme ergänzt werden können, ohne die bestehende Reihenfolge und Navigation erneut umzubauen.

**Aktive Arbeitspriorität:** Ausschließlich Menü-Inventur, ATS↔Mini_OS-Menü-Matrix, Architekturabgleich und danach Menüintegration. Decoder-Implementierungen CW/RTTY/NAVTEX/WEFAX bleiben bis zum Abschluss der Menügrundlage pausiert. FT8/FT4 bleibt fertig und wird nicht erneut portiert.



## Erweiterte Portierungsstrategie und Veröffentlichungsziel – Nutzerentscheidung (2026-12-21)

Der Nutzer stellt klar, dass ATS Mini Dev in seinem aktuellen Zustand als vollständige Referenz für weitere Übernahmen dient. Neben dem Menüsystem sollen später ausdrücklich auch die normalen Programm-/UI-Layouts und weitere passende Bestandteile aus ATS Mini Dev geprüft und schrittweise nach Mini_OS übernommen werden.

### Verbindliche Reihenfolge

1. **Menüsystem zuerst:** vollständige Menüstruktur, Hierarchie, Reihenfolge, Navigation, Auswahl- und Rücksprungverhalten sowie Menüoptik angleichen.
2. **Normale UI-Layouts danach:** die eigentlichen Programmoberflächen und Ansichten aus ATS Mini Dev erfassen und einzeln gegen Mini_OS vergleichen. Dazu zählen je nach Modul unter anderem Anzeigen, Bedienelemente, Statusbereiche, Dialoge, Popups, Grafiken und Layoutverhalten.
3. **Weitere Funktionen/Module anschließend:** erst nach dokumentiertem Vergleich und klarer Integrationsentscheidung einzeln übernehmen.
4. **Abschluss und Veröffentlichung:** Mini_OS soll nach Fertigstellung als eigenständige, vollständige Veröffentlichung erscheinen. Ziel ist eine möglichst originalgetreue Umsetzung des gewünschten Mini_OS-Funktions- und Erscheinungsbilds als gemeinsame Arbeit.

### Entscheidungsverfahren für jeden ATS-Bestandteil

Für jedes Modul, Layout oder Feature wird vor einer Übernahme dokumentiert:

- Was ist im ATS-Referenzstand tatsächlich vorhanden?
- Was existiert bereits in Mini_OS und in welchem Reifegrad?
- Was wird übernommen (möglichst originalgetreu)?
- Was wird bewusst nicht übernommen und warum?
- Welche Anpassungen sind wegen Mini_OS-Hardware, Treibern, Services oder Architektur erforderlich?
- Welche bestehenden Mini_OS-Funktionen müssen erhalten oder sinnvoll einsortiert werden?
- Welche Dateien, Abhängigkeiten, Ressourcen und Seiteneffekte sind betroffen?
- Welche statischen Prüfungen und späteren Nutzer-Build-/Hardwaretests sind erforderlich?

Kein Bestandteil wird allein aufgrund seiner Existenz im ATS blind kopiert. ATS ist die maßgebliche Funktions-/UI-Referenz; die technisch beste und stabile Mini_OS-Integration bleibt das Ziel. Bestehende Schutzgrenzen und die Regel, vor jeder Dateiänderung den vollständigen Inhalt samt Blob-SHA zu lesen, gelten unverändert.

### Veröffentlichungsziel

- [x] Nutzerziel dokumentiert: Mini_OS soll nach Fertigstellung eigenständig und öffentlich veröffentlicht werden.
- [x] Nutzerziel dokumentiert: Veröffentlichung soll die gemeinsam entwickelte Arbeit nachvollziehbar würdigen.
- [ ] Später eine Release-/Veröffentlichungs-Checkliste erstellen (Funktionsumfang, Versionsstand, Dokumentation, Credits, Lizenz-/Drittanbieterhinweise, Build-/Hardwarevalidierung und Release-Artefakte).
- [ ] Vor Veröffentlichung alle übernommenen ATS-Bestandteile und deren Lizenz-/Urheberrechtsbedingungen prüfen; keine Veröffentlichung fremder Bestandteile ohne geklärte Nutzungsrechte.
- [ ] Vollständige UI-Layout-Inventur nach Abschluss der Menügrundlage durchführen.
- [ ] Für jedes UI-Layout eine ATS↔Mini_OS-Gegenüberstellung mit Übernahmeentscheidung und Integrationsstatus anlegen.
- [ ] Eine fortlaufende ATS-Portierungsliste für neue Ideen und spätere Module pflegen.

**Aktueller Status:** Diese Erweiterung ist dokumentiert. Die aktive Reihenfolge bleibt unverändert: zuerst ATS-Menü-Inventur und Menü-Matrix; normale UI-Layouts folgen danach. Keine Firmware-Codeänderung, kein Build, keine GitHub Actions, kein Flash.


## Erste technische Menü-Inventur begonnen (2026-12-21)

- [x] Aktuellen Mini_OS-Branch-HEAD vor der Inventur verifiziert: `fcc93608a98b3c3c96ae89198489abe3efa59c8e`.
- [x] ATS-Referenzbranch-HEAD verifiziert: `f018c5181657a5199d897a88bc505a9ba48509d3`.
- [x] Beide rekursiven Repository-Trees vollständig gelesen (`truncated=false`).
- [x] Erste ATS↔Mini_OS-Menümatrix in `docs/ATS_MENU_MATRIX.md` erstellt.
- [x] Hauptmenüreihenfolge, Programme-, Decoder-, Decoder-Kategorien-, RF-Monitor-, Spektrum- und Einstellungen-Listen als erste Bestandsaufnahme dokumentiert.
- [x] Zentrale Architekturabweichung festgehalten: ATS unterscheidet Vollbildlisten, kompakte Popup-/Sidebar-Menüs und eigenständige Programmseiten; Mini_OS nutzt derzeit überwiegend einen gemeinsamen Vollbildrenderer.
- [x] Mini_OS-Encoder-Events und bestehende numerische Menüseiten als Integrationsausgangspunkt identifiziert.
- [ ] Vollständige Command-ID-, Handler-, Draw-Funktions- und Rücksprungmatrix abschließen.
- [ ] ATS-Icons und sämtliche UI-Details vollständig zuordnen.
- [ ] Mini_OS-Seiten und Aktionen vollständig auf die ATS-Struktur abbilden.

**Wichtig:** Die neu angelegte Matrix ist eine erste belastbare Bestandsaufnahme, noch keine abgeschlossene Vollinventur. Es wurden noch keine Firmwaredateien geändert. Keine Builds, Actions, Flash- oder Hardwaretests.


## Verbindliche Klarstellung zur Menüstruktur – Nutzerbestätigung (2026-12-21)

Der Nutzer hat die gewünschte Abweichung ausdrücklich ausgeschlossen: Mini_OS soll nicht seine bisherige Menüstruktur behalten, in der einzelne Decoder, Wetterbericht oder Mondkalender direkt im Hauptmenü liegen. **Die Menüstruktur von ATS Mini Dev ist die verbindliche Vorlage für Hierarchie, Positionen und Reihenfolge.**

### Zielstruktur und Konsequenzen

- [x] Entscheidung bestätigt: ATS-Menübaum und Reihenfolge werden übernommen; die aktuelle Mini_OS-Hauptmenübelegung ist kein Zielzustand.
- [ ] Mini_OS-Hauptmenü auf die ATS-Hauptmenüeinträge in exakt derselben Reihenfolge umstellen.
- [ ] Decoder-Funktionen aus dem Hauptmenü herausnehmen und ausschließlich unter **PROGRAMME → DECODER** anbieten.
- [ ] Wetterbericht und Mondkalender aus dem Hauptmenü herausnehmen und unter **PROGRAMME** an den ATS-Positionen anbieten.
- [ ] Programme-Menü in ATS-Reihenfolge aufbauen: DECODER, RF-MONITOR, CW TRAINER, HF BANDMONITOR, FM-DX, EiBi ON AIR, WETTERBERICHT, MONDKALENDER, ZURÜCK.
- [ ] Decoder-Untermenü in ATS-Reihenfolge aufbauen und die vorhandene FT8/FT4-Implementierung unverändert weiterverwenden.
- [ ] Spektrum, UI-Layouts und Einstellungen in ihrer jeweiligen ATS-Menühierarchie und Reihenfolge nachbilden.
- [ ] Bereits vorhandene Mini_OS-Funktionen an die passenden ATS-Menüpunkte anbinden, statt ihre bisherigen Hauptmenüpositionen beizubehalten.
- [ ] Mini_OS-spezifische Zusatzfunktionen sinnvoll in Untermenüs/Kategorien einsortieren; keine zusätzlichen Hauptmenüeinträge ohne ausdrückliche Entscheidung.
- [ ] Alte direkte Menüpfade und doppelte Einträge erst entfernen, wenn die neue ATS-Navigation für die jeweilige Funktion angebunden ist.

### Umsetzungsprinzip

Zuerst wird der ATS-Menübaum als Struktur mit Originalreihenfolge aufgebaut. Danach werden vorhandene Mini_OS-Funktionen an diese Positionen angeschlossen. Fehlende ATS-Funktionen bleiben als klar dokumentierte Portierungsaufgaben bestehen. Es wird keine vorhandene Funktion stillschweigend gelöscht und keine Funktion durch einen abweichenden Menüpfad „beibehalten“, der die gewünschte ATS-Struktur unterläuft.

Diese Klarstellung ist Teil der verbindlichen Anforderungen für Phase A bis D und muss bei jeder weiteren Menüentscheidung sowie bei neuen Feature-Ideen berücksichtigt werden.


## Zweite technische Inventur – Auswahl- und Handlerpfade (2026-12-21)

- [x] ATS `clickMenu()`, `clickProgrammesMenu()` und `clickDecoderMenu()` untersucht.
- [x] ATS-Programme-Ziele belegt: Decoder, RF-Monitor, CW Trainer, HF Bandmonitor, FM-DX, EiBi On Air, Wetterbericht und Mondkalender werden jeweils über konkrete Handler geöffnet.
- [x] ATS-Decoder-Ziele belegt: Decoder-Frequenzen, CW, RTTY, FT8 Original, FT8 Waterfall/Amberwave und NAVTEX.
- [x] ATS-RF-Monitor-Untermenü mit Waterfall, Signalhistorie und Bandmonitor samt Rücksprung zum Programme-Menü geprüft.
- [x] ATS-Encoder-Drehung (`doSideBar()`), Klickverteilung (`clickHandler()`) sowie die getrennten Renderer (`drawFullScreenMenu()`, `drawSideBar()`, `drawRadioMenuPopup()`) identifiziert.
- [x] Mini_OS-Seiten-IDs und vorhandene Spezialseiten Wetter (18), Mond (20) sowie Decoder-Kategorien (26) in der Renderdatei als wiederverwendbare Ausgangspunkte identifiziert.
- [x] Abweichung bestätigt: Mini_OS-Hauptmenü führt Decoder-Funktionen, Wetter und Mond direkt; ATS führt sie über Programme → Decoder bzw. Programme.
- [ ] Vollständige ATS-Command-/Settings-Handler-Matrix und Rücksprungpfade abschließen.
- [ ] Mini_OS-Seiten-/Handler-Matrix vollständig abschließen.
- [ ] Menümodell entwerfen und dokumentieren; erst danach Firmware-Menücode ändern.

**Arbeitsgrenze:** Nur statische Quellprüfung und Markdown-Dokumentation. Keine Firmwaredatei geändert. Keine GitHub Actions, kein Build, kein Flash und keine Hardwaretests.


## Dritte technische Inventur – Menümodell vorbereiten (2026-12-21)

- [x] ATS-Hauptmenüindizes 0–22 und konkrete Auswahl-Dispatchziele erneut geprüft.
- [x] ATS-Startauswahl (KEYPAD, Index 1) als separaten Zustand dokumentiert.
- [x] Programme-, Decoder- und RF-Monitor-Untermenüs einschließlich ihrer Eltern-/Zurückpfade verifiziert.
- [x] Settings-Indexabbildung sowie direkte Aktionen für Diagnose-Log und EiBi-Laden erfasst.
- [x] Spectrum-Zweitpunkt als im geprüften ATS-Handler noch nicht implementiert markiert; nicht als fertige Funktion übernehmen.
- [x] Mini_OS-Hauptmenü und Seiten-/Sonderseitenkopplung erneut gegen aktuelle vollständige Quellstände geprüft.
- [x] Architekturfolgerung festgehalten: Menüdefinition, Aktion/Command, Ansichtstyp und Navigation/Exit müssen getrennt modelliert werden.
- [ ] Mini_OS-Seiten-zu-Handler-Matrix einschließlich Seiten oberhalb 27 vollständig erstellen.
- [ ] Mini_OS-spezifische Zusatzfunktionen kategorisieren und Erhaltungs-/Integrationsentscheidung je Funktion dokumentieren.
- [ ] ATS-Radio-/Settings-Commands vollständig auf Mini_OS-Serviceadapter, Renderer und Exit-Pfade abbilden.
- [ ] Konkretes Menümodell und Übergangsregeln dokumentieren.
- [ ] Erst nach Abschluss der Inventur Firmware-Menücode in kleinen, einzeln überprüfbaren Änderungen migrieren.

**Verbindliche Reihenfolge bleibt:** ATS-Menübaum und Navigation zuerst; danach normale UI-Layouts; danach weitere Programmports. CW → RTTY → NAVTEX → WEFAX bleiben bis zum Abschluss der Menügrundlage zurückgestellt. FT8/FT4 wird nicht erneut portiert.

**Arbeitsgrenze:** Nur statische Quellprüfung und Markdown-Dokumentation. Keine Firmwaredatei geändert. Keine Actions, Builds, Flash- oder Hardwaretests.


## Vierte technische Inventur – Mini_OS-Sonderseiten und Exit-Verhalten (2026-12-21)

- [x] Zusätzliche Seitenzustände 28, 30–40 und 41–45 identifiziert und in der Matrix eingeordnet.
- [x] FT8-Unteransichten, Preset-Preview-Rollback und Locator-Speicherung als getrennte Rückwege dokumentiert.
- [x] Long-Press-Sonderbehandlung für Scanner, Seek, CW-Decoder, Decoder-Kategorien und Dateimanager erfasst.
- [x] Separates `MenuSSB`-BFO-Feinabstimmungsmenü abgegrenzt.
- [ ] Mini_OS-Seiten 0–45 in einer konsolidierten Eintritt-/Renderer-/ShortPress-/LongPress-/Exit-Matrix vervollständigen.
- [ ] Jede bestehende Exit-Aufräumaktion einem typisierten Navigationsübergang zuordnen.
- [ ] Radio-, Decoder-, FT8- und Dateimanager-Sessions gegen unbeabsichtigtes Schließen absichern.
- [ ] Danach Architekturentwurf finalisieren und erst dann Firmwarecode ändern.

**Arbeitsgrenze:** Nur statische Quellprüfung und Markdown-Dokumentation. Keine Firmwaredatei geändert. Keine Actions, Builds, Flash- oder Hardwaretests.


## Fünfte Inventurphase – Bestandsseiten, Funktionserhalt und Menümodell (2026-12-21)

- [x] Mini_OS-Seiten 0–45 einschließlich dynamischer Decoder-Kategorien und FT8-Sonderansichten konsolidiert.
- [x] Symbolische `MenuSSB::kPage`-Überlagerung mit BFO-Seite 12 erkannt.
- [x] Vorhandene Funktionen (Dateimanager, CPU-Profil, WLAN/NTP, Boot-Log, Layoutgruppen, RX/FM-Optionen, Speicher, Scanner, Seek, Weather, Moon, Decoder) auf ATS-Menükategorien abgebildet.
- [x] Nicht gleichwertige/fehlende ATS-Ports separat markiert (RF-Monitor, CW Trainer, HF Bandmonitor, FM-DX, EiBi On Air, RTTY, NAVTEX, Amberwave-Waterfall, Spektrum, DUAL RX/VFO-Parität).
- [x] Konzeptionelle Spezifikation in `docs/MENU_MODEL_SPEC.md` erstellt.
- [ ] Spezifikation gegen verbleibende ATS-Renderer-/Settings-Details reviewen.
- [ ] Vor Implementierung konkrete symbolische Menü- und Command-IDs finalisieren.
- [ ] Danach strukturelle Migration in kleinen, getrennten Schritten; Services und Spezial-Exitpfade erhalten.

**Nächster Implementierungsschritt (noch nicht freigegeben):** Zunächst reine symbolische Menü-/Command-Definitionen einführen, ohne das aktuelle Laufzeitverhalten zu verändern. Erst danach Controller/Router anschließen.

**Arbeitsgrenze:** Dokumentation und statische Quellprüfung; keine Firmwaredatei geändert. Keine Actions, Builds, Flash- oder Hardwaretests.


## Sechste Inventurphase – ATS Settings und Renderertypen (2026-12-21)

- [x] ATS Settings-Liste (22 Einträge) und Dispatchzuordnung ergänzt.
- [x] Historischen Settings-Indexversatz sowie direkte EiBi-/Diagnose-Log-Aktionen dokumentiert.
- [x] ATS Fullscreen-, Sidebar-, Parameter-Popup- und Programmrenderer voneinander abgegrenzt.
- [x] Unterschiede zum aktuellen Mini_OS-Renderer festgehalten.
- [x] Iconheader mit 17 Slots/Mapping-Arrays geprüft; tatsächliche Nutzung in weiteren ATS-Dateien bleibt offen.
- [ ] Iconheader-Verwendung im restlichen ATS-Quellbaum abschließend prüfen.
- [ ] Mini_OS-Settings-Einträge einzeln auf ATS-Settings-Commands abbilden.
- [ ] Nach Abschluss dieser beiden Punkte Spezifikation final reviewen; danach erst Codeänderungen.



## Siebte Inventurphase – Mini_OS-Settings-Mapping (2026-12-21)

- [x] Alle 22 ATS-Settings einzeln auf Mini_OS-Bestandsseiten und Handler geprüft.
- [x] Vorhandene und teilweise vorhandene Gegenstücke dokumentiert.
- [x] Fehlende Settings ohne nachgewiesenen Mini_OS-Handler als offen markiert.
- [x] Mini_OS-Erweiterungen (Dateimanager, CPU-Profil, WLAN/NTP, Boot-Log, RX/FM-Optionen, Layoutgruppen) als Erhaltungsumfang aufgenommen.
- [x] EiBi-Fahrplanladen nicht mit EiBi ON AIR gleichgesetzt.
- [x] Boot-Log-Toggle nicht mit ATS-Diagnose-Log gleichgesetzt.
- [x] Wahrscheinliche ATS-UI-/Rendererdateien und drei Sprachvarianten auf Iconheader-Referenzen geprüft; keine Treffer in diesen Dateien.
- [ ] Restlichen ATS-Quellbaum bei Bedarf gezielt auf Iconheader-Einbindung prüfen.
- [ ] Fehlende Settings nach Funktions-/Hardwareprüfung als Portierungsentscheidung behandeln.
- [ ] Spezifikation final reviewen; danach erst Firmwaremigration.



### Korrektur aus abschließender Renderer-Gegenprüfung (2026-12-21)

- [x] Bestandsseite 29 präzisiert: Ein Legacy-FM-Panorama-Renderer ist in `drawRadioUtilityPage()` vorhanden.
- [x] Gleichzeitig festgehalten: Im geprüften Hauptsketch ist kein aktiver Menüeinstieg/Handler und kein aktuelles Main-Menü-Ziel für Seite 29 nachgewiesen.
- [x] Dokumentation korrigiert, damit der Renderer nicht fälschlich als nicht vorhanden oder gefahrlos löschbar gilt.
- [ ] Vor einer späteren Bereinigung alle Aufruf-/Referenzpfade der Legacy-FM-Panorama-Ansicht prüfen.


## Achter Schritt – typisierte Menü-IDs vorbereitet (2026-12-21)

- [x] Vollständige Spezifikation und die Menü-Matrix erneut gegen den aktuellen Branch-Stand geprüft.
- [x] Deklarativen Header firmware/ats-mini-os/src/menus/MenuModelIds.h mit getrennten MenuId, MenuEntryId, CommandId, MenuEntryKind, ViewKind und Availability-IDs angelegt.
- [x] ATS-Menüreihenfolge und die 22 Settings-Einträge erhalten stabile Eintrags-IDs.
- [x] Fehlende Ports sind als vorbereitete IDs markiert; sie gelten ausdrücklich nicht als implementiert.
- [x] Menüdefinitionstabellen und Verfügbarkeitsstatus aus der ATS-Matrix ableiten.
- [ ] Legacy-Adapter für die vorhandenen numerischen Seiten und Sonder-Exitpfade entwerfen.
- [ ] Erst danach Controller/Router und Renderer in getrennten kleinen Änderungen integrieren.

**Grenze dieses Schritts:** Die neue Header-Datei ist noch nicht eingebunden; bestehende Laufzeitpfade und Firmwaredateien bleiben unverändert. Keine Actions, Builds, Flash- oder Hardwaretests.
## Settings-Erweiterungen sauber untergliedert (2026-12-21)

- [x] Fünf eigene Settings-Unterkategorien für Mini_OS-Erweiterungen festgelegt: Speicher, System/Leistung, Verbindung, Radioempfang und Diagnose.
- [x] Die ATS-Settings-Reihenfolge bleibt davon unberührt; Mini_OS-Erweiterungen werden erst danach als eigene Untermenüs ergänzt.
- [x] Stabile Kategorie-Entry-IDs und Commands ergänzt.
- [x] Eltern-/Zurückpfade und die genaue Position der Erweiterungs-Untermenüs in der Definitionstabelle festlegen.


## Neunter Schritt – Menüdefinitionstabellen erstellt (2026-12-21)

- [x] Neue Datei `firmware/ats-mini-os/src/menus/MenuModelDefinitions.h` angelegt.
- [x] Statische Definitionen mit Elternmenü, Entry-ID, Command-ID, Eintragsart, Availability, Zielmenü, ViewKind und Label erstellt.
- [x] ATS-Hauptmenü mit 23 Einträgen in der verbindlichen Reihenfolge definiert.
- [x] PROGRAMME, DECODER und RF-MONITOR samt Rücksprungzielen definiert.
- [x] Vorhandene Mini_OS-Layoutgruppen und Layoutoptionen in getrennte Tabellen übernommen.
- [x] ATS-Settings mit exakt 22 Einträgen als ersten Block erhalten; fünf Mini_OS-Kategorien dahinter ergänzt.
- [x] Alle Settings-Untermenüs mit Rücksprungziel ausgestattet.
- [x] Fehlende Ports mit PortPending und konkreten TODO(PORT)-Kommentaren versehen.
- [x] Statische Größenprüfungen für zentrale ATS-Menüs ergänzt.
- [ ] Vollständige Legacy-Seiten-/Handler-/Input-/Exit-Matrix erstellen.
- [ ] Session-Restore und Long-Press-Aufräumaktionen je Spezialprogramm abgleichen.
- [ ] Erst nach diesem Review Menüdefinitionen mit Laufzeitcontroller und Dispatcher verbinden.

**Grenze dieses Schritts:** Zwei neue deklarative Header-Dateien insgesamt; keine bestehenden Laufzeitdateien geändert, keine Laufzeitintegration, keine Actions/Builds/Flash/Hardwaretests.


## Zehnter Schritt – Legacy-Adapter-Inventur dokumentiert (2026-12-21)

- [x] Neue Datei `docs/LEGACY_MENU_ADAPTER_MATRIX.md` erstellt.
- [x] Legacy-Seiten 0–45 und die alte Hauptmenü-Zielseitentabelle erfasst.
- [x] Rotation, Short-Press und Long-Press mit den wichtigen Sonderfällen dokumentiert.
- [x] CW-/FT8-/FileManager-/Scanner-/Seek-Sessiongrenzen und Rückkehr-/Restore-Anforderungen festgehalten.
- [x] Page 29, Page 15 und MenuSSB-/BFO-Page-12 als offene technische Risiken festgehalten.
- [x] FREQUENZ-LINE auf PortPending korrigiert; Keypad ist kein Ersatz.
- [x] Page-15-Auswahlanzahl an die fünf sichtbaren Positionen angepasst.
- [x] Page-12/MenuSSB-Überlappung im aktuellen Dispatchpfad analysiert und als verwaisten Legacy-Zweig eingeordnet.
- [ ] Verwaisten MenuSSB-Altcode nur nach vollständiger Referenzprüfung separat bereinigen.
- [ ] Verbleibende Radio-Command-/Popup-/Exitpfade vollständig prüfen.
- [ ] Legacy-Adapter und Parent-/Back-Stack erst nach vollständigem Review festlegen.

## Page-15-Auswahlzähler korrigiert (2026-12-21)

- [x] Encoder-Rotationsgrenze der LW/MW/KW-Layoutseite auf fünf Einträge angepasst.
- [x] Die vier vorhandenen Layoutoptionen und ihre IDs bleiben erhalten.
- [ ] Nutzerseitiger Build und Hardwaretest.

## Page-12/MenuSSB-Prüfung (2026-12-21)

- [x] BFO-Seite 12 und MenuSSB-Aliaswert 12 gegenübergestellt.
- [x] Aktuelle Dispatchreihenfolge geprüft; der spätere MenuSSB-Zweig ist im normalen Encoderpfad nicht erreichbar.
- [x] Keine Laufzeitdatei für MenuSSB gelöscht oder verändert.
- [ ] Vollständige Quellbaumreferenzprüfung vor einer möglichen Bereinigung.


## ATS-Command-Baseline ergänzt (2026-12-21)

- [x] ATS-`CMD_*`-Commands für Radio, Settings und Programme in `docs/LEGACY_MENU_ADAPTER_MATRIX.md` den Mini_OS-Bestandsseiten zugeordnet.
- [x] Nicht gleichwertige oder fehlende Funktionen als PortPending belassen.
- [ ] Pro Command Auswahlargumente, Ziel-Entry-ID, Renderer und Exit-/Restore-Verhalten finalisieren.


## 14. Auswahlpfade und Navigationsaktionen – Quellprüfung (2026-12-21)

**Geprüfte Quelle:** `firmware/ats-mini-os/ats-mini-os.ino`, Blob-SHA `7b9408c438c73670bf0f1a3288447396326510a6`, Branch `dev/first-build-preparation`. Die folgenden Zuordnungen stammen aus dem aktuellen Encoder-/ShortPress-/LongPress-Dispatch. Sie beschreiben den Mini_OS-Iststand, nicht bereits die endgültige ATS-Implementierung.

### 14.1 Bestätigte Untermenü-Einstiege und Auswahlbereiche

| Legacy-Seite | Auswahl | Aktion / Ziel | Rückweg / Seiteneffekt |
|---|---:|---|---|
| 3 – Radio | 2 | Seite 8 – Band | Zurück zu Hauptmenü-Auswahl 2 |
| 3 – Radio | 3 | Seite 7 – Bandbreite | Zurück zu Hauptmenü-Auswahl 3 |
| 3 – Radio | 4 | Seite 9 – Schrittweite | Zurück zu Hauptmenü-Auswahl 4 |
| 3 – Radio | 5 | Seite 11 – AGC/Soft-Mute/AVC | Zurück zu Hauptmenü-Auswahl 5 |
| 3 – Radio | 6 | Seite 12 – BFO | Zurück zu Hauptmenü-Auswahl 6 |
| 3 – Radio | 7 | Seite 27 – DSP-Patch | Zurück zu Radio-Auswahl 7 |
| 5 – Einstellungen | 1 | Seite 2 – Display | Display-Untermenü; Zurück zu Einstellungen-Auswahl 1 |
| 5 – Einstellungen | 2 | Seite 17 – CPU-Profil | Zurück zu Einstellungen-Auswahl 2 |
| 5 – Einstellungen | 4 | Dateimanager öffnen (Seite 6) | Eigener Dateimanager-Flow |
| 5 – Einstellungen | 6 | Seite 14 – FM-Layouts | Legacy-Rückweg über Einstellungen-Auswahl 5/6-Kontext; beim neuen Modell auf UI LAYOUTS normalisieren |
| 5 – Einstellungen | 7 | Seite 15 – AM/KW/MW/LW-Layouts | Legacy-Rückweg über Einstellungen-Auswahl 6/7-Kontext; beim neuen Modell auf UI LAYOUTS normalisieren |
| 5 – Einstellungen | 8 | EiBi-Fahrplandownload | Downloadaktion; danach Rückkehr zum Radio |
| 5 – Einstellungen | 9 | Seite 4 – WLAN-Modus | Zurück zu Einstellungen-Auswahl 9 |
| 5 – Einstellungen | 10 | Boot-Diagnose-Log umschalten | Direkte Aktion; kein Untermenü |
| 3 – Radio | 6 / BFO | Seite 12, Auswahl 1 | BFO-Einstellung verlassen; BFO-Drehmodus wird separat aktiviert |
| 3 – Radio | 7 / DSP | Seite 27, Auswahl 1–3 | DSP-Profil anwenden; danach Rückkehr zum Radio |

### 14.2 Bestätigte Parameter-Auswahlseiten

| Legacy-Seite | Auswahlbereich | Bedeutung / Handler |
|---|---|---|
| 7 – Bandbreite | 0 = zurück; 1..n = Bandbreitenoption | `radio.setBandwidthChoice()`; SSB-Auswahl wird zusätzlich in Settings gespeichert |
| 8 – Band | 0 = zurück; 1..n = Band | `radio.selectBand()`; danach Radio-Rückkehr |
| 9 – Schrittweite | 0 = zurück; 1..n = Schrittweite | `radio.setStepChoice()`; danach Radio-Rückkehr |
| 11 – Empfang | 0 = zurück; 1 = AGC Auto; 2–5 = AGC Gain; 6–9 = Soft-Mute-Stufen; 10–13 = AVC-Gain | Jede erfolgreiche Auswahl wird angewendet und beendet das Menü |
| 12 – BFO | 0 = zurück; 1 = BFO-Drehmodus | BFO-Drehmodus verlässt das Menü und wird als eigener Eingabezustand geführt |
| 16 – Modulation | 0 = zurück; 1 = AM; 2 = USB; 3 = LSB (wenn verfügbar) | `radio.setModulation()`; danach Radio-Rückkehr |
| 25 – RX/FM-Optionen | 0 = zurück; 1–7 = Squelch; 8–12 = ATT; 13–15 = UKW-Region; 16–18 = UKW-Stereo | Konkrete Radio-Parameter werden gesetzt; danach Radio-Rückkehr |
| 17 – CPU-Profil | 0 = zurück; 1..n = Profil | Performance-Profil setzen und speichern; danach Radio-Rückkehr |

### 14.3 Eingabe- und Rückkehrregeln, die der Adapter erhalten muss

- [x] Kurzer Druck auf Hauptmenü-Auswahl öffnet die zugeordnete Legacy-Seite bzw. startet die direkte Aktion.
- [x] Auswahl 0 ist auf mehreren Legacy-Unterseiten ein expliziter Zurück-Eintrag; sie darf nicht pauschal als „Menü schließen“ interpretiert werden.
- [x] Slider für Lautstärke (Seite 1/Auswahl 1) und Helligkeit (Seite 2/Auswahl 1) haben einen eigenen Anpassungszustand: Drehen ändert den Wert, kurzer oder langer Druck beendet die Anpassung.
- [x] BFO besitzt einen separaten Drehzustand außerhalb des normalen Menü-Scrollens.
- [x] Lange Taste beendet Scanner (Seite 23) und Seek (Seite 24) mit Service-Aufräumaktion und Rückkehr an die jeweilige ATS-nahe Auswahl.
- [x] Lange Taste beendet CW (Seite 21) über `cwDecoder.exit()` und stellt WLAN über `restoreWifiAfterDecoder()` wieder her.
- [x] Lange Taste beendet FT8/FT4 (Seite 41) über `stopFtxDecoderSession()`; Audiozustand und WLAN werden kontrolliert wiederhergestellt.
- [x] FT8-Unterseiten 42–45 haben jeweils eigene Rückwege; Preset-Preview (43) muss vor dem Zurückkehren erfolgreich zurückgerollt werden.
- [x] Dateimanager (Seite 6) behandelt Long-Press abhängig vom Modus: Bearbeitung speichern, Verzeichnis hoch, Aktion abbrechen oder Manager schließen.
- [x] Speicher (Seite 22) nutzt Long-Press zum Umbenennen bzw. Speichern eines belegten/leeren Slots; dies ist keine allgemeine Zurück-Aktion.
- [x] Die vollständige Hauptmenü-Auswahl-zu-Zielseiten-Tabelle einschließlich aller 24 Legacy-Auswahlindizes gegen Renderer und Dispatch abgeschlossen.
- [ ] Die vollständige Auswahl-/Argument-Matrix für Scanner, Seek, Decoder-Kategorien und alle dynamischen Presets muss in stabile Entry-IDs überführt werden.
- [ ] Die ATS-Command-Ziele und Mini_OS-Handler müssen danach in einem typisierten Adapter zusammengeführt werden; die Legacy-Seitenzahlen dürfen nicht als neue MenuId/EntryId weiterleben.

**Ergebnis dieser Prüfphase:** Die Radio-Untermenüs, Parameterbereiche und kritischen Long-Press-/Restore-Aktionen sind weiter konkretisiert. Die Matrix ist noch nicht vollständig genug für Runtime-Integration. Es wurde keine Firmwaredatei geändert; keine Actions, Builds, Flash- oder Hardwaretests wurden gestartet.


### 14.4 Vollständige Legacy-Hauptmenü-Auswahlabbildung (Display + Dispatch)

Die alte Mini_OS-Hauptmenüliste besitzt 24 Auswahlindizes (0–23). Sie enthält einen eigenen Zurück-Eintrag und entspricht daher nicht direkt den 23 ATS-Haupteinträgen. Die Tabelle wurde gegen `DisplayDriver.cpp::drawMenu()` und `ats-mini-os.ino` (Zielseitentabelle und Short-Press-Dispatch) abgeglichen.

| Legacy-Auswahl | Angezeigtes Label | Zielseite / Verhalten | ATS-Ziel / Entscheidung |
|---:|---|---|---|
| 0 | Zurück | Menü schließen / Radio | Kein ATS-Menüeintrag; globale Zurück-Aktion |
| 1 | Decoder-Frequenzen | Seite 26 – Decoder-Kategorien | PROGRAMME → DECODER → DECODER-FREQUENZEN |
| 2 | FT8 / FT4 Decoder | Seite 28 – FT8/FT4-Auswahl | PROGRAMME → DECODER; vorhandene Implementierung erhalten |
| 3 | CW DECODER | Seite 21 – CW-Decoder | PROGRAMME → DECODER → CW-DECODER |
| 4 | Modulation | Seite 16 | Hauptmenü → MODULATION |
| 5 | Bänder | Seite 8 | Hauptmenü → BAND |
| 6 | Lautstärke | Seite 1 | Hauptmenü → LAUTSTÄRKE |
| 7 | Keypad | Seite 19 | Hauptmenü → KEYPAD |
| 8 | DUAL RX* | Ziel 255 / keine Aktion | Hauptmenü → DUAL RX; PortPending, Stern ist kein Implementierungsnachweis |
| 9 | VFO A/B* | Ziel 255 / keine Aktion | Hauptmenü → VFO A/B; PortPending |
| 10 | Frequenz* | Ziel 255 / keine Aktion | Hauptmenü → FREQUENZ-LINE; PortPending, nicht mit Keypad gleichsetzen |
| 11 | BFO | Seite 12 | Hauptmenü → BFO |
| 12 | STEP | Seite 9 | Hauptmenü → STEPS |
| 13 | Suche | Seite 24 | Hauptmenü → SUCHE |
| 14 | Scannen | Seite 23 | Hauptmenü → SCANNEN |
| 15 | Speicher | Seite 22 | Hauptmenü → SPEICHER |
| 16 | Rauschsperre | Seite 25 | Hauptmenü → RAUSCHSPERRE |
| 17 | Bandbreite | Seite 7 | Hauptmenü → BANDBREITE |
| 18 | AGC/Dämpfung | Seite 11 – Empfang | Hauptmenü → AGC/DÄMPFUNG; genaue ATS-Aufteilung mit AUTO-LAUTSTÄRKE und SOFT-MUTE abgleichen |
| 19 | Auto-Lautstärke | Seite 11 – Empfang | Hauptmenü → AUTO-LAUTSTÄRKE; Handler-/Auswahlargument noch zu verifizieren |
| 20 | Soft-Mute | Seite 11 – Empfang | Hauptmenü → SOFT-MUTE |
| 21 | Einstellungen | Seite 5 | Hauptmenü → EINSTELLUNGEN |
| 22 | Wetterbericht | Seite 18 | PROGRAMME → WETTERBERICHT |
| 23 | Mondkalender | Seite 20 | PROGRAMME → MONDKALENDER |

**Dispatch-Auffälligkeit – Seite 11:** Der Hauptmenü-Dispatch öffnet Seite 11 für die Auswahlindizes 18, 19 und 20, initialisiert die Auswahl aber nur mit Sonderfällen für die alten Indizes 15, 16 und 17. Diese Sonderfälle treffen laut Zielseitentabelle tatsächlich auf Speicher, Rauschsperre und Bandbreite zu – nicht auf die drei Seite-11-Einstiege. Damit starten AGC/Dämpfung, Auto-Lautstärke und Soft-Mute nach dem geprüften Pfad zunächst auf Auswahl 0 („Zurück“). Das ist als bestehende Dispatch-Inkonsistenz dokumentiert; in dieser Inventur wurde sie nicht im Firmwarecode korrigiert.

- [x] Alle 24 alten Hauptmenü-Auswahlindizes gegen Labels, Zielseitentabelle und Short-Press-Dispatch abgeglichen.
- [x] ATS-Zielposition für jeden vorhandenen Eintrag festgelegt; fehlende Funktionen bleiben PortPending.
- [x] Alte direkte Decoder-, Wetter- und Mondpfade als Umzug in die ATS-Programme-Hierarchie markiert.
- [ ] Die Seite-11-Dispatch-Inkonsistenz bei der späteren Adapterimplementierung gezielt korrigieren und durch statische Prüfung absichern.
- [ ] Die Auswahlargumente der drei Empfangsfunktionen (AGC/Dämpfung, Auto-Lautstärke, Soft-Mute) final gegen die ATS-Commands abgleichen.


## 14.5 Decoder-Kategorien und dynamische Frequenz-Presets

**Geprüfte Quellen:**
- `firmware/ats-mini-os/ats-mini-os.ino`, Blob-SHA `7b9408c438c73670bf0f1a3288447396326510a6`
- `firmware/ats-mini-os/src/display/DisplayDriver.cpp`, Blob-SHA `df6db75597b6a41ae61ca6e2e5d32104ecc298d4`
- `firmware/ats-mini-os/src/radio/DecoderFrequencyList.h`, Blob-SHA `998250aeedb90f0b7ef219bbcd57b0318ce1ff6c`

Die Legacy-Seite 26 ist die Kategorieauswahl. Die dynamischen Seiten 30–40 werden über `decoderCategoryForPage(page) = page - 30` auf elf Kategorien abgebildet. Jede Kategorie enthält einen Zurück-Eintrag plus ihre Presets.

| Kategorieindex | Legacy-Seite | Kategorie | Presets | Startindex im Preset-Array |
|---:|---:|---|---:|---:|
| 0 | 30 | CW | 9 | 0 |
| 1 | 31 | FT8 | 10 | 9 |
| 2 | 32 | FT4 | 8 | 19 |
| 3 | 33 | RTTY | 5 | 27 |
| 4 | 34 | DWD / Pinneberg | 9 | 32 |
| 5 | 35 | NCDXF Beacons | 5 | 41 |
| 6 | 36 | Zeitzeichen | 6 | 46 |
| 7 | 37 | Kurzwellen-Rundfunk | 8 | 52 |
| 8 | 38 | SSB QSO | 7 | 60 |
| 9 | 39 | Signal-/Datenfunk | 5 | 67 |
| 10 | 40 | CB-Funk | 2 | 72 |

**Gesamt:** 11 Kategorien, 74 Presets. Die Arraybereiche sind lückenlos und reichen von Index 0 bis 77.

### Bedien- und Preview-Verhalten

- Encoder-Drehung in Seite 26 wählt zwischen Zurück und elf Kategorien.
- Kurzer Druck öffnet die dynamische Kategorie-Seite 30–40.
- Encoder-Drehung in einer Kategorie wählt zwischen Zurück und den dortigen Presets.
- Nach zwei Sekunden ohne weitere Drehung wird das gewählte Preset tatsächlich auf das Radio angewendet (Band ALL, Modulation, Bandbreite, Frequenz); das ist keine rein grafische Vorschau.
- Kurzer Druck auf ein Preset startet den zugehörigen Decoder oder schließt das Menü nach einer reinen Hörfrequenz-Auswahl.
- Long-Press in einer dynamischen Kategorie kehrt zu Seite 26 zurück und setzt die Preview-Auswahl zurück; ein automatisches Zurücksetzen des bereits eingestellten Radios ist in diesem Pfad nicht implementiert.
- Die Auswahl eines Presets mit DecoderKind CW startet CW und öffnet die CW-Ansicht. WLAN wird für den Decoder suspendiert und bei fehlgeschlagenem Start wiederhergestellt.
- Presets mit DecoderKind FT8 oder FT4 starten die bestehende FT8-/FT4-Session und öffnen die FT8-Ansicht. Offline-Synchronisation wird nur für FT8 Original berücksichtigt.
- Presets mit DecoderKind None sind reine Empfangs-/Tuning-Presets; sie beenden das Menü nach erfolgreicher Abstimmung.
- Die FT8-Preset-Vorschau in den separaten Seiten 42/43 besitzt einen Radio-Snapshot und Rollback. Dieser Schutzmechanismus ist **nicht** identisch mit der allgemeinen Decoder-Frequenz-Vorschau auf Seiten 30–40.

### ATS-Zielzuordnung und Grenzen

- Alle elf Frequenzkategorien gehören im Zielbaum unter PROGRAMME → DECODER → DECODER-FREQUENZEN.
- CW, RTTY, FT8 Original, FT8 Waterfall (Amberwave) und NAVTEX bleiben eigenständige Decoder-Einträge gemäß ATS-Hierarchie.
- Mini_OS-FT4 bleibt als vorhandene Erweiterung erhalten, auch wenn FT4 kein eigener Eintrag in der dokumentierten ATS-Decoderliste ist.
- Die vorhandenen RTTY-Frequenz-Presets beweisen keinen fertigen RTTY-Decoder. RTTY-Decoder-Port bleibt separat offen.
- DWD-/Pinneberg-, NCDXF-, Zeitzeichen-, Rundfunk-, SSB-QSO-, Signal-/Datenfunk- und CB-Presets sind überwiegend reine Empfangs-/Tuning-Presets; sie dürfen nicht als fertige Spezialdecoder dargestellt werden.
- Die Decoder-Frequenzliste darf nicht mit dem ATS-Eintrag DECODER-FREQUENZEN oder mit den eigenständigen Decoder-Ansichten verwechselt werden; sie ist die Mini_OS-Bestandsimplementierung, die in den ATS-Zielpfad einzuhängen ist.

- [x] Alle elf dynamischen Kategorie-Seiten und 74 Presets gegen die Quellarrays abgeglichen.
- [x] Auswahl 0, Encoder-Preview, Short-Press und Long-Press-Verhalten dokumentiert.
- [x] CW-/FT8-/FT4-Startpfade von reinen Hörfrequenz-Presets unterschieden.
- [x] Fehlende RTTY-Decoder-Funktion nicht aus vorhandenen RTTY-Presets abgeleitet.
- [ ] Preset-IDs und Kategorien in stabile MenuEntryIds überführen; keine Seitenzahlen 26/30–40 als neue IDs übernehmen.
- [ ] Radio-Preview-Verhalten für den neuen Menücontroller explizit entscheiden: übernehmen, zurückrollen oder bewusst auf der gewählten Frequenz verbleiben.
- [ ] Beim Port die 74 Frequenz-Presets und ihre Reihenfolge/Modulation/Bandbreite erhalten, sofern keine separat dokumentierte ATS-Abweichung beschlossen wird.

## 14.6 Scanner und Seek – Service-, Eingabe- und Exit-Matrix

**Geprüfte Quellen:**
- `firmware/ats-mini-os/ats-mini-os.ino`, Blob-SHA `7b9408c438c73670bf0f1a3288447396326510a6`
- `firmware/ats-mini-os/src/display/DisplayDriver.cpp`, Blob-SHA `df6db75597b6a41ae61ca6e2e5d32104ecc298d4`
- `firmware/ats-mini-os/src/radio/ScanService.h`, Blob-SHA `6f67d3f128a49ee7a831f650a4c162c57a40d8be`
- `firmware/ats-mini-os/src/radio/ScanService.cpp`, Blob-SHA `98ad5f4df4554211d86b38b19b1529a3212f1184`
- `firmware/ats-mini-os/src/radio/SeekService.h`, Blob-SHA `165d0183fe32eb2dcce5c6aa09af084f8b14c076`
- `firmware/ats-mini-os/src/radio/SeekService.cpp`, Blob-SHA `4e05a4fd7e5a738c41373173dc1c27a1737282fc`

### Scanner – Legacy-Seite 23

- [x] Short-Press bei Idle startet `scanner.start(radio)`; die aktuelle Frequenz wird als Rückkehrfrequenz gespeichert.
- [x] Der Scan verwendet das aktive Band und dessen aktuelle Schrittweite.
- [x] Maximal 256 Messpunkte werden aufgenommen. Ist das Band größer, wird ein auf die aktuelle Frequenz zentriertes 256-Punkte-Fenster verwendet; es ist dann kein vollständiger Bandsweep.
- [x] Der Service arbeitet kooperativ: pro Tick maximal ein Tuning- oder Messschritt; Messung frühestens 560 ms nach dem Tuning, passend zum 500-ms-RSSI/SNR-Aktualisierungszyklus.
- [x] Beim vollständigen Scan oder beim Stop wird die gespeicherte Ausgangsfrequenz wieder eingestellt.
- [x] Während des Scans beendet Short-Press den Scan. Nach vorhandenen Messdaten kann der nächste Short-Press den ausgewählten Messpunkt übernehmen und das Menü schließen.
- [x] Encoder-Drehung nach vorhandenen Messdaten sucht zyklisch den nächsten lokalen RSSI-Peak (mit Fallback auf den stärksten erreichbaren Messpunkt) und stimmt das Radio direkt auf diesen Punkt ab.
- [x] Long-Press stoppt den Scan und kehrt zum Hauptmenü zurück; ein bereits vorhandener Teilscan bleibt als Messdatenbasis verfügbar.
- [ ] Scanner ist nicht gleichbedeutend mit ATS VHF SPEKTRUM oder ALL BAND SPEKTRUM. Diese ATS-Ansichten bleiben eigene Port-/Vergleichsaufgaben.
- [ ] Peak-Auswahl und 256-Punkte-Fenster bei der ATS-Menüintegration als bestehendes Mini_OS-Verhalten erhalten oder eine bewusste, dokumentierte Abweichung beschließen.

### Seek – Legacy-Seite 24

- [x] Short-Press startet Seek, wenn der Service nicht läuft; während des Laufens stoppt Short-Press den Suchlauf.
- [x] Der aktuelle Einstieg verwendet fest `direction=1` (aufwärts) und `threshold=12`; im aktuellen Menü ist keine Richtungs-/Schwellenauswahl vorhanden.
- [x] Seek nutzt die aktive Bandgrenze und Schrittweite; bei USB/LSB wird der Suchbereich auf 1800–30000 kHz begrenzt.
- [x] Pro Kandidat wird mindestens 560 ms auf die aktualisierte Signalqualität gewartet. Ab dem ersten Kandidaten gilt RSSI >= 12 als Treffer.
- [x] Am Bandende wird zyklisch am anderen Bandende weitergesucht.
- [x] Bei Treffer bleibt das Radio auf der gefundenen Frequenz. Bei erfolgloser vollständiger Suche wird die Ausgangsfrequenz wieder eingestellt.
- [x] Long-Press stoppt Seek und kehrt zum Hauptmenü zurück. `SeekService::stop()` stellt dabei die Ausgangsfrequenz nicht selbst wieder her; beim Abbruch kann die zuletzt geprüfte Frequenz aktiv bleiben.
- [ ] Die ATS-Funktion SUCHE muss gegen den ATS-Seek-Handler verglichen werden; Mini_OS-Schwelle 12 und feste Aufwärtsrichtung nicht ungeprüft als ATS-Verhalten übernehmen.
- [ ] Für den neuen Adapter explizit festlegen, ob ein Abbruch die Ausgangsfrequenz wiederherstellt oder die zuletzt geprüfte Frequenz beibehält; keine stillschweigende Verhaltensänderung.

### Gemeinsame Navigationsregeln

- Scanner und Seek sind eigenständige Laufzeitansichten/Services, keine gewöhnlichen Listen-Untermenüs.
- Der neue Menücontroller muss den aktiven Service beim Verlassen sauber stoppen und den passenden Radiozustand erhalten.
- Scanner- und Seek-Long-Press sind nicht mit dem globalen Long-Press zum Schließen eines normalen Menüs gleichzusetzen.
- Keine der beiden Mini_OS-Funktionen belegt die ATS-Spectrum-/RF-Monitor-Funktionalität.

- [x] Service-Zustände, Start-/Stop-Aktionen, Dreh-/Klick-/Langdruckpfade und Radio-Rückkehrverhalten dokumentiert.
- [ ] Stabile Entry-/Command-IDs und ViewKind-Zuordnung für SUCHE und SCANNEN ergänzen.
- [ ] ATS-Handler und Mini_OS-Serviceverhalten direkt gegenüberstellen, bevor der Runtime-Adapter geschrieben wird.


## 14.7 ATS-Quellstandprüfung – Radio-Menüimplementierungen nicht auffindbar

**Prüfstand:** ATS-Referenzrepository `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

### Geprüfte Dateien
- `ats-mini/Menu.h` – Deklarationen für `doSideBar()`, `clickHandler()`, `drawRadioMenuPopup()` sowie die Radio-Parameterfunktionen.
- `ats-mini/ats-mini.ino` – Aufrufstellen für `doSideBar()` und `clickHandler()`; in der vollständigen abgerufenen Datei keine Implementierungen dieser Funktionen gefunden.
- `ats-mini/Draw.cpp` – Aufruf von `drawRadioMenuPopup()`; in der vollständigen abgerufenen Datei keine Implementierung gefunden.
- `ats-mini/Common.h`, `ats-mini/Draw.h`, `ats-mini/Button.cpp` – ebenfalls keine Definitionen der gesuchten Funktionen.
- Der rekursive Git-Tree des genannten Commits wurde geprüft; in den versionierten Dateien sind keine offensichtlichen zusätzlichen Menu-/Radio-Implementierungsdateien vorhanden.

### Konsequenz
Die bisherige Funktions-/Bedienmatrix für Radio-Seitenleiste und Parameter-Popups kann anhand dieses aktuell abgerufenen ATS-Quellstands nicht belastbar vervollständigt werden. Deklarationen und Aufrufstellen belegen noch nicht das tatsächliche Verhalten (Encoderbereiche, Short-/Long-Press, Wertebereiche, Rücksprung und Radio-State).

- [x] ATS-Branch und konkreten Referenz-Commit festgehalten.
- [x] Menu.h, ats-mini.ino und Draw.cpp vollständig abgerufen und nach den Funktionsdefinitionen geprüft.
- [x] Rekursiven ATS-Git-Tree auf weitere versionierte Implementierungsdateien geprüft.
- [ ] Klären, ob der ATS-Branch unvollständig ist, die Implementierungen in einem nicht eingecheckten/generated Source liegen oder ein anderer Referenz-Commit/Branch als Vorlage gilt.
- [ ] Erst nach Klärung die tatsächlichen Handler für Lautstärke, Band, Modulation, BFO, Steps, Bandbreite, Squelch, AGC, AVC/Auto-Lautstärke, Soft-Mute, Dual RX und VFO A/B auswerten.
- [ ] Bis dahin keine Radio-Menü-Adapterimplementierung und keine Verhaltensannahmen aus älteren Quellständen übernehmen.

**Sicherheitsentscheidung:** Keine Firmwaredatei geändert. Keine Builds, GitHub Actions, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624); diese Funktionen sind im Sprachquelltext tatsächlich definiert.
- [x] ATS-Radio-Handler und grundlegende Menüaufrufe gefunden: u. a. `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; die IDs sind weiterhin Commands/Zustandswerte, keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs sind in denselben Quellen enthalten.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die zugehörige Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz für die ATS-Bediensemantik verwenden; englische/italienische Variante nur bei unklaren oder abweichenden Handlerdetails vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die tatsächlich kompilierte Firmware eingebunden werden. Keine Build-Aktion ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt nur hinsichtlich des Build-Include-/Generierungswegs und der Referenzvalidierung teilweise offen. Die Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository wurde ausschließlich gelesen. Mini_OS-Code wurde in diesem Schritt nicht geändert. Keine GitHub Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624); diese Funktionen sind im Sprachquelltext tatsächlich definiert.
- [x] ATS-Radio-Handler und grundlegende Menüaufrufe gefunden: u. a. `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; die IDs sind weiterhin Commands/Zustandswerte, keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs sind in denselben Quellen enthalten.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die zugehörige Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz für die ATS-Bediensemantik verwenden; englische/italienische Variante nur bei unklaren oder abweichenden Handlerdetails vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die tatsächlich kompilierte Firmware eingebunden werden. Keine Build-Aktion ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt nur hinsichtlich des Build-Include-/Generierungswegs und der Referenzvalidierung teilweise offen. Die Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository wurde ausschließlich gelesen. Mini_OS-Code wurde in diesem Schritt nicht geändert. Keine GitHub Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624).
- [x] Radio-Handler gefunden: `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624).
- [x] Radio-Handler gefunden: `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`, Commit `f018c5181657a5199d897a88bc505a9ba48509d3`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften `Menu.h`, `ats-mini.ino` oder `Draw.cpp`, sondern in den versionierten Sprachquellen `ats-mini/Menu_english.cpp.src`, `ats-mini/Menu_german.cpp.src` und `ats-mini/Menu_italian.cpp.src`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] `Menu_english.cpp.src` vollständig abgerufen; Blob-SHA `e45256e97c9182e5d2899d4842afa5e8e81ab2d3`.
- [x] `Menu_german.cpp.src` vollständig abgerufen; Blob-SHA `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- [x] `Menu_italian.cpp.src` vollständig abgerufen; Blob-SHA `949ace8eb768bb02d5ecdb0442245aa5f7977724`.
- [x] Die drei Dateien enthalten u. a. `doSideBar()` (ab Zeile 1216), `clickHandler()` (ab Zeile 1263) und `drawRadioMenuPopup()` (ab Zeile 2624).
- [x] Radio-Handler gefunden: `doMode`, `doStep`, `doAgc`, `doBandwidth`, `doVolume`, `doBfo`, `doSoftMute`, `doBand`, `doAvc`, `doMemory`, `doSquelch`, `clickSeek`, `clickScan`, `clickVfo`, `clickMenu`.
- [x] `clickMenu()` ordnet Radio-Menüpunkte den `CMD_*`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] `Draw.cpp` ruft `drawRadioMenuPopup(currentCmd)` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die `.cpp.src`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** \`firetvstick2k2-afk/ats-mini-dev\`, Branch \`development\`, Commit \`f018c5181657a5199d897a88bc505a9ba48509d3\`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften \`Menu.h\`, \`ats-mini.ino\` oder \`Draw.cpp\`, sondern in den versionierten Sprachquellen \`ats-mini/Menu_english.cpp.src\`, \`ats-mini/Menu_german.cpp.src\` und \`ats-mini/Menu_italian.cpp.src\`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] \`Menu_english.cpp.src\` vollständig abgerufen; Blob-SHA \`e45256e97c9182e5d2899d4842afa5e8e81ab2d3\`.
- [x] \`Menu_german.cpp.src\` vollständig abgerufen; Blob-SHA \`50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb\`.
- [x] \`Menu_italian.cpp.src\` vollständig abgerufen; Blob-SHA \`949ace8eb768bb02d5ecdb0442245aa5f7977724\`.
- [x] Die drei Dateien enthalten u. a. \`doSideBar()\` (ab Zeile 1216), \`clickHandler()\` (ab Zeile 1263) und \`drawRadioMenuPopup()\` (ab Zeile 2624).
- [x] Radio-Handler gefunden: \`doMode\`, \`doStep\`, \`doAgc\`, \`doBandwidth\`, \`doVolume\`, \`doBfo\`, \`doSoftMute\`, \`doBand\`, \`doAvc\`, \`doMemory\`, \`doSquelch\`, \`clickSeek\`, \`clickScan\`, \`clickVfo\`, \`clickMenu\`.
- [x] \`clickMenu()\` ordnet Radio-Menüpunkte den \`CMD_*\`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] \`Draw.cpp\` ruft \`drawRadioMenuPopup(currentCmd)\` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die \`.cpp.src\`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.8 ATS-Radio-Menüimplementierungen gefunden – Sprachquellen

**Prüfstand:** \`firetvstick2k2-afk/ats-mini-dev\`, Branch \`development\`, Commit \`f018c5181657a5199d897a88bc505a9ba48509d3\`.

Die vorherige Quellstandslücke ist für diesen Commit geklärt: Die zentralen Definitionen befinden sich nicht in den bereits geprüften \`Menu.h\`, \`ats-mini.ino\` oder \`Draw.cpp\`, sondern in den versionierten Sprachquellen \`ats-mini/Menu_english.cpp.src\`, \`ats-mini/Menu_german.cpp.src\` und \`ats-mini/Menu_italian.cpp.src\`. Diese Dateien enthalten neben lokalisierten Menütexten auch die ausführbaren Menü- und Radio-Handler.

- [x] \`Menu_english.cpp.src\` vollständig abgerufen; Blob-SHA \`e45256e97c9182e5d2899d4842afa5e8e81ab2d3\`.
- [x] \`Menu_german.cpp.src\` vollständig abgerufen; Blob-SHA \`50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb\`.
- [x] \`Menu_italian.cpp.src\` vollständig abgerufen; Blob-SHA \`949ace8eb768bb02d5ecdb0442245aa5f7977724\`.
- [x] Die drei Dateien enthalten u. a. \`doSideBar()\` (ab Zeile 1216), \`clickHandler()\` (ab Zeile 1263) und \`drawRadioMenuPopup()\` (ab Zeile 2624).
- [x] Radio-Handler gefunden: \`doMode\`, \`doStep\`, \`doAgc\`, \`doBandwidth\`, \`doVolume\`, \`doBfo\`, \`doSoftMute\`, \`doBand\`, \`doAvc\`, \`doMemory\`, \`doSquelch\`, \`clickSeek\`, \`clickScan\`, \`clickVfo\`, \`clickMenu\`.
- [x] \`clickMenu()\` ordnet Radio-Menüpunkte den \`CMD_*\`-Zuständen zu; Commands sind keine Mini_OS-Seitenindizes.
- [x] Programme-/Decoder-/RF-Monitor-Untermenüs in denselben Quellen gefunden.
- [x] \`Draw.cpp\` ruft \`drawRadioMenuPopup(currentCmd)\` auf; die Definition steht im Sprachquelltext.
- [ ] Vollständige Radio-Parameter-, Encoder- und Short-/Long-Press-Matrix aus Handlern und Popup-Renderer abschnittsweise erstellen.
- [ ] Deutsche Menüquelle als primäre Lesereferenz verwenden; andere Sprachen nur bei Abweichungen vergleichen.
- [ ] Prüfen, wie die \`.cpp.src\`-Dateien im Buildsystem in die kompilierte Firmware eingebunden werden. Keinen Build ausführen.

**Folge:** Der frühere P0-Blocker „fehlende Definitionen“ ist nicht mehr offen. P0 bleibt hinsichtlich Build-Include-/Generierungsweg und Referenzvalidierung teilweise offen. Adapterimplementierung bleibt bis zum Abschluss der Command-Matrix gesperrt.

**Sicherheitsentscheidung:** ATS-Repository nur gelesen. Keine Mini_OS-Laufzeitdatei geändert. Keine Actions, Builds, Tests, Flash- oder Hardwaretests gestartet.

## 14.9 Detaillierte ATS-Radio-Verhaltensmatrix

- [x] Eigene Referenzmatrix erstellt: [`docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`](ATS_RADIO_MENU_BEHAVIOR_MATRIX.md).
- [x] `enc`/`enca`-Zuordnung, Radio-Parameter-Handler, Short-/Long-Press-Verhalten, VFO-/Memory-/Band-State und Popup-Anzeige anhand der deutschen ATS-Quelle dokumentiert.
- [x] Build-Sprachauswahl verifiziert: `.github/workflows/build.yml` kopiert `Menu_german.cpp.src` nach `Menu.cpp`; `ats-mini/Makefile` kompiliert `Menu.cpp`.
- [ ] Physische Short-/Long-Press-Erzeugung, Parameter-Tabellen, Seek-/Scan-Core und Persistenzpfade noch nachverfolgen.
- [ ] Adapter weiterhin gesperrt, bis die offenen Core-Abhängigkeiten belegt sind.

**Arbeitsregel eingehalten:** Nur Dokumentation im Mini_OS-Branch geändert; ATS-Repository nur gelesen. Keine Builds, Actions, Tests oder Hardwarezugriffe gestartet.

## 14.10 Physische Button-Zeitgrenzen verifiziert

- [x] Button-Debounce: 50 ms; Click: 50–<500 ms; mittlerer Druck: 500–<2000 ms; echter Long-Press: ab 2000 ms während des Haltens.
- [x] `clickHandler(..., bool shortPress)` erhält `true` für den mittleren Druck, nicht für den >=2-s-Long-Press. VFO-A/B-Klickzuordnung entsprechend präzisiert.
- [x] Detaillierte Korrektur und Quellenbelege stehen in `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 8.
- [ ] Mini_OS-Interaktionsentscheidung zum Mitteldruck dokumentieren, bevor ein Adapter diese Bedienung übernimmt.

## 14.11 SEEK-/SCAN-Core geprüft

- [x] SEEK: AM/FM nutzt Hardware-Stationensuche; SSB nutzt BFO-Step-Navigation; Zeitplanmodus nutzt EiBi next/previous.
- [x] SCAN: Center-Sweep mit 10-kHz-Schritten, RSSI/SNR-Messung, Abbruch über Rotary/Button/BLE/Serial/TCP und Wiederherstellung von Frequenz/BFO/Mute dokumentiert.
- [x] Details und Quellenstellen: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 9.
- [ ] `seekMode()`-Persistenz und `SCAN_POINTS`-Konstante nachweisen.
- [ ] ATS-SCAN mit bestehender Mini_OS-Scanner-Engine vergleichen; nichts ersetzen, bevor die Semantik klar ist.

## 14.12 SEEK-/SCAN-Konstanten und SEEK-Zustand abgeschlossen

- [x] SEEK-Modus ist ein nicht persistenter static-RAM-Zustand; Zeitplan ist nur aktiv, wenn kein FM-Modus, EiBi-Daten und Uhr verfügbar sind.
- [x] SCAN verwendet 256 Punkte und 10-ms-Polling; Tune-Complete-Fallback nach 350 ms.
- [x] Detaillierte Belege: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 10.
- [ ] Memory-Speicher-/Löschpfad und VFO-Persistenz noch prüfen.

## 14.13 VFO-/Memory-Persistenz geprüft

- [x] VFO A/B speichert beide Slots plus aktiven Slot persistent im bands-Namespace.
- [x] Memory-Slots liegen im RAM und besitzen einen separaten SAVE_MEMORIES-Preferences-Pfad.
- [ ] clickMemory() ruft setMemory() auf, fordert im sichtbaren Menüpfad aber kein SAVE_MEMORIES an. Klären, ob weiterer Hintergrundpfad speichert oder ein ATS-Referenzfehler vorliegt.
- [x] Details: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 11.
- [ ] Mini_OS-Memory-UX erst nach geklärter Persistenzsemantik festlegen.


## 14.14 Memory-Persistenzpfad geklärt und Mini_OS-Service verglichen

- [x] ATS `clickMemory()` ruft nach Schreiben/Löschen nur `setMemory()` auf; ein gezielter `prefsRequestSave(SAVE_MEMORIES)` fehlt im lokalen Menü-Klickpfad.
- [x] Allgemeines `SAVE_ALL` wird bei Menü-Encoderbewegungen angefordert und kann Memory-Änderungen zufällig mitnehmen; das ist keine verlässliche Persistenzgarantie für den Klickpfad.
- [x] ATS `Storage.cpp` schreibt Memory-Slots ausschließlich über `SAVE_MEMORIES`; Startup lädt diesen Namespace separat.
- [x] Mini_OS `MemoryService::save/rename/erase()` persistieren unmittelbar über `persist()`; diesen stärkeren Servicevertrag bei der Migration erhalten.
- [x] Detailanalyse, Quellen-SHAs und offene Adapterfragen: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 12.
- [x] Mini_OS-Menü-Anbindung nachgewiesen: `memories.begin()` beim Start; Seite 22 speichert/leitet ab, ruft gespeicherte Slots ab und benennt per Long-Press um.
- [ ] Fehlende sichtbare Löschaktion für belegte Mini_OS-Memory-Slots bewerten und dokumentieren.
- [x] ATS-Mitteldruck nicht blind übernehmen; die Mini_OS-Persistenz bleibt unmittelbar.
- [ ] Nutzerseitigen Neustarttest für Speichern/Löschen/Umbenennen nach späterer Integration durchführen.

**Status:** Persistenzrisiko im ATS-Referenzpfad auf Quelltextebene identifiziert; Mini_OS besitzt bereits einen unmittelbar persistierenden Service. Keine Runtime-Datei geändert, keine Hardwareprüfung durchgeführt.


## 14.15 Mini_OS-Memory-Menü-Anbindung geprüft

- [x] `MemoryService::begin()` wird beim Setup aufgerufen und lädt den NVS-Speicher.
- [x] Menüseite 22 ist mit 99 Memory-Slots verbunden.
- [x] Normaler Klick: belegten Slot abrufen; leeren Slot mit aktuellem Radiozustand speichern.
- [x] Long-Press: Namensbearbeitung öffnen bzw. Änderung mit `memories.rename()` persistieren.
- [x] `save()` und `rename()` schreiben unmittelbar über `persist()`; der bestehende Service wird nicht ersetzt.
- [ ] `erase()` ist im Service vorhanden, aber im untersuchten Menüpfad nicht sichtbar aufrufbar. Lösch-UX entscheiden und dokumentieren.
- [x] ATS↔Mini_OS-Abgleich und Quell-SHAs: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 12.

**Status:** Memory-Service und Menü sind bereits verbunden. Der verbleibende Funktionsunterschied ist vor allem die explizite Löschbedienung; die ATS-Persistenzlücke wird nicht übernommen.


## 14.16 Memory-Command im ATS-Menümodell eingeordnet

- [x] `MenuModelDefinitions.h` enthält `SPEICHER` in der ATS-Hauptmenüreihenfolge und `CommandId::OpenMemory` ist als implementiert markiert.
- [x] `MenuModelDefinitions.h` ist ausdrücklich deklarativ; die Datei übernimmt selbst weder Rendering noch Runtime-Dispatch.
- [x] Die aktuelle Memory-Funktion läuft weiterhin über den Legacy-Sketch und `menuPage == 22`; das ist nicht mit einer bereits abgeschlossenen Verbindung des neuen Menümodells gleichzusetzen.
- [ ] `MenuEntryId::MainMemory` / `CommandId::OpenMemory` im späteren Runtime-Adapter auf den bestehenden Memory-Flow routen.
- [ ] Legacy-Seite 22 erst nach erfolgreicher Adapterintegration und Nutzerprüfung ablösen.
- [x] Quellen und Einordnung: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 12.

**Status:** Memory-Service und bestehende Legacy-UI funktionieren laut Quellstruktur zusammen; die neue ATS-Menümodell-Schicht ist weiterhin eine deklarative Grundlage und noch nicht als Runtime-Dispatcher integriert.


## 14.17 Neuer Menümodell-Dispatcher ist noch nicht angebunden

- [x] `MenuModelIds.h` stellt stabile typisierte Menu-/Entry-/Command-IDs bereit.
- [x] `MenuModelDefinitions.h` ist ausdrücklich deklarativ; kein Rendering und kein Action-Dispatch.
- [x] Im geprüften `ats-mini-os.ino` laufen Menüauswahl und Encoder-Events weiterhin über die Legacy-Variablen `menuPage` / `menuSelection`; keine Referenz auf `MiniOsMenu`, `MenuModelDefinitions` oder `CommandId` gefunden.
- [x] `MenuSSB` ist nur der BFO-Helfer und kein allgemeiner ATS-Menüadapter.
- [ ] Adaptervertrag definieren: Entry-Lookup, Command-Auflösung, View-/Submenu-Ziel und Fehlerfall.
- [ ] Erst einen risikoarmen Command an die bestehende Runtime anbinden, ohne Legacy-Seiten zu löschen.
- [ ] Danach Radio-Commands mit Zustands-/Persistenz-Nebenwirkungen separat migrieren.
- [ ] ATS-Menümodell-Status `Implemented` künftig nicht mit „neuer Runtime-Dispatcher aktiv“ verwechseln.

**Status:** Das Menümodell bildet die ATS-Struktur bereits ab, steuert die laufende Firmware aber noch nicht. Architektur-/Dokumentationsbefund, keine Runtime-Änderung.

## 14.18 Adapter-Vertrag und Legacy-Index-Grenze dokumentiert

**Neuer Prüfpunkt 2026-12-21 – nur Quelltextanalyse, keine Runtime-Änderung.**

- [x] Felder von `MenuEntryDefinition` vollständig erfasst: Parent, Entry-ID, Command-ID, Kind, Availability, Zielmenü, View-Kind und Label.
- [x] 14 separate Menütabellen in `MenuModelDefinitions.h` identifiziert.
- [x] Festgestellt: Es existiert noch kein zentraler `MenuId -> Tabelle + Anzahl`-Katalog; `menuEntryCount()` ist nur ein Array-Helfer.
- [x] Sketch-Includes und Eventfluss geprüft: Das neue Definitions-Header wird nicht eingebunden; Legacy-Klickpfad verwendet `menuPage`, `menuSelection` und `targetPages[24]`.
- [x] Kritische Abweichung festgestellt: Legacy-Hauptmenüindex 0 = Zurück, Modellindex 0 = Lautstärke. Ein Mapping über Arraypositionen ist ausdrücklich verboten.
- [x] `AvailabilityId::Implemented` als Modellstatus und nicht als Runtime-Routing-Nachweis eingeordnet.
- [ ] Legacy-Seiten und ATS-`MenuId` explizit und vollständig einander zuordnen.
- [ ] Alle `CommandId`-Werte gegen existierende Mini_OS-Handler und echte Funktionsverfügbarkeit prüfen.
- [ ] Adapter-API mit Menü-Katalog, Lookup über stabile IDs, Availability-Prüfung, expliziter Command-Registry und typisiertem Fehlerstatus spezifizieren.
- [ ] Einen risikoarmen Submenu-/Back-Pilot auswählen; keine positionsbasierte Hauptmenüübernahme.
- [ ] Erst nach dokumentierter Freigabe Adapter-Runtime implementieren und Legacy-Pfad parallel erhalten.

**Vorgeschlagene Schnittstellengrenze:** Die Modellschicht bleibt deklarativ. Ein Adapter löst `MenuId + MenuEntryId` in einen geprüften Eintrag auf und übergibt eine explizit registrierte Aktion an bestehende Mini_OS-Handler. Er reimplementiert keine Radio- oder Persistenzlogik. `PortPending` wird nicht dispatcht; `Conditional` benötigt eine echte Runtime-Prüfung.

**Quellen:** `MenuModelDefinitions.h` Blob `372c7059ced6aaad97eddb54ac03951211adf865`; `MenuModelIds.h` Blob `aae5e47b26ce6d8091ff14f81ae5083392632439`; `ats-mini-os.ino` Blob `7b9408c438c73670bf0f1a3288447396326510a6`. Details: `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 14.1.

**Arbeitsregel:** Nur Markdown-Dokumentation geändert. Keine Builds, Actions, Tests oder Hardwarezugriffe gestartet.

## 14.19 Sichtbare Legacy-Menüs gegen ATS-Modell abgeglichen

- [x] `DisplayDriver::drawMenu()` und `DisplayDriver::render()` geprüft.
- [x] Legacy-Hauptmenü hat 24 sichtbare Positionen und beginnt mit „Zurück“; das neue ATS-Modell beginnt mit „Lautstärke“ und besitzt andere Menüeinträge.
- [x] Legacy enthält zusätzliche Mini_OS-Menüpunkte (u. a. Decoder-Frequenzen, FT8/FT4, CW-Decoder, Wetter und Mondkalender), die nicht positionsgleich in der ATS-Hauptmenüliste stehen.
- [x] Dynamische Legacy-Seiten identifiziert: Bandbreite, Schrittweite, Modulation und Bandwahl variieren abhängig von Radiozustand bzw. Banddaten.
- [x] Sonderseiten für Memory, SEEK, SCAN, Decoder und FT8 werden separat gerendert und sind keine normalen Einträge der allgemeinen Seitenliste.
- [ ] Vollständige Klassifizierung aller Legacy-Seiten als ATS-Entsprechung, Mini_OS-Erweiterung oder Spezialansicht erstellen.
- [ ] Pro ATS-Entry-ID vorhandene Anzeige, dynamische Datenquelle, Interaktion und Rücksprungverhalten zuordnen.
- [ ] Erst danach den risikoarmen Pilot bestimmen.

**Konsequenz:** Die neue Modellliste kann nicht als direkte Ersatzliste an `drawMenu()` übergeben werden. Ein ID-basierter Adapter muss die unterschiedlichen Menühierarchien und Sonderansichten explizit berücksichtigen.

**Quelle:** `firmware/ats-mini-os/src/display/DisplayDriver.cpp`, Blob `df6db75597b6a41ae61ca6e2e5d32104ecc298d4`; Details in `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 14.2.

## 14.20 Command-Mapping vollständig geprüft und Pilot ausgewählt

- [x] Alle Hauptmenü-Commands mit Legacy-Seiten und tatsächlichen Klickpfaden abgeglichen.
- [x] Programme-, Decoder- und RF-Monitor-Commands geprüft.
- [x] UI-Layout- und Settings-Commands geprüft.
- [x] Legacy-Spezialseiten 18–28, 30+ und 41–45 berücksichtigt.
- [x] Echte Entsprechung von bloß ähnlicher Funktion getrennt: z. B. Frequenz-Keypad ≠ Frequency Line, EiBi-Download ≠ EiBi ON AIR, AVC ≠ Auto-Volume, Scanner ≠ VHF-Spektrum, Boot-Log ≠ ATS-Diagnose-Log.
- [x] Dynamische Seiten und zusammengelegte Mini_OS-Dialoge dokumentiert; Seite 11 und Seite 25 dürfen nicht pauschal einem einzelnen Command zugeordnet werden.
- [x] Pilotkandidat festgelegt: `MainBack` (stabile ID) → `CommandId::Back` → vorhandenes `closeMenuToRadio()`.
- [x] Menü-Katalog und Lookup nach stabilen IDs implementieren.
- [x] Parent-/Availability-/Kind-Prüfung für den Pilot integriert.
- [x] MainBack-Pilot geroutet, ohne Legacy-Menü zu entfernen.
- [ ] Build und Hardwareprüfung durch den Nutzer.

**Pilotbegründung:** Der Zurück-Pfad ändert keine Radio- oder Speicherzustände und hat bereits eine eindeutige Legacy-Aktion. Der Adapter darf die Auswahl nicht über Arrayindex oder numerische Menüposition ableiten.

**Detailmapping:** `docs/ATS_RADIO_MENU_BEHAVIOR_MATRIX.md`, Abschnitt 14.3.  
**Quellen:** `MenuModelIds.h`, `MenuModelDefinitions.h`, `ats-mini-os.ino`, `DisplayDriver.cpp` (Blob-SHAs im Abschnitt 14.3).

**Status:** Recherche und Dokumentation abgeschlossen; Runtime-Implementierung noch nicht begonnen.



## 14.21 ID-Katalog und erster Back-Pilot implementiert

- [x] Zentrale Datei `src/menus/MenuModelCatalog.h` angelegt.
- [x] Alle 14 Menütabellen registriert; Lookup nach `MenuId` und `MenuEntryId`.
- [x] Routability-Check blockiert `PortPending` und `Conditional` bis zur echten Laufzeitbedingung.
- [x] Nur `MainBack` im Legacy-Klickpfad an den Katalog angebunden.
- [x] Der vorhandene `closeMenuToRadio()`-Handler bleibt unverändert und wird nur nach ID-, Kind- und Command-Prüfung aufgerufen.
- [x] Fehlerfall: keine Aktion und keine Änderung des Menüstatus.
- [ ] Weitere Adapter-Routen einzeln prüfen und dokumentieren.
- [ ] Nutzer-Build und Hardwareprüfung ausstehend.

**Geänderte Dateien:** `firmware/ats-mini-os/src/menus/MenuModelCatalog.h` (neu), `firmware/ats-mini-os/ats-mini-os.ino`.  
**Nicht durchgeführt:** Keine Actions/Builds/Tests gestartet; ATS-Referenzrepo unverändert.
## Fortsetzung: vollständige 1:1-Menümigration gestartet (2026-12-21)

**Verbindliches Nutzerziel:** Hauptmenü und sämtliche Untermenüs von ATS Mini Dev sollen in Mini_OS hinsichtlich Aufbau, Reihenfolge und Design möglichst 1:1 übernommen werden. ATS-Referenz bleibt read-only.

### Verifizierte Quellstände dieser Arbeitsrunde
- Mini_OS Branch `dev/first-build-preparation`: HEAD `c944e77c57914e8e5431e1b2aec9de938a23a3e3`.
- ATS Mini Dev Branch `development`: HEAD `f018c5181657a5199d897a88bc505a9ba48509d3`.
- ATS `Menu.h`: Blob `2f96e589f4d90e98795c3f3f4bd938650ef6e00b`.
- ATS `Menu_german.cpp.src`: Blob `50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb`.
- ATS `XXLMenuIcons.h`: Blob `05faec25d8e249e1530c50eac2ba49e9310340b7`.
- Mini_OS `DisplayDriver.cpp`: Blob `df6db75597b6a41ae61ca6e2e5d32104ecc298d4`.
- Mini_OS Menümodell: `MenuModelCatalog.h` Blob `b1cf1d1c5f50f0ca0c3cdd441771a66d7cff11f9`, `MenuModelDefinitions.h` Blob `372c7059ced6aaad97eddb54ac03951211adf865`.

### Neu bestätigte Migrationsanforderungen
- [x] Referenzstände und Branches erneut geprüft.
- [x] ATS definiert separate Darstellungsarten: Vollbildlisten, kompakte Sidebar-/Radio-Popups und eigenständige Programmseiten. Diese Trennung muss erhalten bleiben.
- [x] ATS Icon-System mit 17 Icon-Slots sowie getrennten Menü-/Settings-Zuordnungstabellen identifiziert.
- [x] ATS Command-IDs sind Aktions-/Ansichtszustände, nicht einfach Menüpositionen; keine blinde Übernahme als Mini_OS-Seiten-IDs.
- [ ] Vollständige Liste sämtlicher ATS-Menülisten, Unterlisten und Settings-Einträge aus dem aktuellen deutschen Referenzquelltext extrahieren.
- [ ] Vollständige Zuordnung ATS-Menüpunkt → ATS-Command → ATS-Handler/Renderer → Mini_OS-Aktion erstellen.
- [ ] Zentrales Mini_OS-Menümodell um die vollständige ATS-Hierarchie und Originalreihenfolge vervollständigen.
- [ ] Mini_OS-Menü-Rendering auf ATS-Design einschließlich Auswahlrahmen, sichtbarer Zeilen, Zähler, Footer, Icons und Popup-Typen angleichen.
- [ ] Encoder-/Zurück-Navigation und alle Eltern-/Kindpfade angleichen.
- [ ] Legacy-Menüpfade erst nach erfolgreicher Anbindung der jeweiligen ATS-Position kontrolliert stilllegen.
- [ ] Statische Paritätsprüfung und später Nutzer-Build/Hardwaretest.

**Nächster Umsetzungsschritt:** Vollständige Quellinventur des ATS-Menübaums und der Mini_OS-Menü-/Eingabeintegration abschließen; anschließend in kleinen, nachvollziehbaren Codepaketen implementieren. Keine Änderung an Decoderkern, Audio/DSP, Boot-/Partitions-/Recovery-Bereichen. Keine Actions/Builds/Flash/Hardwaretests durch ChatGPT.


## 2026-12-21 – Sternkennzeichnung offener ATS-Programmports

- [x] Sichtbare Menüregel festgelegt: Ein abschließendes `*` kennzeichnet Programme/Funktionen, deren ATS-Portierung in Mini_OS noch nicht vollständig abgeschlossen ist.
- [x] Decoder-Menü entsprechend markiert: `CW-DECODER *`, `RTTY-DECODER *`, `NAVTEX *`.
- [x] Programm-Menü markiert: `CW TRAINER *`, `HF BANDMONITOR *`, `FM-DX *`, `EiBi ON AIR *`.
- [x] RF-Monitor-Unterpunkte markiert: `RF-WATERFALL *`, `SIGNALHISTORIE *`, `BANDMONITOR *`.
- [x] FT8-Ausnahme festgehalten: `FT8 ORIGINAL` und `FT8 WATERFALL (AMBERWAVE)` sind beide bereits in Mini_OS integriert/ausgetauscht und erhalten ausdrücklich **kein** Sternchen.
- [x] FT8 WATERFALL (AMBERWAVE) im Menümodell von PortPending auf Implemented gesetzt.
- [x] CW-Decoder im Menümodell als PortPending markiert, bis die ATS-Portierung vollständig abgeschlossen ist.
- [ ] Bei jeder abgeschlossenen Portierung Sternchen entfernen und Availability/Kind erst nach tatsächlicher Integration auf Implemented setzen.

Die ATS-Menüreihenfolge und Eintragsanzahl bleiben unverändert. Das Sternchen ist ausschließlich ein sichtbarer Statushinweis, kein zusätzlicher Menüpunkt.


## 2026-12-21 – Runtime-Pilot 1: ATS-Hauptmenü und erste Untermenüs

- [x] Legacy-Hauptmenü auf die ATS-Reihenfolge mit exakt 23 sichtbaren Einträgen umgestellt.
- [x] Hauptmenü-Rotation, Auswahlanzahl und explizite Zielseiten-Tabelle auf 23 Einträge synchronisiert.
- [x] ZURÜCK an die letzte ATS-Position verschoben und über MenuEntryId::MainBack / CommandId::Back validiert.
- [x] PROGRAMME mit 9 Einträgen als eigene Runtime-Seite angebunden.
- [x] DECODER mit 7 Einträgen als eigene Runtime-Seite angebunden.
- [x] RF-MONITOR mit 4 Einträgen als eigene Runtime-Seite angebunden.
- [x] Encoder-Zählung und Rücksprungpfade für diese Untermenüs ergänzt.
- [x] DECODER-FREQUENZEN in den bestehenden Frequenzkategorien-Flow eingebunden; dessen Zurück-Pfad führt wieder in das ATS-DECODER-Menü.
- [x] FT8 ORIGINAL und FT8 WATERFALL (AMBERWAVE) auf die bestehenden FT8-Auswahlpfade geroutet. FtxEngine::Experimental ist in ExperimentalFtxDecoder.h ausdrücklich als Amberwave-basierter DSP-Engine dokumentiert.
- [x] WETTERBERICHT und MONDKALENDER aus PROGRAMME erreichbar gemacht; Rückkehr erfolgt an den jeweiligen Eintrag im PROGRAMME-Menü.
- [x] UI-LAYOUTS-Reihenfolge auf UKW/FM, LW/MW/KW, ZURÜCK angepasst; FM-/AM-Unterseiten kehren in die Layoutgruppe zurück.
- [x] AGC-/Soft-Mute-/AVC-Auswahl auf alle 14 vorhandenen Optionen erweitert, damit die ATS-Hauptmenüeinträge Auto-Lautstärke und Soft-Mute erreichbar bleiben.
- [x] PortPending-Programme bleiben sichtbar, lösen aber keine nicht vorhandenen Funktionen aus.
- [x] Sternchen nur bei unvollständig portierten PROGRAMME-/DECODER-/RF-MONITOR-Funktionen; normale Hauptmenü-Radiofunktionen behalten ihre Modellbeschriftung ohne Sternchen.
- [ ] ATS-EINSTELLUNGEN mit allen 22 Originaleinträgen und den Mini_OS-Erweiterungskategorien als eigene Runtime-Hierarchie anbinden.
- [ ] Radio-Sidebar-/Parameter-Popup-Ansichten vollständig gemäß ATS-Verhalten integrieren; die bisherigen Mini_OS-Dialogseiten sind noch nicht 1:1.
- [ ] Sämtliche Encoder-, Short-/Long-Press-, Exit- und Radio-State-Restore-Pfade gegen ATS final abgleichen.
- [ ] ATS-Icons und restliche Detailparität ergänzen.
- [ ] Nutzerseitigen Compile-/Gerätetest abwarten und Ergebnisse dokumentieren.

Runtime-Grenze dieses Piloten: Die bestehenden Mini_OS-Seiten/Services bleiben die Aktionsadapter. Die neue Menüstruktur ersetzt noch nicht alle Legacy-Dialoge. PortPending-Einträge werden weiterhin nicht dispatcht. Keine Decoder-/Audio-/DSP-Implementierung, Boot-/Recovery-/Partitionslogik oder Flashparameter geändert. Kein Hardwaretest durch ChatGPT ausgeführt.


## 2026-12-21 – Runtime-Pilot 2: ATS-Einstellungen und Mini_OS-Kategorien

- [x] ATS-EINSTELLUNGEN als Runtime-Seite mit exakt 27 Einträgen eingebunden: 22 ATS-Einträge plus 5 Mini_OS-Erweiterungskategorien.
- [x] Auswahl wird über die stabilen Settings-MenuEntryIds und findMenuEntry aufgelöst.
- [x] isMenuEntryRoutable blockiert PortPending- und Conditional-Einträge, bevor eine Aktion ausgeführt wird.
- [x] SPEICHER, SYSTEM/LEISTUNG, VERBINDUNG, RADIOEMPFANG und DIAGNOSE als eigene Untermenüs (Seiten 50–54) angebunden.
- [x] Vorhandene Aktionen für Helligkeit, Themen, UI-Layouts, UKW-Stereo, UKW-Region, DSP-Patches, EiBi-Laden, WLAN-Modi/NTP, CPU-Profil, Dateimanager, Empfangsoptionen und Boot-Log als Adapter genutzt.
- [x] Eltern-/Rücksprungkontext für Settings-Unterseiten ergänzt; Dateimanager kann zum SPEICHER-Menü zurückkehren.
- [x] DATUM-ZEIT, UTC OFFSET, SCHLAF, SCHLAFMODUS, ZOOM-MENÜ, SCROLLRICHTUNG, RDS-RADIO TEXT, KALIBRIEREN, UPDATE FIRMWARE, USB/TCP PORT, BLUETOOTH und ÜBER bleiben bis zur echten Portierung gesperrt.
- [x] DIAGNOSE-LOG bleibt Conditional und wird nicht mit BOOT-LOG gleichgesetzt.
- [ ] ParameterPopup-ViewKind als echte kompakte ATS-Popup-/Sidebar-Darstellung portieren; die bestehenden Mini_OS-Aktionsseiten sind derzeit noch Vollbilddialoge.
- [ ] ProgramScreen-Ansichten und restliche ATS-Spezialansichten abgleichen.
- [ ] Fehlende ATS-Handler und UI-Parität anhand verifizierter Referenzimplementierungen ergänzen.
- [ ] Nutzerseitigen Compile- und Hardwaretest abwarten.

Wichtig: Die Runtime-Hierarchie ist jetzt für Hauptmenü, PROGRAMME, DECODER, RF-MONITOR, UI-LAYOUTS und EINSTELLUNGEN verdrahtet. Das ist noch keine vollständige 1:1-Parität: Insbesondere Parameter-Popups/Sidebars, Spezialansichten und einzelne ATS-Funktionen sind offen. Keine geschützten Decoder-/Audio-/DSP-/Boot-/Partitionspfade verändert.


## 2026-12-21 – Runtime-Pilot 3: ATS-Listenlayout und Slider-Popups

- [x] ATS-FullScreenList für Hauptmenü, PROGRAMME, DECODER, RF-MONITOR, EINSTELLUNGEN, Settings-Kategorien und UI-Layoutlisten umgesetzt.
- [x] Drei sichtbare Zeilen, fortlaufende Nummern, markierter Auswahlrahmen und rechter Scroll-Indikator wie in der ATS-Referenz.
- [x] Untermenü-Pfeile an den entsprechenden Haupt-/Kategorieeinträgen ergänzt.
- [x] Lautstärke- und Helligkeits-Slider bei aktiver Einstellung als ATS-artige Parameter-Popups umgesetzt.
- [ ] RadioMenuPopup für Band, Modulation, Step, Bandbreite, AGC, AVC, Soft-Mute, BFO und Squelch portieren.
- [ ] Kompakte Radio-Sidebar während des normalen Radioempfangs portieren.
- [ ] SettingsPopup für Themen, WLAN, DSP-Patches, CPU-Profil und weitere Parameter vollständig an ATS angleichen.
- [ ] ProgramScreen-/SpecialFlow-Ansichten vollständig angleichen.

**Verifizierte ATS-Referenz:** ats-mini/Menu_german.cpp.src SHA 50dc19b3721e84314e3ecf88daaccc9bf1c1d1cb. Die zuvor als nicht gefunden notierten Funktionen sind jetzt in der Referenzdatei lokalisiert: doSideBar (ab Zeile 1216), clickHandler (ab 1263), drawFullScreenMenu (ab 2075), drawVolumePopup (ab 2164), drawBrightnessPopup (ab 2192), drawSettingsPopup (ab 2270), drawSideBar (ab 2346) und drawRadioMenuPopup (ab 2624). Menu.h SHA 2f96e589f4d90e98795c3f3f4bd938650ef6e00b.

Die ATS-Referenz bleibt read-only. Der Runtime-Pilot bildet die FullScreenList-Seiten jetzt deutlich näher nach; RadioSidebar, RadioMenuPopup und SettingsPopup sind ausdrücklich noch offen.


## 2026-12-21 – Runtime-Pilot 4: RadioMenuPopup / SettingsPopup

- [x] Für Band, Bandbreite, Steps, AGC/Soft-Mute/AVC, BFO, Modulation und Receiver-Optionen eine eigene ATS-artige Parameter-Popup-Darstellung ergänzt.
- [x] Für WLAN-Modi, Themes, CPU-Profil und DSP-Patches eine SettingsPopup-Darstellung ergänzt.
- [x] Band-Popup zeigt zusätzlich Bandgrenzen und aktuelle Frequenz.
- [x] WLAN-/Theme-Popup markiert die aktive Auswahl.
- [x] Lautstärke und Helligkeit behalten eigene Slider-Popups.
- [ ] Popup-Werte und Interaktionen vollständig gegen die ATS-Livewerte abgleichen; aktuelle Adapter zeigen je nach Seite vor allem die ausgewählte Option.
- [ ] ATS-Parameter-Sidebars (`drawSideBar`) für einzelne Radio-/Settings-Commands portieren und mit dem Command-State verknüpfen. Diese sind von Quick Menu (Long-Press-Overlay) getrennt.
- [ ] ProgramScreen/SpecialFlow für Dual RX, Scanner, Decoder, Wetter und Mondkalender weiter angleichen.

Die ATS-Referenzfunktionen drawRadioMenuPopup und drawSettingsPopup wurden gefunden und ausgewertet; Mini_OS besitzt jetzt erste passende Popup-Adapter. Die kompakte drawSideBar-Ansicht und die dazugehörige ATS-Kommando-/Encoder-Zustandsmaschine bleiben offen.


## 2026-12-21 – ATS Quick Menu (Long-Press Overlay)

- [x] ATS reference verified: long-press on the normal radio screen opens a separate Quick Menu overlay; encoder rotation changes its selection and a short press dispatches the selected action.
- [x] Mini_OS opens the Quick Menu on long press when no full-screen menu, BFO adjustment or frequency-cursor interaction owns the encoder.
- [x] The active radio layout remains visible behind the centered overlay.
- [x] Six supported entries are wired to existing Mini_OS routes: Decoder (page 47, first action), Volume (page 1 slider), Band (page 8), Modulation (page 16), Keypad (page 19), Settings (page 49).
- [x] Encoder rotation, short-press selection and long-press dismissal are handled before normal tuning/menu input.
- [x] Queued frequency steps are committed before the overlay opens.
- [x] WEFAX is intentionally omitted because a Mini_OS WEFAX runtime is not yet ported.
- [x] Overlay rendering occurs after the normal radio layout draw; decoder, audio, DSP, PSRAM, RF-waterfall and timing-sensitive signal paths were not changed.
- [ ] Hardware validation: open/rotate/select/close on ATS Mini; verify all six entries and normal receive/layout redraw.

- [x] Added an explicit **Exit** item as the seventh Quick Menu entry. Selecting it closes only the overlay and leaves the current radio screen unchanged.
- [x] Seven-row overlay spacing adjusted to keep the Exit row clear of the footer on the 320×170 display.
