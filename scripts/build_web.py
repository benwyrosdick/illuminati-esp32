#!/usr/bin/env python3
"""Regenerates gzipped PROGMEM headers (src/web_ui.h, src/map_ui.h, src/api_docs.h) from web/."""
import gzip
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WEB = ROOT / "web"
SRC = ROOT / "src"

def to_c_array(name: str, data: bytes) -> str:
    lines = [f"static const uint8_t {name}[] PROGMEM = {{"]
    for i in range(0, len(data), 16):
        chunk = ", ".join(f"0x{b:02x}" for b in data[i : i + 16])
        lines.append(f"  {chunk},")
    lines.append("};")
    lines.append(f"static const size_t {name}_LEN = sizeof({name});")
    return "\n".join(lines)

ui_gz = gzip.compress((WEB / "index.html").read_bytes(), compresslevel=9)
map_gz = gzip.compress((WEB / "map.html").read_bytes(), compresslevel=9)
docs_gz = gzip.compress((WEB / "docs.html").read_bytes(), compresslevel=9)
openapi_gz = gzip.compress((WEB / "openapi.json").read_bytes(), compresslevel=9)

(SRC / "web_ui.h").write_text(
    "#pragma once\n#include <Arduino.h>\n#include <pgmspace.h>\n\n"
    "// Generated from web/index.html via scripts/build_web.py\n"
    + to_c_array("WEB_UI_HTML_GZ", ui_gz) + "\n"
)
(SRC / "map_ui.h").write_text(
    "#pragma once\n#include <Arduino.h>\n#include <pgmspace.h>\n\n"
    "// Generated from web/map.html via scripts/build_web.py\n"
    + to_c_array("MAP_UI_HTML_GZ", map_gz) + "\n"
)
(SRC / "api_docs.h").write_text(
    "#pragma once\n#include <Arduino.h>\n#include <pgmspace.h>\n\n"
    "// Generated from web/docs.html and web/openapi.json via scripts/build_web.py\n"
    + to_c_array("API_DOCS_HTML_GZ", docs_gz) + "\n\n"
    + to_c_array("API_OPENAPI_JSON_GZ", openapi_gz) + "\n"
)
print(f"Built web headers: ui={len(ui_gz)}B, map={len(map_gz)}B, docs={len(docs_gz)}B, openapi={len(openapi_gz)}B")
