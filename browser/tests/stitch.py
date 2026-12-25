#!/usr/bin/env python3
"""Stitch the chrome header strip over the full-height tab content capture,
producing a faithful full-window screenshot of a real run."""
import sys
from PIL import Image

header_path, content_path, out_path = sys.argv[1], sys.argv[2], sys.argv[3]

header = Image.open(header_path).convert("RGBA")
content = Image.open(content_path).convert("RGBA")

canvas = content.copy()
if header.width == canvas.width or True:
    h = header.resize((canvas.width, header.height)) if header.width != canvas.width else header
    canvas.paste(h, (0, 0), h)
canvas.convert("RGB").save(out_path, "PNG")
print(f"stitched -> {out_path} ({canvas.width}x{canvas.height})")
