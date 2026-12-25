<div align="center">

[🇩🇪 Deutsch](README.md) | [🇬🇧 English](README.en.md) | [🇮🇹 Italiano](README.it.md) | [🇷🇺 Русский](README.ru.md)

<img src="firmware/galaxy-os/assets/splash.png" alt="Galaxy OS Startbild" width="360">

# Galaxy OS 1.0

**Die ganze Welt des Radioempfangs in einem kleinen Gerät.**

**Von Grund auf entwickelte, eigenständige Firmware** für den ATS Mini V4 mit ESP32-S3 und SI4732/4735.

[![Version](https://img.shields.io/badge/Version-1.0-269C5B)](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/v1.0)
[![Plattform](https://img.shields.io/badge/Plattform-ESP32--S3-202A44)](docs/HARDWARE_INVENTORY.md)
[![Build](https://img.shields.io/badge/Build-169%20bestanden-269C5B)](https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/51497714318)

[**Firmware-Downloads**](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases) · [**Funktionsumfang**](#was-kann-galaxy-os) · [**Entwicklung**](#ein-blick-hinter-die-kulissen) · [**danke**](#danksagung)

</div>

---

> **Sprachversionen (Entwicklung):** Deutsch, Englisch, Italienisch und Russisch sind als separate BINs mit einheitlichem Funktionsumfang und der jeweils benötigten Schrift verfügbar. #203: Alle vier kompiliert und SHA256-geprüft; 965 Geräte- und 416 Web-Textschlüssel geprüft. [Vier Sprach-BINs und Prüfsummen](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-203). Die Gerätetests stehen noch aus; das offizielle v1.0-Image unten ist davon unabhängig. [Sprachplan](docs/LOCALIZATION_PLAN.md).

## Willkommen bei Galaxy OS

Ob Musik auf UKW, entfernte Rundfunkstationen auf Kurzwelle, die ersten Morsezeichen oder Wetterfaxbilder aus dem Äther: Galaxy OS macht aus dem kompakten ATS Mini einen vielseitigen tragbaren **Radioempfänger**.

Unser Ziel ist eine attraktive, übersichtliche Bedienoberfläche mit großen Ziffern, vielen wählbaren Designs und leistungsfähigen Empfangswerkzeugen. Alles lässt sich direkt am Radio bedienen. Für zusätzliche Funktionen steht eine eigene Weboberfläche zur Verfügung, die das Gerät selbst bereitstellt.

### Von der ersten Zeile zum vollständigen System

**Galaxy OS wurde als eigenständiges Firmwareprojekt von Grund auf entwickelt.** Am Anfang stand kein fertiger Firmware-Fork, sondern ein neues Repository mit eigener Architektur, einem modularen Systemgerüst und einem klaren Ziel: einen stabilen, erweiterbaren Radioempfänger aufzubauen.

Zuerst entstand das Fundament von Galaxy OS: Hardware-Anbindung, Empfangslogik, Bedienung, Anzeige, Einstellungsverwaltung und ein kontrollierter Umgang mit Speicher und Hintergrundaufgaben. Nachdem die Basis aufgebaut war und sich in ersten erfolgreichen Stabilitätstests am realen ATS Mini bewährt hatte, wurde das System Schritt für Schritt erweitert.

In dieser zweiten Phase kamen digitale Decoder, zusätzliche Empfangsprogramme, die Weboberfläche und weitere Layouts hinzu. Ein Teil wurde speziell für Galaxy OS entwickelt, ein anderer Teil gezielt aus bewährten Community-Projekten übernommen, angepasst und in die eigene Architektur integriert. Bei jeder Erweiterung stand die Stabilität des Gesamtsystems im Vordergrund.

So verbindet Galaxy OS eine selbst entwickelte Systembasis mit der wertvollen Arbeit und den Ideen der Funk- und Open-Source-Community.

## Was kann Galaxy OS?

### 📻 Radioempfang

- **UKW/FM (VHF):** wählbare Empfangsbereiche für Europa, USA, Japan und Full VHF (64–108 MHz als Standard). Auch die gewählte Region gilt für Tastatur und Spektrum.
- **Langwelle, Mittelwelle und Kurzwelle:** AM-Gesamtbereich von 100 kHz bis 30 MHz, zahlreiche vordefinierte Rundfunk- und Amateurfunkbänder, CB-Bereich sowie USB/LSB (SSB) innerhalb der unterstützten Frequenzgrenzen.
- **Präzise Bedienung:** Frequenz per Drehknopf, Ziffernauswahl oder Keypad einstellen; passende Schrittweite, Bandbreite, BFO, Rauschsperre, AGC/Dämpfung, Soft-Mute und UKW-Stereo/Mono wählen.
- **Sendersuche und Speicher:** Frequenzen suchen, scannen und bis zu 99 Stationen mit Namen verwalten. Zwei unabhängig gespeicherte Abstimmzustände (VFO A/B) erleichtern das Wechseln zwischen Empfangsfrequenzen.
- **Dual RX:** Zwei Frequenzen im gleichen Empfangsmodus abwechselnd überwachen. Der ATS Mini verwendet dafür einen einzigen Tuner, also keine zwei gleichzeitig arbeitenden Empfänger.
- **RDS:** Sendername, Radiotext, Programminformationen, PI und RDS-Zeit, soweit der empfangene Sender diese Daten liefert. In passenden Layouts können auch verfügbare Senderlogos angezeigt werden.

### 🌊 Robo Rocky Waterfall

Ein besonderes Highlight und eine eigene Entwicklung für Galaxy OS: Das neue **Robo Rocky Waterfall**-Layout vereint eine große Frequenzanzeige, den UKW-Sendernamen und einen flüssigen Audio-Wasserfall.

Der Wasserfall stellt echte Frequenzanteile des empfangenen Audiosignals als farbige, nach unten laufende Spuren dar. So kann man beispielsweise einen Morse-Ton beim Abstimmen auch sehen. Die Farben reichen von Dunkelblau über Cyan bis Gelb und Weiß für besonders ausgeprägte Anteile.

- 512-Punkt-FFT (Spektralanalyse) mit 256 Messspalten über 0–2 kHz Audiofrequenz.
- Unmittelbare Frequenzabstimmung per Encoder, auch während die Anzeige läuft.
- Ein eigener Quick-Menüpunkt mit **80, 160 oder 240 MHz** Prozessortakt. Die Auswahl wird gespeichert und gilt nur für dieses Layout.
- Tatsächlich gemessene Zeilenrate statt einer fest eingeblendeten Geschwindigkeitsangabe.

Im Gerätetest wurden bei 160 MHz etwa 23–24 und bei 240 MHz etwa 31–32 Zeilen pro Sekunde erreicht. Die Geschwindigkeit hängt von der jeweiligen Last ab; die Audio-Abtastrate bleibt gleich.

### 🎨 Zwölf Radio-Layouts

Von vertrauten Analog- und Digitalanzeigen über besonders gut lesbare Frequenzziffern bis zu eigenen Spektrumdarstellungen: Wähle das Display, das zu deinem Geschmack passt.

| Layout | Besonderheit |
| --- | --- |
| Original | Vertraute ATS-Anzeige mit Frequenz und Empfangsinformationen |
| S-Meter | Großes Signalstärkeinstrument |
| NewUI | Übersichtliche digitale Anzeige |
| Waterfall | Kompakte laufende Signalvisualisierung |
| Clean | Ruhiges Design mit Bandplanhinweisen |
| TEF6686 | Klassisch inspirierte Funkempfängeranzeige |
| TinyRadio | Kompakte, von TinyRadio inspirierte Anzeige |
| HJB | Signalverlauf und umfangreiche Empfangsdaten |
| DAB Style | UKW-Anzeige mit Senderlogo und Radiotext |
| Neon Bars | Farbige Balken aus der gemessenen Audio-FFT |
| Phys1cs | Großschrift, sieben Bedienbereiche; Standard bei Neuinstallationen |
| Robo Rocky Waterfall | Echtzeit-Audio-Wasserfall mit großer Frequenz und RDS |

Elf auswählbare Farbthemen bieten weitere Gestaltungsmöglichkeiten. Das Phys1cs-Layout behält seine charakteristische eigene Farbgestaltung. DAB Style ist ein **Anzeige-Design für FM**, kein DAB+-Empfang; TEF6686 ist ebenfalls ein Designname und kein anderer eingebauter Tuner.

### 🔎 Empfangssignale entdecken

- **VHF-Spektrum und All-Band-Spektrum:** Frequenzbereiche abtasten, echte Signalstärke grafisch sehen und ausgewählte Peaks direkt als Empfangsfrequenz übernehmen.
- **RF-Waterfall und RF-Bandmonitor:** Verlauf echter Messungen über einen ausgewählten Frequenzbereich beobachten.
- **Signalhistorie:** Signalstärke (RSSI) und Signal-Rausch-Abstand (SNR) über die Zeit verfolgen.
- **FM-DX:** adaptive Filterbandbreite zur Unterstützung beim Empfang schwacher oder benachbarter UKW-Sender.

Ein RF-Spektrum misst nacheinander Radiofrequenzen. Der Robo Rocky Waterfall analysiert dagegen das Audio des gerade eingestellten Senders. Beide Funktionen ergänzen sich.

### 🔤 Digitale Decoder

Viele interessante Funksignale bestehen nicht aus Sprache, sondern aus Tönen, die Nachrichten, Rufzeichen oder Bilder übertragen. Galaxy OS kann solche Signale direkt am Gerät auswerten.

| Decoder | Was er anzeigt |
| --- | --- |
| **CW** | Morsezeichen als lesbaren Text, mit Geschwindigkeit und Frequenzhilfen |
| **RTTY** | Radiotelex-Nachrichten |
| **FT8 ORIGINAL** | Empfangene FT8-Kurzmeldungen aus dem Amateurfunk |
| **FT8 FFT** | Zweiter FT8-Decoder mit FFT-Ansicht und eigener Darstellung |
| **FT4** | Schnellere digitale Betriebsart mit zeitbasierter Synchronisation |
| **NAVTEX** | Seefunk-Nachrichten und nautische Warnmeldungen |
| **WEFAX** | Wetterfax-Bildzeilen aus empfangenen Funksignalen |
| **JS8 CALL – NORMAL (Development)** | Digitale Textmeldungen, Rufzeichen und Heartbeats, 15-Sekunden-Zeitfenster |
| **JS8 CALL – SLOW (Development)** | Gleiche Meldungsarten, 30 Sekunden für schwächere Signale |
| **JS8 CALL – FAST (Development)** | Kürzere 10-Sekunden-Zeitfenster |
| **JS8 CALL – TURBO / JS8 40 (Development)** | 6-Sekunden-Zeitfenster bei ausreichend starkem Empfang |
| **JS8 CALL – ULTRA / JS8 60 (Development, experimentell)** | 4-Sekunden-Zeitfenster gemäß aktuell dokumentierter JS8I-Geometrie |
| **JS8 CALL – AUTO (Development, neuer Teststand)** | Automatische Erkennung anhand verifizierter Empfangssignale |
| **PSK31/63/125 (Entwicklung, experimentell)** | Schmalbandige Textnachrichten, BPSK 31,25/62,5/125 Baud, ohne UTC-Zeitfenster |

Beide FT8-Varianten bieten einen Offline-Modus mit signalbasierter Synchronisation. Die Frequenzsammlung unter Programme enthält neben Decoderfrequenzen auch Rundfunk, Baken und weitere Empfangsvorgaben. Eigene Actions-Menüs mit Hörvorschau und Empfangsprotokolle erleichtern den Einstieg. FT4 benötigt eine gültige UTC-Zeit. Die tatsächliche Dekodierung hängt von Empfang, Antenne, Zeitabgleich und Signalqualität ab.

**JS8 auf dem Entwicklungsbranch:** NORMAL ist der Standardmodus. Unter MODE sind NORMAL, SLOW, FAST, TURBO, experimentell ULTRA und AUTO wählbar. Alle verwenden dasselbe lokale MIT-lizenzierte Wörterbuch (`/js8.jsc`) und denselben RX-Worker. NORMAL und SLOW wurden anhand offizieller WAV-Referenzen in CI geprüft; NORMAL wurde am Gerät geöffnet. FAST wurde in CI mit einer aus der offiziellen SLOW-Datei frequenzverschobenen und beschleunigten Referenz geprüft. TURBO wurde mit demselben Testansatz geprüft. ULTRA nutzt ebenfalls eine zeitlich/frequenziell umgerechnete Referenz und bleibt ausdrücklich experimentell; native FAST-/TURBO-/ULTRA-Aufnahmen fehlen. AUTO prüft dieselben empfangenen Audiodaten nacheinander auf die fünf Signalformen. Ein gültiger Rahmen bestimmt den Modus, der im Empfangslog angezeigt wird. Bewusst begrenzte 30-Sekunden-Fenster und ein Zeitbudget von 18 Sekunden schützen den kleinen ATS; schnelle oder kurz einmalig gesendete Nachrichten können dabei übersehen werden, kein vollständiger gleichzeitiger Desktop-MULTI-Ersatz. Einzelmodi bleiben für gezielten Empfang verfügbar. Alle fünf Einzelmodi und die AUTO-Moduserkennung wurden in CI geprüft; der reale JS8-Empfang am ATS Mini steht noch aus. JS8 gehört noch nicht zum veröffentlichten v1.0-Image. [Entwicklungsdetails](docs/JS8_RX_IMPLEMENTATION.md).

**PSK auf dem Entwicklungsbranch:** PSK31 ist in der [Testversion #207](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-207) integriert und in CI einschließlich aller Sprach-BINs geprüft. Die Erweiterung bietet unter Actions die manuelle Moduswahl PSK31, PSK63 oder PSK125 über denselben exklusiven 4-kHz-Empfangsdienst am vorhandenen GPIO11-Audioeingang. Pro Modus stehen zwölf bzw. neun bzw. neun USB-Aktivitäts-/Suchfrequenzen mit Hörvorschau nach zwei Sekunden, Tonwahl (300–1700 Hz, 5-Hz-Schritte), Lautstärke, Text löschen, Reset und Zurück zur Verfügung. Alle Frequenzen sind auch separat in der Frequenzsammlung zu finden; Auswahl dort startet den passenden Modus. Frequenz und passenden PSK-Ton wählen; die erste Ausbaustufe benötigt eine empfangene Präambel. Kein WLAN/UTC-Abgleich nötig, kein FEC/QPSK oder gleichzeitiger Mehrkanalempfang. Alle drei Modi haben die Hostprüfungen und vier Firmware-Kompilierungen in [#208](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-208) bestanden; nur der Upload des separaten SHA256-Manifests scheiterte. Die vier BIN-Digests sind [im Decoder-Fahrplan](docs/DECODER_ROADMAP.md) dokumentiert. Echte Empfangs- und Stabilitätstests am unveränderten ATS Mini V4 stehen noch aus.

**Galaxy OS empfängt ausschließlich. Es sendet keine Amateurfunk- oder Funknachrichten.** HF-APRS und SSTV Martin M1 sind experimentell integriert; Olivia/Contestia folgt hier. WSPR und Feld-Hell sind geplant. [Decoder-Fahrplan](docs/DECODER_ROADMAP.md).

### 🌍 Mehr als Radio

- **EiBi ON AIR:** zeigt geplante laufende Kurzwellensendungen nach Uhrzeit, Band und Sprache und erlaubt das direkte Abstimmen. Bei fehlendem Plan kann das Gerät ihn über WLAN laden. Ein Sendeplan-Treffer ist noch kein bestätigter Empfang.
- **HF-Bandmonitor:** Ausbreitungsprognosen und aktuelle Aktivitätsdaten als Hilfe bei der Bandsuche.
- **CW-Trainer:** Morsezeichen spielerisch lernen, mit Encoder und ergänzender lokaler Browseransicht.
- **Wetterbericht:** aktuelle Wetterwerte und Vorschau für den eingestellten Ort über WLAN. Der Ort kann weltweit über Länderkennzeichen + Postleitzahl/Ortsname (z. B. `DE:48143`, `IT:Roma`) oder Koordinaten gewählt werden; echter Netztest der neuen weltweiten Suche steht noch aus.
- **Mondkalender:** Mondphase, Beleuchtungsgrad sowie kommende Voll- und Neumondtermine.
- **Dateimanager, Uhrzeit und Einstellungen:** lokale Dateien verwalten, UTC und unabhängige lokale Zeitzone einstellen, Helligkeit, Lautstärke, Designs und CPU-Profil speichern.

### 🌐 Dein Radio im Browser

Die Weboberfläche **GALAXY OS Controller** läuft direkt auf dem Empfänger. Ein Smartphone, Tablet oder PC im gleichen lokalen Netz genügt. Es ist kein Cloud-Konto erforderlich.

Nach Einrichtung der WLAN-Verbindung kannst du die Oberfläche über [http://galaxy-os.local](http://galaxy-os.local) (falls mDNS verfügbar ist) oder die IP-Adresse des Radios öffnen. Das Setup-Netz heißt **GALAXY-OS-WEB**.

- Radio abstimmen, Empfangsmodus und Lautstärke steuern, RDS und Empfangswerte live verfolgen.
- VHF- und All-Band-Spektrum im Browser darstellen und Peaks auswählen, ohne bei jedem Klick an den Seitenanfang zurückzuspringen.
- 99 Speicherplätze bearbeiten, sortieren, als JSON sichern und wieder importieren.
- Empfangsprotokolle ansehen und vorhandene FT8/FT4-Logs herunterladen.
- WLAN (bis zu drei Netzwerke), Theme, Uhrzeitoptionen und eingebettete DSP-Patch-Profile konfigurieren.
- Statusinformationen zur Firmware anzeigen.

Außerdem sind lokale Fernsteuerung über USB, TCP und Bluetooth Low Energy (Ad hoc) sowie die Unterstützung ausgewählter BLE-HID-Fernbedienungen integriert. Bluetooth-Audio, beliebige HID-Geräte und ein interner Firmware-Updater gehören nicht zum derzeitigen Funktionsumfang. Die lokale Weboberfläche nutzt HTTP; bitte nicht ungeschützt ins Internet freigeben.

## Ein Blick hinter die Kulissen

Galaxy OS ist modular in C++ für Arduino-ESP32 aufgebaut. Hinter der Oberfläche arbeiten spezialisierte Komponenten zusammen:

| Codebereich | Aufgabe |
| --- | --- |
| [Radio und Tuner](firmware/galaxy-os/src/radio/) | Empfangszustand, Bandwahl, Speicher und Scansteuerung |
| [Display und Layouts](firmware/galaxy-os/src/display/ats/) | Getrennte Renderpfade, skalierbare Schrift, Themen und Statusanzeigen |
| [Audio-Visualisierung](firmware/galaxy-os/src/audio/) | Gemessene Audiodaten, FFT und speichersparende Wasserfall-Historie |
| [Decoder](firmware/galaxy-os/src/digital/) und [CW](firmware/galaxy-os/src/cw/) | Verarbeitung digitaler Empfangssignale |
| [Netzwerk](firmware/galaxy-os/src/network/) | WLAN, lokale Weboberfläche und Fernsteuerung |
| [Programme](firmware/galaxy-os/src/programmes/) | Empfangswerkzeuge und Monitorfunktionen |
| [Einstellungen](firmware/galaxy-os/src/settings/) und [System](firmware/galaxy-os/src/system/) | Gespeicherte Präferenzen, Diagnose und CPU-Verwaltung |
| [Host-Tests](firmware/galaxy-os/tests/) | Automatisierte Prüfungen unter anderem für Menüs, Signale und Decoder |

Stabilität ist ein eigenes Entwicklungsziel: Rechenintensive Funktionen belegen Speicher möglichst nur dann, wenn sie gebraucht werden. Größere Puffer liegen nach Möglichkeit im PSRAM. Netzwerkaufgaben, Scanner und Decoder werden koordiniert, damit sie sich nicht gegenseitig die Empfangsressourcen wegnehmen. Beim Verlassen einer Funktion werden ihre Ressourcen kontrolliert freigegeben.

Weitere Einzelheiten stehen in der [Architektur](docs/ARCHITECTURE.md), der [Layout-Dokumentation](docs/ATS_LAYOUT_PORT_2026-12-23.md), der [Web-Dokumentation](docs/ATS_WEB_PORT_2026-12-23.md) und im [Entwicklungsstand](docs/GALAXY_OS_NEXT_FEATURES.md).

## Download, Hardware und Release-Stand

**Galaxy OS 1.0 ist offiziell veröffentlicht.** Die Datei `Galaxy-OS_v1.0.bin` entspricht bitgenau dem erfolgreich gebauten #169 vom 24. Dezember 2026 und wurde ohne Neukompilierung als regulärer [v1.0-Release](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/v1.0) auf dem verifizierten Main-Stand veröffentlicht. Die Firmware-Kompilierung, die erforderlichen Menü-/Wasserfall-Prüfungen und die FT8-Testvektoren sind bestanden. Die FT4-Diagnose weist noch bekannte Fehler auf; weitere reale Empfangs- und Hardwaretests (insbesondere die drei Wasserfall-Taktstufen) bleiben Teil der laufenden Entwicklung.

[![Firmware herunterladen](https://img.shields.io/badge/Download-Galaxy%20OS%20v1.0-1479D6?style=for-the-badge)](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/download/v1.0/Galaxy-OS_v1.0.bin)

| | |
| --- | --- |
| Referenzgerät | ATS Mini V4, ESP32-S3 mit OSPI-PSRAM |
| Aktuelles Image | `Galaxy-OS_v1.0.bin`, 2.514.352 Byte (App-BIN) |
| Buildprofil | OSPI-DE mit 8-MB-Flash-Einstellung |
| Dual-Boot | Speziell für GNBD DBFM (DualBoot Firmware Manager), Referenz v4.2.2 (DES) |

### ⚠️ Installation mit DBFM (DualBoot Firmware Manager)

> **Wichtig:** Galaxy OS v1.0 wurde für den Einsatz mit dem [GNBD DualBoot Firmware Manager (DBFM)](https://github.com/GNBD/ats-mini-dualboot/tree/v4.2.2-dualboot) optimiert. Das Referenzgerät ist der ATS Mini V4 mit ESP32-S3 N16R8 (16 MB Flash und 8 MB OPI-PSRAM). Andere Flashverfahren, Bootloader und Hardwarevarianten wurden nicht ausreichend geprüft und erfolgen ausdrücklich **ohne Gewähr**.

**Warum die Partitionsgröße so wichtig ist:** Galaxy OS hat viele zusätzliche Funktionen und die Datei ist mit **2.514.352 Byte (ca. 2,51 MB / 2,40 MiB)** größer als manche Standard-Firmwareimages. Die App-Slots des DBFM v4.2.2 (DES) haben jeweils **3,5 MiB (3.670.016 Byte)**. Unser Release passt nachweislich in diese Grenze. Ein grüner Build garantiert aber nicht, dass die BIN auch in die anders partitionierten oder kleineren Slots anderer Flashmethoden passt. Die 8-MB-Flash-Einstellung des Buildprofils ist nicht die physische Flash-Größe oder die DBFM-App-Slotgröße.

**Empfohlener Installationsweg (DBFM bereits eingerichtet):**

1. Prüfe Gerät, PSRAM-Variante und vorhandenen DBFM-Stand. Bei einem noch nicht eingerichteten Gerät folge zunächst ausschließlich der [offiziellen DBFM-Dokumentation](https://github.com/GNBD/ats-mini-dualboot/tree/v4.2.2-dualboot). Die Galaxy-OS-BIN installiert nicht den Bootmanager.
2. Sichere den vollständigen Flash und wichtige Einstellungen. Lasse einen bekannten funktionierenden Firmware-Slot als Rückfallmöglichkeit unangetastet.
3. Lade [Galaxy-OS_v1.0.bin](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/download/v1.0/Galaxy-OS_v1.0.bin) herunter. Öffne DBFM durch Gedrückthalten des Encoders beim Einschalten. Bei DBFM v4.2.2 kannst du das Image entweder über das OTA-Menü von DBFM oder über die DBFM-Weboberfläche im lokalen WLAN laden.
4. Über die Weboberfläche: **Firmware → Upload** öffnen, die BIN auswählen und den vorgesehenen freien bzw. bewusst zum Überschreiben gewählten App-Slot (App0 oder App1) wählen. Kontrolliere die angezeigte Slotgröße und den Zielslot vor dem Start.
5. Warte den erfolgreichen Flashvorgang vollständig ab und schalte das Gerät dabei nicht aus. Starte anschließend Galaxy OS aus dem neuen Slot. Falls der Start fehlschlägt, nutze den zuvor erhaltenen funktionierenden Slot über DBFM.

**Kein vollständiges Flash-Image:** Die veröffentlichte BIN ist ausschließlich ein App-Image. Sie darf nicht als Merged-/Full-Flash-Image verwendet werden. Keine Partitionstabellen, Bootloader, Recovery-Daten oder unbekannten Flash-Adressen damit überschreiben. Insbesondere das vorhandene DBFM-/DES-Layout und der andere App-Slot sollen erhalten bleiben.

Weitere Informationen: [DBFM-Originalprojekt und Installationsanleitung](https://github.com/GNBD/ats-mini-dualboot/tree/v4.2.2-dualboot), [technischer Kompatibilitätsabgleich](docs/DBFM_4_2_2_COMPATIBILITY_CHECK.md).

## Danksagung

Galaxy OS lebt von der großartigen Arbeit vieler Radio-Enthusiasten und Entwickler. Ein großes, ehrliches Dankeschön an:

- **[Phys1csGamez](https://github.com/phys1csgamez/phys1cs-radio)** ([phys1cs.com RADIO](https://www.phys1cs.com/radio.html)) für das ausdrucksstarke Phys1cs-Design und die grafische Grundlage aus r0.13. Das Layout wurde für Galaxy OS angepasst und bleibt als eigenes Design erkennbar.
- **[lsongdev / TinyRadio](https://github.com/lsongdev/tinyradio)** für die Inspiration zum TinyRadio-Layout. Unsere Darstellung orientiert sich an diesem Projekt und ist als eigenes ATS-Layout umgesetzt.
- **Max Arnold (R9UCL)**, Marat Fayzullin und allen Mitwirkenden des ursprünglichen [ESP32-SI4732 / ATS Mini](https://github.com/esp32-si4732/ats-mini)-Projekts für ihre wichtige Grundlagenarbeit an der ATS-Mini-Firmware und die Weiterentwicklung des Radioempfangs auf dieser Plattform.
- **[GNBD / DBFM](https://github.com/GNBD/ats-mini-dualboot)** für den DualBoot Firmware Manager, der den Betrieb mehrerer Firmware-Slots und einen Rückfall auf ein vorhandenes Image ermöglicht.
- **[hoanb1 / Amberwave](https://github.com/hoanb1/amberwave)** für die Inspiration und Referenz der FFT-orientierten FT8-Oberfläche.
- **[JS8Call / Jordan Sherer (KN4CRD)](https://js8call.com/)** und den Mitwirkenden für das dokumentierte JS8-Protokoll, die offiziellen WAV-Referenzen und die MIT-Neulizenzierung des [JSC-Wörterbuchs](https://github.com/js8call/jsc). Die JS8-RX-Signalverarbeitung ist eine eigenständige Implementierung. [JSC MIT-Lizenz](firmware/galaxy-os/src/digital/js8/JSC-MIT.LICENSE.txt).
- **[Kārlis Goba / ft8_lib](https://github.com/kgoba/ft8_lib)**, Mark Borgerding (KISS FFT), joaquimorg und die Decoder-Autoren für ihre Signalverarbeitungsarbeit.
- **[PU2CLR SI4735](https://github.com/pu2clr/SI4735)**, **[LovyanGFX](https://github.com/lovyan03/LovyanGFX)**, **[ArduinoJson](https://github.com/bblanchon/ArduinoJson)** und den Roboto-Projektautoren für die Bibliotheken, Treiber und Schriften.
- **EiBi**, Radio-Browser, den Anbietern von Senderlogos, Bright Sky/DWD, Open-Meteo (Geocoding), OpenPLZ, MapForHAM, WSPR.live und Skeds für die zugänglichen Datenquellen.

Die jeweiligen Urheber- und Lizenzhinweise bleiben erhalten, beispielsweise [ATS-MIT-Lizenz](firmware/galaxy-os/src/display/ats/ATS-MiniDev.LICENSE.txt), [Roboto OFL](firmware/galaxy-os/src/display/ats/Phys1csFont.LICENSE.txt), [ft8_lib MIT](firmware/galaxy-os/src/digital/ftx/ft8_lib/LICENSE), [KISS FFT BSD-3-Clause](firmware/galaxy-os/src/digital/ftx/ft8_lib/fft/LICENSE-BSD-3-Clause.txt) und [RTTY MIT](firmware/galaxy-os/src/digital/rtty/LICENSE.md). Für Drittanbieterkomponenten gelten deren jeweilige Lizenzen.

Galaxy OS ist ein unabhängiges Hobbyprojekt, keine offizielle Herstellerfirmware.

---

<div align="center">

**Von Funkbegeisterten für Funkbegeisterte.**

Entwicklung, Ideen und Gerätetests: [firetvstick2k2-afk](https://github.com/firetvstick2k2-afk) · KI-Unterstützung: Robo Rocky 🤖

Viel Freude beim Entdecken des Äthers!

</div>

### Experimenteller HF-APRS-Empfänger (Entwicklungsbranch)
HF APRS / AX.25 empfängt ausschließlich 300-Baud-SSB/USB-Pakete am vorhandenen ATS Mini V4 Audioeingang. CRC-geprüfte AX.25-Adressen und APRS-Rohtext, blätterbare letzte Nachricht, fein einstellbarer Empfangston/BFO; 10.1476 MHz USB sowie regionale australische 7.0452 und 14.103 MHz in Actions (2 s Hörvorschau) und Frequenzsammlung. Keine Positionsauswertung, Sendung oder Netzweiterleitung. Kern-Hosttests #209 bestanden; Geräteintegration #210 wartet auf automatische CI, echte Geräteprüfung offen.

### SSTV (experimenteller Empfangskern)
Martin M1 (320×256 Farbe) wird im isolierten 6-kHz-Empfangskern für den unveränderten ATS Mini V4 vorbereitet. Noch keine Geräteoberfläche, kein bestätigter Geräteempfang; keine Modifikation oder Sendefunktion vorgesehen. #211 automatische Prüfung ausstehend.

### SSTV Martin M1 Geräteintegration (experimentell)
SSTV empfängt analoge Martin-M1-Farbbilder (320×256 RGB565) über den vorhandenen 6-kHz-Audioeingang. Bild und Kern nur während Empfang in PSRAM, mit Teilbild-/Vollbildstatus, Fortschritt, BFO und Pause. Sieben HF-Frequenzen nach DARC/ARRL: 3735/3845/7165/7171 kHz LSB, 14230/21340/28680 kHz USB mit Hörvorschau und Frequenzsammlung. Kein TX, keine Hardwareänderung vorgesehen. #211 Bildvektoren grün; #212 Integration grün, tatsächlicher V4-Empfang noch zu testen.

### Olivia / Contestia 8/250 (experimenteller Empfangskern)
Isolierter 4-kHz-RX-Kern für beide getrennten 8-Ton-/250-Hz-Protokolle mit Walsh-Fehlerkorrektur und manueller Mittenfrequenz. Olivia 7-bit ASCII, Contestia reduzierter 6-bit-Zeichensatz; kein CRC und kein TX. #213 und #214 vollständig grün (isolierter Kern 30.608 Byte, Ringpuffer 2.120 Byte auf Host). Geräteansicht mit Moduswahl, 400–1700 Hz Empfangston (5-Hz-Schritte), BFO (10 Hz), Text, Walsh-Qualität Q und Überlaufzähler; nur USB. 12 Olivia-Aufrufpunkte und 9 Contestia-Suchpunkte in gemeinsam genutzten schmalbandigen Digitalbereichen, keine exklusiven Contestia-Kanäle. Jeweils Actions-Hörvorschau nach 2 s und Frequenzsammlung. Standard-Audiomitte 1500 Hz. Zwei nur aktive Tasks, PSRAM-Kern; WLAN/Lautstärke-Rückgabe. #215 CI und echter V4-Empfang/CPU/Watchdog-Test offen.

### WSPR Typ 1 (experimenteller RX)
Empfang von Standard-Rufzeichen, vierstelligem Locator und gemeldeter Sendeleistung (dBm), jeweils höchstens eine Nachricht pro 120-s-UTC-Fenster. Genaue UTC erforderlich: bei gültiger Uhr auch offline, andernfalls WLAN-Zeitabgleich oder manuelle UTC-Einstellung vor dem Start. USB-Empfang mit 1500 Hz nomineller Audiomitte, BFO in 10-Hz-Schritten. Zehn veröffentlichte HF-USB-Dials (160–10 m, 60 m regional) in Actions mit 2 s Hörvorschau und Frequenzsammlung. Countdown, Empfangsfortschritt, letzter Empfang mit UTC und Qualitätswert Q (kein SNR in dB), Audiolücken und Uhrsprünge. Nur während des Empfangs PSRAM-Kern; kein TX, kein Spot-Upload. #216/#218 Host-/ESP32-CI grün, #219 UI-CI und tatsächliche V4-Geräteprüfung offen. Noch kein Mehrsignalempfang, keine Typ-2/3-Meldungen und keine WSJT-X-Empfindlichkeitsbehauptung.

### Feld-Hell (experimenteller RX)
Klassischer Hellschreiber-Empfang mit 245 Halb-Pixeln/s, doppelter Graustufen-Rasteranzeige statt künstlicher Zeichenerkennung. 144 Spalten rollender Verlauf, gelber Trennstrich bei Unterbrechungen. USB, Empfangston 400–1700 Hz (5 Hz), BFO (10 Hz), 14 veröffentlichte bzw. gemeinsame HF-Suchpunkte und EU-Netzfrequenzen in Actions (2 s Hörvorschau) und Frequenzsammlung. Nur während des Empfangs PSRAM-Kern/Rasterpuffer und ein exklusiver Task; ohne TX oder Hardwareänderung vorgesehen. #220 Host- und ESP32-CI grün (isolierter Kern 360 Byte), #221 Geräte-CI und echter V4-Empfang ausstehend. FSK-Hell nicht unterstützt.

### SSTV Robot 36 (zusätzlicher experimenteller Empfangsmodus)
Im bestehenden SSTV-Menü ist Martin M1 weiterhin Standard. Unter Actions → Modus kann Robot 36 gewählt werden (VIS 8, 320×240 Farbe, etwa 36 s; Darstellung 200×150). Der bisherige Task und Bildspeicher werden vor dem Moduswechsel vollständig freigegeben; jeweils nur der gewählte Empfänger und sein Bildpuffer (Martin 163.840 Byte, Robot 153.600 Byte) im PSRAM. Sieben gemeinsame HF-Frequenzen mit 2 s Hörvorschau und Frequenzsammlung, BFO/Lautstärke und Pause wie bisher. Kein VHF-ISS-Empfang mit dem unveränderten ATS Mini V4, kein TX. #223 beide Kerne, vier Robot36-Testbilder und CI grün (isolierter Robot36-Kern 6.192 Byte), #224 Geräteintegration CI und reale V4-Tests offen.

### SSTV-Bilder speichern (experimentell)
Nach einem vollständigen Martin-M1- oder Robot36-Empfang: Actions → Bild speichern. Das Bild wird als unveränderte RGB565-BMP-Datei mit 320×256 bzw. 320×240 Pixeln direkt im LittleFS-Hauptverzeichnis / mit SSTV_-Dateinamen abgelegt (163.906 bzw. 153.666 Byte). Ein eindeutiger Dateiname mit UTC-Sekunden bzw. markierter Laufzeit verhindert Überschreiben. Der Empfang pausiert mit gestopptem Worker, während die Datei zeilenweise geschrieben und vollständig per CRC32 zurückgelesen wird; danach automatische Rückkehr zum gewählten Modus. Abbruch löscht nur die eigene temporäre Datei. Der vorhandene StorageBudget schützt 3,5 MiB DBFM-Uploadreserve plus 128 KiB Schreibmarge; bei zu wenig Platz wird nicht gespeichert. Kein automatisches Speichern/Löschen, keine Formatierung oder Partitionsänderung. #224 beide SSTV-Modi vollständig CI-grün; #225 Speicherfunktion und echte V4-Tests ausstehend.

### JS8 in der Frequenzsammlung
Die elf bestehenden JS8-USB-Dials aus Actions (einschließlich CB 24/25) sind nun auch als eigene JS8-Kategorie in der allgemeinen Frequenzsammlung vorhanden. Auswahl mit Hörvorschau und direktem Start des unveränderten JS8-Empfängers. #226 automatische CI ausstehend; reale JS8-Geräteprüfung offen.
