#!/usr/bin/env python3
"""Independent packed RX dictionary; only the pinned MIT JSC map data.
Copyright (c) 2018 Jordan Sherer; Copyright (c) 2026 JS8Call (Official).
See firmware/galaxy-os/src/digital/js8/JSC-MIT.LICENSE.txt.
"""
import ast, hashlib, re, struct, sys, zlib
from pathlib import Path
src=Path(sys.argv[1]).read_bytes()
assert hashlib.sha1(f"blob {len(src)}\0".encode()+src).hexdigest()=="42214afd4a190a4bfc8df97aa668484923003601"
# Real JSC uses null-terminated Latin-1 strings, not Tuple.size.
clean=re.sub(r"/\*.*?\*/","",src.decode("utf-8"),flags=re.S)
rows=re.findall(r'\{\s*("(?:\\.|[^"\\])*")\s*,\s*(\d+)\s*,\s*(\d+)\s*\}',clean)
assert len(rows)==262144
words=[]
for q,n,i in rows:
    word=ast.literal_eval(q).encode("latin1").split(b"\0")[0]
    assert int(i)==len(words) and len(word)<=26
    words.append(word)
blocks=[]
for i in range(0,len(words),128):
    plain=b"\0".join(words[i:i+128])+b"\0"
    packed=zlib.compress(plain,9)
    assert len(plain)<=1536 and len(packed)<=800 and zlib.decompress(packed)==plain
    blocks.append(packed)
assert len(blocks)==2048
offsets=[16+4*(len(blocks)+1)]
for block in blocks:offsets.append(offsets[-1]+len(block))
header=b"JSC1"+struct.pack("<III",262144,128,2048)
out=header+struct.pack("<"+"I"*len(offsets),*offsets)+b"".join(blocks)
assert len(out)==offsets[-1] and len(out)<1250000
Path(sys.argv[2]).write_bytes(out)
print(f"MIT JSC packed: {len(words)} entries, {len(out)} bytes, SHA256 {hashlib.sha256(out).hexdigest()}")

# Optional packaged asset must decode to every exact upstream word.
if len(sys.argv)>3:
    asset=Path(sys.argv[3]).read_bytes()
    assert asset[:16]==header and len(asset)<1250000
    table=struct.unpack_from("<"+"I"*2049,asset,16)
    assert table[0]==16+4*2049 and table[-1]==len(asset)
    for i in range(2048):
        start,end=table[i:i+2]
        assert start<end<=len(asset) and end-start<=800
        expected=b"\0".join(words[128*i:128*(i+1)])+b"\0"
        assert zlib.decompress(asset[start:end])==expected
    print("All 262144 packaged words match pinned MIT map exactly.")
