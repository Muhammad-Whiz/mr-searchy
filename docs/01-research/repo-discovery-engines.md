# Repository Discovery — Browser Engines & Forks

> **Blackbox** Phase 1 · Doc A-1 · Status: ready for review
> Method: direct inspection of repository trees, license files and build/patch layouts on 2026-12-25 (via GitHub API). No conclusions below are based on READMEs alone.

---

## Summary matrix

| Repo | Role for Blackbox | License (verified) | Integration complexity | Maintenance cost | Use now? |
|---|---|---|---|---|---|
| chromium/chromium | Engine + browser base | BSD-3-style | Extreme | Continuous (4-week cadence) | Yes — foundation |
| chromiumembedded/cef | Embedding framework | BSD-3 | High (wrong tool) | Medium | Reference only |
| brave/brave-browser + brave-core | Fork architecture model | MPL-2.0 (core) | n/a (pattern study) | n/a | Pattern only |
| ungoogled-software/ungoogled-chromium | De-Google patch set | LICENSE present; verify before reuse | Medium | Medium | Reference |
| mozilla/gecko-dev | Phase-2 engine | MPL-2.0 | Very high | Continuous | Later, behind EAL |
| zen-browser/desktop | Gecko productization proof | MPL-2.0 | n/a (study) | n/a | Study |
| Floorp-Projects/Floorp | Gecko productization proof | MPL-2.0 (declared) | n/a (study) | n/a | Study |
| servo/servo | Rust engine components | MPL-2.0 (declared) | Very high | High | Long-term watch |

Each repo below reports the nine required items: purpose, internal architecture, key modules (verified), what we reuse, what we must build, license and distribution obligations, integration complexity, maintenance cost, security impact.

---

## 1. chromium/chromium

1. **Purpose.** The upstream browser engine and Chrome browser source. Blackbox's engine base and the source of ~95% of browser behavior we will ship.
2. **Internal architecture.** Multi-process: browser process (UI + services), renderer processes (Blink + V8 per site, site-isolated), GPU process, network service, storage service, utility processes. Build via GN (`BUILD.gn`, `DEPS` for dependency pinning) and `depot_tools`. Verified top-level tree: `chrome/` (browser app), `components/` (reusable browser services), `content/` (embedder API), `base/`, `net/`, `storage/`, `sandbox/`, `third_party/`, `pdf/`, `tools/`, `testing/`.
3. **Key modules (verified in `components/` listing, 2026-12-25).** `sessions` (tab/session restore), `tabs`, `tab_groups`, `saved_tab_groups`, `split_tabs`, `omnibox`, `download`, `permissions`, `content_settings`, `subresource_filter` + `url_pattern_index` (built-in filtering), `performance_manager`, `memory_pressure`, `memory_system`, `history_clusters`, `visited_url_ranking`, `on_device_ai`, `glic` (Chrome's AI assistant), `pdf`, `themes`, `webauthn`, `password_manager`, `safe_browsing`, `translate`, `webapps`, `webui`.
4. **Reusable.** The entire engine, network stack, sandbox, storage, PDF viewer, extension system, updater plumbing, and most of the service components above. We do **not** rewrite rendering (`chrome/` UI layer is what we replace).
5. **Must build ourselves.** All app-level UI chrome (tab strip variants, workspaces, docks, theme engine surfaces), AI orchestration, privacy orchestration on top, sync service, brand, installer/update UX.
6. **License & distribution.** BSD-3-style ("Copyright 2015 The Chromium Authors"; verified). Obligations: retain copyright + license notices, reproduce notice in distributions, no use of "Chromium"/Google names or logos to promote our product. Commercial closed-source distribution is explicitly permitted. Chromium's `third_party/` (~1,400 packages) carries its own per-package licenses surfaced by `chrome://credits`.
7. **Integration complexity.** Extreme but well-trodden: ~35M LOC, ~100 GB checkout, full builds 1–3 h, rebase every 4 weeks against upstream releases. Manageable with the Brave-style layered approach (our own module + override file tree + small patch series).
8. **Maintenance cost.** Highest line item in the project: 1–2 engineers permanently on "fork hygiene" (rebases, API churn, security merges) in a team of 10.
9. **Security impact.** We inherit Chrome's sandbox, site isolation and rapid CVE response — but we must ship upstream security merges promptly, run our own update-signing infra, and avoid disabling any sandbox components.

## 2. chromiumembedded/cef

1. **Purpose.** CEF embeds a Chromium web view inside arbitrary host applications (Spotify/Steam-style). Candidate base for "a browser in an app"; evaluated and rejected as a browser base.
2. **Internal architecture.** Verified tree: `include/` (C/C++ embedder API), `libcef/` (the Chromium integration library), `libcef_dll/` (C++ wrapper), `patch/` containing `patch.cfg` and a patch series applied onto a specific Chromium release, `tests/` (cefclient sample), `CHROMIUM_UPDATE.txt` (upstream-sync procedure), `cef_api_versions.json`.
3. **Key modules.** The C API (`cef_browser_*`, lifecycle, request handlers), the patch layer, binary distribution tooling.
4. **Reusable.** Ideas only for us: handler taxonomy, the discipline of a versioned C API.
5. **Must build ourselves.** Everything browser-product-shaped: multi-window/tab choreography, downloads UI, extension hosting, profiles, devtools UX, autofill UI — CEF exposes none of these as product-ready surfaces.
6. **License & distribution.** BSD-3 (Marshall A. Greenblatt, verified). Commercial use fine; attribution required.
7. **Integration complexity.** High for embedding; **high-and-wrong** for building a browser: we would re-implement what `chrome/` already gives us, fighting CEF's single-view design.
8. **Maintenance cost.** CEF lags Chromium releases and pins its own patches; we would carry a double rebase burden (CEF onto Chromium, us onto CEF).
9. **Security impact.** Update lag = slower CVE turnaround; not acceptable for a privacy-first product.
10. **Verdict.** Reference material for API design; not a product base. Details in `engine-decision.md`.

## 3. brave/brave-browser + brave/brave-core

1. **Purpose.** The most instructive live example of a closed-source-friendly product built on Chromium with a clean fork architecture.
2. **Internal architecture.** `brave-browser` is the thin orchestration repo (verified: `package.json`, `build/`, `configs/`, `scripts/`) that checks out Chromium and applies `brave-core`. `brave-core` (verified tree) is the layered product module: `chromium_src/` — files that override Chromium's own tree at build time by mirroring its paths; `patches/` — hundreds of path-mirrored `.patch` files (e.g. `chrome-browser-ui-tabs-...` including vertical-tab-strip patches, download bubbles, WebUI settings pages); `components/` (shields, rewards, etc.); `updater/`; `installer/`; `ios/`; `snapcraft.yaml`.
3. **Key modules.** `chromium_src` override mechanism, patch series, GN integration (`brave_paks.gni`).
4. **Reusable.** The **pattern**: our proprietary app layer lives in a separate module; `chromium_src` overrides where possible; patches kept small and path-mirrored for rebasability. Also study their updater/installer layouts.
5. **Must build ourselves.** Our own modules; we must **not copy MPL-2.0 brave-core code** into the proprietary layer (license constraint, see licensing.md).
6. **License & distribution.** brave-core is MPL-2.0: file-level copyleft. Copying and modifying MPL files is fine **if** those files stay available under MPL. Clean approach: treat as reference, don't vendor.
7. **Integration complexity.** n/a — we replicate the architecture, not the code.
8. **Maintenance cost.** n/a; but their rebasing tooling concepts inform our fork-hygiene budget (1–2 engineers, M0 onward).
9. **Security impact.** Demonstrates that a small team can ship security-critical Chromium updates on time with a disciplined patch surface.

## 4. ungoogled-software/ungoogled-chromium

1. **Purpose.** Chromium with Google integrations stripped out (verified tree: `patches/`, `utils/`, `devutils/`, `domain_substitution.list`, `pruning.list`, `flags.gn`, `chromium_version.txt`).
2. **Internal architecture.** Three patch families: (a) upstream Chromium patches, (b) domain-substitution lists (rewrite Google domains out of source), (c) binary pruning lists + GN flag overrides (`flags.gn`) disabling background Google services.
3. **Key modules.** `domain_substitution.list`, `pruning.list`, `flags.gn`, per-platform packaging repos (windows/macos/debian under the same org).
4. **Reusable.** A checklist of *which* Google touchpoints exist in Chromium (keys, endpoint pings, component updater targets, URL tracker, etc.) and GN flags to disable them. This feeds our privacy hardening pass directly.
5. **Must build ourselves.** Our own defaults and UX around them; ungoogled's approach is all-or-nothing, ours is policy-driven per workspace.
6. **License & distribution.** `LICENSE` exists at root (not extracted this pass); before any reuse we verify terms. Default plan: reference-only, zero code copying.
7. **Integration complexity.** Low as reference; the ideas are lists and flags, not a code dependency.
8. **Maintenance cost.** Zero as reference.
9. **Security impact.** Positive: a public, audited map of Chromium's phoning-home surface to neutralize.

## 5. mozilla/gecko-dev

1. **Purpose.** Gecko/Firefox source mirror — the Phase-2 engine candidate behind our Engine Abstraction Layer.
2. **Internal architecture.** Verified tree: `dom/`, `layout/`, `gfx/`, `netwerk/`, `xpcom/`, `js/` (SpiderMonkey), `toolkit/`, `browser/`, `mobile/`, plus **Rust in-tree** (`Cargo.toml`, `Cargo.lock`, `supply-chain/` — Stylo and friends). Build via `mach`. XPCOM component model with IDL interfaces.
3. **Key modules (verified in `browser/components/`).** `sessionstore`, `tabbrowser`, `places` (history/bookmarks), `urlbar`, `privatebrowsing`, `resistfingerprinting`, `contextualidentity` (containers — prior art for our workspace isolation), `profiles`, `customizableui`, `downloads`, `safebrowsing`, `screenshots`, `ipprotection`, `aboutwelcome`.
4. **Reusable.** Engine + Firefox UI as a fork base (Zen and Floorp prove the path); containers/RFP concepts.
5. **Must build ourselves.** Same app-layer list as Chromium, in Gecko's tech (XUL/JS/CSS), plus the EAL mapping.
6. **License & distribution.** **MPL-2.0** (the canonical MPL text; identical text verified in the zen fork's LICENSE). Critical: MPL is file-level copyleft — our *modifications to MPL-covered files* must be published in source form. Our browser would effectively have an open-sourced engine layer with a proprietary app layer. This is a business decision to make explicitly (see licensing.md § Gecko).
7. **Integration complexity.** Very high: different UI toolkit, XPCOM learning curve, smaller contributor pool than Chromium.
8. **Maintenance cost.** Continuous; Firefox ESR cadence (~every 4 weeks) softens it.
9. **Security impact.** Strong sandbox; smaller CVE bounty ecosystem than Chromium; updates via ESR.

## 6. zen-browser/desktop

1. **Purpose.** Proof that a small team can ship a competitive Gecko-based browser with heavy UI rework (vertical tabs, workspaces-ish "spaces", glassy themes).
2. **Internal architecture.** Verified tree: `configs/`, `src/`, `locales/`, `prefs/`, `scripts/`, `build/`, `rust-toolchain.toml` — a Firefox fork with a productization layer (CSS/JS UI rework + patches), then packaged builds per platform.
3. **Key modules.** UI rework layer, preference presets, brand assets, release pipeline.
4. **Reusable.** UX precedents (spaces, split views, compact mode), release automation patterns.
5. **Must build ourselves.** Everything; MPL means their changes are visible — still avoid copying to keep our layer clean.
6. **License & distribution.** MPL-2.0 (verified full text).
7. **Integration complexity / maintenance.** n/a (study).
8. **Security impact.** Useful cautionary reference: fork teams must keep pace with Firefox security releases.

## 7. Floorp-Projects/Floorp

1. **Purpose.** Second Gecko productization datapoint; recently restructured into a TS/Deno-flavored monorepo (verified: `bridge/`, `browser-features/`, `native/`, `libs/`, `configs/`, `deno.json`, root `moz.build`, `LICENSE`).
2. **Internal architecture.** Feature layer (`browser-features/`) + bridge/native code + config-driven builds over Firefox.
3. **Key modules.** `browser-features/`, `bridge/`, `native/`, config system.
4. **Reusable.** Their "feature flag layer over the engine" idea maps to our EAL; their multi-profile "Split View / workspace" features are UX prior art.
5. **Must build ourselves.** All.
6. **License & distribution.** MPL-2.0 (declared at root LICENSE).
7. **Integration complexity / maintenance.** n/a (study).
8. **Security impact.** Same note as Zen.

## 8. servo/servo

1. **Purpose.** Independent Rust engine; source of modern components and a long-term optionality hedge.
2. **Internal architecture.** Verified `components/`: `constellation` (session/navigation orchestration), `script` (DOM/JS via SpiderMonkey), `layout`, `net`, `paint`, `canvas`, `webgpu`, `webrtc`, `fonts`, `storage`, `webdriver_server`, plus `ports/`, `ffi/`.
3. **Key modules.** `constellation`, `script`, `layout`, `net`.
4. **Reusable.** Not near-term. Possible future: standalone Rust utilities (URL/HTML handling) and research collaboration.
5. **Must build ourselves.** Everything product-level.
6. **License & distribution.** MPL-2.0 (declared at root).
7. **Integration complexity.** Not embeddable as a product engine today (compatibility gap vs Blink/Gecko).
8. **Maintenance cost.** n/a if only watched.
9. **Security impact.** Rust-first architecture is a useful reference for our Rust subsystem boundaries.

---

## Dependency & maintenance inventory (engines)

| Dependency | Sync cadence we inherit | Dedicated owner | Risk if we slip |
|---|---|---|---|
| Chromium releases | every 4 weeks | 1–2 fork-hygiene engineers | CVE exposure, patch rot |
| CEF | none (reference) | none | none |
| Gecko/ESR | every 4 weeks (Phase 2) | 1 engine engineer | CVE exposure |
| ungoogled lists | quarterly review | privacy engineer | stale Google-endpoint map |
