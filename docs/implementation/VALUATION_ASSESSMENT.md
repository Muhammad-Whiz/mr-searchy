# Value assessment — Blackbox (2026-12-26, v1.0.0)

**Question:** what is Blackbox worth if listed (acquisition or raise)?
**Answer, honestly:** bands with stated assumptions — not offers, not
projections of revenue that does not exist. What changed since the
2026-12-25 assessment: the product is now **packaged, verified end-to-end,
and carries a measured differentiator** (the Lite-Mode low-bandwidth result),
which moves it within — not above — its honest band.

## 1. Real, cited comps

- **The Browser Company (Arc)**: raised **$68M** over 3 rounds; **$50M at a
  $550M valuation** (TechCrunch, 2024-03); acquired by Atlassian for
  **$610M** (2025-09) — with millions of users and years of traction.
- **Brave**: raised **~$178M** total (PitchBook); **$980M valuation in 2022**
  with ~$20M revenue (Sacra) — revenue-backed, not code-backed.

**What buyers and investors actually price a browser on:** active users,
retention, distribution channels, revenue or a credible path to it. Code is
a fraction of it. Those comps set the top of the market; a pre-traction
product, however clean, prices near the bottom of it.

## 2. What exists today (the asset inventory)

| Asset | State |
|---|---|
| Working browser v1.0.0 (Chromium 138 engine, 100% our shell) | runs, browses real sites, verified 3× cold per cell |
| Installable packages | AppImage 111 MB, .deb 87 MB, zip 105 MB (Win/mac configs ready) |
| Measured differentiator | Lite Mode: −55% wall-clock on a tracker-heavy page @ 400 kbps, 14/14 trackers cancelled, zero regression on clean pages — reproducible from committed harness |
| Design system | 9 themes × 3 glass levels, machine-gated WCAG-AA, brand + icon set |
| Engineering foundation | Chromium pin + SHA, patch pipeline, 90 C++ cases, 37 Rust tests, SBOM, CI ×3 OS |
| Test infrastructure | cold-cell runner with variance bands, 5 plans, 19 unit gates |
| Cold-build readiness | patch set + GN config + orchestrator + runbook; **owner-approved 2026-12-26** |
| Users / revenue / distribution | **none** |

## 3. Honest bands (pre-users, pre-revenue)

| Scenario | Basis | Indicative band |
|---|---|---|
| Sale as-is (code + design system + verified test rig, no users) | Engineering-hours replacement value; nobody pays startup prices for unproven code | **$15k–40k** (specialist acquirer who wants a head start; raised from $5k–25k because the asset is now packaged + benchmarked, not just source) |
| With signed builds + landing page + first 100–1k early users | Small product acquisition / fast-track | **$25k–150k** |
| With 10k+ MAU, retention data, and the slow-network wedge story | Seed-stage comparable logic | **$150k–750k** |
| If it ever reaches Brave-like revenue traction | Revenue multiples (Brave: ~49× at $980M/$20M) | $1M+ territory, user-count dependent |

These bands are estimates with stated assumptions, not offers. The defensible
claim today: **a real, packaged, differentiating browser exists at zero
infrastructure spend, verified by committed evidence.**

## 4. What moves the number (in order of leverage)

1. **Distribution** — a GitHub Release of the built packages + a landing page
   with the benchmark story. Cost: ~1 day. This is the cheapest lever and it
   converts the packaged MVP band from potential to actual.
2. **The wedge** — "fast on bad networks" is measurable and demoable
   (tracker fixture + throttling harness is committed; anyone can re-run it).
   Marketing built on a reproducible benchmark survives scrutiny; claims
   without it do not.
3. **The native fork** — the approved Track B compile turns the "engine
   provenance" boundary into a full Chromium-direct product, which matters
   for technical acquirers and for store policies that expect a custom
   engine story.
4. **Users + retention data** — the only lever that reaches the upper bands.

## 5. What this assessment does NOT claim

- No revenue multiple is applied (there is no revenue).
- No user-growth projection is priced in (there are no users).
- No AI-feature premium is claimed (M5 capabilities are not implemented —
  by design, until the browser core proved itself).
- The comps are context for how the market prices browsers, not a claim that
  Blackbox is comparable to them today.
