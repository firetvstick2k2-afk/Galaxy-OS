# Mini_OS recursive firmware source inventory

**Repository:** `firetvstick2k2-afk/Mini_OS`  
**Branch:** `dev/first-build-preparation`  
**Commit inspected:** `eedfbe1291b8a90da96c07947f7c6ebca788c849`  
**Git tree:** `eedfbe1291b8a90da96c07947f7c6ebca788c849`  
**Tree response:** complete (`truncated=false`)  
**Inventory date:** 2026-12-21

## Scope and result

- [x] Recursive Git tree retrieved for the exact branch commit.
- [x] Tree completeness checked: GitHub returned `truncated=false`.
- [x] All firmware source/header translation units and headers under `firmware/ats-mini-os/` enumerated.
- [x] Every listed path paired with its current Git blob SHA.
- [x] Existing subsystem audit documents cross-checked against the current source layout.
- [x] No newly added firmware source path was found outside the documented `firmware/ats-mini-os/` source structure in this inspected commit.
- [ ] This tree inventory does not prove which conditional code is compiled or executed; that requires the exact generated build configuration, link map, or runtime inspection.
- [ ] Indirect library/framework behavior and runtime task/heap measurements remain separate Phase-1 items.

**Counts:** 223 total tree entries; 173 files; 115 firmware source/header files in scope.

## Complete source/header path inventory

### Sketch root (1)

- `firmware/ats-mini-os/ats-mini-os.ino` — blob `688820a6686f8d09967bdab81a30ea33bad00dbb`

### src/audio (4)

- `firmware/ats-mini-os/src/audio/AudioCaptureService.cpp` — blob `a834fcfeb0e4c7f0a52e9f5d1617319279175101`
- `firmware/ats-mini-os/src/audio/AudioCaptureService.h` — blob `37bf6a709ca096aa341fdc0701c9f34bb4b2cac0`
- `firmware/ats-mini-os/src/audio/FmAudioFftService.cpp` — blob `276df868f2f9696e4011f79cae6b19498eefdf3f`
- `firmware/ats-mini-os/src/audio/FmAudioFftService.h` — blob `5355bedb049f1eab7b808a4afe13ca0fcb3c46db`

### src/cw (3)

- `firmware/ats-mini-os/src/cw/CwDecoder.h` — blob `924bc6c6c38bf6eaa9eccc738b159b921cac7ab6`
- `firmware/ats-mini-os/src/cw/CwDecoderService.cpp` — blob `8a2c29ae72cf38473fe214bd5a26d2fce9093dc9`
- `firmware/ats-mini-os/src/cw/CwDecoderService.h` — blob `30af4436dc8ef5705db17d9848014885b2886b73`

### src/digital (29)

- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/common/common.h` — blob `fc2a2f90850dd15a54a564f892fc3cc4e140bcba`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/common/monitor.c` — blob `521f38b793e08bcadf0573736c76d73c1c270ffc`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/common/monitor.h` — blob `719a9e9d1b7d23bc62f7c21ea0f2aaaad4748265`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/fft/_kiss_fft_guts.h` — blob `bf5d53c7100f008f83ee50f992f1dc6f5cce4ccf`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/fft/kiss_fft.c` — blob `af2f695d8de658be900e154ec65144a650c15f77`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/fft/kiss_fft.h` — blob `45c3a6a5b2de483cdb649fa5734aab5933a38f39`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/fft/kiss_fftr.c` — blob `8102132c0efd0fa36da7eb4a8df90ad68128a108`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/fft/kiss_fftr.h` — blob `588948d30b71e1f9c622339b9c4f1c5a06c36546`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/constants.c` — blob `330342a9cf89bf9e059a46afe569edc8802d395b`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/constants.h` — blob `eb50fca087790de7b8906a4c38877dfe7148394b`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/crc.c` — blob `72a4c8968fca1434deeca118c55a05aa4b317777`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/crc.h` — blob `f9bc7e0da9e3887358ace534145f924423ec8717`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/debug.h` — blob `49226655d3810fdb827fcd4e8c7ac2c73222c503`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/decode.c` — blob `efb1718d5ad4fc2a9db38ba58e399a6a3da0696c`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/decode.h` — blob `43cd37691e3f86ff17a48aa8091e1f38486dde10`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/encode.c` — blob `33c249cd2c604342815836f90a3ccb77c882acdd`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/encode.h` — blob `dd3712fe04444f03d7a0972d682defc12793ec76`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/ldpc.c` — blob `539a1df2694d4bff143fc1d3ab2fda8c66ce8977`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/ldpc.h` — blob `02f4a992a307e12c6c4a9d4ec8f658301a2af661`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/message.c` — blob `59756360fcadb6a0609edc701b9e8b0a76d41bdc`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/message.h` — blob `a88a9c829854c018674e4c86f3f25cd402dbe9fe`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/text.c` — blob `e8b6101b0e868e883fc512cea79b9b742bf675d8`
- `firmware/ats-mini-os/src/digital/ftx/ft8_lib/ft8/text.h` — blob `d395d6978068f0b374c945ccf8a68d65b1f73dc1`
- `firmware/ats-mini-os/src/digital/ftx/FtxDecoder.cpp` — blob `08d9375c4a0ae8fec8afcd8e53f80a24cb41ad80`
- `firmware/ats-mini-os/src/digital/ftx/FtxDecoder.h` — blob `965eae52ef30911ac133f349a4ace221946d930b`
- `firmware/ats-mini-os/src/digital/ftx/FtxDecoderService.cpp` — blob `1f49d417fc92ed9fbb00c2fc67a070c0b3f3c1a2`
- `firmware/ats-mini-os/src/digital/ftx/FtxDecoderService.h` — blob `368de4b23a73c2ff4ec1f1a600b289ff539c5673`
- `firmware/ats-mini-os/src/digital/rtty/RttyDecoder.cpp` — blob `42ecfc4bf975f81c074b3f92b665b8c3aa725d53`
- `firmware/ats-mini-os/src/digital/rtty/RttyDecoder.h` — blob `c72893b1d0f239a09a379da4eeb5ad8f6f90ecf4`

### src/display (11)

- `firmware/ats-mini-os/src/display/DisplayDriver.cpp` — blob `6a6fcb81d3a8bcd541aa533b3b817d74fbefc413`
- `firmware/ats-mini-os/src/display/DisplayDriver.h` — blob `11f8764bb8691a1bc538d55d8b3fc8633001202a`
- `firmware/ats-mini-os/src/display/DisplayLayoutAM.h` — blob `e08b7b7f557ffcc8c0028c8fe86dc03fabd2959a`
- `firmware/ats-mini-os/src/display/DisplayLayoutFmAudioFft.h` — blob `47eabc2f274fef203582e9c55b8880cbb8ee62c7`
- `firmware/ats-mini-os/src/display/DisplayLayoutFmPanorama.h` — blob `72b50ed5156e67322e2c8602e6adf33c5a90918d`
- `firmware/ats-mini-os/src/display/DisplayLayoutHJB.h` — blob `d2aa067611514e195f3fd0c297f510a41247f3f8`
- `firmware/ats-mini-os/src/display/DisplayLayoutSW.h` — blob `02d782432a3e9af3cb8e41c822d93e11d6a067c9`
- `firmware/ats-mini-os/src/display/DisplayStatusBar.h` — blob `7d9aaed494f77da790e2755eb671f2c1b2db1dba`
- `firmware/ats-mini-os/src/display/LegacyFrequencyRenderer.h` — blob `5ebd69c8aad12c02ac41a3508270aa8cbf4a1e48`
- `firmware/ats-mini-os/src/display/ThemeManager.cpp` — blob `bd41b1b2dc58688856468cac88d703c93b672c34`
- `firmware/ats-mini-os/src/display/ThemeManager.h` — blob `f579053440277972ec39b6c7672fe664fbe35ca4`

### src/eibi (2)

- `firmware/ats-mini-os/src/eibi/EiBiService.cpp` — blob `595bd3cc16d97a469edc1f778a0bf982dafd46c8`
- `firmware/ats-mini-os/src/eibi/EiBiService.h` — blob `ee65b0a7f53c320dd8c088ac45fc26d2beced34a`

### src/input (4)

- `firmware/ats-mini-os/src/input/EncoderInput.cpp` — blob `432d2de58adcda1528d4bec1dd45eba18b50f322`
- `firmware/ats-mini-os/src/input/EncoderInput.h` — blob `973cc010968a9d03143c31d46e99507336a80475`
- `firmware/ats-mini-os/src/input/FrequencyKeypad.cpp` — blob `61833cd2fcf9df09d0d547dc47efda70862a6e43`
- `firmware/ats-mini-os/src/input/FrequencyKeypad.h` — blob `23dee067b7289d4fe8c75b7b576dfb8949e9f021`

### src/logo (2)

- `firmware/ats-mini-os/src/logo/StationLogoClient.cpp` — blob `89e3cca7c8cea35b8bfcba6562256002f7dcb97d`
- `firmware/ats-mini-os/src/logo/StationLogoClient.h` — blob `fcbd424ad2af14bb365b6a7e15f09a7a2a816528`

### src/menus (2)

- `firmware/ats-mini-os/src/menus/MenuSSB.cpp` — blob `18b99378942eb45729357f0894eb76cd1df2eca2`
- `firmware/ats-mini-os/src/menus/MenuSSB.h` — blob `1e912a86b54e9cc95d01eec7e1f74e728ba0fce9`

### src/network (6)

- `firmware/ats-mini-os/src/network/TcpRemoteService.cpp` — blob `e291905c93996207ae7b6596c8b92c4430bc6b7f`
- `firmware/ats-mini-os/src/network/TcpRemoteService.h` — blob `6edbe59ef07bee0ec7c44ca94578243d181919c2`
- `firmware/ats-mini-os/src/network/WifiClient.cpp` — blob `e2e3bba44b000f1eb9375a73bbe1ac5b68642f44`
- `firmware/ats-mini-os/src/network/WifiClient.h` — blob `350e8e4b766084a4298083d3f702aff81c6142dc`
- `firmware/ats-mini-os/src/network/WifiScanner.cpp` — blob `dceee3401acbe77e554d07c52f0b4aeb895b0ed6`
- `firmware/ats-mini-os/src/network/WifiScanner.h` — blob `9648a7e97475840ab4d6e620690aabca66bfa711`

### src/news (2)

- `firmware/ats-mini-os/src/news/NewsService.cpp` — blob `733b7ec1362d3ad5a3b76d96e9924f087db505d3`
- `firmware/ats-mini-os/src/news/NewsService.h` — blob `f6a4b02ac603ac6f60281eec3da64036a49d2287`

### src/radio (17)

- `firmware/ats-mini-os/src/radio/BandManager.cpp` — blob `52edc2d13dc94ce1829595a43fed1479721574f7`
- `firmware/ats-mini-os/src/radio/BandManager.h` — blob `ef827d8c8545727a45cf893c757dfee3f55bef55`
- `firmware/ats-mini-os/src/radio/DecoderFrequencyList.h` — blob `998250aeedb90f0b7ef219bbcd57b0318ce1ff6c`
- `firmware/ats-mini-os/src/radio/FmLivePanoramaService.cpp` — blob `fd2e7ae9ce6c1d40fcb70703a00aceb0a173d2d1`
- `firmware/ats-mini-os/src/radio/FmLivePanoramaService.h` — blob `0f3555d655f540b20cfd45ef1b756e64225c7dad`
- `firmware/ats-mini-os/src/radio/FmPanoramaService.cpp` — blob `40d762b84ce8a790f48c507f7b962c52ff82cf6c`
- `firmware/ats-mini-os/src/radio/FmPanoramaService.h` — blob `eb6945f264b5fab976939af1f2fa35343d90372b`
- `firmware/ats-mini-os/src/radio/MemoryService.cpp` — blob `d51d7b08ed330e0341060cfdf5ced47e71efaa5a`
- `firmware/ats-mini-os/src/radio/MemoryService.h` — blob `d8b1559cde093d2963f75303c7fa0a708d56a5a3`
- `firmware/ats-mini-os/src/radio/RadioCore.cpp` — blob `011df77a8f356a4c3776bf3c1641dea04fd1374f`
- `firmware/ats-mini-os/src/radio/RadioCore.h` — blob `a1030f88dd861a3f1e48f99acb2c7fb122205d9e`
- `firmware/ats-mini-os/src/radio/RadioSnapshot.cpp` — blob `79cad1aae9ef73b8b54d52ebb891800e2497acc3`
- `firmware/ats-mini-os/src/radio/RadioSnapshot.h` — blob `5406cc52365d4532f7a2a96213b5192fa48206af`
- `firmware/ats-mini-os/src/radio/ScanService.cpp` — blob `98ad5f4df4554211d86b38b19b1529a3212f1184`
- `firmware/ats-mini-os/src/radio/ScanService.h` — blob `6f67d3f128a49ee7a831f650a4c162c57a40d8be`
- `firmware/ats-mini-os/src/radio/SeekService.cpp` — blob `4e05a4fd7e5a738c41373173dc1c27a1737282fc`
- `firmware/ats-mini-os/src/radio/SeekService.h` — blob `165d0183fe32eb2dcce5c6aa09af084f8b14c076`

### src/settings (2)

- `firmware/ats-mini-os/src/settings/SettingsStore.cpp` — blob `1d2f06ffaedeed63f3123b7202b5a68b60c54654`
- `firmware/ats-mini-os/src/settings/SettingsStore.h` — blob `8c7559d151a0254fa50250f9cf687fadc25f76a3`

### src/storage (6)

- `firmware/ats-mini-os/src/storage/FileManager.cpp` — blob `54059dd1512fe502d04b09b64ba8f80c327bc14b`
- `firmware/ats-mini-os/src/storage/FileManager.h` — blob `25dac7d14919e0fba809a59b73dc1833df4d23c1`
- `firmware/ats-mini-os/src/storage/LittleFsStore.cpp` — blob `d7ead71b1c568630f6153070b37a9279090e7848`
- `firmware/ats-mini-os/src/storage/LittleFsStore.h` — blob `fd043b368832803370a9bfc4cdb38bd1ea02282e`
- `firmware/ats-mini-os/src/storage/StorageDiscovery.cpp` — blob `d9f29f08ce4030b1e9e4de6a3f1e20ef4904a58f`
- `firmware/ats-mini-os/src/storage/StorageDiscovery.h` — blob `3e01d1ee891cb27ed342dc11eef0d57ed4c6b952`

### src/system (15)

- `firmware/ats-mini-os/src/system/BootDiagnostics.cpp` — blob `8f4f69fb2a896d3bac966b310fdfe938bb386a45`
- `firmware/ats-mini-os/src/system/BootDiagnostics.h` — blob `45a4868ca4962bdf6e4af9633e6bb97da4879d35`
- `firmware/ats-mini-os/src/system/ClockService.cpp` — blob `3df8eeb04c46786234e700adc15d254ada044c78`
- `firmware/ats-mini-os/src/system/ClockService.h` — blob `d207f3d0f81885053412b7740a2b06b89d008208`
- `firmware/ats-mini-os/src/system/DiagnosticLog.h` — blob `12c0879f69adb9673ef3c77ec35d9df9b8e58b50`
- `firmware/ats-mini-os/src/system/MemoryManager.cpp` — blob `2cc6df45ed94ddd113f9a390b9a4b7544279d5b9`
- `firmware/ats-mini-os/src/system/MemoryManager.h` — blob `7a806a10020ff084f3cc2f445570c99c7e2671fa`
- `firmware/ats-mini-os/src/system/MoonCalendar.cpp` — blob `cae02a293781c25f399d25acb99d8ad7c56fd6b2`
- `firmware/ats-mini-os/src/system/MoonCalendar.h` — blob `48fc3da09360f5c00a7cd832b67237a1b069abee`
- `firmware/ats-mini-os/src/system/OsStatus.cpp` — blob `141b1832182eb90e3b7f0818c1bd6403c973d2cf`
- `firmware/ats-mini-os/src/system/OsStatus.h` — blob `269e740fb311faddd187c5d78a3c03427f176a74`
- `firmware/ats-mini-os/src/system/PartitionDiagnostics.cpp` — blob `1a894d9e9b7e8d62f9f2fe1bda3173c05189f143`
- `firmware/ats-mini-os/src/system/PartitionDiagnostics.h` — blob `def0140df7e5425dd07022583b34651fdf24e53c`
- `firmware/ats-mini-os/src/system/PerformanceManager.cpp` — blob `fe7a158b571ab33632991c0dc98aac9bfa5476f0`
- `firmware/ats-mini-os/src/system/PerformanceManager.h` — blob `42f00a952fbf73ce2154d7d193a8bf6590e8021a`

### src/tuner (5)

- `firmware/ats-mini-os/src/tuner/PatchBinaryData.h` — blob `d15a1c0c96a5141d72c28ba75efe2f59086e7461`
- `firmware/ats-mini-os/src/tuner/ssb_patch.h` — blob `2e85f8c6d8ebc0bbc678345cebd6794614d73393`
- `firmware/ats-mini-os/src/tuner/SsbPatchManager.h` — blob `a093f3a4f0ffeaa486b041ea9bf2efc60585a18b`
- `firmware/ats-mini-os/src/tuner/TunerDriver.cpp` — blob `1753b49c7db593db80ef214ede19fb24c8aa3923`
- `firmware/ats-mini-os/src/tuner/TunerDriver.h` — blob `06604753bcbee34896653ab6c733b58991442f39`

### src/weather (2)

- `firmware/ats-mini-os/src/weather/WeatherService.cpp` — blob `25cf78d2f7ad8b79967958ceb57c4d052bf99d21`
- `firmware/ats-mini-os/src/weather/WeatherService.h` — blob `c7e3d31bfbae5fae300ceff99c29e8ccc24acd80`

### tests (2)

- `firmware/ats-mini-os/tests/ftx_decoder_vectors.cpp` — blob `1872d114e45fab73ae9342b59bdb9c81fb3ca6e1`
- `firmware/ats-mini-os/tests/stubs/Arduino.h` — blob `7a69e149cd2c472f18a34cf2e9c14bb2072e9485`

## Interpretation and boundaries

This is a repository-tree inventory, not a build or runtime inventory. The file list is complete for the inspected Git tree, but it does not establish that every file is compiled, linked, instantiated, or reached at runtime. Header-only code, conditional compilation, generated SDK configuration, external library source and framework internals require their own checks.

The previously documented direct application task/timer scan and service lifecycle findings remain in `docs/WORKER_LIFECYCLE_COMPARISON.md` and `docs/DEPENDENCY_AUDIT.md`. This file establishes the current source-file denominator against which those findings can be reconciled.

## Safety

- No firmware source was changed.
- No build was started.
- No GitHub Actions workflow was triggered.
- No device was flashed.
