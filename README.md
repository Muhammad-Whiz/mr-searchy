<div align="center">

<img src="assets/banner.svg" alt="Blackbox" width="100%"/>

# Blackbox

**A premium, privacy-first, AI-native browser — engineered openly, built honestly.**

[![Phase](https://img.shields.io/badge/status-Phase_1%20Proposal-3D7FFF?style=flat-square&labelColor=12151D)](docs/00-executive-summary.md)
[![Engine](https://img.shields.io/badge/engine-Chromium--first-8B5CFF?style=flat-square&labelColor=12151D)](docs/01-research/engine-decision.md)
[![Privacy](https://img.shields.io/badge/telemetry-zero-2EC48A?style=flat-square&labelColor=12151D)](docs/06-security/security.md)
[![AI](https://img.shields.io/badge/AI-1%2C000%2B_providers_via_adapters-3D7FFF?style=flat-square&labelColor=12151D)](docs/02-architecture/ai-adapter-layer.md)
[![License](https://img.shields.io/badge/product-proprietary-6E7686?style=flat-square&labelColor=12151D)](LICENSE.md)

</div>

---

> **Approval gate active.** This repository contains the complete Phase-1 research, architecture and design proposal — **no browser implementation exists yet**, and none will begin until the project owner explicitly approves the plan. Design images below are **rendered design comps, not product screenshots.**

<div align="center"><img src="assets/mascot.svg" width="120" alt="Blackbox mascot"/></div>

---

## What this repository is

The full pre-implementation deliverable for Blackbox: verified source-level research of 14 upstream projects, the engine decision record, the system architecture, the design system, feature specifications (including 30 original proposals), the performance/security/licensing programs, and a costed 24-month roadmap — ending at a clear **STOP** for approval.

## The research behind it

14 repositories were inspected directly — trees, license files and patch layouts, not READMEs:

| Engine tier | Library tier | Toolchain tier |
|---|---|---|
| [chromium](docs/01-research/repo-discovery-engines.md#1-chromiumchromium) · [cef](docs/01-research/repo-discovery-engines.md#2-chromiumembeddedcef) · [gecko-dev](docs/01-research/repo-discovery-engines.md#5-mozillagecko-dev) · [servo](docs/01-research/repo-discovery-engines.md#8-servoservo) | [adblock-rust](docs/01-research/repo-discovery-libraries.md#1-braveadblock-rust) · [easylist](docs/01-research/repo-discovery-libraries.md#2-easylisteasylist) · [pdfium](docs/01-research/repo-discovery-libraries.md#3-pdfiumpdfium) · [playwright](docs/01-research/repo-discovery-libraries.md#4-microsoftplaywright) | [rust](docs/01-research/repo-discovery-toolchain.md#1-rust-langrust) · [tauri](docs/01-research/repo-discovery-toolchain.md#2-tauri-appstauri) |
| [brave-core](docs/01-research/repo-discovery-engines.md#3-bravebrave-browser--bravebrave-core) · [ungoogled-chromium](docs/01-research/repo-discovery-engines.md#4-ungoogled-softwareungoogled-chromium) · [zen](docs/01-research/repo-discovery-engines.md#6-zen-browserdesktop) · [floorp](docs/01-research/repo-discovery-engines.md#7-floorp-projectsfloorp) | 9-point report per repo: architecture · modules · reuse · build-needed · license · complexity · maintenance · security | + dependency inventory & SBOM policy |

**Engine decision:** direct Chromium fork with a layered product module (Brave-pattern), CEF rejected as a product base, Gecko variant deferred behind an Engine Abstraction Layer. [Decision record](docs/01-research/engine-decision.md).

## Architecture at a glance

```mermaid
flowchart LR
  UI["Presentation (ours)\ntab strips · workspaces · docks\ntheme engine · AI panel"] --> APP["Application services (ours, Rust-first)\nworkspaces · tab lifecycle · AI orchestration\nprivacy shield · downloads/Wormhole · sync"]
  APP --> EAL["Engine Abstraction Layer"]
  EAL --> B["Blink + V8 (now)"]
  EAL -.Phase 2.-> G["Gecko (never merged)"]
```

Full detail: [system architecture](docs/02-architecture/system-architecture.md) · [AI adapter layer](docs/02-architecture/ai-adapter-layer.md) · [Rust subsystems](docs/02-architecture/rust-subsystems.md).

## Design preview (10 of 30 deliverables shipped as rendered comps)

| | |
|---|---|
| <img src="assets/ui/01-main-dark.svg" width="100%"/> | <img src="assets/ui/07-privacy-dashboard.svg" width="100%"/> |
| *Browsing — graphite glass, workspace rail* | *Privacy Shield — evidence shown, uncertainty labeled* |
| <img src="assets/ui/05-ai-panel.svg" width="100%"/> | <img src="assets/ui/08-theme-editor.svg" width="100%"/> |
| *AI dock — cited synthesis, token meter, 0-token actions* | *Theme editor — opacity, blur, radius, density live* |

Gallery: [01-main-dark](assets/ui/01-main-dark.svg) · [02-main-light](assets/ui/02-main-light.svg) · [03-vertical-tabs](assets/ui/03-vertical-tabs.svg) · [04-workspaces](assets/ui/04-workspaces.svg) · [05-ai-panel](assets/ui/05-ai-panel.svg) · [06-pdf-studio](assets/ui/06-pdf-studio.svg) · [07-privacy-dashboard](assets/ui/07-privacy-dashboard.svg) · [08-theme-editor](assets/ui/08-theme-editor.svg) · [09-command-palette](assets/ui/09-command-palette.svg) · [10-mobile](assets/ui/10-mobile.svg) — plus the [design system](docs/03-design/design-system.md) and [mockup index](docs/03-design/ui-mockups.md).

## Documentation map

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

## Time & cost (computed, see [cost doc](docs/08-roadmap/cost-estimate.md))

| Scenario | Shape | Total (incl. 15% contingency) |
|---|---|---:|
| A — Lean, AI-accelerated | 2 engineers · 24 months | **$486,450** |
| B — Standard team (recommended) | 10 engineers + staff · 24 months | **$5,308,400** |
| C — Full vision | mobile + Gecko · 48 months | **$18,779,500** |

Milestones from a 2027-01 kickoff: foundation **2027-03** → alpha **2027-09** → feature-complete **2028-03** → public beta **2028-08** → **v1.0 2029-01**.

## Status

- [x] 14-repo source-level research with verified licenses
- [x] Engine decision record (Chromium direct · CEF rejected · Gecko deferred)
- [x] Architecture, design system, 10 rendered UI comps, feature specs, 30 proposals
- [x] Performance/security/licensing/SBOM programs · roadmap · costs
- [ ] **Owner approval** — engine decision, budget scenario, scope gates
- [ ] (only after approval) implementation begins

---

<sub>© Blackbox project. Product concept, research and design documents are proprietary (see [LICENSE.md](LICENSE.md)); verified third-party licenses are catalogued in the [licensing doc](docs/07-business/licensing.md). All design images are proposal-stage design comps.</sub>
