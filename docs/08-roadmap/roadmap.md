# Development Roadmap — 24 Months to v1.0

> **Blackbox** Phase 1 · Doc G-1 · Status: ready for approval
> Kickoff assumed 2027-01-04 (first Monday after approval window, Asia/Karachi). All anchors computed in `scripts/cost_calc.py`.

```mermaid
gantt
  dateFormat YYYY-MM
  axisFormat %Y-%m
  section Foundation
  CI, fork hygiene, EAL skeleton            :m0, 2027-01, 2M
  section Shell v1
  Workspaces, tabs, theme engine            :m3, 2027-03, 6M
  Privacy Shield v1 (adblock-rust)          :p1, 2027-04, 4M
  AI adapters v1 + zero-token actions       :a1, 2027-05, 4M
  Internal alpha (M8)                       :milestone, 2027-09, 0M
  section Power features
  PDF Studio, Clipboard, Downloads+Wormhole :f1, 2027-09, 6M
  Command center, mini-apps, screenshots    :f2, 2027-11, 4M
  Feature-complete alpha (M14)              :milestone, 2028-03, 0M
  section Scale & hardening
  Local AI, sync, packaging 3 OS            :s1, 2028-03, 5M
  Performance program + security hardening  :s2, 2028-05, 5M
  Public beta (M19)                         :milestone, 2028-08, 0M
  v1.0 (M24)                                :milestone, 2029-01, 0M
```

## Phase gates

| Gate | Month (calendar) | Exit criteria |
|---|---|---|
| Foundation | M2 (2027-03) | CI green on 3 OS; fork rebases cleanly; EAL traits frozen v0 |
| Shell v1 alpha | M8 (2027-09) | Workspaces + both tab modes + theme engine + shield v1 + 8 providers dogfooded daily |
| Feature-complete | M14 (2028-03) | All B-1 specs implemented; baselines + first published perf numbers |
| Hardened | M18 (2028-07) | Local AI + sync + installers signed; perf targets met or documented |
| Public beta | M19 (2028-08) | External testers; crash-free sessions > 99% |
| v1.0 | M24 (2029-01) | Perf/security/license gates closed; subscription live |

## Staffing plan (Scenario B baseline)

| Function | Headcount | From |
|---|---|---|
| Chromium fork hygiene | 2 | M0 |
| App-services Rust | 3 | M0–M2 |
| UI (views/WebUI + design) | 3 (+1 design PM) | M0 |
| AI orchestration | 1 | M3 |
| Privacy/anti-abuse | 1 | M3 |
| QA/perf (Playwright harness) | 1 | M4 |
| Release engineering | 1 (shared) | M4 |

## What is explicitly deferred (honest scope)

Android (M20+), iOS research (M24+), Gecko variant (Phase 2 program), Turnkey hosted AI relay, extension-store curation. Parity claims per platform are declared, never assumed.
