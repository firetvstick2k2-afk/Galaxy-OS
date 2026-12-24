# Menu Model Specification – ATS Mini Dev → Mini_OS

**Status:** Architekturvorschlag auf Basis der statischen Quellinventur; noch keine Firmwareimplementierung.  
**Stand:** 2026-12-21  
**Zielbranch:** `dev/first-build-preparation`  
**Referenz:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development` (read-only)

## 1. Verbindliche Ziele

- Die Menüstruktur, Reihenfolge, Beschriftungen und Navigation folgen ATS Mini Dev exakt.
- Die ATS-Darstellungsarten bleiben unterscheidbar: Vollbildlisten, kompakte Sidebar, Parameter-Popup und eigenständige Programmoberflächen.
- Mini_OS-eigene, bereits vorhandene Funktionen bleiben erhalten und werden an passenden ATS-Menüstellen einsortiert.
- Nicht vorhandene ATS-Funktionen werden als offene Portierungsaufgaben dokumentiert, nicht als funktionsfähige Einträge vorgetäuscht.
- Bestehende Services und Renderer werden nach Möglichkeit über Adapter weiterverwendet.
- Keine Änderung an geschützten Radio-/DSP-/Waterfall-/Boot-/Lizenz-/Hardwarebereichen im Rahmen des Menüumbaus.

## 2. Trennung der vier Ebenen

### 2.1 Menüdefinition
Beschreibt nur die sichtbare Struktur:
- stabile symbolische Menü-ID,
- stabile symbolische Eintrags-ID,
- Label/Übersetzungsschlüssel,
- Elternmenü und Reihenfolge,
- Eintragstyp (Untermenü, Aktion, Wert, Toggle, Zurück),
- Sichtbarkeits-/Verfügbarkeitsbedingung.

Ein Listenindex ist niemals eine dauerhafte Identität.

### 2.2 Command / Aktion
Ein Command beschreibt, was beim Bestätigen geschieht, z. B. Lautstärke-Popup öffnen, Band wechseln, Scanner starten, Weather-Service öffnen oder eine Einstellung speichern. Commands werden unabhängig von Menüpositionen definiert. ATS-`CMD_*`-Werte werden nicht als Mini_OS-Seiten-IDs übernommen.

### 2.3 Ansichtstyp / Renderer
Mindestens folgende Typen:
1. `FullScreenList` – ATS-Vollbildlisten für Hauptmenü, Programme, Decoder, RF-Monitor, Spektrum und Einstellungen.
2. `RadioSidebar` – kompakte Radio-/Settings-Sidebar mit ATS-Auswahl-/Zoom-Verhalten.
3. `ParameterPopup` – gezielte Parameterkarte mit Wert/Bar/Bedienhinweis.
4. `ProgramScreen` – eigenständige Programmoberfläche, z. B. Decoder, Weather, Moon oder RF-Visualisierung.
5. `SpecialFlow` – mehrstufige Eingabe-/Sessionansicht, wenn eine Funktion eigene Zwischenzustände und Rollback benötigt (z. B. FT8-Preset-Preview).

Nicht jedes Menü wird zum Vollbildmenü umgebaut. Bestehende Spezialrenderer für Weather, Moon, FT8, CW, Dateimanager und SSB/BFO bleiben erhalten, bis eine getrennte Funktionsprüfung etwas anderes belegt.

### 2.4 Navigation / Exit
Jeder Übergang kennt:
- Zielmenü oder Zielansicht,
- Eltern-/Zurückziel,
- zu erhaltende Auswahlposition,
- Eintrittsaktion,
- Short-Press-Aktion,
- Long-Press-/Abbruchaktion,
- erforderliche Session-Aufräumaktion (z. B. Scanner stoppen, Decoder beenden, WLAN wiederherstellen, Preview zurückrollen).

Ein pauschales „Menü schließen“ darf keine Session-Aufräumarbeiten ersetzen.

## 3. Vorgeschlagenes Datenmodell (konzeptionell)

```cpp
enum class MenuId : uint16_t { Main, Programmes, Decoder, RfMonitor, Spectrum, Settings, /* ... */ };
enum class MenuEntryKind : uint8_t { Submenu, Command, Value, Toggle, Back };
enum class ViewKind : uint8_t { FullScreenList, RadioSidebar, ParameterPopup, ProgramScreen, SpecialFlow };
enum class InputAction : uint8_t { Rotate, ShortPress, LongPress, Cancel };

struct MenuEntry {
  MenuEntryId id;             // stabile symbolische Identität
  const char* labelKey;       // Anzeige/Übersetzung
  MenuEntryKind kind;
  MenuId targetMenu;          // nur für Submenu
  CommandId command;          // nur für Aktion/Wert/Toggle
  AvailabilityId availability;
};

struct MenuDefinition {
  MenuId id;
  const char* titleKey;
  ViewKind view;
  const MenuEntry* entries;
  uint8_t entryCount;
  MenuId parent;
};

struct NavigationTransition {
  MenuId targetMenu;
  ViewKind targetView;
  EntryAction onEnter;
  EntryAction onShortPress;
  EntryAction onLongPress;
  ExitAction onExit;
};
```

Dies ist eine Spezifikation, kein bereits angelegter C++-Code. Die finalen Typen und Speicheranforderungen werden vor Implementierung gegen die ESP32-Speicher-/Flash-Budgets geprüft. Keine dynamische Heap-Abhängigkeit ohne begründete Notwendigkeit.

## 4. Zuständigkeiten

| Baustein | Verantwortung | Darf nicht |
|---|---|---|
| MenuDefinitions | ATS-konforme Einträge, Labels, Reihenfolge, Eltern | Hardware/Radio direkt steuern |
| MenuController | Auswahl, Rotation, Bestätigung, Navigation | Renderdetails oder Radio-Register enthalten |
| CommandDispatcher | Command an passenden Adapter/Service geben | Menüindex als Command interpretieren |
| ViewRouter | Renderer/ViewKind auswählen | Programmfunktionen duplizieren |
| InputAdapter | Encoder-Ereignisse und Long-/Short-Press übersetzen | eigene Menülisten pflegen |
| ServiceAdapter | vorhandene Mini_OS-Services auf Commands abbilden | geschützte Kernmodule verändern |
| RenderAdapter | ATS-Optik und vorhandene Spezialrenderer nutzen | Commands/Radiozustände verändern |

## 5. Mini_OS-Seiteninventar und Integrationshinweise

Die bisherige Implementierung verwendet `menuPage` als numerischen Sammelzustand. Die folgenden IDs sind Bestandswerte, keine Ziel-IDs des neuen Modells.

| Bestandsseite | Aktuelle Funktion | Zielkategorie / Behandlung |
|---:|---|---|
| 0 | Hauptmenü | Durch ATS-Hauptmenü ersetzen |
| 1 | Lautstärke | ATS Hauptmenü → LAUTSTÄRKE; Sidebar/Popup gemäß ATS prüfen |
| 2 | Anzeige/Helligkeit/Layout/Theme | ATS EINSTELLUNGEN bzw. UI LAYOUTS; vorhandene Spezialpfade erhalten |
| 3 | Radio-Untermenü | ATS-Radio-Commands; nicht als zusätzliches ATS-Untermenü ausgeben, wenn ATS Sidebar genügt |
| 4 | WLAN-Modus | EINSTELLUNGEN → WLAN/Verbindung |
| 5 | Systemeinstellungen | EINSTELLUNGEN; Mini_OS-Zusatzfunktionen darin einsortieren |
| 6 | Dateimanager | EINSTELLUNGEN → Speicher/Dateimanager (Mini_OS-Erweiterung) |
| 7 | Bandbreite | ATS Hauptmenü → BANDBREITE |
| 8 | Bandwahl | ATS Hauptmenü → BAND |
| 9 | Schrittweite | ATS Hauptmenü → STEPS |
| 10 | Theme-Auswahl | EINSTELLUNGEN → THEMEN |
| 11 | Empfang (AGC/Soft-Mute/AVC) | ATS Hauptmenü → AGC/DÄMPFUNG, AUTO-LAUTSTÄRKE, SOFT-MUTE; passende ATS-Sidebar/Popup-Commands |
| 12 | BFO / separates MenuSSB | ATS Hauptmenü → BFO; vorhandene SSB-Feinabstimmung erhalten |
| 13 | Layout-Gruppe | ATS Hauptmenü → UI LAYOUTS |
| 14 | FM-Layouts | UI LAYOUTS → UKW/FM |
| 15 | AM/KW/MW/LW-Layouts | UI LAYOUTS → LW/MW/KW |
| 16 | Modulation | ATS Hauptmenü → MODULATION |
| 17 | CPU-Profil | EINSTELLUNGEN → System/Leistung (Mini_OS-Erweiterung) |
| 18 | Weather-Spezialansicht | PROGRAMME → WETTERBERICHT |
| 19 | Frequenz-Keypad | ATS Hauptmenü → KEYPAD |
| 20 | Moon-Spezialansicht | PROGRAMME → MONDKALENDER |
| 21 | CW-Decoder | PROGRAMME → DECODER → CW-DECODER |
| 22 | Speicherverwaltung | ATS Hauptmenü → SPEICHER |
| 23 | Scanner/Spectrum-Peaks | ATS Hauptmenü → SCANNEN; nicht mit ATS RF-WATERFALL gleichsetzen |
| 24 | Seek/Seeker | ATS Hauptmenü → SUCHE |
| 25 | RX/FM-Optionen | EINSTELLUNGEN/Radioempfang; Einzeloptionen auf ATS-Sidebar-/Settings-Commands abbilden |
| 26 | Decoder-Kategorien | PROGRAMME → DECODER → DECODER-FREQUENZEN |
| 27 | DSP-Patch-Profil | EINSTELLUNGEN → DSP PATCHES |
| 28 | FT8/FT4-Auswahl/Session-Einstieg | PROGRAMME → DECODER; vorhandenen FT8/FT4-Decoder erhalten, nicht erneut portieren |
| 29 | Legacy-FM-Panorama-Spezialrenderer vorhanden (`drawRadioUtilityPage`), aber im geprüften Hauptsketch kein aktiver Menüeinstieg/Handler und kein aktuelles Main-Menü-Ziel | Altpfad/Funktion dokumentiert erhalten; vor späterer Bereinigung alle Referenzen prüfen, nicht neu belegen |
| 30–40 | Decoder-Preset-Kategorien (dynamisch aus Kategorieindex) | Unter DECODER-FREQUENZEN; keine separaten Top-Level-Menüs |
| 41 | FT8-Decoder-Hauptansicht | PROGRAMME → DECODER → FT8; bestehende Ansicht erhalten |
| 42 | FT8-Aktions-/Ansichtsauswahl | FT8-SpecialFlow |
| 43 | FT8-Preset-Preview inkl. Rollback | FT8-SpecialFlow; Rollback zwingend erhalten |
| 44 | FT8-Unteransicht | FT8-SpecialFlow |
| 45 | FT8-QTH-/Locator-Eingabe | FT8-SpecialFlow; Locator-Speicherung erhalten |
| `MenuSSB::kPage` (= 12) | SSB/BFO-Feinabstimmung | Bestehendes BFO-Untermenü im Radio-Kontext erhalten |

**Wichtig:** Seite 12 wird sowohl als BFO-Seite als auch als symbolische `MenuSSB::kPage` verwendet. Diese Überlagerung ist ein weiteres Argument, Bestandsseiten nicht als neue stabile Menü-IDs zu verwenden.

## 6. Mini_OS-Funktionen, die erhalten und einsortiert werden müssen

| Funktion | Zielposition | Status / Entscheidung |
|---|---|---|
| Decoder-Frequenzlisten inkl. Live-Preview und Radio-Rollback | PROGRAMME → DECODER → DECODER-FREQUENZEN | Vorhanden; Audio-/VFO-/BFO-Rollback zwingend erhalten |
| FT8/FT4-Decoder und Unteransichten | PROGRAMME → DECODER | Vorhanden; keine erneute Portierung |
| CW-Decoder | PROGRAMME → DECODER → CW-DECODER | Vorhanden; WLAN-/Audio-Aufräumlogik erhalten |
| Speicherplätze/Umbenennen | Hauptmenü → SPEICHER | Vorhanden |
| Scanner | Hauptmenü → SCANNEN | Vorhanden; Stop/Exit-Verhalten erhalten |
| Seek | Hauptmenü → SUCHE | Vorhanden; Stop/Exit-Verhalten erhalten |
| Dateimanager | EINSTELLUNGEN → Speicher/Dateimanager | Vorhanden; Kopieren/Verschieben/Löschen/Ordner/Umbenennen erhalten |
| CPU-Profile | EINSTELLUNGEN → System/Leistung | Vorhanden; Mini_OS-Erweiterung |
| FM- und AM-Layoutgruppen | UI LAYOUTS | Vorhanden; Layout-IDs und gespeicherte Einstellungen erhalten |
| WLAN-Modi und NTP-Synchronisation | EINSTELLUNGEN → Verbindung | Vorhanden; WLAN-/Decoder-Abhängigkeiten beachten |
| Boot-Log-Schalter | EINSTELLUNGEN → Diagnose | Vorhanden; direkter Toggle statt normaler Popup-Seite |
| RX-/FM-Optionen (RSSI/SNR/Squelch/ATT/Region/Stereo) | EINSTELLUNGEN/Radioempfang | Vorhanden; einzeln auf ATS-Settings/Sidebar abbilden |
| Wetterbericht | PROGRAMME → WETTERBERICHT | Vorhandene Spezialansicht erhalten |
| Mondkalender | PROGRAMME → MONDKALENDER | Vorhandene Spezialansicht erhalten |
| SSB-BFO-Feinabstimmung | Hauptmenü → BFO | Vorhandenes MenuSSB erhalten |

## 7. ATS-Funktionen, die nicht als Mini_OS-fertig gelten dürfen

- RF-MONITOR-Untermenü mit RF-WATERFALL, SIGNALHISTORIE und BANDMONITOR: Mini_OS-FM-FFT/Panorama ist nicht ohne Funktionsvergleich gleichwertig.
- CW TRAINER, HF BANDMONITOR und FM-DX: als eigenständige zukünftige Programmports führen.
- EiBi ON AIR: vom vorhandenen EiBi-Fahrplanladen unterscheiden; Laden allein ist kein On-Air-Browser.
- RTTY und NAVTEX: nicht vorhanden bzw. nicht als vollständiger Decoder bestätigt; nach Menüfundament portieren.
- FT8 WATERFALL (Amberwave): ATS-Ansicht nicht mit vorhandenen Mini_OS-Waterfall-Layouts gleichsetzen; nur nach Vergleich/gezielter Portierung.
- VHF SPEKTRUM und ALL BAND SPEKTRUM: Scanner/Seek/Panorama nicht automatisch als gleichwertig markieren.
- DUAL RX und VFO A/B: ATS-Funktionalität gezielt vergleichen; vorhandene Mini_OS-Platzhalter mit Stern sind kein Nachweis.
- Gesamtes Bandspektrum: ATS-Handler markiert den zweiten Spektrumseintrag im geprüften Stand ausdrücklich als späteren Ausbau.

## 8. Input- und Navigationsregeln

- Rotation: nur die aktive Menüdefinition/Ansicht bewegt ihre Auswahl; Werte-Popups dürfen Rotation an den Parameteradapter geben.
- ShortPress: aktiviert den selektierten Eintrag gemäß EntryKind/Command.
- LongPress: kontextabhängige ExitAction; Session-Cleanup vor dem Navigationswechsel.
- Back: navigiert zum expliziten Elternmenü und stellt die dortige Auswahlposition wieder her.
- Encoder-Events bleiben aus `EncoderInput`; die bestehende Interrupt-/Debounce-/Beschleunigungslogik wird im Menüumbau nicht verändert.
- Auswahlzustände je Menü/Session getrennt speichern, nicht in einem globalen Index zusammenfassen.

## 9. Implementierungsreihenfolge

1. [x] Statische ATS-Menüstruktur und wesentliche Dispatchpfade inventarisiert.
2. [x] Mini_OS-Bestandsseiten und wesentliche Spezial-Exitpfade inventarisiert.
3. [x] Erhaltungs-/Integrationskategorien und offene ATS-Portierungen festgehalten.
4. [x] Vier-Ebenen-Menümodell (Definition, Command, ViewKind, Navigation/Exit) spezifiziert.
5. [ ] Review der Spezifikation und vollständiger Abgleich verbleibender Renderer-/Settings-Details.
6. [ ] Symbolische Menü-/Command-Definitionen als reine Struktur einführen, ohne Verhalten zu ändern.
7. [ ] MenuController und ViewRouter schrittweise einführen.
8. [ ] ATS-Menübaum und Reihenfolge auf neue Struktur umstellen.
9. [ ] Mini_OS-Serviceadapter verbinden und alle vorhandenen Funktionen erhalten.
10. [ ] Statische Quellprüfung, Diff-Review und Dokumentation; Builds/Actions/Hardwaretests führt ausschließlich der Nutzer aus.

## 10. Schutz- und Qualitätscheckliste

- [ ] Branch ausschließlich `dev/first-build-preparation`.
- [ ] Keine Änderungen an `main`.
- [ ] Vor jeder Codeänderung vollständige Datei und aktueller Blob-SHA abrufen.
- [ ] Keine Package-/Application-ID-Änderung.
- [ ] Keine Lizenz-/TSL1-/Licence-Studio-/Product-Claim-/Admin-Aktivierungsänderung.
- [ ] Keine Änderungen an Bootloader, Recovery, Partitionen, Slots, Offsets oder `FlashSize=8M`.
- [ ] Keine Änderungen an RadioCore, DSP-/Decoder-Kern, Hardwarepins oder Waterfall-Performancepfad.
- [ ] Keine bestehenden Mini_OS-Funktionen still entfernen.
- [ ] Keine GitHub Actions, Builds, Flash- oder Hardwaretests starten.
- [ ] Jeden Schritt, jede neue Idee, erledigte und offene Aufgabe in Markdown dokumentieren.


## 11. ATS-Renderer- und Settings-Details (Quellabgleich 2026-12-21)

### 11.1 ATS Settings – exakte sichtbare Reihenfolge

| Index | ATS-Eintrag | Auswahlaktion / Command |
|---:|---|---|
| 0 | HELLIGKEIT | `CMD_BRT` |
| 1 | DATUM-ZEIT | `dateTimeInit()`, `CMD_DATETIME` |
| 2 | UTC OFFSET | `CMD_UTCOFFSET` |
| 3 | SCHLAF | `CMD_SLEEP` |
| 4 | SCHLAFMODUS | `CMD_SLEEPMODE` |
| 5 | THEMEN | `CMD_THEME` |
| 6 | UI DESIGNS | `CMD_UI` |
| 7 | ZOOM-MENUE | `CMD_ZOOM` |
| 8 | SCROLLRICHTUNG | `CMD_SCROLL` |
| 9 | RDS-RADIO TEXT | `CMD_RDS` |
| 10 | UKW STEREO | `CMD_FM_STEREO` |
| 11 | UKW REGION | `CMD_FM_REGION` |
| 12 | KALIBRIEREN | `CMD_CAL` (nur bei SSB) |
| 13 | DSP Patches | `CMD_DSP_PATCHES` |
| 14 | LADE EiBi | direkte Aktion `eibiLoadSchedule()` |
| 15 | Update Firmware | `CMD_UPDATEFW` |
| 16 | USB PORT | `CMD_USBMODE` |
| 17 | TCP PORT | `CMD_TCPMODE` |
| 18 | BLUETOOTH | `CMD_BLEMODE` |
| 19 | WLAN-VERBINDUNG | `CMD_WIFIMODE` |
| 20 | ÜBER | `CMD_ABOUT` |
| 21 | DIAGNOSE-LOG | direkter Toggle mit Speicherung |

Der sichtbare Settings-Index ist nicht identisch mit dem internen Settings-Command-Index: Index 0 ist Zurück; für Einträge bis einschließlich ZOOM wird der sichtbare Index um 1 verschoben. Diese historische Indexabbildung darf nicht ins neue Modell übernommen werden. Das neue Modell speichert jeden Eintrag direkt über seine stabile ID und Aktion.

### 11.2 ATS-Darstellungsgeometrie und Stil

**Vollbildlisten** (`drawFullScreenMenu`):
- Zieloberfläche im Quellstand: 320 × 170.
- Schwarzer Hintergrund, cyanfarbener Außenrahmen und blauer Innenrahmen.
- Rahmenposition etwa x=8, y=6, Breite 304, Höhe 143.
- Drei sichtbare Listenzeilen, je 36 px vertikaler Abstand; scrollendes Fenster um die Auswahl.
- Titel links oben, Produktbezeichnung rechts davon, Positionszähler rechts oben.
- Aktive Zeile erhält einen cyan/blauen Outline-Rahmen und seitliche Markierungsbalken; die Zeile bleibt ansonsten transparent.
- Zeilennummern, Label und Trennlinien; rechts ein Scrollindikator.
- Bedienhinweise unten: Drehen = wählen, Klick = OK.
- Der Fullscreen-Renderer zeigt die Einträge von Main, Programme, Decoder, RF-Monitor, Spektrum und Settings. Im geprüften Code zeichnet er keine Menü-Icons.

**Radio-/Settings-Sidebar** (`drawSideBar`):
- Separater kompakter Renderer mit spezialisierten Draw-Funktionen je Command.
- Auswahl-/Wertdarstellung ist nicht dieselbe Ansicht wie die Vollbildlisten.
- Commands wie SEEK können aktiv bleiben, ohne eine Sidebar zu zeichnen; der ATS-Quelltext kommentiert ausdrücklich, dass das SEEK-Panel das Radio-Layout verdecken würde.

**Parameter-Popups**:
- `drawRadioMenuPopup`, `drawVolumePopup`, `drawBrightnessPopup` und `drawSettingsPopup` sind eigenständige Darstellungen.
- Beispiel Lautstärke/Helligkeit: dunkle Fläche, cyanfarbener Rahmen, große Wertanzeige und Balken, eigene Bedienhinweise.
- Nicht jeden Parameter automatisch in eine Sidebar oder Vollbildliste zwingen.

**Programmoberflächen**:
- Decoder, Weather, Moon, RF-Monitor, Spectrum und andere Programme besitzen eigene Ansichten/Renderer und sind keine Untervarianten der normalen Menülisten.

### 11.3 ATS-Iconinventar – nicht ungeprüft übernehmen

`XXLMenuIcons.h` enthält 17 Bitmap-Slots sowie Mapping-Arrays mit 18 Main-Menü- und 22 Settings-Einträgen. Die geprüfte `drawFullScreenMenu()`-Funktion zeichnet jedoch nur Nummern, Text und Auswahlrahmen. In `Menu_german.cpp.src` wurde keine Verwendung von `XXL_ICON_MENU_MAP` oder `XXL_ICON_SETTINGS_MAP` gefunden. Die Mapping-Arrays und ihre tatsächliche Laufzeitverwendung sind daher als ungeklärter/ggf. veralteter Bestand zu behandeln. Vor einer Übernahme muss die Einbindung in weitere ATS-Dateien geprüft werden; die Icon-Anzahl darf nicht blind auf die 23 Main-Menüeinträge übertragen werden.

### 11.4 Mini_OS-Renderer – aktueller Unterschied

- `DisplayDriver::drawMenu()` rendert aktuell überwiegend eine einzelne groß dargestellte Auswahl auf Vollbild, nicht die ATS-Dreizeilenliste.
- Weather (Bestandsseite 18) und Moon (20) werden vor der normalen Liste an eigene Spezialrenderer delegiert.
- Decoder-Kategorien, Speicher/Scanner/Seek, Decoder-Frequenz-Presets und FT8 besitzen eigene Rendererpfade.
- Die ATS-ähnliche Grundfarbwelt ist teilweise vorhanden; das belegt noch keine Rendererparität. Die Migration muss die jeweiligen ViewKinds getrennt herstellen und Spezialrenderer erhalten.

### 11.5 Fortschritt des Renderer-/Settings-Reviews

- [x] ATS-Settings-Reihenfolge 0–21 mit Dispatch-/Sonderaktionen abgeglichen.
- [x] Settings-Indexversatz und direkte Aktionen für EiBi-Laden/Diagnose-Log dokumentiert.
- [x] ATS-Vollbildlisten-Geometrie, drei sichtbare Zeilen, Auswahlrahmen und Scrollindikator festgehalten.
- [x] Sidebar, Parameter-Popup und Programmoberflächen als getrennte Renderertypen abgegrenzt.
- [x] ATS-Iconheader und fehlende Verwendung im geprüften Fullscreen-/Menu-Quelltext als Prüfpunkt dokumentiert.
- [x] Unterschiede zum aktuellen Mini_OS-Renderer festgehalten.
- [ ] Iconheader-Verwendung in sämtlichen übrigen ATS-Quelldateien abschließend prüfen.
- [x] Mini_OS-Settings-Einträge vollständig einzeln auf ATS-Settings-Commands abbilden.


## 12. Mini_OS-Settings-zu-ATS-Settings – Einzelzuordnung

| ATS-Einstellung | Mini_OS-Bestand / Quellpfad | Bewertung |
|---|---|---|
| HELLIGKEIT | Anzeige-Seite 2, Auswahl 1; Helligkeits-Slider | Vorhanden; als Parameter-Popup/Sidebar-Verhalten abbilden |
| DATUM-ZEIT | Kein manueller Datum-/Zeit-Editor in den geprüften Menüpfaden gefunden; NTP-Synchronisation existiert | Teilweise Infrastruktur, kein nachgewiesenes UI-Äquivalent |
| UTC OFFSET | Systemseite 5 zeigt festen Text „UTC+01:00 …“; kein verifizierter Einstellungs-Handler | Anzeige/Platzhalter, keine vollständige ATS-Parität |
| SCHLAF | Kein entsprechender Menüeintrag/Handler gefunden | Offen |
| SCHLAFMODUS | Kein entsprechender Menüeintrag/Handler gefunden | Offen |
| THEMEN | Anzeige-Seite 2, Auswahl 3 → Theme-Seite 10 | Vorhanden |
| UI DESIGNS | Layoutgruppe 13 → FM 14 / AM-KW-MW-LW 15 | Vorhanden, Struktur Mini_OS-spezifisch; ATS UI-Layouts-Command muss semantisch abgeglichen werden |
| ZOOM-MENUE | Kein entsprechender Menüeintrag/Handler gefunden | Offen |
| SCROLLRICHTUNG | Kein entsprechender Menüeintrag/Handler gefunden | Offen |
| RDS-RADIO TEXT | Kein entsprechender Menüeintrag/Handler gefunden | Offen |
| UKW STEREO | RX/FM-Optionen Seite 25, Auswahl 16–18 | Vorhanden |
| UKW REGION | RX/FM-Optionen Seite 25, Auswahl 13–15 | Vorhanden |
| KALIBRIEREN | Kein entsprechender Menüeintrag/Handler in der geprüften Mini_OS-Menülogik gefunden | Offen |
| DSP Patches | Radio-Seite 3, Auswahl 7 → DSP-Seite 27 | Vorhanden |
| LADE EiBi | Systemseite 5, Auswahl 8; direkte Fahrplan-Ladeaktion | Vorhanden; nicht mit EiBi ON AIR gleichsetzen |
| Update Firmware | Kein passender ATS-artiger Update-Unterpunkt im geprüften Mini_OS-Menüpfad gefunden | Offen |
| USB PORT | Kein entsprechender Menüeintrag/Handler gefunden | Offen |
| TCP PORT | Kein entsprechender Menüeintrag/Handler gefunden | Offen |
| BLUETOOTH | Kein entsprechender Menüeintrag/Handler gefunden | Offen |
| WLAN-VERBINDUNG | Systemseite 5, Auswahl 9 → WLAN-Seite 4; enthält WLAN-Modi und NTP-Synchronisation | Vorhanden, mit Mini_OS-Erweiterungen |
| ÜBER | Kein entsprechender About-Eintrag im geprüften Mini_OS-Menüpfad gefunden | Offen |
| DIAGNOSE-LOG | Systemseite 5, Auswahl 10 schaltet Boot-Log um | Teilweise vorhanden; Boot-Log-Toggle ist nicht automatisch ATS-Diagnose-Log-Parität |

### 12.1 Mini_OS-Erweiterungen ohne direkten ATS-Settings-Gegenpart

- CPU-Profil: Systemseite 5 → CPU-Seite 17.
- Dateimanager: Systemseite 5 → Seite 6.
- Systeminfo: derzeit als „später“ beschrifteter Eintrag, keine fertige Funktion behaupten.
- FM- und AM/KW/MW/LW-Layoutgruppen: eigene Unterseiten 13–15.
- WLAN-Modi und NTP-Synchronisation: WLAN-Seite 4.
- Boot-Log: Systemseite 5, Auswahl 10.
- RX-/FM-Zusatzoptionen (RSSI/SNR, ATT, Squelch, Region, Stereo): Seite 25.

Diese Funktionen bleiben erhalten. Sie werden als Mini_OS-Erweiterungen in passende Kategorien integriert; sie werden nicht still entfernt und nicht als ATS-Originalfunktionen ausgegeben.

### 12.2 Review-Ergebnis

- [x] Alle 22 ATS-Settings einzeln gegen die geprüften Mini_OS-Menüpfade abgeglichen.
- [x] Vorhandene, teilweise vorhandene und fehlende Äquivalente unterschieden.
- [x] Mini_OS-Erweiterungen separat aufgelistet.
- [x] EiBi-Fahrplanladen von EiBi ON AIR abgegrenzt.
- [x] Boot-Log-Toggle von ATS-Diagnose-Log abgegrenzt.
- [ ] Fehlende Settings erst nach Funktions-/Hardwareprüfung implementieren; bis dahin als Portierungsaufgabe kennzeichnen.

## 13. Symbolische IDs und erster deklarativer Implementierungsschritt (2026-12-21)

### 13.1 Verbindliche ID-Regeln

- Menü-IDs, Eintrags-IDs und Command-IDs sind getrennte, typisierte Identitäten.
- Keine ID wird aus einem sichtbaren Listenindex abgeleitet.
- ATS-CMD-Werte werden nicht als Mini_OS-IDs übernommen.
- Die bisherigen numerischen Mini_OS-menuPage-Werte 0–45 bleiben ausschließlich Legacy-Bestandswerte, bis jeder Handler kontrolliert migriert wurde.
- IDs erhalten feste numerische Werte und feste Integerbreiten; keine dynamischen Strings oder Heap-Objekte für die Identität.
- Neue oder noch nicht portierte Funktionen dürfen eine stabile Entry-/Command-ID besitzen, erhalten aber AvailabilityId::PortPending und eine dokumentierte TODO-Portstelle. Eine ID ist kein Implementierungsnachweis.

### 13.2 Erste Header-Datei

Neue Datei: firmware/ats-mini-os/src/menus/MenuModelIds.h.

Sie definiert deklarativ:
- MenuId: Hauptmenü, Programme, Decoder, RF-Monitor, Spektrum, UI-Layouts und Settings-Kategorien.
- MenuEntryId: ATS-Haupteinträge in verbindlicher Reihenfolge, Programme-/Decoder-/RF-/Spectrum-Einträge, die 22 ATS-Settings sowie Mini_OS-Erweiterungseinträge.
- CommandId: getrennte Aktions-IDs für Radio, Programme, Settings und Mini_OS-Erweiterungen.
- MenuEntryKind, ViewKind und AvailabilityId.

Die Datei wird in diesem Schritt noch von keinem Laufzeitpfad eingebunden. Das bestehende Verhalten bleibt daher unverändert. Die Header-Datei ist eine Grundlage für die spätere Definitionstabelle und den Legacy-Adapter.

### 13.3 Quellabgleich vor der ersten Laufzeitintegration

- Mini_OS-Hauptsketch: menuPage und menuSelection sind globale numerische Zustände; Menüauswahl und Navigation liegen aktuell in verzweigten Encoder-Handlern.
- Mini_OS-Renderer: DisplayDriver.cpp::drawMenu() enthält die aktuelle Seiten-/Labelauswahl und Sonderrenderer-Delegation für Weather/Moon sowie den Legacy-FM-Panorama-Zweig.
- ATS-Referenz: Menu.h definiert CMD_* als Command-/View-Zustände; sie sind keine Menülistenindizes.
- Die neue Header-Datei führt noch keine Navigation, Serviceaufrufe oder Rendereränderungen aus.

### 13.4 Fortschritt

- [x] Vollständige aktuelle Spezifikation und die drei ergänzenden Menü-Dokumente erneut gelesen.
- [x] Mini_OS- und ATS-Repository-Trees vollständig abgerufen (beide Antworten truncated=false).
- [x] Aktuellen Mini_OS-Menü- und Rendererzustand erneut geprüft.
- [x] Stabile typisierte Menü-, Eintrags- und Command-IDs als deklarativen Header angelegt.
- [x] Fehlende ATS-Ports als IDs mit explizitem Availability-/Port-Pending-Konzept vorbereitet.
- [ ] Vollständige ATS-Iconheader-Nutzung im restlichen Quellbaum abschließend ausschließen oder nachweisen.
- [x] Definitionstabellen mit exakter ATS-Reihenfolge und Availability je Eintrag anlegen.
- [ ] Legacy-Page-zu-MenuId-/CommandId-Adapter vollständig anhand aller Eintritts- und Exitpfade spezifizieren.
- [ ] Erst danach den Header in Laufzeitcode einbinden; Renderer und Handler in getrennten Schritten migrieren.
- [ ] Statische Quellprüfung und Diff-Review nach jeder Codeintegration; Builds/Actions/Hardwaretests ausschließlich durch den Nutzer.

**Arbeitsgrenze:** Nur neue deklarative Header-Datei und Markdown-Dokumentation. Keine bestehende Firmwaredatei geändert, keine Laufzeitintegration, keine GitHub Actions, kein Build, kein Flash und keine Hardwaretests.
### 13.5 Settings-Erweiterungen als Unterkategorien

Die 22 ATS-Settings-Einträge behalten ihre exakte Reihenfolge. Mini_OS-spezifische Funktionen werden nicht zwischen diese Einträge gemischt und nicht als zusätzliche Hauptmenüeinträge dargestellt. Die neuen stabilen IDs sehen dafür eigene Settings-Unterkategorien vor:

- Speicher → Dateimanager.
- System/Leistung → CPU-Profil und Systeminfo-Platzhalter.
- Verbindung → WLAN-Modi und NTP-Synchronisation.
- Radioempfang → RSSI/SNR, Squelch-Erweiterungen und Dämpfung.
- Diagnose → Boot-Log.

Die Kategorien sind als Eintrags-IDs und Commands vorbereitet. Ihre konkreten Positionen in der Settings-Liste werden erst in der Definitionstabelle festgelegt; die 22 ATS-Einträge bleiben davor unverändert.


## 14. Deklarative Menüdefinitionstabellen (2026-12-21)

Neue Datei: `firmware/ats-mini-os/src/menus/MenuModelDefinitions.h`.

### 14.1 Datensatz und Regeln

Jeder Eintrag enthält:
- Elternmenü (`MenuId`),
- stabile Eintrags-ID (`MenuEntryId`),
- Aktion (`CommandId`),
- Eintragsart (`MenuEntryKind`),
- Verfügbarkeit (`AvailabilityId`),
- Ziel-Untermenü (`MenuId`, sofern vorhanden),
- Renderer-/Ansichtstyp (`ViewKind`),
- sichtbare Beschriftung.

Die sichtbare Reihenfolge ist ausschließlich die Reihenfolge im jeweiligen Array. IDs werden nicht als Sortierschlüssel oder sichtbare Indizes verwendet. Der Header enthält nur statische Definitionen; keine dynamischen Allokationen, Navigation, Serviceaufrufe oder Rendereränderungen.

### 14.2 Angelegte Tabellen

| Tabelle | Einträge | Zweck |
|---|---:|---|
| `kMainMenuEntries` | 23 | Exakte ATS-Hauptmenüreihenfolge |
| `kProgrammesMenuEntries` | 9 | Programme |
| `kDecoderMenuEntries` | 7 | Decoder inklusive Back an ATS-Position 1 |
| `kRfMonitorMenuEntries` | 4 | RF-Waterfall, Signalhistorie, Bandmonitor, Zurück |
| `kSpectrumMenuEntries` | 3 | Separat erhaltene ATS-Spektrum-Referenzliste |
| `kUiLayoutsMenuEntries` | 3 | UI-Layouts mit zwei getrennten Untergruppen |
| `kUiLayoutsFmEntries` | 6 | Vorhandene UKW-/FM-Layouts und Zurück |
| `kUiLayoutsAmKwMwLwEntries` | 5 | Vorhandene LW-/MW-/KW-Layouts und Zurück |
| `kSettingsMenuEntries` | 27 | 22 ATS-Settings zuerst, danach 5 Mini_OS-Kategorien |
| Fünf Settings-Untermenüs | 14 | Speicher, System, Verbindung, Radioempfang, Diagnose; jeweils mit Rücksprung |

Insgesamt sind 14 statische Tabellen mit 101 Eintragsdefinitionen vorhanden.

### 14.3 Verfügbarkeit und Port-Hinweise

- `Implemented`: Gegenstück im geprüften Mini_OS-Bestand vorhanden.
- `Conditional`: nur teilweise oder unter Bedingungen vorhanden; z. B. Diagnose-Log.
- `PortPending`: kein bestätigtes gleichwertiges Gegenstück; keine Aktion darf allein aufgrund der vorbereiteten ID ausgelöst werden.
- `Always`: Navigations-/Zurück-Eintrag.

Noch nicht portierte Funktionen tragen zusätzlich konkrete `TODO(PORT)`-Kommentare direkt an ihrer Tabellenposition. Der spätere Dispatcher muss `PortPending` sicher abweisen oder eine eindeutige Nicht-verfügbar-Rückmeldung zeigen, statt einen leeren Handler aufzurufen.

### 14.4 UI-Layouts und Spectrum

Die bisherigen Mini_OS-Auswahlgruppen für UKW/FM sowie LW/MW/KW sind als getrennte Untermenüs modelliert. Die jeweiligen vorhandenen Layoutoptionen bleiben erhalten. Die ATS-Spectrum-Referenzliste bleibt separat dokumentiert; die ATS-Hauptmenüeinträge VHF- und All-Band-Spektrum bleiben bis zur fachlichen Portierung als `PortPending` markiert. Scanner, Seek und FM-Panorama werden nicht als gleichwertiger Ersatz deklariert.

### 14.5 Rücksprungziele

- PROGRAMME → Hauptmenü.
- DECODER → PROGRAMME.
- RF-MONITOR → PROGRAMME.
- UI-Layouts → jeweilige Layoutgruppe → UI-Layouts → Hauptmenü.
- Mini_OS-Settings-Unterkategorien → EINSTELLUNGEN.

Die Definitionen sind noch nicht in den Laufzeitcode eingebunden. Der nächste Schritt ist die vollständige Legacy-Page-/Handler-/Exit-Matrix, insbesondere Short-Press, Long-Press, Session-Restore und Sonder-Aufräumaktionen.


## 15. Legacy-Adapter-Matrix begonnen (2026-12-21)

Neue Datei: `docs/LEGACY_MENU_ADAPTER_MATRIX.md`.

- [x] Legacy-Seiten 0–45 mit bekannten Funktions-/Zielkategorien erfasst.
- [x] Altes 24-Einträge-Hauptmenü gegen ATS-23-Einträge-Hauptmenü abgeglichen.
- [x] Short-Press-/Long-Press-Sonderverhalten und wichtige Session-Grenzen dokumentiert.
- [x] Dateimanager-, Scanner-, Seek-, CW- und FT8-Sonderzustände berücksichtigt.
- [x] ATS FREQUENZ-LINE als `PortPending` markiert; das alte Keypad ist kein bestätigter Ersatz.
- [ ] Page-15-Layout-Anzahl und MenuSSB-/BFO-Page-12-Überlappung klären.
- [ ] Vollständige Radio-Command-/Popup-/Exit-Matrix abschließen.
- [ ] Legacy-Adapter erst nach vollständigem Review spezifizieren.

### 15.1 Page-15-Layout-Auswahlzähler korrigiert

Die bestehende LW/MW/KW-Layoutseite rendert fünf Positionen (Zurück plus vier Layouts) und besitzt vier Layout-IDs. Der Encoder-Rotationszähler war auf sechs Positionen gesetzt und erlaubte eine nicht gerenderte, nicht ausführbare Auswahl. Dieser Zähler wurde auf fünf korrigiert. Die vier Layoutoptionen und ihre IDs bleiben unverändert.

### 15.2 Page-12/MenuSSB-Überlappung

Die Prüfung des aktuellen Hauptsketches zeigt: `MenuSSB::kPage` hat den Wert 12 und kollidiert mit der BFO-Seite. Die BFO-Auswahlzweige für die zwei aktuell möglichen Positionen stehen vor dem späteren MenuSSB-Zweig. Der MenuSSB-Zweig ist damit im geprüften Encoderpfad nicht erreichbar. Die bestehende MenuSSB-Klasse bleibt bis zu einer separaten vollständigen Referenz-/Cleanup-Prüfung unangetastet. Für die neue Menüarchitektur ist Page 12 ausschließlich als bestehende BFO-Seite zu behandeln.


### 15.3 ATS-Command-Baseline abgeglichen

Die Legacy-Adapter-Matrix enthält nun zusätzlich den Abgleich der ATS-`CMD_*`-Commands für Radio, Settings und Programme mit konkreten Mini_OS-Bestandsseiten/Handlern. Commands bleiben getrennt von Entry-IDs und alten ATS-Werten. Nicht nachgewiesene Gleichwertigkeiten bleiben PortPending.
