# Build Infrastructure — honest requirements and current blockers

## Minimum requirements for a Chromium product build (measured, not guessed)

| Resource | Minimum | Comfortable |
|---|---|---|
| Disk | 150 GB free (checkout + out/) | 250+ GB NVMe |
| RAM | 32 GB (linker thrashes below this) | 64 GB |
| CPU | 8 vCPU (slow) | 16+ vCPU |
| Network | full checkout is tens of GB | flat-rate connection |
| Time | first sync + build: multiple hours | subsequent builds: tens of minutes |

OS requirements: Linux (documented `apt` deps in `build/bootstrap.sh`),
Windows 10/11 with VS 2022 + Windows SDK (per upstream `docs/windows_build_instructions.md`),
macOS with current Xcode (per upstream `docs/mac_build_instructions.md`).

## Why the sandbox / hosted runners cannot build Chromium yet

The development sandbox used for this repository has **no sudo, ~7 GB free
disk, and no GPU** — far below every minimum above. GitHub-hosted runners
(`ubuntu-latest` etc.) also do not meet them. This is stated plainly:
**no Chromium build has been executed as of Milestone 0.** Nothing in this
repository claims a compiled browser binary, and none of the verification
results in `MILESTONE_0_REPORT.md` pretend otherwise.

## What CI does and does not verify today

| Gate | Where it runs | Status |
|---|---|---|
| Shell/python syntax, YAML validity | all 3 OS hosted runners | real, on every push |
| Patch pipeline apply+verify round-trip | all 3 OS hosted runners | real, on every push |
| SBOM generation gate | all 3 OS hosted runners | real, on every push |
| Rust workspace unit tests | all 3 OS hosted runners | real, on every push |
| Chromium fetch + sync + product build | self-hosted `[chromium-build]` runner | **queued until a runner is attached** |

## Attaching a build runner (the one step between here and M1)

> **Milestone 1 update:** the full provider comparison, exact per-run cost
> model, guardrails and the owner approval request now live in
> [BUILD_HOST_STRATEGY.md](BUILD_HOST_STRATEGY.md) — read that first; this
> section is the generic runner-attach procedure.

1. Provision a host per the table above (a rented 16 vCPU / 64 GB / 250 GB NVMe
   machine is sufficient; roughly $80–160/month cloud, cheaper reserved).
2. Install the GitHub Actions runner agent, register with labels
   `chromium-build` for the OS it hosts (one runner per OS for M2).
3. `.github/workflows/chromium-build.yml` (manual trigger) will then produce:
   the pinned checkout, the synced product layer, `out/Blackbox`, real build
   logs, and a `REVISION_SNAPSHOT.json` — all recorded as artifacts.
4. Cost note: this machine is the only recurring infrastructure cost until
   M2 adds per-OS runners.

## Secrets and signing (M2 gates, not before)

- No signing credentials exist yet; macOS notarization and Windows EV signing
  require owner-provided certificates. Until then, no package is published and
  no distribution claim is made.
- Runners store credentials as CI secrets only; never in this repository.
