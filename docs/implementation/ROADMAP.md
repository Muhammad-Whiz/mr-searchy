# Blackbox — Implementation Roadmap

Kickoff: **2026-12-25** (per the implementation authorization). The Phase-1
plan (`docs/08-roadmap/roadmap.md`, 2027-01 kickoff) is preserved unchanged;
dates below are re-anchored to the actual kickoff. Dates are estimates tied to
when build infrastructure becomes available — see the honest blocker note in
`BUILD_INFRASTRUCTURE.md`.

## Milestone 0 — Engineering foundation ✅ (complete 2026-12-25)

| # | Task | Status |
|---|---|---|
| 0.1 | Repository structure: engine integration / product code / Rust services / tools / CI / docs separated | done |
| 0.2 | Chromium revision pinned by tag **and** SHA with rationale | done — `PINNED_REVISIONS.md` (162.0.8238.1) |
| 0.3 | Reproducible build scripts (depot_tools → fetch → checkout pin → sync → product layer → GN) | done — `build/bootstrap.sh` (syntax-verified; full run requires build host) |
| 0.4 | Manifest-driven patch strategy, additive-first | done — `patches/PATCH_MANIFEST.yaml`, `build/apply_patches.py`, `build/make_patches.sh` |
| 0.5 | Patch pipeline executable test (fixture tree, apply+verify round-trip) | done — runs in CI on every push |
| 0.6 | CI on Windows/macOS/Linux with shared verification script | done — `.github/workflows/ci-{linux,windows,macos}.yml` |
| 0.7 | Dependency + license inventory (machine-readable, gated) | done — `dependencies/DEPS_INVENTORY.yaml` → `sbom/cyclonedx.json` |
| 0.8 | Security baseline: SECURITY.md, boundaries, reporting channel | done |
| 0.9 | First product integration code (C++, Chromium conventions) | done — `chromium_integration/` (10 files) |
| 0.10 | First Rust services with unit tests | done — `services/` (2 crates, 17 tests) |
| 0.11 | Chromium **compiled** | **blocked** — needs a build host; see `BUILD_INFRASTRUCTURE.md` |

## Milestone 1 — Real browser shell (target: +3–6 weeks after a build host exists)

> **Status (2026-12-25, M1 directive execution, wave 3):** the milestone's
> host-independent work is complete and verified — the theme system (9 themes
> × 3 glass levels, WCAG machine-gated), motion system, omnibox navigation
> policy, tab lifecycle controller, Net Accelerator (C++ + Rust, 37 tests),
> the browser-shell views layer (window-control policy, toolbar layout solver
> with the visual-hierarchy contract, app-menu model, bookmark store, settings
> store — 90 C++ cases green), the steps 1–5 orchestrator with a standalone
> self-tested pin verifier ([STEPS_1_5_PLAYBOOK.md](STEPS_1_5_PLAYBOOK.md)),
> the generated visual-spec preview ([design/preview/index.html](../design/preview/index.html)),
> the build-host strategy with exact costs (awaiting approval, nothing
> purchased), and the M1 report ([MILESTONE_1_REPORT.md](MILESTONE_1_REPORT.md)).
> Weighted completion: **34.9% of M1, 60.9% of the first-launchable-browser
> scope** — arithmetic in [PROGRESS_REPORT.md](PROGRESS_REPORT.md). Tasks
> 1.1–1.9 remain open and are gated on exactly one thing: the approved
> build host (§1.1). Task 1.10 is delivered.

Acceptance: a launchable desktop binary on ONE platform first (Linux), then the
other two; every visible control performs its real function.

| # | Task |
|---|---|
| 1.1 | Attach build host(s) / CI runners meeting documented minimums; first `chromium-build` run; record real logs |
| 1.2 | Startup patch: install `BlackboxBrowserClient`; validate against pinned tree; commit generated `.patch` |
| 1.3 | Wire `//blackbox` targets into the chrome build; product UA token verified live |
| 1.4 | Real browser window: launch/shutdown, native window management (per-OS) |
| 1.5 | Omnibox: URL navigation + search queries; loading/error states |
| 1.6 | Tab strip (horizontal): new/close/duplicate/switch; back/forward/reload/stop all functional |
| 1.7 | Browser menu; basic bookmarks; download manager foundation (`blackbox-download-queue` wired in) |
| 1.8 | Browser settings storage; basic profile + session persistence |
| 1.9 | Startup metrics live (`Blackbox.Startup.FirstWindowShown`); FIRST baseline measurements recorded — before any optimization claims |
| 1.10 | Milestone 1 report per §10 contract |

## Milestone 2 — Cross-platform reliability (target: ~M1 + 6–8 weeks)

Windows build green, macOS build green, Linux build green — each verified on
its own runner; "one OS passing is not proof for the other two."

- Native integrations per OS: window management, file dialogs, credential
  storage (DPAPI / Keychain / libsecret), system fonts, GPU acceleration,
  notifications, download locations.
- Packaging: NSIS/MSIX research (Win), signed/notarized DMG (macOS),
  DEB/RPM/Flatpak/AppImage/AUR (Linux).
- Update channel + signature verification design.
- Crash handling and session restoration; crash tests.
- Rust toolchain pinned per-platform; runner matrix frozen.

## Milestone 3 — Browser essentials

Profiles (multi, isolated), history, settings UI, permissions model, full
download management (pause/resume/priority via `blackbox-download-queue`), tab
lifecycle with sleep policy from `blackbox-workspace-core::lifecycle` (hard
protections veto sleep), keyboard shortcuts, accessibility pass 1.

## Milestone 4 — Premium experience

Workspaces (instant switch, snapshot restore), vertical tabs, split view,
theme engine (Graphite Glass tokens → live opacity/blur/radius/density),
theme import/export, real-time theme editor, motion system (spring physics,
60/120 FPS targets, prefers-reduced-motion honored), responsive sidebars.

## Milestone 5 — Advanced capabilities (feature-gated, privacy-first)

AI provider adapters (1,000+ configs via adapter pattern), Privacy Shield
(`adblock-rust`, cookie isolation, fingerprint resistance, HTTPS-only, DoH),
PDF Studio (PDFium), clipboard intelligence (no passwords/codes by default),
Wormhole device transfer (NAT traversal research gate), local AI
(hardware-aware, no silent big-model downloads), sync (no-cloud mode), 24
mini-apps, Page Modding/Boosts (permission-declared, sandboxed).

## Scheduling honesty

M1 cannot start compilation without a build host meeting the minimums; that is
the single critical-path dependency. Everything in M0 was chosen so that
attaching a runner is the ONLY step between this repo and the first real
Chromium build.
