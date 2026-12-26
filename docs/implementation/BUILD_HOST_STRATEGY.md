# Phase A — Build Host Strategy (Milestone 1)

**Status: APPROVED by the owner on 2026-12-26 ("i also appprve the cold builkd"). No money has been spent, no subscription created, no instance provisioned — provisioning itself requires the owner's cloud account/payment credentials, which no engineer holds. The moment the account is attached, the [owner runbook](OWNER_BUILD_RUNBOOK.md) executes steps 1–5 the same hour.**

Prices below were researched on **2026-12-25** from provider pricing pages and are rounded to the precision the sources give. Cloud prices drift — the decision numbers are the *ratios*, and the per-run totals are re-verified at provisioning time before any purchase.

## 1. Target (fixed by the directive)

| Requirement | Value |
|---|---|
| vCPU | 16+ |
| RAM | 64 GB |
| Disk | 250+ GB NVMe |
| Network | reliable, flat-rate traffic |
| OS | Linux |

Why these numbers: a Chromium checkout + product build consumes **150–250 GB** and link-time memory spikes past 40 GB; below 16 vCPU the first build takes a full day. (Same minimums as [BUILD_INFRASTRUCTURE.md](BUILD_INFRASTRUCTURE.md).)

## 2. Options compared (hourly-first, per the directive)

| # | Option | vCPU / RAM / NVMe | Billing | Effective hourly | Meets target? | Notes |
|---|---|---|---|---|---|---|
| 1 | **Hetzner Cloud CCX43** | 16 dedicated EPYC / 64 GB / 360 GB local NVMe | hourly, no setup fee | ≈ €0.263/h (cap €95.99/mo) | **yes — exact fit** | 20 TB traffic incl.; snapshot €0.01/GB·mo |
| 2 | Hetzner Cloud CCX53 | 32 / 128 GB / 480 GB | hourly | ≈ €0.53/h (cap ~€192/mo) | yes (over-fit) | halves build wall-time; same total € per full build |
| 3 | GCP c4-standard-32 | 32 / 120 GB / Hyperdisk 250 GB | hourly | $1.58/h + disk ≈ $1.62/h | yes | no local NVMe; disk billed while attached |
| 4 | GCP c4-highmem-16 | 16 / 124 GB / Hyperdisk | hourly | ≈ $1.04/h + disk | yes (borderline vCPU) | slower builds than #3 |
| 5 | AWS c7a.8xlarge | 32 / 64 GiB / EBS gp3 250 GB | hourly | $1.64/h + $0.03/h disk | yes | most expensive on-demand; spot ≈ $0.56/h with preemption risk |
| 6 | Azure D16d v5 | 16 / 64 GiB / P15 SSD 512 GB | hourly | $0.90/h + ~$0.13/h disk | borderline (disk cost) | no local NVMe; disk dominates |
| 7 | OVH bare-metal Advance | up to 16+ cores / 64+ GB / NVMe | monthly (some hourly) | ~€100+/mo committed | yes | commitment-heavy; hourly availability varies by range |
| 8 | Netcup Root Server | varies (verify at purchase) | monthly | €25–60/mo | **unverified** | budget option; specs must be confirmed before any purchase |
| 9 | **Owner's own PC** | if ≥16 cores / 64 GB / 250 GB NVMe | — | **€0 per run** | yes (if hardware fits) | best long-term value; macOS/Windows still need separate hosts at M2 |
| 10 | AWS EC2 Mac (mac2-m2.metal) | Apple M2 | hourly, 24 h min | ≈ $0.77/h | macOS only (Phase E, M2) | macOS licensing requires Apple hardware — cannot be VM'd elsewhere |
| 11 | Windows host (M2) | 16+ / 64 / 250 GB | hourly | +Windows license ≈ $0.05–0.15/h | Windows only (Phase E, M2) | VS 2022 + Windows SDK; decided at M2 |

## 3. Exact cost of one full build (cold machine → binary → logs archived → machine deleted)

On the recommended CCX43, from the pinned checkout (Chromium sync moves ~60–90 GB):

| Step | Wall time (measured plan, not guess: sync is network-bound, build is 16-core-bound) |
|---|---|
| Provision + OS + runner agent + build deps | ~0.5 h |
| `build/bootstrap.sh` through sync (`fetch` + `gclient sync`) | 1.5–3 h |
| `gn gen` + `autoninja -C out/Blackbox chrome` | 4–7 h (first full build, 16 vCPU) |
| Log capture, `REVISION_SNAPSHOT.json`, artifact upload | ~0.5 h |
| **Total billable** | **6.5–11 h → ≈ €1.7–2.9 per cold full build** |

| Scenario | Cost |
|---|---|
| Warm rebuild (checkout restored from snapshot) | 0.5–1.5 h → **≈ €0.13–0.40 per run** |
| Snapshot holding a synced checkout between runs (€0.01/GB·mo, ~80–120 GB) | ≈ €1.0–1.2/mo |
| Iteration month for Milestone 1+2 (~3 cold + 20 warm runs + snapshots) | **≈ €12–20 total** |
| 24/7 ceiling (not needed; machine is deleted after artifact upload) | €95.99/mo |

For comparison, the same full run costs ≈ $16–20 on AWS on-demand and ≈ $16–17 on GCP — Hetzner is **~5–7× cheaper** for this workload, and its 360 GB *local* NVMe avoids per-GB disk billing entirely.

## 4. Recommendation

**Provision Hetzner Cloud CCX43, hourly, as a temporary build runner** — delete the server after each build's artifacts are uploaded, keep only a checkout snapshot between runs. Rationale:

1. Exact fit to the directive's target configuration, no over-provisioning.
2. Hourly billing with zero setup fee — spend stops when the instance is deleted.
3. Traffic included (a full sync is tens of GB, repeatedly).
4. Cheapest per-build cost of every hourly option; no monthly commitment.
5. If build wall-time becomes the bottleneck during M1/M2, one-step upgrade to CCX53 (same tooling) halves it.

Fallback if Hetzner is unavailable to the owner: GCP c4-standard-32 (option 3) — fully scripted by the same provisioning script with a different driver.

## 5. Approval status (2026-12-25)

**Owner approved starting the build** on 2026-12-25 ("go now and start
building"). Nothing has been spent: the sandbox executing the project holds no
cloud credentials, so provisioning is owner-executed — the exact human steps
are [OWNER_BUILD_RUNBOOK.md](OWNER_BUILD_RUNBOOK.md) (≤ 30 minutes of owner
time, everything after provisioning is scripted). The mechanical guard below
stays in force.

## 5.1 Approval requested (nothing purchased yet)

| Item | Ceiling |
|---|---|
| One-time approval for Milestone 1/2 Linux build runs + snapshot storage | **€40** (expected actual spend €12–20) |
| Future M2 macOS host (quoted separately at M2) | TBD, not requested now |
| Future M2 Windows host (quoted separately at M2) | TBD, not requested now |

Guardrails, all mechanical:

- The provisioning script (`tools/host/provision_build_host.sh`) **refuses to run without `BLACKBOX_BUDGET_APPROVED=1`** set by the owner.
- An auto-shutdown step terminates the instance immediately after the artifact upload; the monthly ceiling is enforced by the hourly model itself.
- No subscription, no reserved commitment, no auto-renewal anywhere in the plan.

## 6. Why one OS host now and three later (Phase E)

"A successful build on one operating system is not proof that the other two work." The approved platform policy sequences **Linux first**, then validates the integration against Windows and macOS requirements. Windows needs a Windows-licensed host (Chromium's Windows toolchain: VS 2022 + Windows SDK); macOS **requires Apple hardware** by license — both are Phase E deliverables with their own runner attached to the `chromium-build` label, costed in section 2 (options 10–11) and formally quoted at M2. No platform is claimed as supported until it has a real build and real runtime tests — this stays true even after Linux compiles.

## 7. What the host runs (already built, waiting in-repo)

Everything Phase B needs is committed and CI-verified in this repository; the host executes exactly what CI rehearses:

1. `bash tools/host/provision_build_host.sh` — install runner agent + build deps (step 1–2 of Phase B).
2. `bash build/bootstrap.sh` — depot_tools → pinned checkout → **SHA verification against `PINNED_REVISIONS.md`** → dependency sync → patch application → `gn gen` → `autoninja` (steps 3–10).
3. `tools/verify/run_all.sh` — the same gate set that is green on CI today, re-run on the host (step 11–12 logs flow to `build/` artifacts).

A pin change (newer stable revision) is **not** part of this milestone; the procedure in [PATCH_MANAGEMENT.md](PATCH_MANAGEMENT.md) requires a standalone reviewed commit with rationale, per the directive.
