# Cost & Time Estimate

> **Blackbox** Phase 1 · Doc G-2 · Status: ready for approval
> All arithmetic computed in `scripts/cost_calc.py` (printed outputs); rates are fully-loaded USD, global-remote assumption for A, mixed US/EU for B/C.

## 1. Time answer (the headline)

| Milestone | Duration | Calendar |
|---|---|---|
| This Phase-1 proposal | delivered today | 2026-12-25 |
| Kickoff (on approval) | M0 | 2027-01 |
| Foundation (CI + EAL) | M2 | 2027-03 |
| Internal alpha | M8 | 2027-09 |
| Feature-complete alpha | M14 | 2028-03 |
| Public beta | **M19 (~19 months)** | 2028-08 |
| **v1.0** | **M24 (~24 months)** | 2029-01 |

## 2. Cost scenarios (computed)

| Scenario | Shape | Subtotal | +15% contingency | **Total** |
|---|---|---:|---:|---:|
| A — Lean, AI-accelerated | 2 engineers × 24 mo @ $6k/mo, AI tooling $24k, infra $36k, design $37k, legal $35k, certs $3k | $423,000 | $63,450 | **$486,450** (plan $420–700k) |
| B — Standard team (recommended) | 10 eng × 24 mo @ $15k/mo, 3 PM/design × 24 mo @ $12k, infra $72k, legal $80k | $4,616,000 | $692,400 | **$5,308,400** |
| C — Full vision (mobile + Gecko + 48 mo) | 18 eng avg × 48 mo, 5 staff × 48 mo, infra $240k, legal $250k | $16,330,000 | $2,449,500 | **$18,779,500** |

## 3. Recurring infrastructure (inside the above)

Chromium CI ~$2/full build × 40 builds/day × 22 days ≈ **$1,760/month** (computed); artifact signing/notarization ~$300/mo; update/relay infra (TURN for Wormhole) $500–2,000/mo once beta; model API costs are user-borne (BYOK).

## 4. One-time / periodic
EV code signing + Apple Developer + notarization ~$3k/yr; OSS legal audit $35k initial, ~$15k/yr; security audit (external) $40–80k before beta (in contingency at A, line-item at B).

## 5. Honest caveats
- Scenario A is a *validation* path (desktop-first, deferred mobile/Gecko); it cannot deliver the full 26-section scope on its own.
- Browser projects fail most often on **sustained funding**, not code: any scenario needs its budget committed through M14 before beta credibility.
- Estimates exclude marketing, support headcount, and revenue-side costs.
