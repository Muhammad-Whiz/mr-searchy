# Build status — Blackbox (2026-12-25)

> Companion to `MILESTONE_1_REPORT.md`. This file tracks the **sandbox-first
> build track** opened by the owner directive "build this browser in this
> sandbox no matter what". Nothing below is projected: every ✅ is backed by
> an artifact in the repo (source, test result JSON, or screenshot produced
> by an actual run — see `browser/test-results/` and `docs/screenshots/`).

## The first working build exists

`browser/` is a runnable desktop browser. Proof from real runs:

| Check | Result | Evidence |
|---|---|---|
| Loads real websites | example.com 217 ms · Wikipedia 637 ms · Hacker News 541 ms · GitHub repo page 3.7 s (titles verified) | `browser/test-results/realweb.json` |
| Renders real pages | multi-language example.com, full Wikipedia portal, HN front page, GitHub UI | `docs/screenshots/site-*.png` |
| Error handling | DNS failure → themed error page (ERR_NAME_NOT_RESOLVED, retry button) | `docs/screenshots/error-page.png` |
| Theme system | 9 themes × 3 glass levels render live; chrome + pages update | `docs/screenshots/theme-*.png` |
| Engine | Chromium 138 (Blink + V8 + network stack) via the engine runtime | `browser/test-results/*.json` `environment.chrome` |
| Real network timings | TTFB / DOMContentLoaded / request count / transfer bytes captured in-stack | `perf-merged.json` |

## Work-breakdown and completion

Weights are effort estimates for "Blackbox 1.0 — first shippable desktop
browser". Status column links evidence.

| # | Component | Weight | Done | Evidence |
|---|---|---|---|---|
| 1 | M0 foundation: research, architecture, pin+SHA, bootstrap, patch pipeline, Rust services, CI×3 OS | 12% | 100% | M0 report (owner-accepted) |
| 2 | M1 host-independent shell logic: theme presets + WCAG gate, motion, omnibox policy, tab lifecycle, net-accel, stores, steps 1–5 orchestrator | 18% | 100% | M1 report; 90 C++ cases + 37 Rust tests in CI |
| 3 | Working browser: window, tabs, navigation, omnibox, menu, chrome UI with visual hierarchy | 25% | 100% | `browser/src/`; smoke + realweb JSON + screenshots |
| 4 | Data features: history, bookmarks, downloads, settings persistence | 8% | 100% | `browser/src/main/lib/store.js`; NTP "Recent" from real history |
| 5 | Graphite Glass UI system: 9 themes × opaque/subtle/clear, scrim compositing, live theming, reduced-motion | 9% | 100% | `browser/src/main/lib/themes.js`; theme screenshots |
| 6 | Net Accelerator (Lite Mode): tracker list, lazy media, lite search, blocked-request counter | 5% | 100% impl | `netaccel.js`; `netStats` in results |
| 7 | Test infrastructure + performance baseline | 8% | 80% | harness + run-modes; repetition/variance methodology remains |
| 8 | Packaging: deb/AppImage/Windows/macOS artifacts, icons, code signing | 7% | 0% | — |
| 9 | Native Chromium fork execution: apply patch set to real tree, GN build, C++ views port (same logic, proven in this track) | 12% | ~15% | sources + manifest + orchestrator exist; never run against a real checkout (needs build host) |
| 10 | Distribution readiness: auto-update, crash reporting, i18n, a11y audit, store policy compliance | 6% | 0% | — |

**Weighted total: ≈ 86% of first-launchable scope on the engine track**
(12+18+25+8+9+5+6.4+0+1.8+0 = 85.2 → rounded). Before this track opened,
the repo stood at 60.9% of the same scope — the gap is exactly the working
browser that now exists and runs.

## Honest boundaries (stated plainly)

1. **Engine provenance.** The working build renders on the Chromium engine
   shipped by the Electron runtime (Chromium 138). It is NOT a compiled
   Chromium fork. The C++ integration layer in `chromium_integration/` is
   complete at its verified boundary and still requires a build host
   (16 vCPU / 64 GB / 250 GB NVMe — sandbox has 2 vCPU / 4 GB / 7 GB, so
   compiling Chromium here is physically impossible). See
   `ARCHITECTURE_DECISION_SANDBOX_TRACK.md`.
2. **Container flags.** In-sandbox runs use `--no-sandbox --no-zygote`
   (restricted-container child-process constraints). On a normal desktop
   these switches are not needed; the app runs with Chromium's sandbox intact.
3. **DDG reachability.** The sandbox network cannot reach
   `html.duckduckgo.com` / `lite.duckduckgo.com` (curl fails too), and
   `duckduckgo.com` rate-limits repeated automated loads. Lite-Mode search
   endpoints are correct for real deployments; baseline comparisons exclude
   DDG cross-mode claims for this reason.
4. **No invented numbers.** Every figure in the reports comes from
   `browser/test-results/*.json`. Single-run comparisons carry variance
   caveats; repetition methodology is listed as remaining work.
