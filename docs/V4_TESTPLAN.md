# Galaxy OS – Testmatrix ATS Mini V4 (25.12.2026)

## Testbasis und unveränderte Grenzen

- Vier getrennte Sprach-BINs DE/EN/IT/RU, gleiche Funktionen und gemeinsame Dev-Commitbasis; **nur** passende Sprachdatei installieren. Die freigegebene Ausgangsbasis vor neuen Decodern bleibt [#203](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-203), Tag `4677602357ad3ccf64caddbbd3dc24e764d9d1b0`; bisherige offizielle stabile Firmware separat unverändert.
- Aktuell vollständig CI-geprüft: [#225](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-225) (manuelle SSTV-Bildablage). #226 ergänzt die JS8-Frequenzsammlung und direkte Ablage im Hauptverzeichnis; erst nach grüner CI neue Testbasis.
- Prüfe SHA256SUMS.txt, richtige Sprache, ausreichend LittleFS-Platz für die jeweilige BIN-Datei und freien Zielslot. DBFM-Prüfung/Fallback verwenden; **keine Änderung an Partitionen, Flashgröße oder Hardware**. Keine automatische Installation.
- #225 Größen: DE 2685776 Byte, EN 2665888 Byte, IT 2685568 Byte, RU 2708304 Byte. Alle < 3,5 MiB (3670016 Byte), vier SHA256-Digests einschließlich Manifest an CI abgeglichen. Der Slotgrenzwert ersetzt nicht die Prüfung des tatsächlich verfügbaren Speicherplatzes beim Einspielen.
- Host-Vektoren und vier ESP32-Kompilierungen ersetzen keine realen Funkempfangs-, Audio-, Zeit-, RAM-/Watchdog- oder Flash-Tests. Diese Matrix ist eine manuelle Prüfliste; alle untenstehenden Punkte sind offen, bis ein tatsächlicher V4-Test vorliegt.

## 1. Erst Grundsystem, dann Funkdecoder

- [ ] Boot, Homescreen, Lautstärke, Helligkeit, Encoder: keine Hänger, keine unerwarteten Neustarts; bei Abweichung Bild und USB-Log sichern.
- [ ] Alle vier Sprachen: komplette Menüs/Untermenüs, Back/Exit, kyrillische Schrift, Umlaute und italienische Zeichen. Große Frequenztexte und Popups, Layoutwechsel, Robo Rocky Waterfall, kein Überlaufen/Lücken bei Text.
- [ ] WLAN-Verbindung, Browser-Oberfläche, Dateimanager, EiBi, RDS/RBDS, Wetter mit Länder-/Ortskennung (z. B. DE:48143) und Koordinaten, Zeitzone/Mondkalender, UKW-Region unabhängig von Sprache.
- [ ] Frequenzsammlung unter Programme → Decoder (nicht nur Decoder-Frequenzen); für jeden neuen Decoder sieben/mehr gemeinsame Presets prüfen, Drehung bis 2 s Hörvorschau, schnelle Auswahl, Bestätigung und Abbruch, keine Mischfrequenzen. Nach Rückkehr WLAN und Ausgangslautstärke korrekt, keine dauerhafte Lautstärkeanhebung.
- [ ] Wiederholt zwischen Decoder, Wasserfall, UKW und WLAN wechseln; mindestens 30 min im Radio/Decoder, normale Encoderbedienung. Kein Watchdog/Reset; freier PSRAM/internal heap nach jedem Exit plausibel; USB-Log ggf. sichern.

## 2. Empfangsdecoder (nur RX)

| Modus | Einstieg / praktische HF-Prüffrequenz | Was als bestanden gilt |
|---|---|---|
| FT8 Original / FFT | Bestehende eigene Presets; z. B. 14074 USB | Bereits bekannte Funktion unverändert; Online/Offline wie bisher, korrekte UTC und keine verspäteten Starts. |
| FT4, CW, RTTY, NAVTEX, WEFAX | Bestehende Presets | Realer Empfang wie bisher, keine Regression; NAVTEX 490/518 kHz ist separat zu prüfen. |
| JS8 | Actions und ab #226 eigene Kategorie in Frequenzsammlung: elf USB-Dials inkl. CB24/25, Mode AUTO/manuelle Modi | Realer Text mit korrektem CRC/Decodierung; JS8 ist noch nicht real am Gerät bestätigt. Kein TX. |
| PSK31 / 63 / 125 | USB, z. B. 14.070/14.072 MHz bzw. vorhandene modusspezifische Suchpunkte | Mode passend zum Signal, erkennbare tatsächliche Zeichen; bei fehlendem Signal keine erfundenen Nachrichten; Actions und Vorschau je Mode. |
| HF APRS 300 Bd / AX.25 | 10147,6 kHz USB mit BFO-Preset | CRC-geprüfter echter Frame/Rufzeichen und APRS-Rohtext; falsche Prüfsumme nicht als Nachricht, keine Netzweiterleitung. |
| SSTV Martin M1 | 14230 USB oder passende 80/40m LSB-Presets | VIS44, 320×256 tatsächliches Bild, 200×160 Anzeige, Fortschritt; Pause/Abbruch zeigt Teilbild, nicht als vollständig; mindestens ein ganzes Bild ohne Reset. |
| SSTV Robot36 (ab #224, nur wenn CI grün) | Sieben gemeinsame HF-SSTV-Presets, Actions → Modus ROBOT 36 | VIS8, 320×240 tatsächliches Farbbild, 200×150 Anzeige; 240 Zeilen nach ca. 36 s. Wechsel M1↔R36 während Warte-/Empfangsphase ohne Stale-Bild oder Reset, Standard bei Neustart M1. Kein VHF-ISS-Versprechen. |
| Olivia / Contestia 8/250 | USB, passende Mode-Suchpunkte, Audio 1500 Hz | Korrekte Mode-Auswahl, echte Zeichen; kein OCR/falscher Text durch Wechsel. Frequenz-/Tonabgleich; CPU-/Überlauf- und Rückkehrprüfung. |
| WSPR Typ1 | 14095,6 kHz USB (20 m) oder andere zehn Dials, nominell 1500 Hz | Genaue UTC, Start zur geraden UTC-Minute, 120 s Aufnahme, danach Analyse, ggf. Call/Locator/dBm und expliziter letzter UTC-Zeitstempel. Kein Spot-Upload. Uhrsprung/Lücke verwirft Fenster; keine alte Ausgabe nach Frequenzwechsel. Mehrsignal/Typ2/3 nicht unterstützt. |
| Feld-Hell | USB, z. B. DARC 20m Mitte 14074 kHz → Dial 14072,5 kHz, andere Suchpunkte | Tatsächlich erkennbares Doppelraster mit Zeichenbild, kein OCR; gelbe Trennung bei Lücken und Retune; Ton/BFO einstellbar. FSK-Hell nicht unterstützt. |

Die Frequenzen sind empfohlene Suchpunkte bzw. veröffentlichte Dials, keine Dauersender und keine exklusiven Kanäle. Fehlendes Signal zu einer Uhrzeit ist kein Decoderfehler. Bei vorhandenem realem Signal genaue Modulation, Frequenz/BFO, Signalstärke und Zeitpunkt (UTC) notieren. Keine Aussendung erforderlich. 

## 3. Abbruch-/Ressourcensicherheit

- [ ] Jeder Decoder: Start bei WLAN aus/an entsprechend seiner Anforderungen, sofort Exit, erneut Start, langes Drücken während aktivem Empfang; alte Worker müssen vollständig beendet sein, kein verzögerter Start danach.
- [ ] Hörvorschau abbrechen, Frequenz bestätigen, BFO anpassen, Lautstärke ändern und Exit: Frequenzzustand wie vorgesehen, WLAN/normaler Ausgangspegel zurück; keine alten Daten als neue Nachricht.
- [ ] WSPR bei falscher/fehlender UTC: klare Anweisung, kein erfundener Empfang; Zeitabgleich manuell oder WLAN, echte UTC-Genauigkeit überprüfen. Kein Zeitstellen während aktiver exklusiver Sitzung.
- [ ] Bilddecoder und WSPR einzeln längere Aufnahme; überprüfen, dass PSRAM wieder frei wird; nach Fehler ist Fallback möglich.
- [ ] Wenn Reset oder starke Audio-/Anzeigefehler: keine weiteren experimentellen Modi freigeben. Gegen #203 vergleichen, konkreten Modus, letzte Bedienhandlung, Uhrzeit und USB-Log/Bild dokumentieren.

## 4. Manuelle SSTV-Bildablage (ab #225 nach grüner CI)
- [ ] Vollständiges M1-/R36-Bild, Actions → Bild speichern; Fortschritt, /SSTV_-Dateiname, 163906 bzw. 153666 B BMP, Originalfarben/Seitenverhältnis und korrekte vertikale Bildrichtung in unabhängigem BMP-Viewer.
- [ ] Zweimal speichern, eindeutige Namen, kein Überschreiben; Teilbild darf nicht gespeichert werden. Kein automatisches Speichern bei Empfang.
- [ ] LittleFS bei wenig Platz: verständlicher Hinweis, 3,5 MiB DBFM-Reserve + Schreibmarge schützen, kein Formatieren/Altdateilöschen. Keine künstliche Speicherfüllung nötig; bei ohnehin knapperem Platz prüfen.
- [ ] Abbruch per Long-Press während Schreiben/Prüfen, keine fertige fehlerhafte BMP; bereits gespeicherte Bilder bleiben. Nach erfolgreicher Sicherung gleiche Frequenz/Modus/Lautstärke, automatischer Empfang, kein Watchdog-Reset, WLAN nach Exit zurück.
- [ ] Bild im Dateimanager direkt unter / mit SSTV_-Präfix auffindbar, kein Unterordner. Freien LittleFS-Platz vor/nach Speichern ablesen; Firmware-App-Slot davon getrennt.

## Ergebnisprotokoll

- ATS Mini V4 unverändert, getestete BIN/Build/Sprache:
- DBFM Slot/Platz (nur abgelesen):
- Grundsystem/Sprachen:
- Decoder: jeweils Signal vorhanden? Frequenz/BFO/Modus/UTC; Ergebnis; Reset ja/nein:
- WLAN/Volumen/PSRAM nach Exit:
- Fotos/USB-Log:

Stabilität vor weiteren Funktionen. Reale Gerätefreigabe erst nach diesen Tests; Main bleibt bis ausdrücklicher Anweisung unverändert.
