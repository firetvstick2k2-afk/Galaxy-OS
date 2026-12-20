# Decoder-Matrix – Mini_OS und ATS Mini Dev

**Stand:** 2026-12-21  
**Zielprojekt:** `firetvstick2k2-afk/Mini_OS`, Branch `dev/first-build-preparation`  
**Referenzprojekt:** `firetvstick2k2-afk/ats-mini-dev`, Branch `development`  
**Zweck:** Decoder-Bestand vergleichen und den Analyseumfang gemäß Nutzerentscheidung festlegen.

## Verbindliche Regel

- Decoder, die ATS Mini Dev bereits enthält, werden später möglichst vollständig aus ATS Mini Dev nach Mini_OS übernommen. Die alte Mini_OS-Implementierung wird nicht weiter tiefgehend als Reparaturziel analysiert.
- Decoder, die nur Mini_OS enthält, bleiben im Stabilitätsaudit und müssen vollständig auf Speicher, Stack, Heap/PSRAM, Tasks, Synchronisation und Ressourcen-Lifecycle geprüft werden.
- Nach der Migration werden alle übernommenen Decoder im Mini_OS-Integrationskontext geprüft. Das umfasst insbesondere Audioquelle/Fan-out, Hardwaregrenzen, Task-Lifecycle und Speicherverhalten.
- Keine parallele alte/neue Decoderimplementierung und kein Fallback auf den alten Mini_OS-Decoder.
- „1:1“ bezieht sich auf die ATS-Decoderlogik und deren zugehörige Lifecycle-/Ressourcenverwaltung. Notwendige Anpassungen an Mini_OS-Hardware, Audio-Bus, APIs und UI werden als Integrationsänderungen separat dokumentiert.

## Bestandsmatrix

| Decoder / Funktion | Mini_OS – aktueller Quellbestand | ATS Mini Dev – aktueller Quellbestand | Einordnung |
|---|---|---|---|
| CW | `src/cw/CwDecoder.h`, `src/cw/CwDecoderService.cpp/.h` | `ats-mini/src/cw/CwDecoderService.cpp/.h`, `NewCWDecoder.cpp/.h`, `NewCWCapture.cpp/.h`, CW-UI | **Gemeinsam – Migration vorgesehen.** Die konkrete aktive ATS-CW-Backend-Verknüpfung wird beim Datei-Mapping verifiziert. |
| FT8 / FT4 (FTX) | `src/digital/ftx/FtxDecoder.cpp/.h`, `FtxDecoderService.cpp/.h`, eingebettete `ft8_lib` | `ats-mini/src/ftx/FtxDecoder.cpp/.h`, `FtxDecoderService.cpp/.h`, `ft8_lib` | **Gemeinsam – Migration vorgesehen.** Alte Mini_OS-FTX-Speicher-/Worker-Detailanalyse wird nicht weiter vertieft. |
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

Die Decoder-Altimplementierungen CW, FTX und RTTY werden nicht weiter als eigenständige Reparaturprojekte analysiert. Die bereits dokumentierten Befunde bleiben als Migrationshinweise erhalten. Die Phase-1-Arbeit konzentriert sich wieder auf die übrigen Mini_OS-Services, Worker, globale Ressourcen, Bibliotheks-/Treiber-Nebenwirkungen und Boot-Lifecycle.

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
- Experimentelle FT8-Dateien und `reference/amberwave` sind nicht automatisch Teil des aktiven Decoderbestands.

**Arbeitsgrenzen:** Nur Dokumentation geändert. Keine Firmware-Codeänderung, kein Build, keine GitHub Actions, kein Flash.
