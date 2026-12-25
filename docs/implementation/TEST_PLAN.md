# Milestone 1 Test Plan — how every claim gets verified

**Rule in force:** never mark a feature complete because its UI exists; a feature is complete only when its behavior works and its relevant tests pass. This plan is the checklist that gate lives on.

## 1. What is verified where

| Layer | Where it runs | When |
|---|---|---|
| Repo gates (shell/py/YAML syntax, patch round-trip, SBOM, theme WCAG) | CI on Linux+Windows+macOS, same script locally (`tools/verify/run_all.sh`) | every push — **green now** |
| Rust service unit tests (`cargo test --workspace`: 28 tests) | CI on Linux+Windows+macOS + locally | every push — **green now** |
| C++ unit tests (`blackbox_unittests`: theme engine, motion, tab lifecycle, net accelerator, omnibox resolver) | `unit_tests` target on the approved build host | **blocked on build host** (Phase A → B) |
| Real browser runtime behavior (Phase C window, Phase F matrix) | manual + scripted, on the build host's Linux desktop/CI display | **blocked on compiled binary** |

## 2. Phase C — first window acceptance matrix

Each row is a Phase C directive item; "verified by" names the exact evidence that must exist before the item is called done. A row with no evidence is open, never "probably fine".

| # | Feature | Implementation vehicle | Verified by |
|---|---|---|---|
| 1 | Real Chromium rendering | engine itself (no WebView) | page renders real content in screenshot + video |
| 2 | Native browser window | `views::BrowserView` via startup client | window appears; screenshot |
| 3 | Address bar / omnibox | upstream LocationBarView + `blackbox_omnibox_resolver` policy | `BlackboxOmniboxResolverTest.*` (C++ unit) + runtime: typing "example.com" navigates to https://example.com, "best pizza" searches default engine |
| 4 | Search engine integration | `BlackboxBuildSearchUrl` templates + upstream default search | runtime: query navigates to engine result page; bang (`!d`) switches engine |
| 5 | Back / forward | upstream NavigationController | runtime: navigate 2 pages, back, forward; history entries correct |
| 6 | Reload / stop | upstream command controller | runtime: reload refreshes; stop aborts a slow load |
| 7 | New tab / close tab | upstream TabStripModel via `blackbox_browser` client | runtime: Ctrl+T / Ctrl+W; tab strip updates; last-tab close exits window |
| 8 | Tab switching | upstream + `BlackboxTabRipple` motion | runtime: click + Ctrl+Tab; active tab indicator slides, content follows |
| 9 | Browser menu | upstream main menu | runtime: menu opens, items execute |
| 10 | Loading indicators | upstream + `BlackboxLoadingPulse` token | runtime: status/favicons animate during load |
| 11 | Error pages | upstream net error interstitials, themed via `blackbox_theme_engine` | runtime: navigate to a dead domain; themed error page shows |
| 12 | Window controls | native frame (GN `use_custom_frame` per-OS) | runtime: minimize/maximize/close on Linux (Wayland + X11) |
| 13 | Proper application shutdown | upstream + startup client teardown | runtime: close window → processes exit (verified with `ps`), no crash-on-exit in logs |
| 14 | **Loads real websites** | the engine | runtime evidence: youtube.com, github.com, wikipedia.org load and are interactive; video plays (also proves decode stack) |

The C++ unit tests that already exist for the policy layer (rows 3, 8, 10, 11 inputs) run in `blackbox_unittests` the moment a build host compiles the tree — they are written and committed, waiting only for `//testing/gtest` to exist in a real checkout.

## 3. Phase F — runtime test matrix (after the first binary exists)

| Test | Method | Pass criterion |
|---|---|---|
| Real website navigation | load 5 sites incl. one with heavy JS | render + interaction, no renderer crash |
| Multiple tabs (10+) | open 10 tabs of mixed sites | window responsive, memory reported per `PERFORMANCE_BASELINE.md` method |
| Tab switching | rapid switch across 10 tabs | ≤ motion budget latency; correct tab activation |
| Reload | 20 reloads across sites | consistent; no blank-page defect left unreported |
| Back/forward | 10-deep history walk | correct entries, no crash |
| Crash and restart | `kill -9` a renderer process mid-load | tab shows crashed-page UI; browser survives; new tab works; restart restores session |
| GPU fallback | launch with `--disable-gpu` | UI remains fully usable; glass level auto-downgrades to Opaque (assert via diagnostics output); theme contrast holds |
| Window resizing | drag-resize 10x across min/max on Wayland and X11 | no layout breakage; tab strip reflows |
| Download | download a file from a test URL | download completes to default location; downloads UI shows progress+complete |
| Application shutdown | close via menu, Ctrl+Shift+W, window X | process tree exits cleanly each way |
| Reduced motion | OS-level reduced-motion enabled | no animation runs; all controls still function (`BlackboxMotionTest` covers policy; runtime confirms wiring) |

## 4. What CI green does and does not mean

CI green **means**: syntax gates pass; the patch pipeline round-trips the 21-file product layer into a fixture tree and verifies it; the SBOM license gate passes; 28 Rust policy tests pass; the theme presets satisfy WCAG contrast and preset-sync invariants.

CI green does **not** mean: Chromium compiled, the first window works, or any runtime behavior is proven. That evidence can only come from the build host (Phase A approval → Phase B steps 1–13). Nothing in this repository claims otherwise.
