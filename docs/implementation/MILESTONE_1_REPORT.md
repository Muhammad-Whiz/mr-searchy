# Milestone 1 Report — Blackbox

**Date:** 2026-12-25 · **Directive:** MILESTONE 1 EXECUTION DIRECTIVE (Phases A–F) · **Pin unchanged:** Chromium `162.0.8238.1` @ `c9d7d871aabc…` (no pin change requested or made)

## Verdict, stated plainly

Milestone 1 delivered **every line of the first-window product source that can be honestly produced without a build host** — the theme system, the motion system, the navigation policy, the tab lifecycle controller, the net accelerator (in-process + Rust service), the build-host strategy with exact costs, and a verification suite that is fully green today. What milestone 1 does **not** yet contain is a **compiled binary, a running window, screenshots, or performance numbers** — those require Phase A infrastructure approval, and the report does not pretend otherwise. The directive's own gate ("Do not purchase infrastructure without approval", "Do not call a successful CI script a successful browser build") is honored, not worked around.

## What was delivered, by phase

### Phase A — Build host strategy (complete, awaiting approval)

[docs/implementation/BUILD_HOST_STRATEGY.md](BUILD_HOST_STRATEGY.md): 11 options compared against the 16 vCPU / 64 GB / 250 GB NVMe target with researched prices (2026-12-25): Hetzner CCX43/CCX53, GCP c4-standard-32 / c4-highmem-16, AWS c7a.8xlarge (on-demand + spot), Azure D16d v5, OVH bare metal, Netcup, owner's own PC, plus M2 macOS/Windows host ballparks. Exact per-run cost model: **€1.7–2.9 per cold full build, €0.13–0.40 per warm rebuild, ≈ €12–20 for the M1/M2 iteration month** on the recommended Hetzner CCX43 (hourly, no subscription). Guardrails are mechanical: `tools/host/provision_build_host.sh` **refuses to run without `BLACKBOX_BUDGET_APPROVED=1`**; the recommendation is delete-after-build with a €1/mo snapshot for warm cache. **No purchase, subscription or instance has been created.** The approval request is section 5 of that document.

### Phase B — first real Chromium build (blocked, with everything pre-staged)

Steps 1–13 of Phase B cannot run without the approved host (sandbox: no sudo, ~7 GB disk). Everything that can exist before the host does:

- Provisioning + runner-attach scripted (`tools/host/provision_build_host.sh`, syntax-gated).
- `build/bootstrap.sh` executes steps 3–10 exactly as the directive orders them (depot_tools → pinned fetch → **SHA verification against the pin** → sync → patch application → `gn gen` → `autoninja`), rehearsed end-to-end on every push against a fixture tree.
- The patch manifest grew from 10 to **21 synced product files**, and the pipeline round-trips all 21 into the fixture tree and verifies them on every push (real, green).

### Phase C — real browser window (policy layer complete and tested; views wiring staged)

The decision layer every window feature consumes now exists as pure, unit-tested C++ inside the product layer:

| Directive item | Code | Tests |
|---|---|---|
| Address bar + omnibox | `browser/blackbox_omnibox_resolver.{h,cc}` — URL vs search policy, HTTPS upgrade for bare hosts, 6 engines, `!d`/`!b`/`!s`/`!e`/`!g` bang switching | `blackbox_omnibox_resolver_unittest.cc`: 10 cases incl. "!design is not a bang" |
| Back/forward, reload/stop, new/close tab, menu, window controls | upstream Chromium views + navigation controller, themed via `blackbox_theme_engine`; startup client (M0) + startup patch generation remain the wiring | runtime matrix: [TEST_PLAN.md §2](TEST_PLAN.md) — 14-row acceptance table with per-row evidence rules |
| Search engine integration | templates for Google/DuckDuckGo/Bing/Brave/Startpage/Ecosia | unit-tested: all templates valid HTTPS |
| Loading indicators / error pages | `ui/blackbox_motion.{h,cc}` (pulse token) + themed interstitials via engine | motion unit tests |
| **Loads real websites** | the engine itself — no WebView shortcut anywhere | runtime evidence rules in TEST_PLAN §2 row 14 |

### Phase D — first product quality (theme system shipped in code + machine-enforced)

- **Theme engine** (`ui/blackbox_theme_engine.{h,cc}`): **Light (Daylight), Dark (Midnight), Graphite Glass (signature) + 7 mood themes** — Nord Frost, Sakura Bloom, Matcha Garden, Amber Dusk, Ocean Deep, Solar Flare (8th mood incl. bonus) — each in **Opaque / Subtle Glass / Clear Glass** (27 visual variants), plus user accent override, GPU-capability fallback (`kNone → Opaque`, `kBasic → Clear degraded`), and a scrim system that keeps text contrast on glass over any backdrop.
- **Motion system** (`ui/blackbox_motion.{h,cc}`): 8 tokens, every interactive duration ≤ 250 ms, `prefers-reduced-motion` collapses to instant cuts, no-GPU degrades blur-class tokens to crossfade — "responsiveness over decorative effects" is a test assertion, not a hope.
- **Machine enforcement**: `tools/verify/check_themes.py` parses the C++ presets and enforces WCAG AA (≥ 4.5:1 text) and component contrast (≥ 3:1) for all 9 themes, comment/value sync, and scrim integrity at glass levels. **This gate is green** — the 27 variants cannot silently regress below AA.

### Phase E — cross-platform plan

Linux is the first target (`build/gn_args/blackbox.gn`: Wayland + X11); Windows/macOS validation is sequenced behind the first Linux build with their host requirements costed in BUILD_HOST_STRATEGY §2/§6 (macOS requires Apple hardware by license — stated, not hand-waved). No platform support is claimed until a real build and runtime tests exist on that platform.

### Phase F — testing (what could be real, is real)

- **Rust: 28/28 unit tests green, executed locally and in CI** (download-queue 7, workspace-core 11, **net-accel 10 — new**). Two real compile errors and one real logic bug (boolean inversion in the private-origin check) were caught by these tests and fixed — evidence the suite does its job.
- **Repo gates: 12/12 green** including the new theme gate and the provisioning script now inside shell-syntax coverage.
- C++ unit tests for the theme engine (11 cases), motion (5), tab lifecycle (7), net accelerator (6), omnibox resolver (10) are committed and wired into the `blackbox_unittests` GN target — they execute on the build host the moment the tree compiles.
- Runtime matrices (Phase F) are specified with pass criteria in [TEST_PLAN.md §3](TEST_PLAN.md); **no runtime result is reported because no binary exists.**

## Session addendum — 2026-12-25 (same-day second wave)

While the build-host approval was being settled, the host-independent work
continued and produced the following, all committed and green:

1. **The C++ unit tests now RUN in CI — not just "staged".** A minimal,
   documented shim (`tools/portable_shim/`: gtest subset, GURL subset,
   base/strings subset, SkColor) compiles the **verbatim product files**
   (staged through the same `apply_patches.py` pipeline the Chromium build
   consumes) with `g++ -std=c++20` and executes **52 pure-logic test cases**
   on every push. Shim semantics were verified against upstream source
   (`kUrlEscape` charmap decoded bit-by-bit, GURL top-level alias, constexpr
   `SkColorSetRGB`), with host-verification notes for Phase B step 8.
   First run caught **three real defects**:
   - *product:* omnibox bang matching had no word boundary — "!design ideas"
     wrongly resolved as a "!d" bang (fixed; the test suite had already
     encoded the intended behavior but had never been executed);
   - *product:* brace-init narrowing in `ResolveGlassParams` would have
     failed the `-Werror` Chromium build (fixed with explicit casts);
   - *tests:* tab-lifecycle unit mismatch (minutes vs hours) and an MRU test
     colliding with the default fraction cap — repaired without weakening
     any product rule.
   The gate itself is adversarially validated: an injected 620 ms motion
   token is caught by the <=250 ms invariant; a shim defect (ASSERT macros
   silently swallowing failures) was found by empirical probing and fixed.
2. **Net Accelerator — low-bandwidth quality profile + search-intent warm
   plan** (the owner's "faster on low internet / faster search engine"
   requirement, implemented honestly): connection-quality buckets from RTT +
   downlink scale the speculation budget DOWN on slow links (speculation is
   the scarce resource there); DNS shrinks less than preconnects (one small
   packet vs several round trips). `BuildSearchIntentPlan` fires on omnibox
   focus / suggestion intent: engine origin preconnect first, highlighted
   suggestion second, best known destination while slots remain, DNS for the
   rest. Nothing makes the engine itself faster — the handshake starts
   EARLIER. Rust parity in `blackbox-net-accel` (C++ is the source of truth; both
   sides carry the same thresholds in unit tests). Composition verified by
   an empirical probe, not by reading the code.
3. **Build-host approval recorded** (owner, 2026-12-25: "go now and start
   building"). [OWNER_BUILD_RUNBOOK.md](OWNER_BUILD_RUNBOOK.md) is now the
   single remaining step: <= 30 minutes of owner time, everything after
   provisioning scripted. Spend remains impossible from the executing
   sandbox (no cloud credentials) — the mechanical guard stands.
4. **Theme showcase** generated *from the C++ preset tables* (never drifts;
   CI-checked sync gate) — assets/ui/themes/, presented in the README.
   Design tokens, not screenshots.

**Counts now:** 52 C++ logic cases + 37 Rust unit tests + 14 repo gates,
all green locally (Rust via CI for this sandbox) and in CI.

## Honest state table

| Directive deliverable | Status |
|---|---|
| First compiled Chromium product | **not yet** — blocked on Phase A approval (the only gate) |
| First real Blackbox window | source + policy layer ready; compiles on the approved host |
| Screenshots of the running app | **none exist; none claimed** |
| Build logs | template + pipeline ready; produced on first host build |
| Test report | 37 Rust + 52 C++ (portable shim) + 14 repo gates green now; C++ gtest suites also staged for the host; runtime matrix defined |
| Performance baseline | protocol fixed, all values TBD — no invented numbers |
| Remaining blockers | see below |
| Milestone 2 next steps | below |

## Blockers (all external, all recorded)

1. **Build host provisioning** — approved 2026-12-25; [OWNER_BUILD_RUNBOOK.md](OWNER_BUILD_RUNBOOK.md) is the single step between the current state and a compiled binary. Nothing has been spent.
2. **Signing credentials** (macOS notarization, Windows EV) — owner-provided, M2 gate; nothing is published before then.
3. **Sandbox environment limits** — no sudo/7 GB disk: permanent constraint for Chromium compilation; documented, not worked around.

## Milestone 2 — exact next steps

1. **On host approval:** run `tools/host/provision_build_host.sh`, attach the runner, execute `bash build/bootstrap.sh`, fix real compiler/linker findings (expected: API drift fixups against the actual 162.0.8238.1 tree — the patch-verification step the directive requires), capture logs, fill PERFORMANCE_BASELINE with real numbers.
2. **Startup patch 0001** generated by `build/make_patches.sh` against the real tree and reviewed (status: pending-generation, by design).
3. **Window bring-up:** verify the TEST_PLAN §2 matrix row by row; screenshots only from the real binary.
4. **Views integration patch 0002:** bind `BlackboxPreconnectExecutor` to `net::PreconnectManager`, bind omnibox resolver to LocationBarView navigation, apply theme engine to the chrome color provider, enable `BlackboxNetAccelerator`/`BlackboxTabSleep` flags only after their execution paths are verified.
5. **Net Accelerator A/B** against stock settings on the throttled set — the measured delta decides whether any speed claim is made.

## Session wave 3 — 2026-12-25 (steps 1–5 + browser-shell views layer)

Directive instruction executed this wave: *build steps 1–5* and *advance the
whole-browser build*. Delivered, all green:

1. **Steps 1–5 are now one command with evidence.** `tools/host/run_steps_1_5.sh`
   orchestrates provision → dependency verification → depot_tools → pinned
   fetch → **SHA verification**, writes machine-readable evidence
   (`build/evidence/step{1..5}.json`), and stops exactly at the directive's
   step-5 boundary (no `gclient sync`, no compile — those are steps 6+, with
   their own gates). Dry-runs are stamped `dry-run` and never write pass
   records. The pin check moved to a standalone verifier
   (`tools/host/verify_pin.sh`) used by both bootstrap and the orchestrator;
   its self-test (in CI now) proves it accepts a matching pin and REFUSES a
   tampered one. Playbook: [STEPS_1_5_PLAYBOOK.md](STEPS_1_5_PLAYBOOK.md).
2. **The browser-shell views layer is written and tested** — the five
   decision/policy modules the window (tasks 1.4–1.8) consumes at runtime:
   - `ui/blackbox_window_controls.{h,cc}` — custom-frame geometry, maximize/restore
     state machine, close-escalation policy (downloads / multi-tab form risk),
     mandatory fullscreen exit hint. 6 cases.
   - `ui/blackbox_toolbar_layout.{h,cc}` — the **visual-hierarchy contract as
     code**: omnibox owns ≥40% inner width at ≥960px with a 280px hard
     minimum, fixed 40px nav controls, deterministic collapse order
     (star → nav trio; an active download button never hides; menu never
     hides), 4/8/12/16/24 spacing scale, glass-level changes never reflow,
     omnibox-first keyboard focus order. 11 cases.
   - `ui/blackbox_menu_model.{h,cc}` — the M1 app menu: 11 real commands, one
     source for shortcuts with conflict detection, Chromium zoom table,
     enable/disable policy. 8 cases.
   - `browser/blackbox_bookmark_store.{h,cc}` — normalized-URL identity
     (trailing-slash merge), trimmed titles with host fallback, newest-first
     with stable ids, case-insensitive search, 500-entry eviction cap. 8 cases.
   - `browser/blackbox_settings_store.{h,cc}` — typed settings with enum clamping
     (unknown values repair to defaults, corrupted-prefs safety), dirty
     tracking. 5 cases.
   The shim's gtest subset gained `EXPECT_DOUBLE_EQ`/`EXPECT_NEAR` to run
   these verbatim. **Core-logic gate: 90/90 cases across 10 modules.**
3. **Visual spec preview** — `design/preview/index.html`, generated by
   `tools/assets/generate_ui_preview.py` directly from the theme-engine
   presets and motion tokens (no hand-made colors): 9 themes × 3 glass
   levels, live AA-contrast readout, the hierarchy contract table, real
   motion durations. Clearly labeled *visual spec only — not a functional
   browser*. A CI gate keeps it in sync with the engine (`--check`).
4. **Honest numbers** — weighted completion and its arithmetic:
   [PROGRESS_REPORT.md](PROGRESS_REPORT.md): M1 34.9%, first-launchable-
   browser scope 60.9%, full five-milestone product 21.8%; remaining M1 wall
   time after host approval ≈ steps 1–5 in ~30–45 min, first compile in
   ~4–6 h (16 vCPU), views wiring 2–4 working days, M1 complete in the
   already-published 3–6 week envelope. Still **zero cost incurred**.

Corrections this wave: stale counts in earlier docs fixed (37 Rust tests —
net-accel grew to 19; 31 synced product files; 11 repo gates). No pin
changes. No fabricated numbers.
