# Performance Baseline — first measurement protocol

**Status: no numbers exist yet.** The authorization forbids invented measurements ("record baseline measurements before making optimization claims", "no invented measurements"). Every cell below that needs a compiled binary is explicitly **TBD** until measured on the approved build host; the *methods* are fixed now so the first numbers are comparable to all later ones.

## 1. Measurement environment (fixed before first run)

| Item | Value |
|---|---|
| Host | Hetzner CCX43 or owner-approved equivalent (BUILD_HOST_STRATEGY.md) — noted per run |
| OS | Ubuntu 24.04 LTS, Wayland session (X11 run recorded separately) |
| Build config | `out/Blackbox` per `build/gn_args/blackbox.gn` (release, symbols level 1) |
| Binary | `out/Blackbox/chrome` at the pinned revision `162.0.8238.1` |
| Network | recorded per run (datacenter uplink — do **not** compare to home connections without repeating the low-bandwidth runs) |

## 2. Startup

| Metric | Method | Baseline (M1) | Baseline (stock Chromium 162, same host) |
|---|---|---|---|
| Cold start to first paint | 10 runs, `perf stat` + internal `kStartupMetrics` histograms | TBD | TBD |
| Warm start | 10 runs after OS cache warm | TBD | TBD |
| New window | 5 runs | TBD | TBD |
| New tab activation | 5 runs | TBD | TBD |

## 3. Idle resource usage

| Metric | Method | Baseline |
|---|---|---|
| Idle RAM, 1 tab | RSS of all product processes after 60 s idle, `smem -t` | TBD |
| Idle RAM, 10 tabs | same, 10 tabs loaded then idle 60 s | TBD |
| Idle CPU | `top -bn2` 60 s window, 1 and 10 tabs | TBD |
| Idle with 10 sleeping tabs | after `BlackboxTabSleep` sweep | TBD (feature-flagged; measured with flag on and off) |

## 4. Page load (the "fast on slow internet" claims live or die here)

| Metric | Method | Baseline |
|---|---|---|
| Page load, 10 popular sites | 3 runs each, `chrome://tracing` net-log + internal navigation timing | TBD |
| Same, throttled to slow-3G profile (DevTools network emulation) | same runs with emulation; this is where Net Accelerator (preconnect/prefetch) is compared against stock settings on the same binary | TBD |
| First contentful paint, throttled | navigation timing, throttled runs | TBD |
| Net Accelerator delta | A/B: `--enable-features=BlackboxNetAccelerator` vs disabled, same throttled set | TBD — **no claims until this delta is measured** |

## 5. UI responsiveness

| Metric | Method | Baseline |
|---|---|---|
| Tab switch latency | 100 switches, 95th percentile via input-event to paint timestamps | TBD |
| Window resize reflow | frame timing during drag resize | TBD |
| Theme switch | first frame after theme change (all 9 themes, 3 glass levels) | TBD |
| Glass impact | frame time with Opaque vs Subtle vs Clear on integrated graphics profile (`--disable-gpu` for the degraded case) | TBD |

## 6. Stability & background

| Metric | Method | Baseline |
|---|---|---|
| Crash recovery | Phase F crash test, session restore completeness | TBD |
| Background tab CPU (sleeping) | sleeping tabs' aggregate CPU over 5 min | TBD (target: ~0; hard-protection vetoes verified by unit tests) |
| Download throughput | 100 MB test file, stock settings | TBD |

## 7. Rules for filling this table

1. Every number gets: date, host, binary revision, run count, and the raw log path (logs stay in build artifacts; summary committed here).
2. A metric without its method executed is not reported, not even as an estimate.
3. The stock-Chromium comparison column is mandatory for any "faster" claim; deltas without the control run are not claims, they are noise.
4. Optimization commits reference the baseline row they move, with the before/after numbers in the commit message.
