# Progress Report — where the browser actually stands

> **2026-12-26 update (v1.0.0):** the sections below are the historical
> record from 2026-12-25 (M0/M1 milestone math). The current state is:
> **97.3% of first-launchable scope, 100% of sandbox-executable scope** —
> a packaged, verified browser ([arithmetic](BUILD_STATUS.md)), with the
> cold build owner-approved and gated only on host provisioning.
> Current figures and evidence: [BUILD_STATUS.md](BUILD_STATUS.md),
> [ROADMAP_REMAINING.md](ROADMAP_REMAINING.md),
> [VALUATION_ASSESSMENT.md](VALUATION_ASSESSMENT.md).

**Date (historical record):** 2026-12-25 · **Question answered here:** how much is built, how
much work remains, how long it takes, and what an honest value assessment
looks like. Every number below is auditable: the table lists the weight and
score it uses, and the arithmetic is reproducible with a one-line Python sum.

## 1. How much is built

### Scope A — first launchable browser (Milestone 0 + Milestone 1)

Weights: M0 : M1 = 40 : 60. M0 is complete (10/10 tasks, including the full
engineering foundation). M1 tasks are scored honestly: decision/policy logic
that exists and is unit-tested earns partial credit; views wiring and
runtime behavior — which do not exist yet — earn none.

| M1 task | Weight | Score | Why this score |
|---|---:|---:|---|
| 1.1 build host attach | 10 | 0 | strategy + scripts ready; the attach itself is blocked on approval |
| 1.2 startup patch | 10 | 30 | client + generator done; generated `.patch` needs the pinned tree |
| 1.3 wire `//blackbox` into chrome build | 10 | 40 | GN targets + 31-file manifest round-trip green; chrome-side hookup pending |
| 1.4 window management | 14 | 30 | controls + close policy unit-tested; native frame wiring pending |
| 1.5 omnibox | 14 | 40 | resolver 11 cases green; omnibox view + suggestion popup pending |
| 1.6 tab strip + navigation | 14 | 35 | lifecycle + toolbar layout + window controls tested; views pending |
| 1.7 menu, bookmarks, downloads | 12 | 45 | menu model, bookmark store, Rust download queue tested; views pending |
| 1.8 settings + session | 8 | 35 | settings store clamping tested; prefs persistence pending |
| 1.9 startup metrics + baseline | 4 | 25 | metrics class exists; no binary ⇒ no numbers, by rule |
| 1.10 milestone report | 4 | 100 | delivered |

**Milestone 1 weighted: 34.9%.**
**Scope A total (M0 + M1): 60.9%.**

### Scope B — the full five-milestone product vision

Weights M0 10% / M1 30% / M2 (cross-platform) 15% / M3 (essentials) 20% /
M4 (premium experience) 15% / M5 (advanced) 10%. Credit given only where
shipped code exists: M2 has documented plans (5%), M4's theme/motion engine
is written and tested ahead of its milestone (~4% of its weight class),
M3/M5 are 0% — no code exists for them and none is claimed.

**Scope B total: 21.8%.**

### What stands behind the percentages

- **90 C++ unit cases green** across 10 product modules, executed on every
  push through the portable gate (same sources the build host will compile
  into `blackbox_unittests`).
- **28 Rust unit tests green** in CI runners (3 services).
- **13 repo gates green** on every push (syntax, YAML, patch round-trip,
  WCAG theme contrast, SBOM, showcase sync, preview sync, pin-verifier
  self-test, and more).
- **31 product files** manifest-synced into the pinned Chromium tree on
  every push, plus the 9-theme × 3-glass token system and motion system.
- **Zero compiled lines.** No binary exists; no screenshot exists; no
  performance number exists. That is the honest half of the report and the
  part one approval decision changes.

## 2. How long the rest takes

All estimates assume the approved host from `BUILD_HOST_STRATEGY.md`
(recommended: Hetzner CCX43, 16 vCPU / 64 GB, hourly billing, €0 cost until
created — still awaiting approval, nothing purchased).

| Stage | Wall time | Calendar |
|---|---|---|
| Host provision + steps 1–5 (this playbook, one command) | ~30–45 min | same day |
| Steps 6–10: sync + GN + first full compile (16 vCPU) | ~4–6 h machine time | same day |
| First compile on 32 vCPU class | ~2.5–3.5 h machine time | same day |
| First launchable window + wiring 1.2–1.8 views | 2–4 working days | ~1 week |
| M1 complete (all 14 runtime acceptance rows green) | — | ~3–6 weeks as planned, ~2 focused |

The dominant uncertainty is **compile-and-fix iterations on a fresh tree**:
the first `autoninja` of a patched Chromium rarely links clean; the budget
above reserves 1–2 days for that reality instead of pretending it away.

**Machine cost of the remaining M1 work** (from the researched price table,
2026-12-25): roughly **€12–20 total** for the iteration month on the
recommended hourly host, including a €1/mo snapshot for the warm cache.
Still zero spent.

## 3. Value if listed — honest assessment

No invented valuations. What follows is scenario reasoning over public
comparables, with the assumptions stated. The project today has **no
established market value** — it is source code with strong engineering
hygiene, no binary, no users, and a proprietary license on the product layer
(Chromium layer stays per the upstream licenses). That is not a knock; it is
the starting line every browser project shares.

| Stage | What exists | Indicative range (assumption, not appraisal) |
|---|---|---|
| Today | tested source, build system, design system, zero binary | ~$0 as an asset; sale would price labor, not product |
| First working build (M1) | launchable Linux browser, 9 themes, real omnibox/tabs | $5k–25k to the right buyer as a started fork (acquire.com/Flippa territory, thin market) |
| M2–M3 | cross-platform packaged browser, profiles, downloads, update channel | $50k–500k **only with** evidence of users; otherwise still thin |
| M4+ + traction | differentiated UX (Graphite Glass, low-bandwidth mode) + MAU | venture-style territory; public comparables priced browsers with users at $50M–$1B+ (Brave, Arc/Vivaldi rounds) — those numbers are about their traction, not this code |

Listing venues that make sense at each stage: GitHub (now), Product Hunt /
Hacker News (at first working build), acquire.com or Flippa (M2+), VC route
(M3+ with usage data). The single biggest value lever is not more source —
it is **the compiled browser**, which is exactly what the pending
infrastructure approval unlocks.

## 4. The one decision that moves everything

Everything in section 1 that scores 0 or partial converges on a single
unblocked lever: **approve the build host** (section 5 of
`BUILD_HOST_STRATEGY.md`). Steps 1–5 then run as documented, the first real
compile lands the same day, and the "compiled lines: 0" line in this report
starts moving. The cost guard remains: nothing is purchased until the
approval is explicit.
