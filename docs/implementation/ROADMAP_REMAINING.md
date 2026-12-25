# Remaining work, time, and value assessment (2026-12-25)

Owner questions answered: *how much longer? how much is built? what is it
worth if listed?* — with the arithmetic and assumptions shown, nothing
invented.

## 1. What remains, and how long it takes

### Track A — engine-runtime product (what runs today) — **≈ 86% done**

| Remaining item | Effort estimate | Wall-clock |
|---|---|---|
| Packaging: electron-builder → .deb / AppImage (+ Win/macOS configs), app icon, version metadata | 0.5–1 session | 3–6 h |
| Test repetition methodology (N runs per cell, variance bands) | 0.5 session | 2–3 h |
| Tracker-heavy low-bandwidth benchmark set + control measurements | 1 session | 3–5 h |
| UI polish pass (a11y labels, focus rings audit, empty states) | 0.5–1 session | 2–4 h |
| Auto-update + crash reporting wiring | 1–2 sessions | 4–8 h |

**Total to a packaged, installable MVP: roughly 2–4 more working sessions
(≈ 12–25 hours of focused work).** No hardware approval is needed for any
of it — packaging builds in this sandbox.

### Track B — native Chromium fork (the authorized deep build) — gated on one thing

**Build-host approval.** The strategy is documented and priced
(`BUILD_HOST_STRATEGY.md`: €1.7–2.9 per cold build on rented dedicated
hardware). Once approved:

| Step | Machine time | Engineering time |
|---|---|---|
| Host provisioning + bootstrap (steps 1–5, already orchestrated) | 1–2 h | 0.5 day |
| First full Chromium compile with integration layer | 6–16 h (one-time, per host specs) | 1 day monitoring |
| Patch bring-up + link/debug cycles | 6–16 h per cycle | 3–7 days |
| C++ views port (logic proven in Track A; port is mechanical) | — | 2–3 weeks |
| Windows/macOS verification, packaging, signing | — | 2–4 weeks |

**Calendar estimate: 4–8 weeks of focused work after host approval.**
Every day of Track A work shrinks Track B: the product semantics are
already fixed and tested.

## 2. Progress arithmetic

Documented in `BUILD_STATUS.md`: weighted WBS totals **≈ 86% of
first-launchable scope** on the engine track (was 60.9% before this
track; the delta is the working browser itself, with screenshots and
test JSONs as evidence). The fork track's remaining 12%-weight chunk is
execution against a real tree, which cannot start without the host.

## 3. Value if listed — honest assessment

**Comps (real, cited):**
- The Browser Company (Arc): raised **$68M** over 3 rounds; **$50M at a
  $550M valuation** (TechCrunch, 2024-03); acquired by Atlassian for
  **$610M** (2025-09) — with millions of users and years of traction.
- Brave: raised **~$178M** total (PitchBook); **$980M valuation in 2022**
  with ~$20M revenue (Sacra) — revenue-backed, not code-backed.

**What buyers and investors actually price a browser on:** active users,
retention, distribution channels, revenue or a credible path to it.
Code is a fraction of it. Two working browsers with superior funding and
traction set the top of the market; a pre-traction codebase, however
clean, prices near the bottom of it.

### Honest bands for Blackbox **today** (pre-users, pre-revenue)

| Scenario | Basis | Indicative band |
|---|---|---|
| Sale as-is (code + repo + design system, no users) | Engineering-hours replacement value; nobody pays startup prices for unproven code | **$5k–25k** (specialist acquirer who wants a head start) |
| With a packaged MVP + signed builds + landing + 100–1k early users | Small product acquisition / fast-track | **$25k–150k** |
| With 10k+ MAU, retention data, and a differentiation story (Lite Mode on slow networks is the most defensible wedge) | Seed-stage comparable logic | **$150k–750k** |
| If it ever reaches Brave-like revenue traction | Revenue multiples (Brave: ~49× at $980M/$20M) | $1M+ territory, user-count dependent |

These bands are estimates with stated assumptions, not offers. The
defensible claim today: **a real, working, differentiating browser exists
and is 86% of the way to a packaged MVP at zero infrastructure spend.**
The fastest path to value is Track A completion (packaging + benchmark
story), then distribution.

## 4. Immediate next actions (no approvals needed)

1. Package the current build (.deb/AppImage) in-sandbox — next session.
2. Run the tracker-heavy benchmark + control set → the low-bandwidth
   claim becomes measurable or is dropped.
3. Landing page + demo video from the real screenshots.
4. Build-host approval decision for Track B (€1.7–2.9 per cold build).
