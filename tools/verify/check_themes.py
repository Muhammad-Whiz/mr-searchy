#!/usr/bin/env python3
"""Blackbox — theme token gate.

Parses the BlackboxThemePalette struct order from blackbox_theme_engine.h and the preset
blocks from blackbox_theme_engine.cc, then enforces:

  1. exactly 9 presets, unique `// name:` values, in sync with BlackboxThemeId
  2. hex comments equal the SkColorSetRGB arguments (no drift)
  3. WCAG AA (>= 4.5:1): text_primary vs background / surface / elevated,
     text_secondary vs surface
  4. WCAG UI-component contrast (>= 3.0:1): accent, success, warning, danger
     vs background
  5. glass scrim math: text_primary vs scrim-composited surface stays >= 4.5:1
     for Subtle and Clear glass (same arithmetic as the C++ ScrimOver())

This gate is the machine replacement for "check the colors by eye". Failing
output is printed per token so the fix is obvious. Run: python3
tools/verify/check_themes.py (wired into tools/verify/run_all.sh).
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent.parent
HEADER = REPO / "chromium_integration/blackbox/ui/blackbox_theme_engine.h"
IMPL = REPO / "chromium_integration/blackbox/ui/blackbox_theme_engine.cc"

# tokens in struct order, extracted from the header
STRUCT_RE = re.compile(
    r"struct\s+BlackboxThemePalette\s*\{(.*?)\n\};", re.DOTALL)
MEMBER_RE = re.compile(r"SkColor\s+(\w+);")
PRESET_RE = re.compile(
    r"//\s*name:\s*(?P<name>[^\n]+)\nconstexpr\s+BlackboxThemePalette\s+"
    r"kPreset(?P<ident>\w+)\s*=\s*\{(?P<body>.*?)\n\};",
    re.DOTALL)
COLOR_RE = re.compile(
    r"SkColorSetRGB\(\s*0x([0-9A-Fa-f]{2})\s*,\s*0x([0-9A-Fa-f]{2})\s*,\s*"
    r"0x([0-9A-Fa-f]{2})\s*\),\s*(?://\s*(?P<comment>.*))?")
HEX_RE = re.compile(r"#([0-9A-Fa-f]{6})")

ENUM_RE = re.compile(r"enum class BlackboxThemeId\s*\{(.*?)\};", re.DOTALL)


def rel_luminance(hex6: str) -> float:
    def chan(v: int) -> float:
        s = v / 255.0
        return s / 12.92 if s <= 0.03928 else ((s + 0.055) / 1.055) ** 2.4

    r, g, b = (int(hex6[i:i + 2], 16) for i in (0, 2, 4))
    return 0.2126 * chan(r) + 0.7152 * chan(g) + 0.0722 * chan(b)


def contrast(a: str, b: str) -> float:
    la, lb = rel_luminance(a), rel_luminance(b)
    hi, lo = max(la, lb), min(la, lb)
    return (hi + 0.05) / (lo + 0.05)


def scrim(surface: str, dark_surface: bool, level: str) -> str:
    alpha = {"opaque": 0,
             "subtle": (90 if dark_surface else 64),
             "clear": (128 if dark_surface else 96)}[level]
    if alpha == 0:
        return surface
    scrim_hex = "000000" if dark_surface else "FFFFFF"
    out = []
    for i in (0, 2, 4):
        s = int(scrim_hex[i:i + 2], 16)
        d = int(surface[i:i + 2], 16)
        out.append((s * alpha + d * (255 - alpha)) // 255)
    return "".join(f"{v:02X}" for v in out)


def dark_surface(hex6: str) -> bool:
    r, g, b = (int(hex6[i:i + 2], 16) for i in (0, 2, 4))
    return (r + g + b) < 3 * 128


def main() -> int:
    failures: list[str] = []

    header = HEADER.read_text(encoding="utf-8")
    impl = IMPL.read_text(encoding="utf-8")

    m = STRUCT_RE.search(header)
    if not m:
        print("FAIL: BlackboxThemePalette struct not found in header")
        return 1
    members = MEMBER_RE.findall(m.group(1))
    if len(members) != 12:
        failures.append(f"struct member count = {len(members)}, expected 12")

    enum_m = ENUM_RE.search(header)
    enum_ids = []
    if enum_m:
        for line in enum_m.group(1).splitlines():
            em = re.match(r"\s*k(\w+)\s*,", line)
            if em:
                enum_ids.append(em.group(1))

    presets: dict[str, dict[str, str]] = {}
    for pm in PRESET_RE.finditer(impl):
        name = pm.group("name").strip()
        ident = pm.group("ident")
        colors: list[tuple[str, str]] = []  # (hex, comment)
        for cm in COLOR_RE.finditer(pm.group("body")):
            hexv = "".join(cm.group(1, 2, 3)).upper()
            comment_hex = HEX_RE.search(cm.group("comment") or "")
            colors.append((hexv, comment_hex.group(1).upper() if comment_hex else ""))
        presets[ident] = {"name": name, "colors": colors}

    # 1. count + identity sync
    if len(presets) != 9:
        failures.append(f"preset count = {len(presets)}, expected 9")
    for ident in presets:
        if not any(ident.lower() == e.lower().replace("_", "") for e in enum_ids):
            failures.append(f"preset '{ident}' has no BlackboxThemeId counterpart")
    names = [p["name"] for p in presets.values()]
    if len(set(names)) != len(names):
        failures.append(f"duplicate display names: {names}")

    # 2..5. per-preset checks
    aa = {"text_primary": 4.5, "text_secondary": 4.5}
    component = {"accent": 3.0, "success": 3.0, "warning": 3.0, "danger": 3.0}

    for ident, preset in presets.items():
        label = preset["name"]
        if len(preset["colors"]) != 12:
            failures.append(
                f"{label}: {len(preset['colors'])} colors, expected 12")
            continue
        palette = {}
        for token, (hexv, comment_hex) in zip(members, preset["colors"]):
            palette[token] = hexv
            # comment drift check
            if comment_hex and comment_hex != hexv:
                failures.append(
                    f"{label}.{token}: comment #{comment_hex} != value #{hexv}")
        bg = palette["background"]
        surf = palette["surface"]
        elev = palette["surface_elevated"]
        for token, floor in aa.items():
            for against in (bg, surf, elev) if token == "text_primary" else (surf,):
                ratio = contrast(palette[token], against)
                if ratio < floor:
                    failures.append(
                        f"{label}.{token} vs {token.split('_')[1] if token=='text_primary' else 'surface'}"
                        f" = {ratio:.2f} < {floor}")
        for token, floor in component.items():
            ratio = contrast(palette[token], bg)
            if ratio < floor:
                failures.append(
                    f"{label}.{token} vs background = {ratio:.2f} < {floor}")
        # glass scrim guarantee for text_primary on every translucent level
        dark = dark_surface(surf)
        for level in ("subtle", "clear"):
            eff = scrim(surf, dark, level)
            ratio = contrast(palette["text_primary"], eff)
            if ratio < 4.5:
                failures.append(
                    f"{label}.text_primary vs scrimmed surface ({level}) "
                    f"= {ratio:.2f} < 4.5")

    if failures:
        print(f"FAIL: {len(failures)} theme violation(s):")
        for f in failures:
            print(f"  - {f}")
        return 1

    print(f"PASS: 9 themes, 12 tokens each, comments in sync; "
          f"AA text contrast + 3:1 component contrast verified; "
          f"scrim keeps AA at subtle+clear glass for all 9 themes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
