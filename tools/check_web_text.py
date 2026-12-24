#!/usr/bin/env python3
"""Check that all browser template keys have exactly four UTF-8 translations."""
import json
import re
from pathlib import Path
src = Path(__file__).resolve().parents[1] / "firmware/galaxy-os/src"
rows = {}
for line in (src / "locale/WebTextCatalog.inc").read_text(encoding="utf-8").splitlines():
    if not line or line.startswith("//"):
        continue
    match = re.fullmatch(r"GALAXY_WEB_TEXT\((\w+), (.*)\)", line)
    assert match, f"invalid row {line}"
    key, payload = match.groups()
    assert key not in rows, f"duplicate row: {key}"
    values = json.loads("[" + payload + "]")
    assert len(values) == 4 and all(isinstance(v, str) and v for v in values), key
    assert all(not any(ord(c) < 32 for c in value) for value in values), key
    rows[key] = values
files = ["network/GalaxyWebPages.h", "network/GalaxyWebRender.h", "network/WifiClient.cpp"]
for filename in files:
    text = (src / filename).read_text(encoding="utf-8")
    # Ignore explanatory C++ lines (not actual template markers).
    text = "\n".join(line for line in text.splitlines() if not line.lstrip().startswith("//"))
    for key in re.findall(r"\{\{(?:web|webjs):(\w+)\}\}", text):
        assert key in rows, f"{filename}: unknown browser key {key}"
    for key in re.findall(r"GalaxyLocale::WebText::(\w+)", text):
        assert key in rows or key == "lookup", f"{filename}: unknown browser member {key}"
print(f"{len(rows)} aligned browser text keys across DE/EN/IT/RU")
