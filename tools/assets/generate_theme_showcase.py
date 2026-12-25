#!/usr/bin/env python3
"""Blackbox — theme showcase generator.

Parses the theme presets VERBATIM from
chromium_integration/blackbox/ui/blackbox_theme_engine.cc (the single source of
truth) and renders SVG preview cards for the 9 themes. The output is a
design-token preview — explicitly NOT a screenshot of the running browser;
runtime evidence only exists after the first real build (TEST_PLAN §2).

Also validates that the committed SVGs are in sync: run with --check to
regenerate in memory and diff against the committed files (CI gate).
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
ENGINE_CC = REPO / "chromium_integration/blackbox/ui/blackbox_theme_engine.cc"
OUT_DIR = REPO / "assets/ui/themes"

FIELDS = [
    "background", "surface", "surface_elevated", "text_primary",
    "text_secondary", "accent", "accent_secondary", "success", "warning",
    "danger", "tab_active_background", "divider",
]

# Order and display names (theme id -> card title / subtitle).
THEMES = [
    ("kGraphiteGlass", "Graphite Glass", "signature dark - default"),
    ("kDaylight", "Daylight", "clean light"),
    ("kMidnight", "Midnight", "deep blue-black"),
    ("kNordFrost", "Nord Frost", "cool nordic glass"),
    ("kSakuraBloom", "Sakura Bloom", "soft pink glass"),
    ("kMatchaGarden", "Matcha Garden", "calm green glass"),
    ("kAmberDusk", "Amber Dusk", "warm evening glass"),
    ("kOceanDeep", "Ocean Deep", "abyssal blue glass"),
    ("kSolarFlare", "Solar Flare", "high-energy warm"),
]


def parse_presets() -> dict[str, dict[str, str]]:
    text = ENGINE_CC.read_text(encoding="utf-8")
    presets: dict[str, dict[str, str]] = {}
    for m in re.finditer(
        r"constexpr BlackboxThemePalette kPreset(\w+) = \{(.*?)\};", text, re.S
    ):
        name, body = m.group(1), m.group(2)
        colors = {}
        for line in body.splitlines():
            cm = re.search(
                r"SkColorSetRGB\(0x([0-9A-Fa-f]{2}), 0x([0-9A-Fa-f]{2}), 0x([0-9A-Fa-f]{2})\)",
                line,
            )
            if not cm:
                continue
            comment = ""
            if "//" in line:
                comment = line.split("//", 1)[1].strip()
            key = comment.split()[0] if comment else None
            # Preset comments abbreviate "surface_elevated" as "elevated".
            if key == "elevated":
                key = "surface_elevated"
            if key and key in FIELDS:
                colors[key] = "#{:02X}{:02X}{:02X}".format(
                    int(cm.group(1), 16), int(cm.group(2), 16), int(cm.group(3), 16)
                )
        missing = [f for f in FIELDS if f not in colors]
        if missing:
            raise SystemExit(f"preset kPreset{name}: missing {missing}")
        presets[name] = colors
    expected = {t[0][len("k"):] for t in THEMES}
    got = set(presets)
    if got != expected:
        raise SystemExit(
            f"preset mismatch: engine has {sorted(got)}, showcase expects {sorted(expected)}"
        )
    return presets


def luminance(hex_color: str) -> float:
    r, g, b = (int(hex_color[i:i + 2], 16) / 255 for i in (1, 3, 5))
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def on_color(bg: str) -> str:
    return "#101318" if luminance(bg) > 0.5 else "#F2F4F8"


def theme_card(tid: str, title: str, subtitle: str, c: dict[str, str]) -> str:
    content = c["surface"]
    txt = on_color(c["background"])
    sub = on_color(content)
    swatches = []
    x = 26
    for key in ["accent", "accent_secondary", "success", "warning", "danger"]:
        swatches.append(
            f'<rect x="{x}" y="218" width="52" height="10" rx="5" fill="{c[key]}"/>'
            f'<text x="{x + 26}" y="240" font-size="9" fill="{sub}" text-anchor="middle" font-family="monospace">{c[key][1:]}</text>'
        )
        x += 62
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="360" height="260" viewBox="0 0 360 260" role="img" aria-label="{title} theme preview">
  <rect width="360" height="260" rx="14" fill="{c["background"]}"/>
  <rect x="0" y="0" width="360" height="52" rx="14" fill="{c["surface"]}"/>
  <rect x="16" y="12" width="96" height="26" rx="13" fill="{c["tab_active_background"]}"/>
  <rect x="24" y="22" width="46" height="5" rx="2.5" fill="{c["accent"]}"/>
  <rect x="122" y="14" width="58" height="22" rx="11" fill="{c["surface_elevated"]}"/>
  <rect x="196" y="14" width="140" height="22" rx="11" fill="{c["surface_elevated"]}" stroke="{c["divider"]}"/>
  <rect x="206" y="22" width="52" height="5" rx="2.5" fill="{c["text_secondary"]}"/>
  <circle cx="330" cy="25" r="7" fill="none" stroke="{c["accent"]}" stroke-width="2"/>
  <rect x="16" y="66" width="328" height="86" rx="10" fill="{content}"/>
  <rect x="30" y="82" width="180" height="9" rx="4.5" fill="{c["text_primary"]}"/>
  <rect x="30" y="100" width="280" height="6" rx="3" fill="{c["text_secondary"]}"/>
  <rect x="30" y="114" width="246" height="6" rx="3" fill="{c["text_secondary"]}"/>
  <rect x="30" y="132" width="96" height="14" rx="7" fill="{c["accent"]}"/>
  {''.join(swatches)}
  <text x="16" y="256" font-size="13" font-weight="600" fill="{txt}" font-family="sans-serif">{title}</text>
  <text x="344" y="256" font-size="10" fill="{sub}" text-anchor="end" font-family="sans-serif">{subtitle}</text>
</svg>
'''


def overview(presets: dict[str, dict[str, str]]) -> str:
    cells = []
    for i, (tid, title, subtitle) in enumerate(THEMES):
        c = presets[tid[len("k"):]]
        x = (i % 3) * 300 + 30
        y = (i // 3) * 190 + 60
        cells.append(
            f'<g transform="translate({x},{y}) scale(0.8)">'
            f'<rect width="270" height="190" rx="12" fill="{c["background"]}"/>'
            f'<rect width="270" height="40" rx="12" fill="{c["surface"]}"/>'
            f'<rect x="12" y="10" width="70" height="20" rx="10" fill="{c["tab_active_background"]}"/>'
            f'<rect x="20" y="17" width="34" height="5" rx="2.5" fill="{c["accent"]}"/>'
            f'<rect x="12" y="52" width="246" height="60" rx="8" fill="{c["surface_elevated"]}"/>'
            f'<rect x="24" y="62" width="130" height="7" rx="3.5" fill="{c["text_primary"]}"/>'
            f'<rect x="24" y="78" width="200" height="5" rx="2.5" fill="{c["text_secondary"]}"/>'
            f'<rect x="24" y="90" width="170" height="5" rx="2.5" fill="{c["text_secondary"]}"/>'
            f'<rect x="12" y="122" width="34" height="16" fill="{c["accent"]}" rx="4"/>'
            f'<rect x="52" y="122" width="34" height="16" fill="{c["accent_secondary"]}" rx="4"/>'
            f'<rect x="92" y="122" width="34" height="16" fill="{c["success"]}" rx="4"/>'
            f'<rect x="132" y="122" width="34" height="16" fill="{c["warning"]}" rx="4"/>'
            f'<rect x="172" y="122" width="34" height="16" fill="{c["danger"]}" rx="4"/>'
            f'<text x="12" y="162" font-size="14" font-weight="600" fill="{on_color(c["background"])}" font-family="sans-serif">{title}</text>'
            f'<text x="258" y="162" font-size="10" fill="{on_color(c["surface"])}" text-anchor="end" font-family="sans-serif">{subtitle}</text>'
            f'</g>'
        )
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="920" height="640" viewBox="0 0 920 640" role="img" aria-label="Blackbox 9 themes">
  <rect width="920" height="640" fill="#0D1017"/>
  <text x="30" y="40" font-size="20" font-weight="700" fill="#F2F4F8" font-family="sans-serif">Blackbox — 9 themes (Graphite Glass token system)</text>
  <text x="30" y="598" font-size="11" fill="#8B93A3" font-family="sans-serif">Design-token previews generated from blackbox_theme_engine.cc — not screenshots; each theme ships Opaque / Subtle Glass / Clear Glass variants.</text>
  {''.join(cells)}
</svg>
'''


def main() -> int:
    presets = parse_presets()
    generated: dict[str, str] = {}
    for tid, title, subtitle in THEMES:
        key = tid[len("k"):]
        name = re.sub(r"(?<!^)(?=[A-Z])", "-", key).lower()
        generated[f"{name}.svg"] = theme_card(tid, title, subtitle, presets[key])
    generated["all-9-themes.svg"] = overview(presets)

    if "--check" in sys.argv:
        drift = []
        for name, content in generated.items():
            path = OUT_DIR / name
            if not path.exists() or path.read_text(encoding="utf-8") != content:
                drift.append(name)
        if drift:
            print(f"theme showcase DRIFT: {drift} — rerun tools/assets/generate_theme_showcase.py")
            return 1
        print(f"theme showcase in sync ({len(generated)} files)")
        return 0

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    for name, content in generated.items():
        (OUT_DIR / name).write_text(content, encoding="utf-8")
        print(f"wrote {OUT_DIR / name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
