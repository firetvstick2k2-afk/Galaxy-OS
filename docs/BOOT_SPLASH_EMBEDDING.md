# Galaxy OS – Firmware-embedded boot splash

**Branch:** `dev/first-build-preparation`  
**Status:** Source changes prepared; compile and device validation pending.

## Architecture decision

Galaxy OS owns its boot artwork. The source of truth is
`firmware/galaxy-os/assets/splash.png`. The PNG is embedded into the Galaxy OS
application image as a read-only `PROGMEM` byte array. Galaxy OS must not load
its boot artwork from LittleFS, shared storage, SD, or the other firmware.

The second firmware in the dual-boot setup remains unchanged and continues to
use its own `splash.png` on LittleFS.

## Build integration

- `tools/embed_boot_splash.py` validates the PNG signature, IHDR dimensions
  (320×170), and IEND terminator.
- The script generates
  `firmware/galaxy-os/src/display/GalaxyOsBootImage.h`.
- The manual Arduino CLI workflow runs the generator immediately before
  compiling Galaxy OS. The generated header is then compiled into the app.
- The renderer passes the embedded bytes and exact byte length to LovyanGFX
  `drawPng()`; no LittleFS mount/read is involved in this display path.
- If PNG decoding fails, a simple Galaxy OS fallback label is shown and a
  diagnostic is printed.

## Changes in this work package

- [x] Confirmed Arduino CLI build flow from `sketch.yaml` and workflow.
- [x] Kept the original uploaded PNG as the source asset.
- [x] Added deterministic firmware-image embedding generator.
- [x] Switched boot splash API from RGB565 pointer to PNG bytes + length.
- [x] Kept the encoder short-press release logic unchanged.
- [x] Left LittleFS consumers and the other firmware untouched.
- [ ] User-run compile and app-slot-size validation.
- [ ] Device verification of splash appearance and encoder release.
- [ ] Confirm dual-boot firmware still displays its independent LittleFS splash.

## Validation boundary

No GitHub Actions run, Arduino compile, flash, or hardware test was started by
the assistant. Static source review only. The PNG asset is expected to add its
compressed byte size to the Galaxy OS app image; the existing workflow's
read-only app-slot size check remains the authoritative compile-time guard.
