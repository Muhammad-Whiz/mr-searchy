#!/usr/bin/env python3
"""Blackbox — visual spec preview generator.

Generates design/preview/index.html from the SAME machine sources the
product consumes: the BlackboxThemePalette presets in blackbox_theme_engine.cc (parsed
exactly like tools/verify/check_themes.py) and the motion durations in
blackbox_motion.cc. The preview is a static visual SPEC for reviewing hierarchy,
contrast and theme behavior — it is not a functional browser and it says so
on the page.

--check  regenerate and exit non-zero when the committed file differs
         (wired into tools/verify/run_all.sh so the preview cannot drift
         from the engine presets).
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent.parent
IMPL = REPO / "chromium_integration/blackbox/ui/blackbox_theme_engine.cc"
MOTION = REPO / "chromium_integration/blackbox/ui/blackbox_motion.cc"
OUT = REPO / "design/preview/index.html"

PRESET_RE = re.compile(
    r"//\s*name:\s*(?P<name>[^\n]+)\nconstexpr\s+BlackboxThemePalette\s+"
    r"kPreset(?P<ident>\w+)\s*=\s*\{(?P<body>.*?)\n\};", re.DOTALL)
COLOR_RE = re.compile(
    r"SkColorSetRGB\(\s*0x([0-9A-Fa-f]{2})\s*,\s*0x([0-9A-Fa-f]{2})\s*,\s*"
    r"0x([0-9A-Fa-f]{2})\s*\)")
MEMBER_RE = re.compile(r"SkColor\s+(\w+);")
STRUCT_RE = re.compile(r"struct\s+BlackboxThemePalette\s*\{(.*?)\n\};", re.DOTALL)
MOTION_RE = re.compile(
    r"case BlackboxMotionToken::k(\w+):\s*\n\s*spec\.duration_ms\s*=\s*(\d+);")


def parse_presets() -> dict[str, dict]:
    header_members = MEMBER_RE.findall(
        STRUCT_RE.search((REPO / "chromium_integration/blackbox/ui/"
                          "blackbox_theme_engine.h").read_text()).group(1))
    impl = IMPL.read_text()
    presets: dict[str, dict] = {}
    for pm in PRESET_RE.finditer(impl):
        colors = {member: hexv
                  for member, hexv in zip(
                      header_members,
                      ["".join(c).upper()
                       for c in COLOR_RE.findall(pm.group("body"))])}
        presets[pm.group("ident")] = {"name": pm.group("name").strip(),
                                      "colors": colors}
    return presets


LEVELS = {"opaque": "Opaque", "subtle": "Subtle Glass", "clear": "Clear Glass"}


def parse_motion() -> dict[str, int]:
    durations = {}
    for m in MOTION_RE.finditer(MOTION.read_text()):
        durations[m.group(1)] = int(m.group(2))
    return durations


def hierarchy_table() -> str:
    rows = [
        ("Tier 1 — omnibox", "&ge; 40% inner width &ge; 960px window; 280px hard minimum; 36px tall, 16px radius", "blackbox_toolbar_layout.h"),
        ("Tier 2 — navigation", "Back / forward / reload: fixed 40&times;40px, never scaled with window width", "blackbox_toolbar_layout.cc"),
        ("Tier 3 — tertiary", "Star / downloads / menu: 36&times;36px; collapse order star &rarr; nav trio; menu never hides", "blackbox_toolbar_layout.cc"),
        ("Window controls", "36&times;36px hit targets (quietest tier), 14px glyphs; radius follows glass level", "blackbox_window_controls.cc"),
        ("Spacing scale", "4 / 8 / 12 / 16 / 24 px only — any other gap fails the unit tests", "kSpacingScale"),
        ("Focus order", "Omnibox first, then back, forward, reload, tertiary left&rarr;right", "ToolbarFocusOrder()"),
        ("Glass degradation", "No compositor &rarr; Opaque; text contrast stays AA on every level (machine-gated)", "blackbox_theme_engine.cc"),
        ("Motion budget", "Every interactive token &le; 250ms; prefers-reduced-motion collapses to instant cuts", "blackbox_motion.cc"),
    ]
    trs = "".join(
        f'<tr><td><b>{a}</b></td><td>{b}</td><td><code>{cc}</code></td></tr>'
        for a, b, cc in rows)
    return f'<table><thead><tr><th>Element</th><th>Contract (unit-tested)</th><th>Source</th></tr></thead><tbody>{trs}</tbody></table>'


def main() -> int:
    presets = parse_presets()
    motion = parse_motion()
    assert len(presets) == 9, f"expected 9 presets, got {len(presets)}"
    motion_rows = "".join(
        f'<tr><td><code>k{name}</code></td><td>{d} ms</td>'
        f'<td>{"interactive" if d <= 250 else "status"}</td></tr>'
        for name, d in sorted(motion.items(), key=lambda kv: kv[1]))

    themes_js = []
    for ident, preset in presets.items():
        themes_js.append(
            '{"id": "%s", "name": "%s", "colors": %s}' % (
                ident, preset["name"],
                repr(preset["colors"]).replace("'", '"')))
    page = f'''<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Blackbox — Visual Spec Preview (not a browser)</title>
<style>
  :root {{ font-family: system-ui, 'Segoe UI', sans-serif; }}
  body {{ margin: 0; background: #101216; color: #e8eaed; }}
  header {{ padding: 28px 36px 10px; }}
  h1 {{ font-size: 22px; margin: 0 0 6px; }}
  .notice {{ background: #2a2410; border: 1px solid #6b5b1e; color: #f2e2a0;
    padding: 10px 14px; border-radius: 10px; font-size: 13.5px; max-width: 1100px; }}
  .controls {{ padding: 14px 36px; display: flex; gap: 10px; flex-wrap: wrap; }}
  select, button {{ background: #1c2026; color: #e8eaed; border: 1px solid #343a44;
    border-radius: 9px; padding: 8px 12px; font-size: 13px; }}
  .stage {{ padding: 6px 36px 40px; }}
  .shell {{ width: 100%; max-width: 1280px; border-radius: 12px; box-shadow: 0 18px 60px rgba(0,0,0,.5); }}
  section {{ padding: 0 36px 26px; max-width: 1280px; }}
  h2 {{ font-size: 16px; color: #aab2bd; margin: 28px 0 10px; }}
  table {{ border-collapse: collapse; width: 100%; font-size: 13px; }}
  th, td {{ border: 1px solid #2a3038; padding: 8px 12px; text-align: left; vertical-align: top; }}
  th {{ color: #aab2bd; font-weight: 600; background: #16191d; }}
  td code {{ color: #9ecbff; }}
  .chips {{ display: flex; gap: 8px; flex-wrap: wrap; }}
  .chip {{ background: #1c2026; border: 1px solid #343a44; border-radius: 999px;
    padding: 6px 12px; font-size: 12.5px; color: #cfd6de; }}
</style>
</head>
<body>
<header>
  <h1>Blackbox — Visual Spec Preview</h1>
  <div class="notice"><b>DESIGN PREVIEW — VISUAL SPEC ONLY.</b> This page is generated
  directly from the product's theme-engine presets (blackbox_theme_engine.cc) and motion
  tokens (blackbox_motion.cc) by tools/assets/generate_ui_preview.py. It shows the intended
  visual hierarchy of the browser shell; it is <b>not a functional browser</b> and
  performs no navigation. The real shell ships from the approved build host
  (docs/implementation/STEPS_1_5_PLAYBOOK.md).</div>
</header>
<div class="controls">
  <label>Theme: <select id="theme"></select></label>
  <label>Glass: <select id="level">
    <option value="opaque">Opaque</option>
    <option value="subtle" selected>Subtle Glass</option>
    <option value="clear">Clear Glass</option>
  </select></label>
  <span class="chip" id="contrast-chip"></span>
</div>
<div class="stage" id="stage"></div>
<section>
  <h2>Visual hierarchy contract (asserted by unit tests, not by eye)</h2>
  {hierarchy_table()}
  <h2>Motion tokens (real values from blackbox_motion.cc)</h2>
  <table><thead><tr><th>Token</th><th>Duration</th><th>Class</th></tr></thead>
  <tbody>{motion_rows}</tbody></table>
  <h2>Palette tokens of the selected theme</h2>
  <div class="chips" id="palette"></div>
</section>
<script>
const THEMES = [{",".join(themes_js)}];
const LEVELS = {repr(LEVELS).replace("'", '"')};
function applyScrim(hex, level) {{
  const dark = (parseInt(hex.slice(0,2),16)+parseInt(hex.slice(2,4),16)+parseInt(hex.slice(4,6),16)) < 384;
  const alpha = level==="opaque" ? 0 : (level==="subtle" ? (dark?90:64) : (dark?128:96));
  if (!alpha) return hex;
  const scrimHex = dark ? "000000" : "FFFFFF";
  let out = "";
  for (let i=0;i<6;i+=2) {{
    const s = parseInt(scrimHex.slice(i,i+2),16), d = parseInt(hex.slice(i,i+2),16);
    out += Math.floor((s*alpha + d*(255-alpha))/255).toString(16).padStart(2,"0").toUpperCase();
  }}
  return out;
}}
function contrast(a, b) {{
  const lum = h => {{
    const c = [0,2,4].map(i => {{ const v = parseInt(h.slice(i,i+2),16)/255;
      return v <= 0.03928 ? v/12.92 : Math.pow((v+0.055)/1.055, 2.4); }});
    return 0.2126*c[0] + 0.7152*c[1] + 0.0722*c[2];
  }};
  const l1 = lum(a), l2 = lum(b);
  return ((Math.max(l1,l2)+0.05)/(Math.min(l1,l2)+0.05)).toFixed(2);
}}
function render() {{
  const t = THEMES.find(x => x.id === document.getElementById("theme").value);
  const level = document.getElementById("level").value;
  const c = t.colors;
  const surface = applyScrim(c.surface, level);
  const stage = document.getElementById("stage");
  stage.innerHTML = `
  <svg viewBox="0 0 1280 800" class="shell">
    <rect width="1280" height="800" rx="12" fill="#${{c.background}}"/>
    <rect x="0" y="0" width="1280" height="52" fill="#${{surface}}"/>
    <rect x="0" y="51" width="1280" height="1" fill="#${{c.divider}}"/>
    <rect x="1216" y="24" r="7" height="1" width="1" fill="none"/>
    <circle cx="1216" cy="24" r="7" fill="none" stroke="#${{c.text_secondary}}" stroke-width="1.2"/>
    <path d="M1213 24h6" stroke="#${{c.text_secondary}}" stroke-width="1.4" fill="none" stroke-linecap="round"/>
    <circle cx="1238" cy="24" r="7" fill="none" stroke="#${{c.text_secondary}}" stroke-width="1.2"/>
    <path d="M1235 27v-6h6v6z" stroke="#${{c.text_secondary}}" stroke-width="1.4" fill="none" stroke-linecap="round"/>
    <circle cx="1260" cy="24" r="7" fill="none" stroke="#${{c.text_secondary}}" stroke-width="1.2"/>
    <path d="M1257 21l6 6M1263 21l-6 6" stroke="#${{c.text_secondary}}" stroke-width="1.4" fill="none" stroke-linecap="round"/>
    <rect x="8" y="10" width="220" height="34" rx="10" fill="#${{c.tab_active_background}}"/>
    <rect x="8" y="44" width="220" height="2" rx="1" fill="#${{c.accent}}"/>
    <circle cx="26" cy="27" r="6" fill="#${{c.accent}}"/>
    <text x="42" y="32" fill="#${{c.text_primary}}" font-size="13" font-weight="600">Chromium docs — Build</text>
    <path d="M216 24l4 4 4-4" stroke="#${{c.text_secondary}}" stroke-width="1.2" fill="none"/>
    <circle cx="254" cy="27" r="6" fill="none" stroke="#${{c.text_secondary}}" stroke-width="1.2"/>
    <text x="270" y="31" fill="#${{c.text_secondary}}" font-size="12">Performance plan</text>
    <path d="M404 27h8M408 23l4 4-4 4" stroke="#${{c.text_secondary}}" stroke-width="1.1" fill="none"/>
    <circle cx="446" cy="27" r="6" fill="none" stroke="#${{c.text_secondary}}" stroke-width="1.2"/>
    <text x="462" y="31" fill="#${{c.text_secondary}}" font-size="12">Theme engine</text>
    <path d="M542 27h8M546 23l4 4-4 4" stroke="#${{c.text_secondary}}" stroke-width="1.1" fill="none"/>
    <rect x="570" y="16" width="28" height="24" rx="7" fill="none" stroke="#${{c.text_secondary}}" stroke-width="1.2"/>
    <path d="M576 28h16M584 20v16" stroke="#${{c.text_secondary}}" stroke-width="1.2"/>
    <rect x="0" y="52" width="1280" height="48" fill="#${{surface}}"/>
    <rect x="0" y="99" width="1280" height="1" fill="#${{c.divider}}"/>
    <path d="M30 70l-8 6 8 6" stroke="#${{c.text_primary}}" stroke-width="1.6" fill="none"/>
    <path d="M66 70l8 6-8 6" stroke="#${{c.text_secondary}}" stroke-width="1.6" fill="none"/>
    <path d="M96 64a10 10 0 1 1-3 8" stroke="#${{c.text_primary}}" stroke-width="1.6" fill="none"/>
    <path d="M93 62v6h6" stroke="#${{c.text_primary}}" stroke-width="1.4" fill="none"/>
    <rect x="168" y="60" width="880" height="32" rx="16" fill="#${{applyScrim(c.surface_elevated, level)}}"/>
    <rect x="168" y="60" width="880" height="32" rx="16" fill="none" stroke="#${{c.accent}}" stroke-width="1"/>
    <circle cx="190" cy="76" r="7" fill="none" stroke="#${{c.text_secondary}}" stroke-width="1.2"/>
    <text x="208" y="81" fill="#${{c.text_primary}}" font-size="13">blackbox://settings/themes</text>
    <rect x="1024" y="70" width="2" height="12" fill="#${{c.accent}}"/>
    <circle cx="1052" cy="76" r="6" fill="none" stroke="#${{c.text_secondary}}" stroke-width="1.1"/>
    <path d="M1076 80v-8l4-3 4 3v8z" stroke="#${{c.text_secondary}}" stroke-width="1.2" fill="none"/>
    <path d="M1108 68v10m0 0a2.5 2.5 0 1 1-.1 0" stroke="#${{c.text_secondary}}" stroke-width="1.3" fill="none"/>
    <path d="M1136 82h12m-2-2 2 2-2 2" stroke="#${{c.text_secondary}}" stroke-width="1.3" fill="none"/>
    <rect x="0" y="100" width="1280" height="700" fill="#${{c.background}}"/>
    <rect x="72" y="168" width="220" height="34" rx="17" fill="#${{applyScrim(c.surface_elevated, level)}}"/>
    <text x="92" y="190" fill="#${{c.text_primary}}" font-size="14" font-weight="600">Getting started</text>
    <text x="72" y="248" fill="#${{c.text_primary}}" font-size="34" font-weight="700">Blackbox</text>
    <text x="72" y="284" fill="#${{c.text_secondary}}" font-size="16">Real Chromium engine. Graphite Glass UI. Nine themes.</text>
    <rect x="72" y="316" width="460" height="1" fill="#${{c.divider}}"/>
    <text x="72" y="352" fill="#${{c.text_primary}}" font-size="14" font-weight="600">Type a URL or search — this shell ships when the build host lands.</text>
    <rect x="72" y="376" width="380" height="40" rx="12" fill="#${{applyScrim(c.surface_elevated, level)}}"/>
    <text x="92" y="401" fill="#${{c.text_secondary}}" font-size="13">example.com → https://example.com (omnibox policy, unit-tested)</text>
  </svg>`;
  const eff = level==="opaque" ? c.surface : surface;
  const ratio = contrast(c.text_primary, eff);
  document.getElementById("contrast-chip").textContent =
    `text vs surface @ ${{t.name}} / ${{LEVELS[level]}}: ${{ratio}}:1 (AA needs 4.50)`;
  const pal = document.getElementById("palette");
  pal.innerHTML = Object.entries(c).map(([k, v]) =>
    `<span class="chip"><span style="display:inline-block;width:12px;height:12px;border-radius:3px;background:#${{v}};vertical-align:-1px;margin-right:6px"></span>${{k}} #${{v}}</span>`).join("");
}}
const sel = document.getElementById("theme");
THEMES.forEach(t => {{ const o = document.createElement("option"); o.value = t.id; o.textContent = t.name; sel.appendChild(o); }});
sel.value = "GraphiteGlass";
document.getElementById("level").addEventListener("change", render);
sel.addEventListener("change", render);
render();
</script>
</body>
</html>
'''
    OUT.parent.mkdir(parents=True, exist_ok=True)
    if "--check" in sys.argv:
        if OUT.exists() and OUT.read_text() == page:
            print("ui preview in sync (design/preview/index.html)")
            return 0
        print("FAIL: design/preview/index.html differs from generated output; "
              "run: python3 tools/assets/generate_ui_preview.py")
        return 1
    OUT.write_text(page)
    print(f"ui preview written: {OUT} ({len(presets)} themes, "
          f"{len(motion)} motion tokens)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
