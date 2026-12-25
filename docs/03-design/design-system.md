# Design System — "Graphite Glass"

> **Blackbox** Phase 1 · Doc E-1 · Status: ready for review · Mockups: `assets/ui/` (gallery in E-2)

## 1. Color tokens

| Token | Value | Use |
|---|---|---|
| Obsidian | `#0D0F14` | Deep background |
| Graphite | `#171A21` | Panels, chrome |
| Graphite-2 | `#1E222B` | Elevated surfaces |
| Soft White | `#F5F6F8` | Primary text |
| Titanium Silver | `#A8B0BF` | Secondary text, borders |
| Electric Blue | `#3D7FFF` | Primary accent, actions |
| Violet | `#7C5CFF` | AI surfaces, gradients |
| Emerald | `#2BB673` | Security/positive states |
| Amber | `#FFB454` | Warnings, PDF highlights |
| Signal Red | `#FF5C5C` | Destructive/blocked |

Light theme maps 1:1 (Ivory variant in the theme editor mockup); themes are token files, not hardcoded colors.

## 2. Glassmorphism system (appearance engine)

Every surface is a **tokenized glass panel**: `fill = base @ opacity α`, `border = 1px @ 14%`, `backdrop blur = β px`, `radius = r px`, `density = d`. The appearance engine exposes:

1. **Transparency:** per-surface alpha (0–100%) with a global "reduce transparency" switch (maps to flat render — accessibility, see § 6).
2. **Blur:** backdrop radius per surface class (chrome/panels/overlays), auto-reduced on battery saver.
3. **Theme import/export:** single `.mrstheme` file = JSON tokens (colors, alphas, blurs, radii, typography, motion, density) + preview PNG; signature-verified for shared themes.
4. **Live theme editor:** every control edits the running UI instantly (mockup 08); presets: Graphite, Ivory, Titanium, Aurora.
5. **Typography:** scale with per-step user scaling (0.85–1.5×), four weights, tabular numerals for meters.
6. **Radius & density:** compact/comfortable/spacious; radius 6–20 px.

## 3. Layout system

- **Tab orientation:** horizontal, vertical (tree with nesting + groups), auto (width-adaptive collapse to icons).
- **Sidebars:** left (workspace rail), right (AI/PDF/privacy docks), either can pin/float/auto-hide.
- **Bottom dock:** mini-apps, downloads, media controls; resizable, hideable.
- **Floating panels:** draggable glass panels for AI, screenshots, notes; snap to edges.
- **Spaces (workspaces):** named, colored, per-workspace everything (sessions, cookies, extensions, appearance, AI context) — mockup 04.
- **Split view:** 2–4 panes per window, per workspace memory (Chromium `split_tabs` component verified as base).

## 4. Motion system

1. **Spring physics** for panels, tab drags, palette (stiffness/damping tokenized).
2. **Budgets:** chrome animations ≤ 180 ms; page transitions ≤ 240 ms; 60 FPS floor, 120 FPS on high-refresh displays — measured, not assumed (perf doc).
3. **`prefers-reduced-motion` is a first-class token set**: springs → fades, parallax disabled, dock pulse off; plus manual "reduce motion" in settings (mockup parity in dark/light).
4. **No animation for its own sake**: motion communicates state (where a tab went, what a panel is attached to). Nothing loops forever except focused-state affordances ≤ 2 concurrently.

## 5. Iconography & mascot

- Single-weight geometric icon set; 16/20 px grid, 1.5 px strokes.
- **Mascot "Blackbox"** — a minimal search-owl: two luminous eyes, glass body, magnifier. Used: onboarding, empty states, update errors, "taking a break" sleep states. Rules: ≤ 3 animations, none mid-task, `reduced-motion` respected, never on top of user content.

## 6. Accessibility

- WCAG AA contrast in both themes (tokens carry contrast pairs, CI-checked).
- Flat-mode rendering (transparency off) that keeps hierarchy via borders.
- Full keyboard operation; command palette exposes every action; screen-reader labels on all custom surfaces.
- Motion: § 4.3.

## 7. The 30 visual deliverables — mapping

Brief § 23 requires 30 visual deliverables. Phase 1 ships **10 rendered design comps now** (`assets/ui/`, real SVG renders, clearly labeled design mockups — not product screenshots); the remaining 20 are specified and scheduled into the design program (each has a spec section in E-2). No mockup may be presented as a finished browser.
