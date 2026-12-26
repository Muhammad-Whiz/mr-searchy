#!/usr/bin/env python3
"""Stitch the chrome header strip over the full-height tab content capture,
producing a faithful full-window screenshot of a real run. The header is
pasted opaque (RGB): a translucent or empty alpha channel must never erase it."""
import sys
from PIL import Image

header_path, content_path, out_path = sys.argv[1], sys.argv[2], sys.argv[3]

header = Image.open(header_path).convert("RGB")
content = Image.open(content_path).convert("RGB")

canvas = content.copy()
if header.width != canvas.width:
    header = header.resize((canvas.width, header.height))
canvas.paste(header, (0, 0))
canvas.save(out_path, "PNG")
print(f"stitched -> {out_path} ({canvas.width}x{canvas.height})")
