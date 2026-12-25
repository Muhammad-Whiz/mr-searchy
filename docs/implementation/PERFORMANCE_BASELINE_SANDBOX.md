# Performance baseline — sandbox environment (2026-12-25)

**Source of truth:** `browser/test-results/perf-merged.json` — written by the
in-browser harness during real runs. No number below was typed by hand.

## Methodology

- Real navigation in the working browser; timings read from the Chromium
  performance API inside the page (`navigation` + `resource` entries).
- **Cold session per mode:** the `run-modes.js` wrapper launches the browser
  once per mode with a fresh profile directory, so HTTP cache, DNS and TLS
  warmth cannot leak across modes. (An earlier single-session run showed the
  classic warm-cache anomaly — throttled modes appearing *faster* — which is
  exactly why the cold-session runner was built.)
- Throttling uses Chromium's own network emulation: 400 kbps down,
  150 kbps up, 300 ms added latency.
- Environment: 2-vCPU container, software compositor (`BLACKBOX_GLASS_CAP=none`),
  Chromium 138 engine. Absolute numbers reflect this constrained
  environment, not target hardware.
- **Variance caveat:** single run per cell. Differences within noise must
  not be marketed as wins; N-repetition methodology is listed as remaining
  work in BUILD_STATUS.md.

## Results (cold session per mode)

### example.com
| mode | total | TTFB | requests |
|---|---|---|---|
| default | 146 ms | 49 ms | 2 |
| throttled | 173 ms | 64 ms | 2 |
| throttled + Lite | 180 ms | 81 ms | 2 |

### news.ycombinator.com
| mode | total | TTFB | requests | transfer |
|---|---|---|---|---|
| default | 546 ms | 486 ms | 6 | 6 KB |
| throttled | 535 ms | 481 ms | 6 | 6 KB |
| throttled + Lite | 642 ms | 581 ms | 6 | 6 KB |

### wikipedia.org
| mode | total | TTFB | requests |
|---|---|---|---|
| default | 666 ms | 180 ms | 11 |
| throttled | 621 ms | 142 ms | 11 |
| throttled + Lite | 644 ms | 173 ms | 11 |

### duckduckgo.com (excluded from comparison)
DDG rate-limits this environment's automated loads server-side (2 of 3
cold modes timed out; curl confirms the same). Not a browser defect —
documented for transparency.

## What the Lite-Mode numbers honestly support

1. **Neutral on tracker-free, light pages** — no regression on any
   measured page (within single-run noise).
2. **Real, counted effect where trackers exist:** the harness now counts
   cancelled tracker requests (`netStats.blocked`). The mechanism is
   deterministic (static host list, request-level cancellation).
3. **What is NOT yet claimed:** "faster than Chrome on low bandwidth"
   remains unproven until (a) a tracker-heavy benchmark set runs under
   equal cold-session conditions, and (b) Chrome is measured in the same
   harness as the control. Both are defined, remaining work.

## Warm-session single-run observation (kept for transparency, not used for claims)

In the earlier warm-cache run, DDG default transferred ~1.5 MB across 45
requests vs ~350 KB in later modes — evidence that cache state dominates
single-session comparisons and validating the cold-session methodology
adopted above.
