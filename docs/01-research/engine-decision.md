# Engine Decision — Direct Chromium vs CEF vs Gecko

> **Blackbox** Phase 1 · Doc C-0 (decision record) · Status: ready for approval

## Decision

**Build Blackbox as a direct Chromium fork with a layered product module, behind an Engine Abstraction Layer (EAL); keep CEF as reference only; deliver the Gecko variant in Phase 2 with an open-sourced engine-patch layer.**

## Options compared

| Criterion | A. Direct Chromium fork | B. CEF base | C. Gecko (Firefox) base |
|---|---|---|---|
| Full browser surface (tabs/downloads/extensions/profiles) | Complete, product-ready | Missing — we re-implement | Complete but different stack |
| UI freedom (workspaces, docks, theme engine) | Full (views/WebUI) | We own windows only | Full (XUL/JS/CSS) |
| Upstream update cadence | 4 weeks, large but proven | Lags upstream (pinned patches) | 4 weeks (ESR) |
| Extension ecosystem | Chrome Web Store | Partial | Firefox AMO |
| Team precedent | Brave, Vivaldi, Arc | Spotify/Steam-style apps | Zen, Floorp (small teams proven) |
| License posture | BSD-3-style, closed-source OK | BSD-3, closed OK | MPL-2.0 — engine mods must be published |
| Rebase burden | High (manageable with layering) | Double (CEF→Chromium, us→CEF) | High |
| Security pipeline | Inherit Chrome's sandbox + fast CVE merges | Slower via CEF lag | Strong, smaller bounty ecosystem |

**Why not CEF (verified from repo structure):** CEF is a single-view embedding layer (`include/` handler API + `patch/` pinned patch series + `CHROMIUM_UPDATE.txt` sync procedure). A browser product needs multi-window/tab choreography, downloads UX, extension hosting, profile management and devtools UX — all outside CEF's API; we would rebuild what `chrome/` already provides while carrying a second rebase burden and slower security updates.

**Why Chromium first (verified):** `components/` ships the service layer we need (`sessions`, `tabs`, `tab_groups`, `saved_tab_groups`, `split_tabs`, `omnibox`, `download`, `permissions`, `content_settings`, `subresource_filter`, `performance_manager`, `memory_pressure`, `themes`, `pdf`, `webauthn`…), and brave-core proves the layered fork pattern (`chromium_src/` overrides + path-mirrored patch series) that keeps our diff small and rebase-able.

**Why Gecko stays on the roadmap (not dropped):** Zen and Floorp prove a small team can productize Gecko; the EAL makes the second engine an application-service port, not a rewrite. MPL-2.0 requires publishing our engine-layer modifications — we plan the Gecko variant as "open engine layer + proprietary app layer" (business decision recorded in licensing.md § 5).

## Engine Abstraction Layer (EAL) — contract sketch

The EAL is a **service boundary, not an engine merge** (per project constraint: Blink and Gecko are never combined).

```
App services (engine-agnostic, ours):
  Workspaces · Tab model · Sessions · AI orchestration · Privacy orchestration
  Downloads/Wormhole · Clipboard · History index · Command center · Sync · PDF Studio
        │  defined Rust traits (WorkspaceStore, TabTree, PrivacyFilter, …)
        ▼
EAL adapters (one per engine):
  Chromium adapter: ChromiumProfile ←→ ServiceTraits   (Phase 1)
  Gecko adapter:    GeckoProfile  ←→ ServiceTraits     (Phase 2)
        ▼
Engines: Blink/V8 (never merged with) · Gecko/SpiderMonkey
```

Rules:
1. App services may not `#include` engine headers directly — only EAL traits.
2. Engine-specific UI (WebUI vs XUL) sits behind per-engine view factories.
3. Feature parity per platform is **declared, not assumed** (mobile and Apple-platform engine constraints researched in core-specs.md § 16).

## Consequences

- We inherit Chromium's release train: a permanent fork-hygiene function (1–2 engineers).
- All custom performance-critical services go to Rust subsystems (see rust-subsystems.md) — **no rendering-engine rewrite** (explicit project rule).
- Chromium-specific telemetry/Google touchpoints get a neutralization pass informed by ungoogled-chromium's verified list-and-flag approach.
