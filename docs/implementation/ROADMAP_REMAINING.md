# Remaining work, time, and value assessment (2026-12-26, v1.0.0)

Owner questions answered: *how much longer? how much is built? what is it
worth if listed?* — with the arithmetic and assumptions shown, nothing
invented. The v1.0.0 status supersedes the 2026-12-25 edition of this file.

## 1. What remains, and how long it takes

### Track A — engine-runtime product — **DONE (100% of sandbox-executable scope)**

Every item from the previous remaining-work list is complete, with evidence:

| Item (from the 2026-12-25 list) | Status | Evidence |
|---|---|---|
| Packaging: .deb / AppImage (+ Win/macOS configs), app icon, version metadata | **done for Linux; Win/mac configs + icons ready, artifact builds pending those OS runners** | `browser/dist/` (AppImage 111 MB, deb 87 MB, zip 105 MB); `package.json` build config; `build-res/icons/` |
| Test repetition methodology (N runs per cell, variance bands) | **done** | `browser/tests/run.js` — cold profile per (plan, mode, repeat), median/p95/min/max aggregation |
| Tracker-heavy low-bandwidth benchmark + control measurements | **done** | `tests/fixtures/trackers/` + `plans/lowband.json` → `lowband-aggregated.json`: −55% wall-clock, 14/14 cancelled, controls clean |
| UI polish pass (a11y labels, focus rings, empty states) | **done** | focus-visible rings in all themes, ARIA roles/labels, keyboard-activatable tabs, aria-live toast; empty states existed from M2 |
| Auto-update + crash reporting wiring | **done (privacy-first: local-only defaults, operator-configured endpoints)** | `src/main/lib/runtime.js` |

Plus one product bug found and fixed during final verification: swapped-in
tab views never produced compositor frames under software compositing
(pages loaded but painted blank on GPU-less systems). Fixed in
`TabManager.activate()`; the fix is verified by the order-swap experiment and
by every screenshot now showing real page content.

**Nothing remains on Track A except Windows/macOS artifact runs (needs those
OS runners, ~0.5 day) and code signing (needs certificates, ~0.5–1 day
including notarization paperwork).**

### Track B — native Chromium fork — **APPROVED, gated on one physical step**

**The owner approved the cold build on 2026-12-26.** The strategy is
documented and priced (`BUILD_HOST_STRATEGY.md`: €1.7–2.9 per cold build on
rented dedicated hardware). The single remaining gate is provisioning, which
requires the owner's cloud account/payment — no engineer can spend without
it, and nothing has been spent.

| Step | Machine time | Engineering time |
|---|---|---|
| Host provisioning + bootstrap (steps 1–5, already orchestrated) | 1–2 h | 0.5 day |
| First full Chromium compile with integration layer | 6–16 h (one-time, per host specs) | 1 day monitoring |
| Patch bring-up + link/debug cycles | 6–16 h per cycle | 3–7 days |
| C++ views port (logic proven in Track A; port is mechanical) | — | 2–3 weeks |
| Windows/macOS verification, packaging, signing | — | 2–4 weeks |

**Calendar estimate: 4–8 weeks of focused work after the host is
provisioned.** Every day of Track A work already shrinks Track B: the product
semantics are fixed and tested, and the C++ modules are the same logic.

## 2. Progress arithmetic

`BUILD_STATUS.md` weighted WBS: **97.3% of first-launchable scope** — and
**100% of the sandbox-executable scope**. The remainder is exactly: Windows/
macOS artifact runs + signing (2.7%) and the fork execution (12%-weight,
15% credit already given for its prepared sources). Before the engine track
opened, the repo stood at 60.9% of the same scope.

## 3. Value if listed — honest assessment

Full framework and comps in [VALUATION_ASSESSMENT.md](VALUATION_ASSESSMENT.md).
Headline: v1.0.0 moves the product from "promising codebase" to "packaged,
verified, differentiating MVP" — the top of the **$25k–150k** packaged-MVP
band is now the honest reference point for a specialist acquirer, with the
Lite-Mode/slow-network wedge as the most defensible asset. Still pre-users
and pre-revenue: nothing in the bands assumes otherwise.

## 4. Immediate next actions

1. Owner provisions the approved build host (runbook:
   `OWNER_BUILD_RUNBOOK.md`) → Track B starts the same hour.
2. Windows/macOS artifact runs on GitHub runners (`npm run dist:win` /
   `dist:mac`) — configs already in the repo.
3. Landing page + demo video from the real screenshots and the measured
   Lite-Mode benchmark.
4. Distribution: the .deb/AppImage are ready to upload as a GitHub Release.
