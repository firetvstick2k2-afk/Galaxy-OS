# FT8/FTX Port – ATS Mini Dev nach Mini_OS

**Ziel:** `firetvstick2k2-afk/Mini_OS` – Branch `dev/first-build-preparation`  
**Referenz:** `firetvstick2k2-afk/ats-mini-dev` – Branch `development`  
**Referenz-Commit bei Inventur:** `f018c5181657a5199d897a88bc505a9ba48509d3`  
**Mini_OS-Commit bei Inventur:** `50e1e75b79db5789398ccd8cb93734d881eb661a`  
**Status:** Beide Decoder-Kerne und DSP-Unterbauten sind im aktiven Mini_OS-Baum; UI-Referenzdateien sind gespiegelt, UI-Adaption steht noch aus.

## Umfang richtig abgegrenzt

ATS Mini Dev enthält im aktiven `ats-mini/src/ftx/` zwei auswählbare Decoder-Engines:

1. **Original FTX engine** – `FtxDecoder.cpp/.h`, basiert auf `ft8_lib`.
2. **Experimental/Amberwave engine** – `experimental/ExperimentalFtxDecoder.cpp/.h`, mit eigenem Monitor, FFT und FT8-Decoder-Unterbau.

FT8 und FT4 sind dabei die Betriebsarten der Engines; sie sind nicht die zwei Engines. Der gemeinsame `FtxDecoderService` verwaltet Auswahl, Audio-Queue, Slot-Synchronisierung, Worker und Ressourcen-Lifecycle.

Zusätzlich gehören zum vollständigen ATS-FTX-Erlebnis zwei Präsentationspfade:
- `FtxUi.cpp/.h`: Haupt-FTX-Oberfläche.
- `AmberwaveFtxUi.cpp/.h`, `AmberwaveFtxLayout.cpp/.h`, `AmberwaveFtxPresentation.h`, `AmberwaveFtxFlags.cpp/.h`, `Ft8MapBits.h`: Amberwave-Ansicht mit Flaggen-/Karten-/Layoutdarstellung.

Beide Designs sind Portumfang. Sie dürfen nicht mit zwei unabhängigen DSP-Engines verwechselt werden.

## Datei-Inventur

Im ATS-FTX-Ordner wurden **68 Dateien** gefunden (Abgleich mit aktivem Mini_OS-Zielpfad nach dem Decoder-Port):
- **38** im Mini_OS-Zielpfad fehlend (ADD),
- **26** byte-identisch (IDENTICAL),
- **4** bestehende Mini_OS-Dateien mit anderem Blob-SHA (REPLACE).

| ATS Mini Dev Quelle | ATS Blob-SHA | Mini_OS Zielpfad | Inventur |
|---|---|---|---|
| `ats-mini/src/ftx/AmberwaveFtxFlags.cpp` | `922b4a6e3956c865d1058910817eb1368243ea34` | `firmware/ats-mini-os/src/digital/ftx/AmberwaveFtxFlags.cpp` | ADD |
| `ats-mini/src/ftx/AmberwaveFtxFlags.h` | `16108303297b9fa77607c96f37faa386d076a143` | `firmware/ats-mini-os/src/digital/ftx/AmberwaveFtxFlags.h` | ADD |
| `ats-mini/src/ftx/AmberwaveFtxLayout.cpp` | `030fbfc25cad265c70f5b436bbb7b9f5c3276684` | `firmware/ats-mini-os/src/digital/ftx/AmberwaveFtxLayout.cpp` | ADD |
| `ats-mini/src/ftx/AmberwaveFtxLayout.h` | `b36673582cec403e81ebe78e5735a6b8d550ba8d` | `firmware/ats-mini-os/src/digital/ftx/AmberwaveFtxLayout.h` | ADD |
| `ats-mini/src/ftx/AmberwaveFtxPresentation.h` | `a46068a1ee66c9d6e44c6a86a54368ccd2337d08` | `firmware/ats-mini-os/src/digital/ftx/AmberwaveFtxPresentation.h` | ADD |
| `ats-mini/src/ftx/AmberwaveFtxUi.cpp` | `582f174e69da6b84aa8f114cb56020f90dda18c1` | `firmware/ats-mini-os/src/digital/ftx/AmberwaveFtxUi.cpp` | ADD |
| `ats-mini/src/ftx/AmberwaveFtxUi.h` | `1101447c3ba196331cb428d10bd654511f077daa` | `firmware/ats-mini-os/src/digital/ftx/AmberwaveFtxUi.h` | ADD |
| `ats-mini/src/ftx/Ft8MapBits.h` | `1797f8d81d4b54aec3de02c81460ca2b6159e894` | `firmware/ats-mini-os/src/digital/ftx/Ft8MapBits.h` | ADD |
| `ats-mini/src/ftx/FtxDecoder.cpp` | `98ea7cb20eca6499f523de6f94620600d1b94e7b` | `firmware/ats-mini-os/src/digital/ftx/FtxDecoder.cpp` | REPLACE |
| `ats-mini/src/ftx/FtxDecoder.h` | `6d9d5fcc2b508645bdc6355f976ccbc463c55746` | `firmware/ats-mini-os/src/digital/ftx/FtxDecoder.h` | REPLACE |
| `ats-mini/src/ftx/FtxDecoderService.cpp` | `ed1ab162eee3b5f9add395433918ea8caf068851` | `firmware/ats-mini-os/src/digital/ftx/FtxDecoderService.cpp` | REPLACE |
| `ats-mini/src/ftx/FtxDecoderService.h` | `5d0f87cb136d8ddc26ebf53967e4cc6ac1c8643c` | `firmware/ats-mini-os/src/digital/ftx/FtxDecoderService.h` | REPLACE |
| `ats-mini/src/ftx/FtxDiagnostics.h` | `9129049a485eb671f5faf2bd23b24ed6d707f9dc` | `firmware/ats-mini-os/src/digital/ftx/FtxDiagnostics.h` | ADD |
| `ats-mini/src/ftx/FtxUi.cpp` | `605e43f097cf52361143dd87d5d53f687678d7d8` | `firmware/ats-mini-os/src/digital/ftx/FtxUi.cpp` | ADD |
| `ats-mini/src/ftx/FtxUi.h` | `160caa373d9c8a7433be98b6c6d8d0725453c918` | `firmware/ats-mini-os/src/digital/ftx/FtxUi.h` | ADD |
| `ats-mini/src/ftx/experimental/ExperimentalFtxDecoder.cpp` | `a07128de2f16b9e23623ca2b355444fe5127a622` | `firmware/ats-mini-os/src/digital/ftx/experimental/ExperimentalFtxDecoder.cpp` | ADD |
| `ats-mini/src/ftx/experimental/ExperimentalFtxDecoder.h` | `238993ef665a2898aae010cc84015fa59f9674ad` | `firmware/ats-mini-os/src/digital/ftx/experimental/ExperimentalFtxDecoder.h` | ADD |
| `ats-mini/src/ftx/experimental/ExperimentalSymbols.h` | `c4cb16dae14f6ec2664bbfc2f4f678f7ae86aa56` | `firmware/ats-mini-os/src/digital/ftx/experimental/ExperimentalSymbols.h` | ADD |
| `ats-mini/src/ftx/experimental/common/ExperimentalMonitor.cpp` | `4655b03aabc644ca3986a07fe90a378ad4c0f570` | `firmware/ats-mini-os/src/digital/ftx/experimental/common/ExperimentalMonitor.cpp` | ADD |
| `ats-mini/src/ftx/experimental/common/ExperimentalMonitor.h` | `98ef78e714ff8050bc9416247b05794cd049bc1b` | `firmware/ats-mini-os/src/digital/ftx/experimental/common/ExperimentalMonitor.h` | ADD |
| `ats-mini/src/ftx/experimental/common/common.h` | `fc2a2f90850dd15a54a564f892fc3cc4e140bcba` | `firmware/ats-mini-os/src/digital/ftx/experimental/common/common.h` | ADD |
| `ats-mini/src/ftx/experimental/fft/_kiss_fft_guts.h` | `c57f132610f818e0a5786c6c596913243738015b` | `firmware/ats-mini-os/src/digital/ftx/experimental/fft/_kiss_fft_guts.h` | ADD |
| `ats-mini/src/ftx/experimental/fft/kiss_fft.c` | `9511e8e7a1061ef44e121113f8977f81f661a4eb` | `firmware/ats-mini-os/src/digital/ftx/experimental/fft/kiss_fft.c` | ADD |
| `ats-mini/src/ftx/experimental/fft/kiss_fft.h` | `4c15a89dca3142cc4553dc5f55b74c0c93bd3783` | `firmware/ats-mini-os/src/digital/ftx/experimental/fft/kiss_fft.h` | ADD |
| `ats-mini/src/ftx/experimental/fft/kiss_fft960_tables.h` | `2d9cf5353ec242c55a0cb508a8ecc9616c81d343` | `firmware/ats-mini-os/src/digital/ftx/experimental/fft/kiss_fft960_tables.h` | ADD |
| `ats-mini/src/ftx/experimental/fft/kiss_fftr.c` | `9d5a63901492c2163b52b6ed9df771ef0326dbf5` | `firmware/ats-mini-os/src/digital/ftx/experimental/fft/kiss_fftr.c` | ADD |
| `ats-mini/src/ftx/experimental/fft/kiss_fftr.h` | `57ce644645f44f26045d1536040d6650260197b2` | `firmware/ats-mini-os/src/digital/ftx/experimental/fft/kiss_fftr.h` | ADD |
| `ats-mini/src/ftx/experimental/ft8/constants.c` | `7748f1b79e8ab99ffde226da1c251873c39fdad4` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/constants.c` | ADD |
| `ats-mini/src/ftx/experimental/ft8/constants.h` | `2cdc8c894bdb622227566c0e1ee9bfd0757c5a44` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/constants.h` | ADD |
| `ats-mini/src/ftx/experimental/ft8/crc.c` | `35c2feb8db27d4125659fc660cc87b8b1b33ea61` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/crc.c` | ADD |
| `ats-mini/src/ftx/experimental/ft8/crc.h` | `c8d4894212c495f8bbba14079fe0163927b9fe3e` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/crc.h` | ADD |
| `ats-mini/src/ftx/experimental/ft8/debug.h` | `54e06b48fc924dffdb0a42a4203d6c0ecc9dd497` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/debug.h` | ADD |
| `ats-mini/src/ftx/experimental/ft8/decode.c` | `65eed1ce527763b588a7c9e8811c759e4fcf9dcf` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/decode.c` | ADD |
| `ats-mini/src/ftx/experimental/ft8/decode.h` | `a1bdd4296963c20fbd542e23624e47491f3d310c` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/decode.h` | ADD |
| `ats-mini/src/ftx/experimental/ft8/encode.c` | `1e01c2f9584f6b3921515395908022ebc41f8ba3` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/encode.c` | ADD |
| `ats-mini/src/ftx/experimental/ft8/encode.h` | `1b78019ee2231d339a1efbb0b36df69b46bc114c` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/encode.h` | ADD |
| `ats-mini/src/ftx/experimental/ft8/ldpc.c` | `d2d0cf002e1812f8c17d6046442ca4a71b51a03c` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/ldpc.c` | ADD |
| `ats-mini/src/ftx/experimental/ft8/ldpc.h` | `ac570d2392ad84f7dd1544f77e33be5d0221fe6a` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/ldpc.h` | ADD |
| `ats-mini/src/ftx/experimental/ft8/message.c` | `781b2cc0e7ce2ed1851724535556b2bb6e8b39af` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/message.c` | ADD |
| `ats-mini/src/ftx/experimental/ft8/message.h` | `804cc24cf6c28567a8033f15ff159eecf3d8780e` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/message.h` | ADD |
| `ats-mini/src/ftx/experimental/ft8/text.c` | `1ecaaec2ae78442c035d5c4d277b7b493ad9641e` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/text.c` | ADD |
| `ats-mini/src/ftx/experimental/ft8/text.h` | `4d2b184db189897977e8619e30311cf2339ceda3` | `firmware/ats-mini-os/src/digital/ftx/experimental/ft8/text.h` | ADD |
| `ats-mini/src/ftx/ft8_lib/LICENSE` | `7fb6a380c0555ca96e30147a6d718d7e3709c7fe` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/LICENSE` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/common/common.h` | `fc2a2f90850dd15a54a564f892fc3cc4e140bcba` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/common/common.h` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/common/monitor.c` | `521f38b793e08bcadf0573736c76d73c1c270ffc` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/common/monitor.c` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/common/monitor.h` | `719a9e9d1b7d23bc62f7c21ea0f2aaaad4748265` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/common/monitor.h` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/fft/COPYING` | `43b8071bd40cd92e3a8839f60b51980ad2ab757c` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/fft/COPYING` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/fft/LICENSE-BSD-3-Clause.txt` | `7b53fa52d9a5df4d78704516ab05414240a5249a` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/fft/LICENSE-BSD-3-Clause.txt` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/fft/_kiss_fft_guts.h` | `bf5d53c7100f008f83ee50f992f1dc6f5cce4ccf` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/fft/_kiss_fft_guts.h` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/fft/kiss_fft.c` | `af2f695d8de658be900e154ec65144a650c15f77` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/fft/kiss_fft.c` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/fft/kiss_fft.h` | `45c3a6a5b2de483cdb649fa5734aab5933a38f39` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/fft/kiss_fft.h` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/fft/kiss_fftr.c` | `8102132c0efd0fa36da7eb4a8df90ad68128a108` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/fft/kiss_fftr.c` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/fft/kiss_fftr.h` | `588948d30b71e1f9c622339b9c4f1c5a06c36546` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/fft/kiss_fftr.h` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/constants.c` | `330342a9cf89bf9e059a46afe569edc8802d395b` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/constants.c` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/constants.h` | `eb50fca087790de7b8906a4c38877dfe7148394b` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/constants.h` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/crc.c` | `72a4c8968fca1434deeca118c55a05aa4b317777` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/crc.c` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/crc.h` | `f9bc7e0da9e3887358ace534145f924423ec8717` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/crc.h` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/debug.h` | `49226655d3810fdb827fcd4e8c7ac2c73222c503` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/debug.h` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/decode.c` | `efb1718d5ad4fc2a9db38ba58e399a6a3da0696c` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/decode.c` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/decode.h` | `43cd37691e3f86ff17a48aa8091e1f38486dde10` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/decode.h` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/encode.c` | `33c249cd2c604342815836f90a3ccb77c882acdd` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/encode.c` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/encode.h` | `dd3712fe04444f03d7a0972d682defc12793ec76` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/encode.h` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/ldpc.c` | `539a1df2694d4bff143fc1d3ab2fda8c66ce8977` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/ldpc.c` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/ldpc.h` | `02f4a992a307e12c6c4a9d4ec8f658301a2af661` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/ldpc.h` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/message.c` | `59756360fcadb6a0609edc701b9e8b0a76d41bdc` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/message.c` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/message.h` | `a88a9c829854c018674e4c86f3f25cd402dbe9fe` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/message.h` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/text.c` | `e8b6101b0e868e883fc512cea79b9b742bf675d8` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/text.c` | IDENTICAL |
| `ats-mini/src/ftx/ft8_lib/ft8/text.h` | `d395d6978068f0b374c945ccf8a68d65b1f73dc1` | `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/text.h` | IDENTICAL |

## Gemeinsame Abhängigkeiten außerhalb des FTX-Ordners

| ATS-Datei | Mini_OS-Datei | Status / Entscheidung |
|---|---|---|
| `ats-mini/src/audio/AudioCaptureService.cpp` | `firmware/ats-mini-os/src/audio/AudioCaptureService.cpp` | ATS-Version startet Sampler erst bei Subscriber und beendet ihn kooperativ ohne Subscriber; Lifecycle-Mutex synchronisiert Stop/Neustart. Portkandidat, bestehende API bleibt erhalten. |
| `ats-mini/src/audio/AudioCaptureService.h` | `firmware/ats-mini-os/src/audio/AudioCaptureService.h` | Ergänzt Lifecycle-Mutex/Task-Handle; gemeinsamer Service für weitere Decoder, daher gezielt testen. |
| `ats-mini/src/DecoderMenuUi.h` | Noch kein Mini_OS-Gegenstück | UI-Referenz; ATS-Version bindet `Common.h`/LovyanGFX ein, das Mini_OS nicht besitzt. Als Design-/Verhaltensvorlage adaptieren. |
| `ats-mini/src/DecoderPageLayout.h`, `DecoderSpectrum.h`, `Layout-Decoder.cpp` | Noch kein direktes Gegenstück | Gemeinsame Decoder-/Display-Helfer. Nur übernehmen, wenn die Mini_OS-UI diese Funktionen tatsächlich benötigt; nicht blind in den Build legen. |

## Integrationsunterschiede

Der aktuelle Mini_OS-Quellbaum besitzt nicht die ATS-Header `Common.h`, `Menu.h`, `Storage.h`, `MultiSpectrumCapture.h`, `Themes.h` und `Utils.h`. Die ATS-UI-Dateien können deshalb nicht einfach in den aktiven Mini_OS-Quellordner kopiert werden, ohne den Build zu brechen.

Das ist kein Grund, Design oder Funktionen wegzulassen: Die zehn ATS-UI-Dateien liegen bereits als verbindliche Referenzkopien unter `firmware/ats-mini-os/reference/ats-mini-dev/ftx/`; sie sind aber noch nicht im aktiven `src/digital/ftx/`-Buildpfad. Die Integrationsdetails stehen in `docs/FT8_UI_INTEGRATION.md`. Sie werden auf Mini_OS-`DisplayDriver`, `RadioSnapshot`, `EncoderInput`, `SettingsStore` und die vorhandene Storage-/Theme-API adaptiert. Decoderlogik bleibt dabei unverändert; jede notwendige Integrationsabweichung wird separat protokolliert.

## Memory-Balance – verbindliche Portregeln

- Original- und Experimental-Monitor müssen ihre tatsächlichen Heap-/PSRAM-Allokationen und Freigaben nachvollziehbar melden.
- PSRAM-only-Puffer behalten ihre Capability-Vorgabe; kein stiller interner-RAM-Fallback.
- Der optionale Offline-Sync-Puffer wird in das vorhandene `MemoryManager`-Tracking eingebunden, ohne seine PSRAM-Policy zu ändern.
- Worker-Queue, Itemgröße, Task-Stack, Task-Priorität, Core-Affinität und Stack-High-Water-Mark werden protokolliert.
- Der ATS-Worker-Stack beträgt 16 KiB, da ATS den ursprünglichen 8-KiB-Stack im LDPC/Kandidaten-Decodierpfad als zu klein dokumentiert. Nicht verkleinern, bevor echte HWM-Messungen dies rechtfertigen.
- Worker, Queue, Mutexes und Completion-Semaphore erst freigeben, nachdem der Worker sein Ende bestätigt hat. Bei Stop-Timeout Ressourcen sicher behalten.
- AudioCapture-Sampler darf erst enden, wenn keine Subscriber mehr registriert sind; Start/Stop muss gegen paralleles Subscribe synchronisiert bleiben.
- Beide Engines werden nicht gleichzeitig gestartet, außer die explizite ATS-Compare-Funktion verlangt dies und deren Mehrbedarf ist vermessen.

## Portierungsreihenfolge

- [x] ATS- und Mini_OS-Branches vor Inventur verifiziert.
- [x] Beide FT8-Engines identifiziert; Original und Experimental sind getrennte Decoder-Implementierungen.
- [x] Vollständige FTX-Dateiliste samt ATS Blob-SHAs und Zielpfaden erfasst.
- [x] Gemeinsame AudioCapture-Abhängigkeit und ATS-UI-Abhängigkeiten identifiziert.
- [x] DSP-/Engine-Kern beider Decoder und beide DSP-Unterbauten in den aktiven Mini_OS-Baum übernehmen; Tests vorhanden, Hardwareprüfung offen.
- [x] FTX-Service-/Worker-Lifecycle aus ATS übernommen und mit Mini_OS-Diagnostik verbunden; Laufzeitprüfung offen.
- [x] Beide Monitor-Allokationspfade über Memory-Bridge an MemoryManager-Tracking angebunden; Laufzeitbilanz offen.
- [ ] ATS-UI- und Amberwave-Design vollständig auf Mini_OS-Display/Input/Storage adaptieren (Referenzkopien liegen bereit; Canvas-basiertes Decoder-Menü ist als erster Baustein portiert).
- [ ] Menü-/Navigation-/Draw-/Tick-Integration in Mini_OS abschließen.
- [ ] Alte Mini_OS-FTX-Implementierung erst nach vollständiger Integration entfernen.
- [ ] Datei-für-Datei-SHA-Vergleich gegen ATS durchführen; Abweichungen nur für klar dokumentierte Mini_OS-Adapter zulassen.
- [ ] Nutzer-Build und FT8-Hardwaretest; erst danach als verifiziert markieren.

## Arbeitsregeln

- Vor jeder Zieldateiänderung vollständigen aktuellen Inhalt und Blob-SHA abrufen.
- Nur Branch `dev/first-build-preparation` ändern; ATS-Referenzbranch `development` bleibt unverändert.
- Keine Partition-/DualBoot-/FlashSize-Dateien ändern. `FlashSize=8M` bleibt wie bestätigt.
- Keine GitHub Actions, Builds oder Flash-Vorgänge durch den Assistenten starten.
- Jede abgeschlossene Teilgruppe, jede neue Idee, offene Arbeit und jeder Nutzer-Test wird in Markdown dokumentiert.

**Wichtig:** Decoder-Kerne sind portiert, aber die beiden vollständigen ATS-Oberflächen sind noch nicht aktiv integriert. Kein Build und kein Hardwaretest wurden vom Assistenten ausgeführt.


## UI-Analyse-Update (2026-12-21)

- [x] Korrektur der Datei-Inventur: Die zehn UI-Dateien liegen bereits unter `reference/ats-mini-dev/ftx/`; sie sind nur noch nicht aktiv in `src/digital/ftx/` integriert.
- [x] Mini_OS-DisplayDriver, EncoderInput, RadioSnapshot, SettingsStore und FTX-Service als Integrationspunkte ermittelt.
- [x] ATS-UI-Globals und fehlende ATS-Subsysteme dokumentiert; keine Dummy-Globals vorgesehen.
- [x] UI-Integrationsplan erstellt: `docs/FT8_UI_INTEGRATION.md`.
- [ ] Als nächstes Canvas-basiertes Decoder-Menü und Amberwave-Layout adaptieren.


## Erster aktiver UI-Baustein (2026-12-21)

- [x] `src/digital/ftx/DecoderMenuUi.h` Canvas-basiert portiert; ATS-Layout-/Farb-/Fontregeln übernommen.
- [ ] In FTX-Aktionsoverlay einhängen und Amberwave-Layout als nächsten Baustein adaptieren.


## Amberwave-Layout-Port (2026-12-21)

- [x] Amberwave Split-/Waterfall-/Log-/Map-Layout aktiv nach Mini_OS Canvas portiert.
- [x] Flaggen-Zeichenlogik und Callsign-Länderzuordnung aktiv portiert.
- [x] Weltkarten-Bitmap byte-identisch übernommen.
- [x] Menüseite 41 in DisplayDriver an Original-FTX-Ansicht und Amberwave-Ansichten angebunden.
- [x] Statischer Algorithmusvergleich: Waterfall-Pixelpfad und Flaggenzeichnung identisch nach Ersetzen des globalen `spr` durch Canvas.
- [ ] ATS-Amberwave-Actions-Overlay und QTH-Persistenz portieren.
- [ ] Hardwaremessung der Bildrate/Flüssigkeit; kein Assistenten-Build ausgeführt.


## Amberwave-Aktionslogik-Mapping (2026-12-21)

- [x] Vollständige ATS-Referenzdatei `AmberwaveFtxUi.cpp` geprüft (391 Zeilen; Start/Stop, QTH, FT8/FT4-Presets, Preview/Restore, Volume, View-Wechsel).
- [x] Vorhandene Mini_OS-Displayseiten 42–45 und `FtxUiState` identifiziert.
- [x] Actions-, Preset-, Volume- und QTH-Steuerung direkt in `ats-mini-os.ino` verdrahtet; ein separater `FtxUiController` ist bewusst nicht als eigenständige Klasse angelegt.
- [x] FT8-/FT4-Preset-Preview mit RadioCore-/BandManager-APIs sowie VFO-/BFO-Abbruch-Restore implementiert (Code-Commit `c3ebdd40dc4c5abcaefb77ce9018d484a9721847`).
- [x] QTH-Locator über SettingsStore laden und speichern.
- [ ] QTH-Validierung, schnelle Bedienfolgen und ungültige Eingaben vollständig gegen ATS prüfen.
- [ ] Start/Stop-Sequenz mit Netzwerk-/UTC-/Speakerzustand integrieren.
- [ ] Hardwaretest für Navigation und Restore-Verhalten.


## Status-Update – Amberwave Actions-Menü (21.12.2026)

Branch-Stand: `dev/first-build-preparation`, Commit `1bd93ae064c0df12f23f380fb856cad78cbe8acf`.

- [x] Seiten 42–45 (Actions, Presets, Volume, QTH) sind in den Sketch-Loop eingebunden.
- [x] Encoder-Navigation für Actions, FT8-/FT4-Presets, Volume und QTH ist verdrahtet.
- [x] Offline-Sync wird geladen/gespeichert.
- [x] QTH-Locator wird geladen/gespeichert.
- [x] FTX-Logging Start/Stop und periodisches Update integriert.
- [x] Ergebnisnavigation, Auto-Scroll, Clear, View-Wechsel und Decoder-Exit angebunden.
- [ ] ATS-Preset-Preview und VFO/BFO-Abbruch-Restore vervollständigen.
- [ ] Start-/Stop-Ablauf inklusive Wi-Fi/UTC und Audio-/Speakerzustand abgleichen.
- [ ] Vollständige Hardwarebedienung und Waterfall-Framezeit prüfen.

Kein Build, keine GitHub Actions und kein Flash durch den Assistenten.


## ATS-Preset-Preview und VFO/BFO-Restore – Implementierungsschritt (2026-12-21)

Ausgangsstand vor diesem Schritt: Mini_OS-Branch-HEAD `e6e1dd0dc361be8d24d023456ffefb9711e0e9e5`; ATS-Referenzbranch `development` bei `f018c5181657a5199d897a88bc505a9ba48509d3` (nur gelesen).

- [x] ATS-Referenzverhalten geprüft: 2-Sekunden-Preview nach Encoder-Ruhe, Preset-Frequenz/Modulation/Filter setzen, Klick übernimmt, Long-Press bricht ab.
- [x] Mini_OS-Originalzustand für Band, Modulation, Frequenz, BFO, Bandbreite und Step vor der Vorschau erfassen.
- [x] Bei Presetwechsel vor einer neuen Vorschau den ursprünglichen Radiozustand wiederherstellen.
- [x] Engstes passendes Mini_OS-Band wie im ATS-Prinzip wählen; bei Frequenzen ohne passendes Teilband auf ALL zurückfallen.
- [x] BFO für die FT8-/FT4-Presetvorschau auf 0 Hz setzen und beim Abbruch den vorherigen Wert wiederherstellen.
- [x] Klick übernimmt die ausgewählte Vorschau; Long-Press stellt den ursprünglichen VFO-/BFO-Zustand wieder her.
- [x] Vorschauzustand und Statusanzeige in FTX-Presetseite ergänzt.
- [ ] Nutzerseitiger Build und Hardwaretest von Preview, schnellem Drehen, Klick-Übernahme und Long-Press-Restore.

**Implementierungsgrenze:** Nur RadioCore-/BandManager-APIs und FTX-Menü-State verwendet. Keine Änderungen an Decoderkern, DSP, Waterfall-Renderpfad, Netzwerkstart/-stop oder Audioverstärker. Kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest durch den Assistenten.


**Code-Commit:** `c3ebdd40dc4c5abcaefb77ce9018d484a9721847` (FTX-Preset-Preview/VFO-Restore). Quellcode ist implementiert, aber nicht gebaut oder auf Hardware getestet.

## FTX-Start-/Stopp-Lifecycle und Audiozustand (2026-12-21)

- [x] ATS-Referenzverhalten aus der gespiegelten AmberwaveFtxUi.cpp geprüft: Netzwerkmodus vor netStop() merken, bei fehlgeschlagenem Start Netzwerk wieder initialisieren, beim Beenden Decoder stoppen und den vorherigen Speaker-Mute-/Amplifier-Zustand exakt wiederherstellen.
- [x] Mini_OS-WLANpfad geprüft: WifiClient::suspend() lässt mode_ unverändert; ensureStarted() wendet denselben gespeicherten Modus erneut an. SNTP wird im Hauptloop bei fehlender WLAN-Verbindung gestoppt und nach wiederhergestellter Verbindung erneut gestartet. Die gültige Systemzeit bleibt dabei erhalten.
- [x] FTX-Worker-Rollback ergänzt: Wenn Engine-/Offline-Pufferinitialisierung oder Audio-Subscriber-Registrierung nach dem Workerstart fehlschlägt, ruft FtxDecoderService::enter() jetzt selbst exit() auf und gibt Worker, Queue, Mutexes und Semaphore nach bestätigtem Workerende frei.
- [x] Tuner-Audioausgabe als expliziten Zustand über TunerDriver und RadioCore verfügbar gemacht: GPIO 3 (Mute, aktiv HIGH) und GPIO 10 (Amplifier Enable, aktiv HIGH).
- [x] Beim erfolgreichen FTX-Start den vorherigen Amplifier-/Mute-Zustand erfassen; Amplifier während der Sitzung aktivieren, aber die vorherige Hörbarkeit respektieren.
- [x] Beim regulären FTX-Ende zuerst den Decoder-Worker geordnet beenden und erst danach den exakten Audioausgabezustand und den zuvor aktiven WLAN-Modus wiederherstellen.
- [x] Alle FTX-Startpfade auf die gemeinsame Session-Funktion umgestellt: Presetstart, direkte FT8-/FT4-Auswahl und erneuter Start beim Umschalten des Offline-Sync.
- [x] FTX-Presetstart meldet einen fehlgeschlagenen Start jetzt tatsächlich als fehlgeschlagen; die UI übernimmt die Vorschau nicht und bleibt auf der Auswahlseite.
- [ ] Nutzerseitiger Build und Hardwaretest: Lautsprecher vorher aktiv/stumm, Amplifier vorher an/aus, FTX-Start/Stop und Rückkehrzustand prüfen.
- [ ] WLAN-Modi OFF, AP_ONLY, AP_CONNECT, CONNECT und SYNC_ONLY jeweils vor/nach FTX prüfen; die tatsächliche Wiederverbindung bleibt asynchron und muss am Gerät beobachtet werden.
- [ ] SNTP Stop/Resume sowie FT8/FT4-Start mit gültiger UTC-Zeit und FT8-Offline-Sync ohne UTC am Gerät prüfen.
- [ ] Fehlerpfade (Engine-Init, PSRAM-Allokation, Subscriber-Registrierung) sowie wiederholtes Starten/Stoppen und Offline-Sync-Umschalten testen.
- [x] News-/Weather-Worker werden von WifiClient::suspend() kooperativ beendet und nach WLAN-Resume bei Bedarf neu gestartet; Runtimeprüfung bleibt offen.
- [ ] Speaker-Zustand während einer laufenden Preset-Preview (kurzzeitig hörbar schalten und danach zurücksetzen) ist noch nicht portiert; die neue Zustands-API schafft dafür die Grundlage.

**Sicherheitsgrenze:** Keine Änderung an Decoderalgorithmen, DSP, Waterfall-Renderpfad, Frequenz-/Timingparametern, Radio-Pins oder Netzwerkzugangsdaten. Kein Build, keine GitHub Actions, kein Flash und kein Hardwaretest durch den Assistenten.

## Ergänzung – Datenworker beim FTX-WLAN-Suspend (2026-12-21)

- [x] WifiClient::suspend() fordert jetzt auch News- und Weather-Worker zum kooperativen Beenden auf.
- [x] Die Worker geben ihre Task-Stacks nach Rückkehr aus dem laufenden Netzwerkvorgang frei; beim WLAN-Resume werden benötigte Worker neu gestartet.
- [ ] Am Gerät prüfen, dass News-/Weather-Daten nach FTX-Ende wieder aktualisiert werden und die letzten Snapshots während FTX erhalten bleiben.
