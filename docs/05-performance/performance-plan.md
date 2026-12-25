# Performance Engineering Plan

> **Blackbox** Phase 1 · Doc F-1 · Status: ready for review · Discipline rule: **no invented numbers.**

## 1. Baseline-first program

Phase 0 (first 4 weeks after kickoff): measure Chrome, Firefox, Brave, Vivaldi and our Chromium-fork-minus-features build on the fixed hardware matrix below. Only after baselines exist do we publish targets, and every target cites the baseline run that produced it.

## 2. Hardware matrix (each metric run on all rows)

| Row | RAM | GPU | Network shape |
|---|---|---|---|
| L1 | 4 GB | Integrated | Broadband 50/10 |
| L2 | 8 GB | Integrated | Broadband 50/10 |
| L3 | 8 GB | Integrated | Low bandwidth 5 Mbps + 150 ms RTT (emulated) |
| L4 | 16 GB | Discrete dGPU | Broadband 100/20 |
| L5 | 16 GB | Integrated | High-latency satellite-like 400 ms RTT (emulated) |

## 3. Metric set (targets published only after baselines)

Cold start · warm start · workspace switch (p50/p95) · tab switch · memory @ 50 tabs / 3 workspaces · idle CPU after 10 min · page load (p50/p95, cached/uncached) · PDF open+render (10/100-page docs) · download throughput · sleep/wake tab latency · extension overhead (top-10 popular) · crash-recovery time · sync (no-cloud LAN) round trip. All numbers reported with hardware row, build hash, and raw logs archived.

## 4. Memory budgets (enforced per hardware tier)

- Budget table per tier set from baselines; per-subsystem budgets (C-3) surfaced in the in-product task manager; CI blocks merges that grow resident memory beyond budget on the 4 GB profile scenario.
- Sleeping-tab policy with hard guards: media playing, form input pending, active upload/download, permissioned websocket mid-task → never sleep (B-1 § 14).

## 5. Optimization governance

1. **Benchmark-before-and-after is a merge requirement** — every optimization PR carries before/after runs on the affected hardware rows, produced by the Playwright-driven harness (verified tooling choice) + in-product tracing.
2. A shared dashboard tracks regression waves per Chromium rebase (rebases can silently move numbers).
3. No "optimization" ships without a reproduction script — a claimed win that cannot be reproduced by CI is not a win.
