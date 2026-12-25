<div align="center">

<img src="assets/banner.svg" alt="Blackbox" width="100%"/>

# Blackbox

**The Internet, Reimagined. — A premium, privacy-first, AI-native browser, engineered directly on Chromium.**

[![Phase](https://img.shields.io/badge/status-Implementation%20%C2%B7%20Milestone%201%20complete-2EC48A?style=flat-square&labelColor=12151D)](docs/implementation/MILESTONE_1_REPORT.md)
[![Engine](https://img.shields.io/badge/engine-Chromium%20162.0.8238.1%20%2B%20Blink%2FV8-8B5CFF?style=flat-square&labelColor=12151D)](PINNED_REVISIONS.md)
[![CI Linux](https://github.com/Muhammad-Whiz/blackbox/actions/workflows/ci-linux.yml/badge.svg)](https://github.com/Muhammad-Whiz/blackbox/actions/workflows/ci-linux.yml)
[![CI Windows](https://github.com/Muhammad-Whiz/blackbox/actions/workflows/ci-windows.yml/badge.svg)](https://github.com/Muhammad-Whiz/blackbox/actions/workflows/ci-windows.yml)
[![CI macOS](https://github.com/Muhammad-Whiz/blackbox/actions/workflows/ci-macos.yml/badge.svg)](https://github.com/Muhammad-Whiz/blackbox/actions/workflows/ci-macos.yml)
[![Security](https://img.shields.io/badge/sandbox%20%2B%20site%20isolation-never%20weakened-3D7FFF?style=flat-square&labelColor=12151D)](SECURITY.md)
[![License](https://img.shields.io/badge/product-proprietary-6E7686?style=flat-square&labelColor=12151D)](LICENSE.md)

</div>

---

> **Implementation authorized (2026-12-25).** The Phase-1 proposal below was reviewed and approved. Development has begun per the [authorization record](docs/implementation/APPROVAL.md): **direct Chromium integration, Blink rendering, V8 JavaScript, C++ product layer, Rust services** — no Electron, no WebView shell, no Gecko merge. All Phase-1 research, architecture and design documentation is preserved untouched. Design images below remain **rendered design comps, not product screenshots.**

<div align="center"><img src="assets/mascot.svg" width="120" alt="Blackbox mascot"/></div>

---

## Milestone status — honest board

| Milestone | Scope | Status |
|---|---|---|
| **M0 — Engineering foundation** | Chromium pin (`162.0.8238.1` by tag **and** SHA) · reproducible bootstrap · manifest-driven patch system · C++ product layer · Rust services with unit tests · CI on all 3 desktop OSes · licensed SBOM gate | **complete** — [report](docs/implementation/MILESTONE_0_REPORT.md) |
| **M1 — Real browser shell (source complete, binary pending host)** | Theme system: **9 themes (Light · Dark · 7 moods) × Opaque/Subtle/Clear glass, WCAG-AA machine-gated** · motion system (≤250 ms interactive, reduced-motion, no-GPU degradation) · omnibox navigation policy (URL/search, HTTPS upgrade, 6 engines, bang switching) · tab lifecycle controller (hard protections + memory-pressure sweep) · Net Accelerator (predictive preconnect + low-bandwidth quality profile + search-intent warm plan — the engine handshake starts before typing ends) · **browser-shell views layer** (window-control policy, toolbar layout solver with the visual-hierarchy contract, app-menu model, bookmark store, settings store) · **steps 1–5 orchestrator** (`run_steps_1_5.sh` + standalone pin verifier, self-tested both directions) · [visual spec preview](design/preview/index.html) generated from the engine presets · build-host strategy approved 2026-12-25 (€1.7–2.9 per cold build), provisioning runbook ready · **90 C++ logic cases** (10 modules) + **37 Rust tests** + **11 repo gates** green in CI | **complete at its honest boundary** — [report](docs/implementation/MILESTONE_1_REPORT.md) · first compiled binary + screenshots gated on [host approval](docs/implementation/BUILD_HOST_STRATEGY.md) |
| M2 — Cross-platform reliability | First compiled product (Phase B steps 1–13) · window bring-up per test matrix · Windows/macOS/Linux builds verified per-OS · native integrations · packaging · crash recovery | **in progress** — engine-track first working build done (below); native fork compile gated on build host |
| M3 — Browser essentials | Profiles · history · permissions · tab lifecycle · shortcuts | **largely done on the engine track** — history, bookmarks, downloads, settings, error pages, NTP live and tested |
| M4 — Premium experience | Workspaces · vertical tabs · split view · Graphite Glass theme engine · motion system | **theme engine live** — 9 themes × 3 glass levels render in the working browser; workspaces/vertical tabs planned |
| M5 — Advanced capabilities | AI adapters (1,000+ providers) · Privacy Shield · PDF Studio · Wormhole · local AI · sync | planned |

### M2 · the first working build (2026-12-25)

The browser **runs and browses real websites**. Per the owner directive
("build this browser in this sandbox no matter what"), the shell ships on
the real Chromium engine (Blink · V8 · network stack) with 100% of the
browser logic ours — a verbatim port of the M1 C++ module semantics
([decision record](docs/implementation/ARCHITECTURE_DECISION_SANDBOX_TRACK.md)).

| Verified in real runs | Result |
|---|---|
| Real sites loaded (titles machine-verified) | example.com 217 ms · Wikipedia 637 ms · Hacker News 541 ms · GitHub repo 3.7 s |
| Tabs · omnibox (URL/search, HTTPS upgrade, 6 engines, bangs) · menu · shortcuts | live — [smoke + realweb JSON](browser/test-results/realweb.json) |
| 9 themes × Opaque/Subtle/Clear glass, live re-theming, reduced-motion | live — [theme screenshot](docs/screenshots/theme-graphite-subtle.png) |
| History · bookmarks · downloads · themed error pages · NTP with real recent-history | live |
| Lite Mode: static tracker blocklist + lazy media + lite search, blocked-request counter | live — [baseline](docs/implementation/PERFORMANCE_BASELINE_SANDBOX.md) |
| Weighted completion of first-launchable scope | **≈ 86%** ([arithmetic](docs/implementation/BUILD_STATUS.md)) |

<div align="center">
<img src="docs/screenshots/theme-graphite-subtle.png" width="80%" alt="Blackbox working browser — Graphite Glass new tab"/>
<img src="docs/screenshots/error-page.png" width="80%" alt="Blackbox themed error page"/>
<p><sub>Real screenshots captured by the test harness from actual runs — not design comps.</sub></p>
</div>

**What runs today, stated plainly:** everything in the table was executed
in this sandbox and every number comes from harness JSON committed to the
repo. The **native Chromium fork compile** (162.0.8238.1 with the C++
layer) still requires a build host meeting [documented minimums](docs/implementation/BUILD_INFRASTRUCTURE.md)
(16 vCPU / 64 GB RAM / 250 GB NVMe — this sandbox physically cannot:
2 vCPU / 4 GB); the [host strategy and approval request](docs/implementation/BUILD_HOST_STRATEGY.md)
remains ready (€1.7–2.9 per cold build). The full verification suite
(patch-pipeline round-trip of 31 product files, SBOM license gate,
**theme WCAG gate**, **90 C++ core-logic cases**, **37 Rust unit tests**,
pin-verifier self-test, visual-spec preview sync) passes locally and on
CI for Windows, macOS and Linux. Remaining scope, time estimates and the
honest value assessment live in [ROADMAP_REMAINING.md](docs/implementation/ROADMAP_REMAINING.md).

## Engineering foundation (Milestone 0)

```
blackbox/
├── chromium_integration/     # C++ product layer, synced into the Chromium tree
│   └── blackbox/            #   features · BrowserClient · startup metrics · design tokens
├── patches/                  # PATCH_MANIFEST.yaml — every upstream deviation tracked
├── build/                    # bootstrap.sh (depot_tools → pinned checkout → GN) · apply_patches.py
├── design/                   # visual spec preview (generated from the theme engine, not a mockup by hand)
├── services/                 # Rust services — safe-only, bounded, unit-tested
│   ├── blackbox-workspace-core/    #   workspace model · tab-sleep veto policy
│   └── blackbox-download-queue/    #   bounded download state machine
├── .github/workflows/        # CI: Linux · Windows · macOS · self-hosted Chromium build
├── tools/                    # verification suite (same gates locally and in CI) · SBOM · fixture
├── dependencies/             # DEPS_INVENTORY.yaml → sbom/cyclonedx.json (CycloneDX 1.5)
├── PINNED_REVISIONS.md       # Chromium tag + SHA, machine-parsed, provenance recorded
├── SECURITY.md               # boundaries, reporting, SBOM/threat-model index
└── docs/
    ├── implementation/       # approval record · roadmap · M0 report · build infra · standards
    └── 00…09/                # Phase-1 research, architecture, design, features, plans (preserved)
```

**Reproduce everything in one command:** `bash tools/verify/run_all.sh` — CI runs the identical script on every push.

## Architecture (approved, binding)

```mermaid
flowchart LR
  UI["Presentation (ours)\ntab strips · workspaces · docks\ntheme engine · AI panel"] --> APP["Application services (ours, Rust-first)\nworkspaces · tab lifecycle · AI orchestration\nprivacy shield · downloads/Wormhole · sync"]
  APP --> EAL["Engine Abstraction Layer"]
  EAL --> B["Blink + V8 (now)"]
  EAL -.Phase 2.-> G["Gecko (never merged)"]
```

Integration discipline: **additive-first** — product files sync into `chrome/browser/blackbox/` via the manifest; the single upstream touchpoint (BrowserClient installation) is a generated, committed, reviewed patch. [Decision record](docs/01-research/engine-decision.md) · [patch rulebook](docs/implementation/PATCH_MANAGEMENT.md) · [system architecture](docs/02-architecture/system-architecture.md).

## The research behind it (Phase 1, preserved)

14 repositories were inspected directly — trees, license files and patch layouts, not READMEs:

| Engine tier | Library tier | Toolchain tier |
|---|---|---|
| [chromium](docs/01-research/repo-discovery-engines.md#1-chromiumchromium) · [cef](docs/01-research/repo-discovery-engines.md#2-chromiumembeddedcef) · [gecko-dev](docs/01-research/repo-discovery-engines.md#5-mozillagecko-dev) · [servo](docs/01-research/repo-discovery-engines.md#8-servoservo) | [adblock-rust](docs/01-research/repo-discovery-libraries.md#1-braveadblock-rust) · [easylist](docs/01-research/repo-discovery-libraries.md#2-easylisteasylist) · [pdfium](docs/01-research/repo-discovery-libraries.md#3-pdfiumpdfium) · [playwright](docs/01-research/repo-discovery-libraries.md#4-microsoftplaywright) | [rust](docs/01-research/repo-discovery-toolchain.md#1-rust-langrust) · [tauri](docs/01-research/repo-discovery-toolchain.md#2-tauri-appstauri) |
| [brave-core](docs/01-research/repo-discovery-engines.md#3-bravebrave-browser--bravebrave-core) · [ungoogled-chromium](docs/01-research/repo-discovery-engines.md#4-ungoogled-softwareungoogled-chromium) · [zen](docs/01-research/repo-discovery-engines.md#6-zen-browserdesktop) · [floorp](docs/01-research/repo-discovery-engines.md#7-floorp-projectsfloorp) | 9-point report per repo: architecture · modules · reuse · build-needed · license · complexity · maintenance · security | + dependency inventory & SBOM policy |

## The 9 themes (Graphite Glass token system)

**Light · Dark · 7 moods — each in Opaque / Subtle Glass / Clear Glass (27 visual variants), WCAG-AA machine-gated**, accent override, no-GPU fallback to Opaque. The previews below are generated directly from the C++ preset tables and CI-checked for sync — they are design tokens, not screenshots.

<div align="center"><img src="assets/ui/themes/all-9-themes.svg" width="92%" alt="Blackbox 9 themes"/></div>

| | | |
|---|---|---|
| [Graphite Glass](assets/ui/themes/graphite-glass.svg) | [Daylight](assets/ui/themes/daylight.svg) | [Midnight](assets/ui/themes/midnight.svg) |
| [Nord Frost](assets/ui/themes/nord-frost.svg) | [Sakura Bloom](assets/ui/themes/sakura-bloom.svg) | [Matcha Garden](assets/ui/themes/matcha-garden.svg) |
| [Amber Dusk](assets/ui/themes/amber-dusk.svg) | [Ocean Deep](assets/ui/themes/ocean-deep.svg) | [Solar Flare](assets/ui/themes/solar-flare.svg) |

## Design preview (Graphite Glass — 10 of 30 comps shipped)

| | |
|---|---|
| <img src="assets/ui/01-main-dark.svg" width="100%"/> | <img src="assets/ui/07-privacy-dashboard.svg" width="100%"/> |
| *Browsing — graphite glass, workspace rail* | *Privacy Shield — evidence shown, uncertainty labeled* |
| <img src="assets/ui/05-ai-panel.svg" width="100%"/> | <img src="assets/ui/08-theme-editor.svg" width="100%"/> |
| *AI dock — cited synthesis, token meter, 0-token actions* | *Theme editor — opacity, blur, radius, density live* |

Gallery: [01-main-dark](assets/ui/01-main-dark.svg) · [02-main-light](assets/ui/02-main-light.svg) · [03-vertical-tabs](assets/ui/03-vertical-tabs.svg) · [04-workspaces](assets/ui/04-workspaces.svg) · [05-ai-panel](assets/ui/05-ai-panel.svg) · [06-pdf-studio](assets/ui/06-pdf-studio.svg) · [07-privacy-dashboard](assets/ui/07-privacy-dashboard.svg) · [08-theme-editor](assets/ui/08-theme-editor.svg) · [09-command-palette](assets/ui/09-command-palette.svg) · [10-mobile](assets/ui/10-mobile.svg) — plus the [design system](docs/03-design/design-system.md) and [mockup index](docs/03-design/ui-mockups.md).

## Documentation map

**Implementation phase**
| Document | Contents |
|---|---|
| [Approval record](docs/implementation/APPROVAL.md) | binding architecture decisions + prohibitions |
| [Roadmap](docs/implementation/ROADMAP.md) | M0–M5 with concrete tasks and acceptance criteria |
| [Milestone 0 report](docs/implementation/MILESTONE_0_REPORT.md) | real verification log · what runs / what does not |
| [Milestone 1 report](docs/implementation/MILESTONE_1_REPORT.md) | theme system · motion · omnibox policy · tab lifecycle · Net Accelerator · honest state table |
| [Build host strategy](docs/implementation/BUILD_HOST_STRATEGY.md) | 11 providers compared · exact per-run costs · approval request (nothing purchased) |
| [Owner build runbook](docs/implementation/OWNER_BUILD_RUNBOOK.md) | the ≤30-minute human path from approval to first compiled binary |
| [Test plan](docs/implementation/TEST_PLAN.md) | Phase-C acceptance matrix · Phase-F runtime matrix · what CI green means |
| [Performance baseline](docs/implementation/PERFORMANCE_BASELINE.md) | measurement protocol fixed · every number TBD until measured |
| [Build infrastructure](docs/implementation/BUILD_INFRASTRUCTURE.md) | measured minimums · the one remaining blocker |
| [Patch management](docs/implementation/PATCH_MANAGEMENT.md) | rebase discipline for the pinned Chromium tree |
| [Coding standards](docs/implementation/CODING_STANDARDS.md) | quality gates per language · definition of done |
| [Pinned revisions](PINNED_REVISIONS.md) | Chromium 162.0.8238.1 @ SHA, provenance, rules |
| [SECURITY.md](SECURITY.md) | reporting · boundaries · SBOM/threat-model index |

**Phase 1 (preserved, pre-implementation)**
| # | Document | Contents |
|---|---|---|
| 00 | [Executive summary](docs/00-executive-summary.md) | the 12-item final report + approval gate |
| 01 | [Research](docs/01-research/repo-discovery-engines.md) | 14-repo discovery · [engine decision](docs/01-research/engine-decision.md) · [libraries](docs/01-research/repo-discovery-libraries.md) · [toolchain+SBOM](docs/01-research/repo-discovery-toolchain.md) |
| 02 | [Architecture](docs/02-architecture/system-architecture.md) | layers · workspaces · [AI adapters](docs/02-architecture/ai-adapter-layer.md) · [Rust subsystems](docs/02-architecture/rust-subsystems.md) |
| 03 | [Design](docs/03-design/design-system.md) | tokens · glass engine · motion · [mockup gallery](docs/03-design/ui-mockups.md) |
| 04 | [Features](docs/04-features/core-specs.md) | core specs · [30 original proposals](docs/04-features/original-features-30.md) |
| 05 | [Performance](docs/05-performance/performance-plan.md) | baseline-first program · hardware matrix · budgets |
| 06 | [Security](docs/06-security/security.md) | threat model · permissions · AI guardrails · updates |
| 07 | [Licensing](docs/07-business/licensing.md) | verified license table · proprietary boundary · [SBOM](docs/07-business/sbom-strategy.md) |
| 08 | [Roadmap](docs/08-roadmap/roadmap.md) | 24-month plan · [time & cost](docs/08-roadmap/cost-estimate.md) |
| 09 | [Risks](docs/09-risks.md) | 10 ranked risks · 6 owner decisions |

## Time & cost (Phase-1 record, computed — see [cost doc](docs/08-roadmap/cost-estimate.md))

| Scenario | Shape | Total (incl. 15% contingency) |
|---|---|---:|
| A — Lean, AI-accelerated | 2 engineers · 24 months | **$486,450** |
| B — Standard team (recommended) | 10 engineers + staff · 24 months | **$5,308,400** |
| C — Full vision | mobile + Gecko · 48 months | **$18,779,500** |

Original plan from a 2027-01 kickoff: foundation **2027-03** → alpha **2027-09** → feature-complete **2028-03** → public beta **2028-08** → **v1.0 2029-01**. Implementation actually began **2026-12-25** (see [roadmap](docs/implementation/ROADMAP.md)).

<sub>© Blackbox project. Product code, research and design documents are proprietary (see [LICENSE.md](LICENSE.md)); verified third-party licenses are catalogued in [dependencies/DEPS_INVENTORY.yaml](dependencies/DEPS_INVENTORY.yaml) and the [licensing doc](docs/07-business/licensing.md). All design images are proposal-stage design comps.</sub>
