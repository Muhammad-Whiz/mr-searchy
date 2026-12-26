# FLEET_PLAN — the real 12-machine fleet, roles, and honest time estimates

**Status:** 2026-12-26. Supersedes the fleet-size assumptions in
[FREE_BUILD_RUNBOOK.md](../FREE_BUILD_RUNBOOK.md) §1–§2 (which were written for
a 26-machine fleet) — this page is the corrected plan for the fleet the owner
actually reported. The runbook's security model, ranking criteria, decision
gate (§9) and risks (§10) remain fully in force; nothing in it is modified.

---

## 1. The actual fleet (owner-reported, 2026-12-26)

| Group | Count | Hardware | OS today | Role |
|---|---|---|---|---|
| A | 8 | 4 GB RAM, 500 GB SSD | Linux Lite | Reserve / CI chores / phase-3 icecc workers at 1 job each |
| B | 1 | 8 GB RAM, 500 GB SSD | Ubuntu-based | Main-host candidate pool |
| C | 4 | 8 GB RAM, 500 GB SSD (planned) | Ubuntu (to be installed) | Main-host candidate pool + future workers |

Total: 12–13 machines. The audit (`tools/host/diagnose_host.sh`, one JSON per
machine) finalizes the exact count and specs.

## 2. Linux Lite — the verdict

**Yes, Linux Lite is usable — as a worker, never as the main builder.**

* Linux Lite is built on Ubuntu LTS (https://www.linuxliteos.com), so the
  audit script, depot_tools and the toolchain run on it; the DISTRO is not
  the problem.
* The problem is 4 GB of RAM. Linking a Chromium binary alone peaks at
  20–40 GB (see FREE_BUILD_RUNBOOK §1). A 4 GB machine cannot host the build,
  no swap file fixes that.
* What 4 GB machines CAN do, honestly:
  * CI chores as `ci-worker` runners (lint, packaging checks, audits) — low
    memory, real value, zero risk.
  * Phase-3 icecc compile workers at **1 concurrent job each** — useful only
    after the first build works standalone, and only if they run the SAME
    Ubuntu base as the main host (check the audit JSON; Linux Lite 6.x =
    Ubuntu 22.04 base, 7.x = 24.04 base). Mismatched bases go CI-only.
* Answer to "can we do it with Linux Lite?": they join the fleet, but they
  do not change the build plan; the build plan lives on the 8 GB machines.

## 3. Main-host candidates: only the five 8 GB machines

The ranking procedure is unchanged (runbook §2, from real audit data):
free disk ≥ 400 GB → NVMe over SATA SSD → highest `cpu_max_mhz` → wired
Ethernet → power stability → RAM. Now applied ONLY within the pool of the
existing 8 GB machine plus the four planned installs. The four 4 GB machines
are auto-disqualified from main-host duty.

Practical recommendation for the four new Ubuntu installs: **Ubuntu 24.04 LTS
desktop or server** (https://ubuntu.com/download/desktop) on the machines with
the best disks, wired Ethernet preferred — the same audit then decides which
one becomes the main host.

## 4. Time and effort — honest estimates for THIS fleet

Estimates, not promises; the audit + a staged rehearsal sharpen them (runbook
§9: fetch-only rehearsal before any compile).

| Step | Estimate | Notes |
|---|---|---|
| Install Ubuntu on the 4 planned PCs | 30–45 min each, ~3 h wall | can be spread over days |
| Audit all 12–13 machines | ~1 h total | one read-only command each |
| Prepare the chosen main host | ~30 min | `prepare_own_host.sh` (deps + 48 GB swap) |
| Runner install + approval gate | ~10 min per machine | `setup_selfhosted_runner.sh` |
| Rehearsal run (fetch + sync + patches + gn, no compile) | overnight | 60–90 GB download; proves the pipeline |
| **First full build on the chosen 8 GB machine** | **~1–2 days wall time** | swap-bound on 4C/8T; link may OOM until proven (runbook §1, §10) |
| First-window verification + fixes | ~1–3 h | Xvfb screenshot per runbook/TEST_PLAN |
| **Total elapsed to a first working browser** | **~3–5 days realistic** | includes a retry buffer; the build itself dominates |
| Later: incremental rebuilds | minutes to ~1 h | normal iteration speed |
| Later: full rebuild, single machine | ~1–2 days | unchanged |
| Phase 3: icecc workers (3 × 8 GB + 8 × 4 GB at 1 job) | one-time setup; compile stage faster | link stays on the main host — workers do not fix the bottleneck |

Consistency note: these match the runbook's own honesty ("first build takes
days, not hours" on this class of hardware). Any claim beyond a measured run
is an estimate, and the measured numbers will go into PERFORMANCE_BASELINE.

## 5. What runs where — summary

* **Main host (1 of the five 8 GB machines):** full Chromium checkout,
  `bootstrap.sh`, the product build, the `chromium-build` runner label.
* **Remaining four 8 GB machines:** workers — rehearsal/CI now, phase-3
  icecc after the first green build (runbook §7).
* **Eight 4 GB Linux Lite machines:** CI chores now; phase-3 icecc at one
  job each IF their Ubuntu base matches the main host; otherwise reserve.
* **GitHub-hosted runners:** unchanged, existing fast CI only (they cannot
  build Chromium — runbook §8).
* **Cost: $0.** All of the above runs on free tiers and your own hardware.

## 6. Immediate next actions (all safe — no build)

1. Run the audit on every machine you can reach today:
   `bash tools/host/diagnose_host.sh` (or via the approved "Own-hardware
   audit" workflow on runner-enabled machines).
2. Send back the JSON reports (paste or upload as workflow artifacts).
3. Install Ubuntu 24.04 on the four planned machines.
4. After the audit review: the main host is confirmed (gate G2), the runner
   + approval gate go on, and ONLY THEN the staged rehearsal → build
   approval (gate G3) → first real build.
