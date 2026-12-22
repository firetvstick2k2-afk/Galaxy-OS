#!/usr/bin/env python3
"""Embed the Galaxy OS splash PNG as a PROGMEM byte array for Arduino-ESP32."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
ASSET = ROOT / "firmware/galaxy-os/assets/splash.png"
OUTPUT = ROOT / "firmware/galaxy-os/src/display/GalaxyOsBootImage.h"
SIGNATURE = b"\x89PNG\r\n\x1a\n"
EXPECTED_SIZE = (320, 170)


def main() -> int:
    data = ASSET.read_bytes()
    if len(data) < 33 or data[:8] != SIGNATURE:
        raise SystemExit(f"ERROR: {ASSET} is not a valid PNG stream")
    if data[12:16] != b"IHDR":
        raise SystemExit("ERROR: PNG IHDR chunk is missing")
    width, height = struct.unpack(">II", data[16:24])
    if (width, height) != EXPECTED_SIZE:
        raise SystemExit(
            f"ERROR: splash dimensions are {width}x{height}; "
            f"expected {EXPECTED_SIZE[0]}x{EXPECTED_SIZE[1]}"
        )
    if b"IEND" not in data[-16:]:
        raise SystemExit("ERROR: PNG IEND terminator is missing")

    rows = []
    for offset in range(0, len(data), 12):
        chunk = data[offset:offset + 12]
        rows.append("  " + ", ".join(f"0x{byte:02X}" for byte in chunk) + ",")
    source = (
        "#pragma once\n"
        "#include <Arduino.h>\n\n"
        "// Generated from firmware/galaxy-os/assets/splash.png by\n"
        "// tools/embed_boot_splash.py. Do not edit this generated file.\n"
        "// The bytes are part of the Galaxy OS application image (PROGMEM);\n"
        "// no LittleFS access is used for the boot splash.\n"
        "static const uint8_t GALAXY_OS_BOOT_PNG[] PROGMEM = {\n"
        + "\n".join(rows)
        + "\n};\n"
        f"static constexpr size_t GALAXY_OS_BOOT_PNG_LEN = {len(data)};\n"
    )
    OUTPUT.write_text(source, encoding="utf-8", newline="\n")
    print(
        f"Embedded {ASSET.relative_to(ROOT)}: {width}x{height}, "
        f"{len(data)} bytes -> {OUTPUT.relative_to(ROOT)}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
