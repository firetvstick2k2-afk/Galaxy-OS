#!/usr/bin/env python3
"""Bake compact 1-bpp LovyanGFX font subsets from pinned OFL Roboto.
Input is the public Roboto TTF; no network or firmware build is performed.
"""
from pathlib import Path
import argparse
import hashlib
from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont

SHA256 = "d7598e12c5dbef095ff8272cfc55da0250bd07fbdecbac8a530b9b277872a134"
LATIN = [(0x20, 0x7e), (0xa0, 0xff)]
RUSSIAN = LATIN + [(0x401, 0x401), (0x410, 0x44f), (0x451, 0x451)]
SIZES = [("Small", 8), ("Medium", 15), ("Large", 24)]

def encode(font, cp):
    ch = chr(cp)
    x0, y0, x1, y1 = font.getbbox(ch, anchor="ls")
    advance = max(1, round(font.getlength(ch)))
    if x1 <= x0 or y1 <= y0:
        return b"", 0, 0, advance, 0, 0
    im = Image.new("L", (x1 - x0, y1 - y0))
    ImageDraw.Draw(im).text((-x0, -y0), ch, font=font, fill=255, anchor="ls")
    im = im.point(lambda x: 255 if x >= 110 else 0)
    box = im.getbbox()
    if box is None:
        return b"", 0, 0, advance, 0, 0
    cx, cy, dx, dy = box
    im = im.crop(box)
    w, h = im.size
    bits = bytearray((w*h+7)//8)
    for n, value in enumerate(im.getdata()):
        if value:
            bits[n//8] |= 0x80 >> (n%8)
    return bytes(bits), w, h, advance, x0+cx, y0+cy

def emit_font(ttf, ranges, label, size):
    font = ImageFont.truetype(str(ttf), size)
    font.set_variation_by_axes([600, 100])
    bitmap, glyphs, indices = bytearray(), [], []
    for lo, hi in ranges:
        indices.append((lo, hi, len(glyphs)))
        for cp in range(lo, hi+1):
            data, w, h, adv, xoff, yoff = encode(font, cp)
            glyphs.append((len(bitmap), w, h, adv, xoff, yoff))
            bitmap.extend(data)
    bytes_text = ",\n".join("  "+", ".join(f"0x{x:02x}" for x in bitmap[i:i+20]) for i in range(0,len(bitmap),20))
    glyph_text = ",\n".join("  {"+", ".join(str(x) for x in g)+"}" for g in glyphs)
    range_text = ", ".join("{"+f"0x{lo:04x}, 0x{hi:04x}, {base}"+"}" for lo,hi,base in indices)
    return f"""inline constexpr uint8_t {label}Bitmap[] PROGMEM = {{
{bytes_text}
}};
inline constexpr lgfx::GFXglyph {label}Glyph[] PROGMEM = {{
{glyph_text}
}};
inline constexpr lgfx::EncodeRange {label}Ranges[] PROGMEM = {{ {range_text} }};
inline constexpr lgfx::GFXfont {label}(
  const_cast<uint8_t*>({label}Bitmap), const_cast<lgfx::GFXglyph*>({label}Glyph),
  0x{ranges[0][0]:04x}, 0x{ranges[-1][1]:04x}, {size+2}, {len(ranges)},
  const_cast<lgfx::EncodeRange*>({label}Ranges));
""", len(bitmap), len(glyphs)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("font", type=Path)
    parser.add_argument("outdir", type=Path)
    args = parser.parse_args()
    if hashlib.sha256(args.font.read_bytes()).hexdigest() != SHA256:
        raise SystemExit("unexpected Roboto TTF")
    cmap=TTFont(args.font).getBestCmap()
    args.outdir.mkdir(parents=True,exist_ok=True)
    for suffix,ranges in [("Latin", LATIN), ("Russian", RUSSIAN)]:
        assert all(cp in cmap for lo,hi in ranges for cp in range(lo,hi+1))
        lines=["#pragma once", "// Generated from OFL Roboto by bake_locale_fonts.py; see LOCALE-FONT.LICENSE.txt.",
               "// SHA-256: "+SHA256, "#include <LovyanGFX.hpp>", "namespace GalaxyLocale::FontData {"]
        for label,size in SIZES:
            content, nbytes, nglyphs = emit_font(args.font,ranges,label,size)
            lines.append(content)
            print(suffix,label,nglyphs,nbytes)
        lines.append("}")
        (args.outdir/f"LocaleFontData{suffix}.h").write_text("\n".join(lines)+"\n",encoding="utf-8")

if __name__=="__main__":
    main()
