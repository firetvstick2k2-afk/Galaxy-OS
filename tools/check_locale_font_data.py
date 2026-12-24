#!/usr/bin/env python3
"""Check checked-in locale glyph data and coverage without rendering or building."""
from pathlib import Path
import json
import re
root=Path("firmware/galaxy-os/src/locale")
keys={}
for lang in ("de","en","it","ru"):
    entries={}
    for group in ("MenuText","DecoderText","ProgramText"):
        pairs=re.findall(r'inline constexpr const char\* (\w+) = ("(?:[^"\\]|\\.)*");', (root/f"{group}_{lang}.h").read_text())
        assert len(pairs)==len(dict(pairs)) and pairs, (lang,group)
        entries.update({(group,k):json.loads(v) for k,v in pairs})
    keys[lang]=entries
assert all(set(x)==set(keys["de"]) for x in keys.values())
fmt=re.compile(r'%(?:[+\-0-9.]*)(?:ll|l|z)?[diusfxX]')
for key,source in keys["en"].items():
    expected=fmt.findall(source)
    for lang in ("de","it","ru"):
        assert expected==fmt.findall(keys[lang][key]),(key,lang)
for variant, langs in (("Latin",("de","it")), ("Russian",("ru",))):
    txt=(root/f"LocaleFontData{variant}.h").read_text()
    needed={ord(c) for lang in langs for s in keys[lang].values() for c in s}
    for size in ("Small","Medium","Large"):
        bitmap=re.search(rf'{size}Bitmap\[\] PROGMEM = \{{(.*?)\}};',txt,re.S).group(1)
        nbytes=len(re.findall(r'0x[0-9a-f]{2}\b', bitmap))
        glyphs=re.search(rf'{size}Glyph\[\] PROGMEM = \{{(.*?)\}};',txt,re.S).group(1)
        tuples=[tuple(map(int,m)) for m in re.findall(r'\{(\d+), (\d+), (\d+), (\d+), (-?\d+), (-?\d+)\}',glyphs)]
        ranges=re.search(rf'{size}Ranges\[\] PROGMEM = \{{(.*?)\}};',txt,re.S).group(1)
        coverage=set()
        count=0
        for lo,hi,base in re.findall(r'\{(0x[0-9a-f]+), (0x[0-9a-f]+), (\d+)\}',ranges):
            assert int(base)==count
            group=set(range(int(lo,16),int(hi,16)+1))
            coverage.update(group);count+=len(group)
        assert count==len(tuples) and needed<=coverage,(variant,size,needed-coverage)
        for offset,w,h,advance,x,y in tuples:
            assert 0<advance<256 and w<256 and h<256 and -128<=x<128 and -128<=y<128
            assert offset+(w*h+7)//8<=nbytes
        assert nbytes<10000
        print(f"{variant} {size}: {count} glyphs, {nbytes} bitmap bytes, all selected UI characters covered")
print(f"{len(keys['de'])} aligned text keys across DE/EN/IT/RU")
