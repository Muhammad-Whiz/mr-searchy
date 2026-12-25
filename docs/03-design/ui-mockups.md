# UI Mockup Gallery (Phase 1 design comps)

> **Blackbox** Phase 1 · Doc E-2 · Status: ready for review
> These are **design renders of the proposed UI** (SVG, authored in this repo) — not screenshots of a finished product. Per the approval gate, no browser implementation exists yet.

## Shipped comps (10)

| # | Mockup | Shows | Spec source |
|---|---|---|---|
| 01 | ![Main dark](../../assets/ui/01-main-dark.svg) | Base browsing: glass chrome, horizontal tabs, workspace rail, AI dock button | E-1 § 2–3 |
| 02 | ![Main light](../../assets/ui/02-main-light.svg) | Ivory theme parity | E-1 § 1 |
| 03 | ![Vertical tabs](../../assets/ui/03-vertical-tabs.svg) | Tree tabs, pinned zone, groups, sleep badges | E-1 § 3 |
| 04 | ![Workspaces](../../assets/ui/04-workspaces.svg) | Workspace switcher: per-workspace sessions/cookies/theme | E-1 § 3 |
| 05 | ![AI panel](../../assets/ui/05-ai-panel.svg) | AI dock: provider adapter badge, tab synthesis, cited sources, token meter, zero-token actions | C-2 |
| 06 | ![PDF studio](../../assets/ui/06-pdf-studio.svg) | Document Studio: annotate/highlight/sign/OCR toolbar, thumbnails, cited local AI | core-specs § 4 |
| 07 | ![Privacy dashboard](../../assets/ui/07-privacy-dashboard.svg) | Shield: blocked counters, cookie isolation, fingerprint resistance, HTTPS/DoH/WebRTC; uncertainty honesty note | core-specs § 6 |
| 08 | ![Theme editor](../../assets/ui/08-theme-editor.svg) | Appearance engine: opacity/blur/radius/density live edits, presets, `.mrstheme` export | E-1 § 2 |
| 09 | ![Command palette](../../assets/ui/09-command-palette.svg) | Command center: fuzzy search, zero-token actions labeled, aliases | core-specs § 12 |
| 10 | ![Mobile](../../assets/ui/10-mobile.svg) | Mobile shell: workspace dots, tab cards, AI button, honest parity note | core-specs § 16 |

## Scheduled remaining deliverables (20 of 30)

Grouped, each has a written spec in E-1/core-specs and enters the design program immediately after approval:

| Group | Deliverables |
|---|---|
| Chrome & windows | side-by-side split view; floating panel dock; bottom dock; toolbar customization sheet |
| Spaces & sessions | profile manager; private browsing window; Tor-routed workspace window (labeled, non-equivalent to Tor Browser); onboarding flow (5 screens); update & what's-new sheet |
| AI & content | research canvas (cross-tab synthesis board); PDF form-filling view; PDF signature flow; offline library reader; website discoverer panel (evidence-based); mini-apps launcher + 4 exemplar mini-apps |
| Capture & data | screenshot editor (annotate/blur); screenshot memory browser; clipboard vault; download manager; torrent inspector; Wormhole pairing + transfer screens |
| System | developer studio (page mod editor + permissions); extension manager; settings (5 pages); task manager with memory budgets; mascot state sheet; error/crash recovery screens |

Production rule: every deliverable above ships in **dark + light**, three transparency levels (0 / 60 / 92% blur-alpha), and reduced-motion variants — enforced by the design-program checklist.
