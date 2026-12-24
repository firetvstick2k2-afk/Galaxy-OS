# Decoder-Matrix – Mini_OS und ATS Mini Dev

**Stand:** 2026-12-21 – FT8-Portauftrag ergänzt  
**Zielprojekt:** `firetvstick2k2-afk/Mini_OS`, Branch `dev/first-build-preparation`  
**Referenzprojekt:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`  
**Zweck:** Decoder-Bestand vergleichen und den Analyseumfang gemäß Nutzerentscheidung festlegen.

## Verbindliche Regel und aktuelle Arbeitsgrenze

- Decoder, die ATS Mini Dev bereits enthält, werden später möglichst vollständig aus ATS Mini Dev nach Mini_OS übernommen. Die alte Mini_OS-Implementierung wird nicht weiter tiefgehend als Reparaturziel analysiert.
- **Aktuell werden sämtliche Decoder-Worker und ihr Ressourcenverhalten aus der allgemeinen Memory-Optimierung herausgehalten.** Das betrifft insbesondere FT8/FT4 (FTX), CW und RTTY sowie später NAVTEX/WEFAX.
- Der gemeinsam genutzte `AudioCaptureService` bleibt in dieser Phase ebenfalls unangetastet, da er Teil der Decoder-Audioaufnahme und Subscriber-Kette ist.
- Die bereits portierten ATS-Lifecycle-Mechanismen für AudioCapture und FTX werden nicht erneut umgebaut. Ein späterer ATS-Quellvergleich ist eine reine Integrations-/Konformitätsprüfung und keine automatische Änderungsfreigabe.
- Decoder, die nur Mini_OS enthält, würden nur nach ausdrücklicher neuer Entscheidung in einen separaten Audit aufgenommen; aktuell wurde kein solcher exklusiver Decoder festgestellt.
- Nach der späteren Migration werden die übernommenen Decoder im Mini_OS-Integrationskontext geprüft. Das umfasst Audioquelle/Fan-out und Hardwaregrenzen; Worker-/Lifecycle-Änderungen bleiben auf notwendige, dokumentierte Integrationsanpassungen begrenzt.
- Keine parallele alte/neue Decoderimplementierung und kein Fallback auf den alten Mini_OS-Decoder.
- „1:1“ bezieht sich auf die ATS-Decoderlogik und deren zugehörige Lifecycle-/Ressourcenverwaltung. Notwendige Anpassungen an Mini_OS-Hardware, Audio-Bus, APIs und UI werden als Integrationsänderungen separat dokumentiert.

## Bestandsmatrix

| Decoder / Funktion | Mini_OS – aktueller Quellbestand | ATS Mini Dev – aktueller Quellbestand | Einordnung |
|---|---|---|---|
| CW | `src/cw/CwDecoder.h`, `src/cw/CwDecoderService.cpp/.h` | `ats-mini/src/cw/CwDecoderService.cpp/.h`, `NewCWDecoder.cpp/.h`, `NewCWCapture.cpp/.h`, CW-UI | **Gemeinsam – Migration vorgesehen.** Die konkrete aktive ATS-CW-Backend-Verknüpfung wird beim Datei-Mapping verifiziert. |
| FT8 / FT4 (FTX) | `firmware/ats-mini-os/src/digital/ftx/` inkl. Original-Engine und `ft8_lib` | `ats-mini/src/ftx/` inkl. `FtxDecoder`, `ExperimentalFtxDecoder`, zwei DSP-/Monitorpfade, gemeinsamer Service, Amberwave- und Haupt-UI | **Aktiver Port zuerst.** Beide Engines und beide Designs vollständig übernehmen; Memory-Balance und Audio-/Worker-Lifecycle integrieren. Siehe `docs/FT8_PORT_STATUS.md`. |
| RTTY | `src/digital/rtty/RttyDecoder.cpp/.h` (DSP-Kern; im geprüften Mini_OS-Bestand kein entsprechender RTTY-Service/UI-Pfad gefunden) | `ats-mini/src/rtty/RttyDecoder.cpp/.h`, `RttyService.cpp/.h`, RTTY-UI | **Gemeinsam – Migration vorgesehen.** Service-/Audio-Anbindung ist ein Integrationspunkt; ATS-Service nicht blind zusätzlich als separaten ADC-Sampler übernehmen. |
| NAVTEX | Im geprüften Mini_OS-Quellbaum kein NAVTEX-Modul gefunden | `ats-mini/src/navtex/NavtexDecoder.cpp/.h`, `NavtexService.cpp/.h`, UI | **Nur ATS Mini Dev.** Kein Mini_OS-exklusiver Decoder; derzeit kein Mini_OS-Auditkandidat. |
| WEFAX | Im geprüften Mini_OS-Quellbaum kein WEFAX-Modul gefunden | `ats-mini/src/wefax/WefaxDecoder.cpp/.h`, `WefaxService.cpp/.h`, UI | **Nur ATS Mini Dev.** Kein Mini_OS-exklusiver Decoder; spätere Erweiterung/Portierung gesondert entscheiden. |
| SSTV | Im geprüften Mini_OS-Quellbaum kein SSTV-Modul gefunden; in `DIGITAL_DECODER_PORTING.md` nur als mögliche spätere Erweiterung erwähnt | Im aktiven `ats-mini/src` kein eigenständiges SSTV-Service-Modul; SSTV-Dateien liegen unter `reference/amberwave` | **Kein aktiver Decoder in beiden Zielbeständen bestätigt.** Referenzmaterial nicht mit aktivem ATS-Decoder gleichsetzen. |
| PSK31 | Im geprüften Mini_OS-Quellbaum kein PSK31-Modul gefunden; nur als mögliche spätere Erweiterung erwähnt | Im aktiven `ats-mini/src` kein PSK31-Modul im Decoderbestand gefunden | **Kein aktiver Decoder in beiden Zielbeständen bestätigt.** |

## Ergebnis für den Mini_OS-exklusiven Audit

**Zum jetzigen Quellstand wurde kein Decoder gefunden, der in Mini_OS vorhanden ist und in ATS Mini Dev vollständig fehlt.**

Damit ergibt sich aktuell:
- [x] CW als gemeinsamer Decoder/Migrationskandidat identifiziert.
- [x] FT8/FT4 als gemeinsamer Decoder/Migrationskandidat identifiziert.
- [x] RTTY als gemeinsamer Decoder/Migrationskandidat identifiziert.
- [x] NAVTEX und WEFAX als ATS-only-Bestand identifiziert; sie sind keine Mini_OS-exklusiven Auditkandidaten.
- [x] SSTV und PSK31 nicht fälschlich als aktive Decoder gezählt; die Mini_OS-Portierungsnotiz nennt sie nur als mögliche spätere Erweiterungen.
- [x] Im geprüften Mini_OS-Quellbaum aktuell keine Mini_OS-exklusive Decoderimplementierung festgestellt.
- [ ] Beim späteren Datei-für-Datei-Mapping aktive ATS-CW-Backend-Verknüpfung und vollständige Modulabhängigkeiten bestätigen.
- [ ] RTTY-Service-/Audiointegration für Mini_OS gegenüberstellen.
- [ ] Nach Migration alle übernommenen Decoder auf Mini_OS-Hardware- und Audio-Bus-Integration prüfen.

## Konsequenz für die laufende Stabilitätsinventur

Die Decoder-Altimplementierungen CW, FTX und RTTY werden nicht weiter als eigenständige Reparaturprojekte analysiert. Ebenso werden die bereits portierten Decoder-Worker-Lifecycles und der AudioCapture-Lifecycle in der aktuellen Optimierungsphase nicht verändert. Die Phase-1-Arbeit konzentriert sich ausschließlich auf die übrigen Mini_OS-Services, Worker, globale Ressourcen, Bibliotheks-/Treiber-Nebenwirkungen und Boot-Lifecycle.

Besondere Klarstellung: Der zuvor dokumentierte FM-Audio-FFT-Stackbedarf gehört zum separaten `FmAudioFftService` und wird durch die Decoder-Migration nicht automatisch beseitigt. Dieser Punkt bleibt Teil der Mini_OS-Stabilitätsinventur.

## Quellpfade der Bestandsaufnahme

### Mini_OS – `dev/first-build-preparation`
- `firmware/ats-mini-os/src/cw/CwDecoder.h`
- `firmware/ats-mini-os/src/cw/CwDecoderService.cpp`
- `firmware/ats-mini-os/src/cw/CwDecoderService.h`
- `firmware/ats-mini-os/src/digital/ftx/FtxDecoder.cpp`
- `firmware/ats-mini-os/src/digital/ftx/FtxDecoder.h`
- `firmware/ats-mini-os/src/digital/ftx/FtxDecoderService.cpp`
- `firmware/ats-mini-os/src/digital/ftx/FtxDecoderService.h`
- `firmware/ats-mini-os/src/digital/rtty/RttyDecoder.cpp`
- `firmware/ats-mini-os/src/digital/rtty/RttyDecoder.h`

### ATS Mini Dev – `development`
- `ats-mini/src/cw/CwDecoderService.cpp/.h`
- `ats-mini/src/cw/NewCWDecoder.cpp/.h`
- `ats-mini/src/cw/NewCWCapture.cpp/.h`
- `ats-mini/src/ftx/FtxDecoder.cpp/.h`
- `ats-mini/src/ftx/FtxDecoderService.cpp/.h`
- `ats-mini/src/rtty/RttyDecoder.cpp/.h`
- `ats-mini/src/rtty/RttyService.cpp/.h`
- `ats-mini/src/navtex/NavtexDecoder.cpp/.h`
- `ats-mini/src/navtex/NavtexService.cpp/.h`
- `ats-mini/src/wefax/WefaxDecoder.cpp/.h`
- `ats-mini/src/wefax/WefaxService.cpp/.h`
- Die experimentelle FT8-Engine unter `ats-mini/src/ftx/experimental/` ist ausdrücklich Teil des FT8-Portauftrags. Die getrennte `experimental/ft8_amberwave`-Versuchsablage und `reference/amberwave` bleiben nur Referenzmaterial, solange sie nicht vom aktiven FTX-Pfad verwendet werden.

**Arbeitsgrenzen:** Nur Dokumentation geändert. Keine Firmware-Codeänderung, kein Build, keine GitHub Actions, kein Flash.


## Nutzerentscheidung – vollständiger FT8-Port zuerst (2026-12-21)

- [x] Beide aktiven ATS-FT8-Engines identifiziert: Original (`FtxDecoder`) und Experimental/Amberwave (`ExperimentalFtxDecoder`).
- [x] ATS-Hauptoberfläche (`FtxUi`) und Amberwave-Layout (`AmberwaveFtxUi`/`AmberwaveFtxLayout`) als Portumfang aufgenommen.
- [x] Die 68 Dateien unter `ats-mini/src/ftx/` abgeglichen: 53 sind byte-identisch, 5 sind gezielt für Mini_OS angepasst, 10 UI-Dateien liegen als Referenzkopien vor und warten auf aktive Canvas-/Input-Integration.
- [x] Integrationsunterschied festgestellt: ATS-UI verwendet globale Header/APIs (`Common.h`, `Menu.h`, `Storage.h`, `MultiSpectrumCapture.h`, `Themes.h`, `Utils.h`), die im Mini_OS-Quellbaum nicht vorhanden sind. UI wird deshalb funktional und visuell auf Mini_OS-APIs adaptiert, nicht blind kopiert.
- [x] Beide Decoder-Engines samt DSP-Unterbauten und Service in den aktiven Mini_OS-Baum portiert; Hardwareprüfung offen.
- [x] Monitor-Allokationen über Memory-Bridge an MemoryManager angebunden; Offline-/Laufzeitbilanz noch zu prüfen.
- [ ] Beide ATS-UI-Designs in Mini_OS integrieren (Referenzdateien vorhanden; Integrationsplan `docs/FT8_UI_INTEGRATION.md`).
- [ ] Alte Mini_OS-FTX-Implementierung erst nach vollständigem Port entfernen.

**Detailliertes Datei-Mapping:** `docs/FT8_PORT_STATUS.md`.


## UI-Integrationsanalyse (2026-12-21)

- [x] ATS-Haupt-UI und Amberwave-UI als getrennte Präsentationspfade bestätigt; beide nutzen denselben Decoder-Service.
- [x] Zehn UI-Dateien im Referenzbereich des Mini_OS-Repositories nachgewiesen; keine davon wird derzeit als aktive Firmware-Datei behandelt.
- [x] Abhängigkeiten auf ATS-Globals und fehlende Subsysteme erfasst.
- [x] Integrationsplan mit Canvas-, Encoder-, Settings- und Lifecycle-Grenzen angelegt (`docs/FT8_UI_INTEGRATION.md`).
- [ ] UI-Dateien auf Mini_OS-APIs adaptieren und beide Ansichten auswählbar machen.


## Verbindliche Nutzerentscheidung – alle ATS-Decoder vollständig übernehmen (2026-12-21)

- [x] Nicht nur Decoder-Kerne: Funktionen, Verarbeitung, Audio-/Signalpfade, Worker/Lifecycle, Fehlerbehandlung, Menüs, Anzeigen, Design, UI und Layout gehören zum Portumfang.
- [x] Vollständige aktive ATS-Decoderliste als Ziel festgelegt: FT8/FT4, CW, RTTY, NAVTEX und WEFAX.
- [x] FT8/FT4 ist bereits teilweise portiert und dient als bestehendes Migrationsmuster; beide Engines und beide UI-Designs müssen vollständig abgeschlossen werden.
- [ ] CW vollständig übernehmen und erst danach den alten Mini_OS-CW-Decoder entfernen.
- [ ] RTTY vollständig übernehmen und erst danach den alten Mini_OS-RTTY-Decoder entfernen.
- [ ] NAVTEX als vollständigen neuen Decoder inklusive UI/Service integrieren.
- [ ] WEFAX als vollständigen neuen Decoder inklusive UI/Service integrieren.
- [ ] Für jeden Port ATS-Dateien und Abhängigkeiten mit Blob-SHAs erfassen; Abweichungen ausschließlich in der Mini_OS-Integrationsschicht dokumentieren.
- [ ] ATS-Verhalten und visuelle Gestaltung in Mini_OS erhalten; eine vereinfachte oder funktional reduzierte UI ist nicht ausreichend.
- [ ] Keine alten/neuen Parallelpfade oder Fallbacks. Alte Implementierungen erst nach vollständiger Integration, Referenzprüfung und Entfernen aller Aufrufpfade löschen.
- [ ] Einheitliche Laufzeitdiagnostik für alle Decoder ergänzen, ohne zeitkritische DSP-/Waterfall-Schleifen zu belasten.
- [ ] Nutzer-Build und Hardwaretest je Portpaket abwarten; keine Builds/Actions durch den Assistenten.

**Reihenfolge:** FT8/FT4 samt UI abschließen → CW → RTTY → NAVTEX → WEFAX.
