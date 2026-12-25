<div align="center">

[🇩🇪 Deutsch](README.md) | [🇬🇧 English](README.en.md) | [🇮🇹 Italiano](README.it.md) | [🇷🇺 Русский](README.ru.md)

<img src="firmware/galaxy-os/assets/splash.png" alt="Galaxy OS splash screen" width="360">

# Galaxy OS 1.0

**The whole world of radio reception in a small device.**

**Independent firmware developed from the ground up** for the ATS Mini V4 with ESP32-S3 and SI4732/4735.

[![Version](https://img.shields.io/badge/Version-1.0-269C5B)](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/v1.0)
[![Platform](https://img.shields.io/badge/Platform-ESP32--S3-202A44)](docs/HARDWARE_INVENTORY.md)
[![Build](https://img.shields.io/badge/Build-169%20passed-269C5B)](https://github.com/firetvstick2k2-afk/Galaxy-OS/actions/runs/51497714318)

[**Firmware downloads**](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases) · [**Features**](#what-can-galaxy-os-do) · [**Development**](#behind-the-scenes) · [**Acknowledgements**](#acknowledgements)

</div>

---

> **Language editions (development):** German, English, Italian and Russian are available as separate BINs with identical functionality and the necessary fonts for each language. Build #203: all four compiled and SHA256-verified; 965 device and 416 web text keys checked. [Four language BINs and checksums](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-203). Device testing remains pending; the official v1.0 image below is independent of this work. [Localization plan](docs/LOCALIZATION_PLAN.md).

## Welcome to Galaxy OS

Whether you listen to FM music, distant shortwave broadcasters, your first Morse characters or weather fax images from the airwaves, Galaxy OS turns the compact ATS Mini into a versatile portable **radio receiver**.

Our goal is an attractive, clear interface with large digits, a choice of designs and powerful reception tools. Everything can be operated directly on the radio. Additional functions are available through a web interface served by the device itself.

### From the first line to a complete system

**Galaxy OS was developed from scratch as an independent firmware project.** Instead of starting from an existing firmware fork, we created a new repository, our own architecture and modular system framework with a clear goal: a stable, extendable radio receiver.

The foundation came first: hardware integration, reception logic, controls, display, settings management and careful use of memory and background tasks. Once that foundation was built and had passed initial stability tests on a real ATS Mini, we extended it step by step.

The second phase added digital decoders, reception tools, the web interface and additional layouts. Some components were developed specifically for Galaxy OS; others were selectively adapted from established community projects and integrated into our architecture. Overall stability remained the priority for each addition.

Galaxy OS combines its own system foundation with the valuable work and ideas of the amateur radio and open-source communities.

## What can Galaxy OS do?

### 📻 Radio reception

- **FM (VHF):** selectable European, US, Japanese and Full VHF reception ranges (64–108 MHz by default). The selected region also applies to the keypad and spectrum.
- **Longwave, medium wave and shortwave:** 100 kHz to 30 MHz overall AM coverage, predefined broadcast and amateur bands, CB, and USB/LSB (SSB) within the supported frequency limits.
- **Precise controls:** tune by encoder, digit selection or keypad; set frequency step, bandwidth, BFO, squelch, AGC/attenuation, soft mute and FM stereo/mono.
- **Station search and memories:** seek, scan and manage up to 99 named stations. Two independently saved tuning states (VFO A/B) make it easier to switch frequencies.
- **Dual RX:** alternate monitoring of two frequencies in the same reception mode. The ATS Mini uses a single tuner, not two simultaneous receivers.
- **RDS:** station name, radio text, programme information, PI and RDS time where supplied by the station. Supported layouts can also show available station logos.

### 🌊 Robo Rocky Waterfall

A special highlight developed for Galaxy OS itself, the **Robo Rocky Waterfall** layout combines a large frequency display, FM station name and a smooth audio waterfall.

The waterfall visualizes real frequency components of the received audio as coloured traces flowing down the screen, making a Morse tone visible while tuning, for example. Colours range from dark blue through cyan to yellow and white for the strongest components.

- 512-point FFT (spectrum analysis) with 256 measurement columns across 0–2 kHz audio.
- Immediate frequency changes via the encoder while the display is running.
- Dedicated quick menu option for **80, 160 or 240 MHz** CPU speed. The choice is saved and applies only to this layout.
- Actual measured line rate, rather than a fixed speed label.

Device testing achieved approximately 23–24 lines per second at 160 MHz and 31–32 at 240 MHz. The rate depends on system load; the audio sampling rate remains unchanged.

### 🎨 Twelve radio layouts

From familiar analogue and digital displays through highly readable frequency digits to dedicated spectrum views, choose the display that suits you.

| Layout | Features |
| --- | --- |
| Original | Familiar ATS display with frequency and reception data |
| S-Meter | Large signal-strength meter |
| NewUI | Clear digital display |
| Waterfall | Compact moving signal visualization |
| Clean | Uncluttered design with band plan hints |
| TEF6686 | Classic radio receiver-inspired display |
| TinyRadio | Compact display inspired by TinyRadio |
| HJB | Signal history and extensive reception data |
| DAB Style | FM display with station logo and radio text |
| Neon Bars | Coloured bars from measured audio FFT |
| Phys1cs | Large lettering and seven control areas; default for new installations |
| Robo Rocky Waterfall | Real-time audio waterfall, large frequency display and RDS |

Eleven selectable colour themes provide further customization. Phys1cs retains its characteristic palette. DAB Style is an **FM display design**, not DAB+ reception; TEF6686 is also a design name, not a different built-in tuner.

### 🔎 Discovering signals

- **VHF spectrum and All-Band spectrum:** scan frequency ranges, visualize actual signal strength and tune directly to selected peaks.
- **RF waterfall and RF band monitor:** observe the progression of real measurements across the selected frequency range.
- **Signal history:** track signal strength (RSSI) and signal-to-noise ratio (SNR) over time.
- **FM-DX:** adaptive filter bandwidth to help receive weak or adjacent FM stations.

An RF spectrum measures radio frequencies sequentially. Robo Rocky Waterfall instead analyses audio from the currently tuned station. Both functions complement each other.

### 🔤 Digital decoders

Many interesting radio signals consist not of spoken words but tones carrying messages, callsigns or images. Galaxy OS can decode these signals directly on the device.

| Decoder | What it displays |
| --- | --- |
| **CW** | Morse characters as readable text, with speed and frequency aids |
| **RTTY** | Radioteletype messages |
| **FT8 ORIGINAL** | Received amateur radio FT8 short messages |
| **FT8 FFT** | Second FT8 decoder with FFT view and its own presentation |
| **FT4** | Faster digital mode with time-based synchronization |
| **NAVTEX** | Maritime messages and navigational warnings |
| **WEFAX** | Weather fax image lines received over radio |
| **JS8 CALL – NORMAL (development)** | Digital text messages, callsigns and heartbeats, 15-second windows |
| **JS8 CALL – SLOW (development)** | Same message types, 30 seconds for weaker signals |
| **JS8 CALL – FAST (development)** | Shorter 10-second windows |
| **JS8 CALL – TURBO / JS8 40 (development)** | 6-second windows with sufficiently strong reception |
| **JS8 CALL – ULTRA / JS8 60 (development, experimental)** | 4-second windows according to documented JS8I geometry |
| **JS8 CALL – AUTO (development, new test stage)** | Automatic recognition based on verified received signals |
| **PSK31/63/125 (development, experimental)** | Narrowband text messages, BPSK 31.25/62.5/125 baud, no UTC slot |

Both FT8 variants offer an offline mode with signal-based synchronization. The Frequency collection under Programmes includes broadcast, beacon and other reception presets in addition to decoder frequencies. Dedicated Actions menus with audio previews and reception logs help users get started. FT4 requires valid UTC time. Actual decoding depends on reception, antenna, time synchronization and signal quality.

**JS8 on the development branch:** NORMAL is the default mode. MODE offers NORMAL, SLOW, FAST, TURBO, experimental ULTRA and AUTO. All use the same local MIT-licensed dictionary (`/js8.jsc`) and RX worker. NORMAL and SLOW were checked in CI against official WAV references; NORMAL was opened on the device. FAST was checked in CI using a frequency-shifted and accelerated reference derived from the official SLOW file. TURBO was tested the same way. ULTRA likewise uses a time/frequency-converted reference and remains explicitly experimental; native FAST/TURBO/ULTRA recordings are missing. AUTO tests the same received audio sequentially against the five signal forms. A valid frame determines the mode shown in the reception log. Deliberately bounded 30-second windows and an 18-second time budget protect the small ATS; fast or briefly transmitted one-off messages can be missed. It is not a full simultaneous desktop MULTI replacement. Individual modes remain available for targeted reception. All five manual modes and AUTO recognition have passed CI checks; real JS8 reception on the ATS Mini is still pending. JS8 is not included in the published v1.0 image. [Development details](docs/JS8_RX_IMPLEMENTATION.md).

**PSK on the development branch:** PSK31 is integrated in [test build #207](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-207) and passed CI including all four language BINs. The extension adds manual PSK31, PSK63 or PSK125 selection in Actions using the same exclusive 4 kHz receive service and existing GPIO11 audio input. The modes offer twelve, nine and nine USB activity/search frequencies respectively, audio preview after two seconds, tone selection (300–1700 Hz, 5 Hz steps), volume, clear text, reset and back. The separate Frequency collection categories launch the corresponding mode. Select a frequency and appropriate PSK tone; the first version requires a preamble. No WLAN/UTC synchronization, FEC/QPSK or simultaneous multi-channel reception. All three modes passed host checks and four firmware compilations in [#208](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/galaxy-os-build-208); only the separate SHA256 manifest upload failed. The four BIN digests are documented in the [decoder roadmap](docs/DECODER_ROADMAP.md). Real reception and stability tests on an unmodified ATS Mini V4 remain pending.

**Galaxy OS is receive-only. It does not transmit amateur radio or other radio messages.** HF-APRS and SSTV Martin M1 are experimentally integrated; Olivia/Contestia follows here. WSPR and Feld-Hell are planned. [Decoder roadmap](docs/DECODER_ROADMAP.md).

### 🌍 More than radio

- **EiBi ON AIR:** displays scheduled current shortwave broadcasts by time, band and language, with direct tuning. If the schedule is missing, the device can download it over Wi-Fi. A schedule match does not confirm actual reception.
- **HF band monitor:** propagation forecasts and current activity information to help search bands.
- **CW trainer:** learn Morse characters with the encoder and an additional local browser interface.
- **Weather report:** current weather and forecast for the configured location via Wi-Fi. Worldwide locations can be selected using country code plus postal code/place name (e.g. `DE:48143`, `IT:Roma`) or coordinates; live network testing of the expanded worldwide search remains pending.
- **Moon calendar:** lunar phase, illumination and upcoming full and new moons.
- **File manager, time and settings:** manage local files, set UTC and the independent local time zone, save brightness, volume, designs and CPU profile.

### 🌐 Your radio in the browser

The **GALAXY OS Controller** web interface runs directly on the receiver. A smartphone, tablet or PC on the same local network is sufficient. No cloud account is required.

After setting up Wi-Fi, access the interface at [http://galaxy-os.local](http://galaxy-os.local) (if mDNS is available) or the radio's IP address. The setup network is called **GALAXY-OS-WEB**.

- Tune the radio, control reception mode and volume, and monitor RDS and reception readings live.
- Display VHF and All-Band spectrum plots and select peaks without jumping back to the top of the page on every click.
- Edit, sort, export and re-import 99 memory slots as JSON.
- View reception logs and download available FT8/FT4 logs.
- Configure Wi-Fi (up to three networks), theme, time options and embedded DSP patch profiles.
- View firmware status information.

Local remote control via USB, TCP and Bluetooth Low Energy (ad hoc), and support for selected BLE-HID remote controls are also integrated. Bluetooth audio, arbitrary HID devices and an internal firmware updater are not currently supported. The local web interface uses HTTP; do not expose it unprotected to the internet.

## Behind the scenes

Galaxy OS is modular C++ for Arduino-ESP32. Specialized components work together behind the interface:

| Code area | Purpose |
| --- | --- |
| [Radio and tuner](firmware/galaxy-os/src/radio/) | Reception state, band selection, memories and scanning |
| [Display and layouts](firmware/galaxy-os/src/display/ats/) | Separate rendering paths, scalable fonts, themes and status |
| [Audio visualization](firmware/galaxy-os/src/audio/) | Measured audio, FFT and memory-efficient waterfall history |
| [Decoders](firmware/galaxy-os/src/digital/) and [CW](firmware/galaxy-os/src/cw/) | Digital reception signal processing |
| [Networking](firmware/galaxy-os/src/network/) | Wi-Fi, local web interface and remote control |
| [Programmes](firmware/galaxy-os/src/programmes/) | Reception tools and monitoring |
| [Settings](firmware/galaxy-os/src/settings/) and [system](firmware/galaxy-os/src/system/) | Saved preferences, diagnostics and CPU management |
| [Host tests](firmware/galaxy-os/tests/) | Automated checks including menus, signals and decoders |

Stability is a development goal in its own right: compute-intensive functions allocate memory only when needed where possible. Larger buffers use PSRAM where possible. Network tasks, scanners and decoders are coordinated to avoid competition over reception resources. Resources are released deliberately when leaving a function.

For more detail see the [architecture](docs/ARCHITECTURE.md), [layout documentation](docs/ATS_LAYOUT_PORT_2026-12-23.md), [web documentation](docs/ATS_WEB_PORT_2026-12-23.md) and [development status](docs/GALAXY_OS_NEXT_FEATURES.md).

## Download, hardware and release status

**Galaxy OS 1.0 has been officially released.** The file `Galaxy-OS_v1.0.bin` is bit-for-bit identical to successful build #169 from 24 December 2026 and was published without recompilation as the regular [v1.0 release](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/tag/v1.0) on the verified Main revision. Firmware compilation, required menu/waterfall checks and FT8 test vectors have passed. FT4 diagnostics still have known failures; further real reception and hardware tests (especially the three waterfall CPU speeds) remain part of ongoing development.

[![Download firmware](https://img.shields.io/badge/Download-Galaxy%20OS%20v1.0-1479D6?style=for-the-badge)](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/download/v1.0/Galaxy-OS_v1.0.bin)

| | |
| --- | --- |
| Reference device | ATS Mini V4, ESP32-S3 with OSPI PSRAM |
| Current official image | `Galaxy-OS_v1.0.bin`, 2,514,352 bytes (app BIN) |
| Build profile | OSPI-DE with 8 MB flash setting |
| Dual boot | Specifically for GNBD DBFM (DualBoot Firmware Manager), reference v4.2.2 (DES) |

### ⚠️ Installation with DBFM (DualBoot Firmware Manager)

> **Important:** Galaxy OS v1.0 was optimized for the [GNBD DualBoot Firmware Manager (DBFM)](https://github.com/GNBD/ats-mini-dualboot/tree/v4.2.2-dualboot). The reference device is ATS Mini V4 with ESP32-S3 N16R8 (16 MB flash and 8 MB OPI PSRAM). Other flashing methods, bootloaders and hardware variants have not been sufficiently tested and are explicitly **without guarantee**.

**Why partition size matters:** Galaxy OS has many additional features; at **2,514,352 bytes (approx. 2.51 MB / 2.40 MiB)** the file is larger than some standard firmware images. DBFM v4.2.2 (DES) app slots are **3.5 MiB (3,670,016 bytes)** each. Our release has been verified to fit that limit. A green build does not guarantee that the BIN fits other flashing methods with different or smaller slots. The 8 MB flash setting in the build profile is not the physical flash capacity or DBFM app slot size.

**Recommended installation (DBFM already set up):**

1. Check your device, PSRAM variant and installed DBFM version. If DBFM is not set up, first follow only the [official DBFM documentation](https://github.com/GNBD/ats-mini-dualboot/tree/v4.2.2-dualboot). The Galaxy OS BIN does not install the boot manager.
2. Back up the entire flash and important settings. Keep a known working firmware slot untouched as a fallback.
3. Download [Galaxy-OS_v1.0.bin](https://github.com/firetvstick2k2-afk/Galaxy-OS/releases/download/v1.0/Galaxy-OS_v1.0.bin). Open DBFM by holding the encoder during power-on. With DBFM v4.2.2 you can load the image via its OTA menu or its web interface on local Wi-Fi.
4. Via the web interface, open **Firmware → Upload**, select the BIN and the intended free app slot (App0 or App1) or one you deliberately choose to overwrite. Check the displayed slot size and destination before starting.
5. Wait until flashing has finished successfully, and do not power off during it. Boot Galaxy OS from the new slot. If it fails to boot, use the preserved working slot via DBFM.

**Not a full flash image:** the published BIN is an app image only. Never use it as a merged/full-flash image or overwrite partition tables, bootloaders, recovery data or unknown flash addresses with it. Preserve the existing DBFM/DES layout and other app slot in particular.

More information: [Original DBFM project and installation instructions](https://github.com/GNBD/ats-mini-dualboot/tree/v4.2.2-dualboot), [technical compatibility check](docs/DBFM_4_2_2_COMPATIBILITY_CHECK.md).

## Acknowledgements

Galaxy OS benefits from the great work of many radio enthusiasts and developers. Our sincere thanks to:

- **[Phys1csGamez](https://github.com/phys1csgamez/phys1cs-radio)** ([phys1cs.com RADIO](https://www.phys1cs.com/radio.html)) for the expressive Phys1cs design and graphical foundation from r0.13. The layout has been adapted for Galaxy OS and remains recognizable as a distinct design.
- **[lsongdev / TinyRadio](https://github.com/lsongdev/tinyradio)** for inspiring the TinyRadio layout. Our display is based on this project and implemented as a separate ATS layout.
- **Max Arnold (R9UCL)**, Marat Fayzullin and all contributors to the original [ESP32-SI4732 / ATS Mini](https://github.com/esp32-si4732/ats-mini) project for their essential foundational work on ATS Mini firmware and its radio reception.
- **[GNBD / DBFM](https://github.com/GNBD/ats-mini-dualboot)** for the DualBoot Firmware Manager, which enables multiple firmware slots and fallback to an existing image.
- **[hoanb1 / Amberwave](https://github.com/hoanb1/amberwave)** for the inspiration and reference for the FFT-oriented FT8 interface.
- **[JS8Call / Jordan Sherer (KN4CRD)](https://js8call.com/)** and contributors for the documented JS8 protocol, official WAV references and MIT relicensing of the [JSC dictionary](https://github.com/js8call/jsc). The JS8 RX signal processing is an independent implementation. [JSC MIT license](firmware/galaxy-os/src/digital/js8/JSC-MIT.LICENSE.txt).
- **[Kārlis Goba / ft8_lib](https://github.com/kgoba/ft8_lib)**, Mark Borgerding (KISS FFT), joaquimorg and the decoder authors for their signal processing work.
- **[PU2CLR SI4735](https://github.com/pu2clr/SI4735)**, **[LovyanGFX](https://github.com/lovyan03/LovyanGFX)**, **[ArduinoJson](https://github.com/bblanchon/ArduinoJson)** and the Roboto project authors for libraries, drivers and fonts.
- **EiBi**, Radio-Browser, station-logo providers, Bright Sky/DWD, Open-Meteo (geocoding), OpenPLZ, MapForHAM, WSPR.live and Skeds for accessible data sources.

The respective copyrights and license notices are preserved, for example [ATS MIT license](firmware/galaxy-os/src/display/ats/ATS-MiniDev.LICENSE.txt), [Roboto OFL](firmware/galaxy-os/src/display/ats/Phys1csFont.LICENSE.txt), [ft8_lib MIT](firmware/galaxy-os/src/digital/ftx/ft8_lib/LICENSE), [KISS FFT BSD-3-Clause](firmware/galaxy-os/src/digital/ftx/ft8_lib/fft/LICENSE-BSD-3-Clause.txt) and [RTTY MIT](firmware/galaxy-os/src/digital/rtty/LICENSE.md). Third-party components remain subject to their own licenses.

Galaxy OS is an independent hobby project, not official manufacturer firmware.

---

<div align="center">

**By radio enthusiasts, for radio enthusiasts.**

Development, ideas and device testing: [firetvstick2k2-afk](https://github.com/firetvstick2k2-afk) · AI support: Robo Rocky 🤖

Enjoy exploring the airwaves!

</div>

### Experimental HF APRS receiver (development branch)
HF APRS / AX.25 receives 300-baud SSB/USB packets only, via the existing ATS Mini V4 audio input. CRC-validated AX.25 addresses and raw APRS text, paged latest frame, adjustable audio centre/BFO; 10.1476 MHz USB plus regional Australian 7.0452 and 14.103 MHz in Actions (2 s audio preview) and the frequency collection. No position decoding, transmission or network forwarding. Core host vectors passed #209; #210 device integration awaits automatic CI and real hardware testing.

### SSTV (experimental receiver core)
Martin M1 (320×256 colour) is being prepared in an isolated 6 kHz receiver core targeting the unmodified ATS Mini V4. No device interface or proven hardware reception yet; no hardware modification or transmission intended. #211 automatic checks pending.

### SSTV Martin M1 device integration (experimental)
SSTV receives analogue Martin M1 colour images (320×256 RGB565) via the existing 6 kHz audio input. Image and core use PSRAM only during the session, with partial/complete status, progress, BFO and pause. Seven DARC/ARRL HF frequencies: 3735/3845/7165/7171 kHz LSB, 14230/21340/28680 kHz USB with audio preview and frequency collection. No TX, no hardware change intended. #211 image vectors passed; #212 integration passed CI, real V4 reception remains to be tested.

### Olivia / Contestia 8/250 (experimental receiver core)
Isolated 4 kHz RX core for the two distinct 8-tone/250 Hz protocols with Walsh error correction and manually selected audio centre. Olivia 7-bit ASCII, Contestia reduced 6-bit alphabet; no CRC and no transmission. #213 and #214 fully green (30,608-byte core, 2,120-byte queue on host). Device view with mode, 400–1700 Hz audio centre (5 Hz), BFO (10 Hz), text, Walsh quality Q and overflow count; USB only. Twelve Olivia calling points and nine Contestia shared narrow digital search points, not exclusive Contestia channels. Both Actions 2 s audio preview and frequency collection. Default audio centre 1500 Hz. Two active-only tasks, PSRAM core; Wi-Fi/volume restoration. #215 CI and actual V4 reception/CPU/watchdog testing pending.

### WSPR type 1 (experimental RX)
Receives a standard callsign, four-character grid and reported transmit power (dBm), at most one message per 120 s UTC slot. Accurate UTC required: offline with valid time, otherwise Wi-Fi time sync or manual UTC setting before starting. USB with nominal 1500 Hz audio centre, 10 Hz BFO steps. Ten published HF USB dials (160–10 m, 60 m regional) in Actions with 2 s audio preview and the frequency collection. Countdown, capture progress, last reception with UTC and quality Q (not SNR in dB), audio gaps and clock jumps. PSRAM core only during the session; no TX or spot uploads. #216/#218 host and ESP32 CI passed; #219 UI CI and actual V4 tests pending. No multi-signal or type 2/3 reception yet, no claim of WSJT-X sensitivity.

### Feld-Hell (experimental RX)
Classic Hellschreiber OOK reception at 245 half-pixels/s with a vertically repeated grayscale raster, not artificial character recognition. Rolling 144-column history, yellow marker for discontinuities. USB, receive tone 400–1700 Hz (5 Hz), BFO (10 Hz), 14 published or shared HF search points and EU net frequencies in Actions (2 s audio preview) and the frequency collection. PSRAM core/raster and an exclusive task only during the session; no TX or intended hardware change. #220 host and ESP32 CI passed (isolated core 360 bytes), #221 device CI and actual V4 reception pending. No FSK-Hell support.

### SSTV Robot 36 (additional experimental RX mode)
Martin M1 remains the default in the SSTV menu. Select Robot 36 in Actions → Mode (VIS 8, 320×240 colour, about 36 s; 200×150 display). The previous task and image are retired before changing modes; only the selected receiver and image buffer (Martin 163,840 bytes, Robot 153,600 bytes) use PSRAM. Seven shared HF presets with 2 s audio preview and frequency collection; BFO, volume and pause as before. No VHF ISS reception on the unmodified ATS Mini V4, no TX. #223 both cores, four Robot36 test frames and CI passed (isolated Robot36 core 6,192 bytes); #224 device CI and actual V4 tests pending.

### Saving SSTV images (experimental)
After a complete Martin M1 or Robot36 reception, select Actions → Save image. The original RGB565 image is saved as a 320×256 or 320×240 BMP directly in the LittleFS root / with an SSTV_ filename (163,906 or 153,666 bytes). A unique name using UTC seconds or marked uptime prevents overwriting. Reception stops while the file is written row by row and read back with CRC32 verification; the selected mode then resumes automatically. Cancellation removes only the transaction's temporary file. The existing StorageBudget protects the 3.5 MiB DBFM upload reserve plus 128 KiB write margin; saving is refused if space is insufficient. No automatic saving/deleting, formatting or partition changes. #224 both modes passed CI; #225 save CI and actual V4 tests pending.

### JS8 in the frequency collection
All eleven existing JS8 USB dials from Actions (including CB 24/25) also appear in a dedicated JS8 category in the shared collection, with audio preview and direct access to the unchanged JS8 receiver. #226 automated CI pending, actual JS8 hardware tests pending.
