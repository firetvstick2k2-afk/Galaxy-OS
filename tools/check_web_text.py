#!/usr/bin/env python3
"""Check that all browser template keys have exactly four UTF-8 translations."""
import json
import subprocess
import sys
import re
from pathlib import Path
src = Path(__file__).resolve().parents[1] / "firmware/galaxy-os/src"
rows = {}
for line in (src / "locale/WebTextCatalog.h").read_text(encoding="utf-8").splitlines():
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
files = ["network/GalaxyWebPages.h", "network/GalaxyWebRender.h", "network/WifiClient.cpp", "programmes/CwTrainerPage.h"]
for filename in files:
    text = (src / filename).read_text(encoding="utf-8")
    # Ignore explanatory C++ lines (not actual template markers).
    text = "\n".join(line for line in text.splitlines() if not line.lstrip().startswith("//"))
    for key in re.findall(r"\{\{(?:web|webjs):(\w+)\}\}", text):
        assert key in rows, f"{filename}: unknown browser key {key}"
    for key in re.findall(r"GalaxyLocale::WebText::(\w+)", text):
        assert key in rows or key == "lookup", f"{filename}: unknown browser member {key}"
print(f"{len(rows)} aligned browser text keys across DE/EN/IT/RU")

# Parse the rendered JavaScript for each language in CI (no browser/hardware).
# Runtime numeric region fields are represented by valid sample values.
if "--check-js" in sys.argv:
    page = (src / "network/GalaxyWebPages.h").read_text(encoding="utf-8") + "\n" + (src / "programmes/CwTrainerPage.h").read_text(encoding="utf-8")
    fields = {"fm_min": "64.0", "fm_max": "108.0",
              "fm_min_hz": "64000000", "fm_max_hz": "108000000"}
    scripts = re.findall(r"<SCRIPT>(.*?)</SCRIPT>", page, re.I | re.S)
    assert scripts, "no browser scripts found"
    for index, language in enumerate(("de", "en", "it", "ru")):
        def js_value(match):
            return json.dumps(rows[match.group(1)][index], ensure_ascii=False).replace("<", "\\u003C").replace(">", "\\u003E").replace("&", "\\u0026")
        for script in scripts:
            rendered = re.sub(r"\{\{webjs:(\w+)\}\}", js_value, script)
            rendered = re.sub(r"\{\{(\w+)\}\}", lambda m: fields[m.group(1)], rendered)
            assert not re.search(r"\{\{(?:web|webjs):", rendered), "unrendered browser text"
            subprocess.run(["node", "--check", "-"], input=rendered, text=True, check=True)
        print(f"Rendered browser JavaScript syntax {language}: {len(scripts)} scripts passed")
