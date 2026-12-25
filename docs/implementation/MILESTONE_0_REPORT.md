# Milestone 0 Report — Engineering foundation

**Date:** 2026-12-25 · **Milestone:** 0 (complete, with one documented blocker)
**Authorization:** `docs/implementation/APPROVAL.md`

This report follows the §10 delivery contract: working source, real test
results, implemented vs incomplete features, known limitations, security
implications, updated docs, and the next milestone. **Every result below is
from commands actually executed**; nothing is projected.

## 1. What was delivered

| Deliverable | Files |
|---|---|
| Pinned Chromium revision (tag + SHA + rationale, real upstream data) | `PINNED_REVISIONS.md` — tag `162.0.8238.1` @ `c9d7d871…` (fetched from upstream 2026-12-25) |
| Reproducible bootstrap: depot_tools → fetch → pinned checkout (SHA-verified) → sync → product layer → GN args → ninja | `build/bootstrap.sh`, `build/gn_args/blackbox.gn` |
| Manifest-driven, additive-first patch system | `patches/PATCH_MANIFEST.yaml`, `build/apply_patches.py`, `build/make_patches.sh` |
| First product integration layer (C++, Chromium conventions) | `chromium_integration/blackbox/` — 10 files (BUILD.gn, features, BrowserClient override, startup metrics, Graphite Glass token resolver) |
| First Rust services with unit tests | `services/` — `blackbox-workspace-core` (workspace model + tab-sleep veto policy), `blackbox-download-queue` (bounded queue state machine) |
| CI on all three desktop platforms | `.github/workflows/ci-{linux,windows,macos}.yml` (shared gate script), `.github/workflows/chromium-build.yml` (self-hosted, manual) |
| Machine-readable dependency + license inventory with SBOM gate | `dependencies/DEPS_INVENTORY.yaml` → `sbom/cyclonedx.json` (CycloneDX 1.5) |
| Security baseline | `SECURITY.md`, boundaries preserved-by-default, reporting channel live |
| Implementation docs | `docs/implementation/` — approval record, roadmap, build infrastructure, patch management, coding standards |
| Phase-1 research/design preserved untouched | `docs/00…09`, `assets/` — verified byte-identical to the reviewed commit |

## 2. Actual verification results (executed 2026-12-25, sandbox, SKIP_RUST=1)

```
== shell syntax ==
  PASS bash -n build/bootstrap.sh
  PASS bash -n build/make_patches.sh
  PASS bash -n tools/verify/run_all.sh
== python syntax ==
  PASS compileall tools build
== YAML validity ==
  yaml ok: .github/workflows/chromium-build.yml
  yaml ok: .github/workflows/ci-linux.yml
  yaml ok: .github/workflows/ci-macos.yml
  yaml ok: .github/workflows/ci-windows.yml
  yaml ok: dependencies/DEPS_INVENTORY.yaml
  yaml ok: patches/PATCH_MANIFEST.yaml
  yaml: 6 checked, 0 failed
  PASS check_yaml
== patch pipeline (fixture tree) ==
  plan: 10 file(s) → chrome/browser/blackbox/**
  applied: 10 file(s)   verified: 10 file(s)
  PASS apply+verify round-trip into fixture
  PASS product layer present at chrome/browser/blackbox/
== SBOM generation ==
  SBOM written: sbom/cyclonedx.json (10 components, all licensed)
  PASS generate_sbom
== Rust tests ==
  SKIP cargo (SKIP_RUST=1: no toolchain in sandbox — no sudo)
run_all: all executed gates passed
```

CI (all three OSes) runs the **same script** with Rust installed, adding the
Rust workspace test pass (`cargo test --workspace`): **17 unit tests** across
the two crates — workspace creation/duplicate/limit/removal guards, tab-sleep
vetoes for every hard protection (media, form input, upload, download,
pinned) + clock-skew safety, download queue bounds, concurrency cap,
pause/resume, progress-overflow rejection, failure terminality. Rust results
are reported from the CI runs on this push, not asserted locally.

## 3. What runs today vs what does not (mandatory honesty)

**Runs and is verified today:**
- The entire verification suite (above) — locally and on all three CI runners.
- The patch pipeline end-to-end: plan → apply → byte-verify of all 10 product
  files into a tree, producing `.blackbox/patches-applied.json` state.
- The SBOM gate (fails the build if any dependency lacks a license).
- The bootstrap script's pin-reading, precondition checks and dry-run mode.

**Does NOT run yet, and is not claimed:**
- **No Chromium build has been executed.** The sandbox lacks sudo, disk and
  RAM (`BUILD_INFRASTRUCTURE.md` documents the measured minimums). The
  `chromium-build` workflow is wired to self-hosted runners and will sit
  queued until one is attached. Attaching that runner is the single step
  between this repository and the first compiled product.
- No browser window exists yet — that is Milestone 1, by design and per the
  authorization's milestone order. The C++ layer targets the pinned tree and
  is validated by the first real build.
- No performance numbers exist yet. The first baseline is a Milestone 1
  deliverable (task 1.9), measured before any optimization claim.

## 4. Known bugs and limitations

- The startup patch (`patches/0001-install-blackbox-browser-client.patch`)
  is `pending-generation` by design: it is generated from the pinned tree on
  the first build, not hand-written, so it cannot drift from upstream.
- `chromium_integration/` C++ has not been compiler-validated yet (requires
  the pinned tree); API drift found at first build is fixed in the product
  layer, per `PATCH_MANAGEMENT.md`.
- SBOM `license_status: needs-verification` entries (depot_tools, gn, ninja,
  easylist data) are open verification tasks, scheduled with the first rebase.

## 5. Security implications of this milestone

- New attack surface introduced: **none** — no network interfaces, no
  privilege changes, no engine modifications; the product layer is additive
  and its one privileged override (BrowserClient UA token) is cosmetic.
- Security posture improved: SBOM gate is now a hard CI failure, security
  reporting channel is live, threat-model deltas are tracked per milestone.

## 6. Next milestone

**Milestone 1 — Real browser shell** (`docs/implementation/ROADMAP.md`):
first `chromium-build` run on a real host, startup patch landed and
validated, `//blackbox` targets in the chrome build, then the real window:
navigation, tabs, menu, bookmarks, downloads, settings, session persistence —
each control doing its actual function, each closure per the §10 contract.

## 7. Infrastructure ask (the blocker, quantified)

One build host (Linux first): 16 vCPU / 64 GB RAM / 250 GB NVMe — cloud cost
roughly $80–160/month, reserved cheaper. Everything is prepared so that
attaching a `[chromium-build]` runner is the only remaining step.
