# Steps 1–5 Playbook — Phase B, executed to the directive boundary

**Date:** 2026-12-25 · **Scope:** Phase B steps 1–5 exactly as ordered by the
Milestone 1 Execution Directive — provision → verify dependencies → bootstrap
→ fetch pinned revision → verify SHA. The run **stops at the step-5 boundary**
by design: step 6 (dependency sync) has its own gate and its own cost
profile, and nothing past the pin verification is allowed to start on a
momentum accident.

## What exists now (host-independent, all green in CI)

| Asset | File | Verified today |
|---|---|---|
| Step-1 executor (budget-gated) | `tools/host/provision_build_host.sh` | syntax + guard test |
| **Steps 1–5 orchestrator** | `tools/host/run_steps_1_5.sh` | syntax + self-test |
| **Pin verifier (single source of truth)** | `tools/host/verify_pin.sh` | **self-test: matching pin accepted, tampered pin refused** |
| Steps 3–10 engine (unchanged contract) | `build/bootstrap.sh` | dry-run + fixture round-trip |
| Evidence capture | `build/evidence/step{1..5}.json` + `index.json` | dry-run rehearsal (status `dry-run`, never `pass`) |

The verifier is now exercised **twice**: once by its own self-test (a local
fixture repo where the matching pin passes and a tampered pin is refused),
and again on the real host inside `bootstrap.sh` step 4. One implementation,
two contexts — that is the whole point of `verify_pin.sh`.

## The one-command run (after host approval)

```bash
# on the approved Linux host (16+ vCPU, 64 GB RAM, 250 GB NVMe):
BLACKBOX_BUDGET_APPROVED=1 bash tools/host/run_steps_1_5.sh
# if the machine already exists and must not be re-provisioned:
BLACKBOX_EXISTING_HOST=1 bash tools/host/run_steps_1_5.sh
```

Per-step behavior:

1. **Step 1 — provision.** Delegates to `provision_build_host.sh`, which
   refuses to create any resource without `BLACKBOX_BUDGET_APPROVED=1`.
   With `BLACKBOX_EXISTING_HOST=1` it instead hard-checks the minimums
   (≥16 vCPU, ≥60 GB RAM, ≥150 GB free) and records the host facts.
2. **Step 2 — dependencies.** Verifies git/python3/curl, installs the
   documented Debian build-dependency set, records tool versions into
   `build/evidence/step2.json`.
3. **Step 3 — bootstrap depot_tools.** Clones depot_tools into
   `$BLACKBOX_BUILD_ROOT` and records its commit into
   `build/REVISION_SNAPSHOT.json` (depot_tools pin provenance).
4. **Step 4 — fetch pinned revision.** `fetch --no-history chromium`, tag
   fetch, checkout of the pinned tag.
5. **Step 5 — SHA verification.** `tools/host/verify_pin.sh` resolves the
   tag and compares against `PINNED_REVISIONS.md`. Any mismatch **refuses to
   continue** — the pin never moves silently (directive rule).

Evidence lands in `build/evidence/` as machine-readable JSON, including the
observed-vs-expected SHA pair on step 5. `index.json` records the run with
status `complete` — and **only** after real execution: dry-runs are stamped
`dry-run` and write no per-step pass records. A rehearsal must never look
like a result.

## Stop boundary and what comes next

At the end of a successful run the tree is: depot_tools present, Chromium at
the pinned SHA, pin verified, **no dependency sync, no patches, no GN, no
compile**. Steps 6–10 (`gclient sync` → apply product layer → `gn gen` →
`autoninja`) are the next command — `bash build/bootstrap.sh` without the
stop flag — and they belong to the same approved host session, not to a
separate approval.

## Honesty notes

- The sandbox cannot execute steps 3–5 for real (no network access to
  Chromium sources, ~7 GB disk). What is verified here is the **control
  plane**: ordering, evidence, failure modes, verifier strictness. The first
  real execution produces the first real evidence files.
- The self-test builds a disposable git fixture; it proves the verifier's
  two decisions (accept match / refuse mismatch), not that Chromium's
  upstream is reachable from the host. Reachability is proven the first time
  step 4 runs on the host.
