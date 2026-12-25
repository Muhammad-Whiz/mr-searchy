# Pinned Revisions — Blackbox

Machine-parsed by `build/bootstrap.sh` and `tools/sbom/generate_sbom.py`
(lines of the form `key: value`). Update this file only via a reviewed commit.

## Chromium

- chromium-tag: 162.0.8238.1
- chromium-sha: c9d7d871aabc1d893ba4ccffefe0b0482afd1285
- chromium-tip-at-authorization: 162.0.8239.0

**Provenance (real data, fetched 2026-12-25):**

- Upstream `chrome/VERSION` at HEAD read via the GitHub API returned
  `MAJOR=162 MINOR=0 BUILD=8239 PATCH=0` (tip of tree at authorization).
- Tag `162.0.8238.1` and its commit SHA were read from the upstream tag list
  on the same date. The pin is the **most recent upstream tag at
  authorization time** on the tip line.

**Rationale.** Bring-up pins a *tagged* (not branch-floating) revision so that
every build is byte-reproducible and every patch is reviewable against a fixed
tree. The first build-sync task includes retargeting to the latest
**stable-channel** tag and recording it here (cadence and procedure:
`docs/implementation/PATCH_MANAGEMENT.md`). The tip/stable delta is
deliberately small at pin time.

## depot_tools

- depot-tools-pin: recorded-at-first-bootstrap

`depot_tools` is cloned once per build root; `build/bootstrap.sh` writes the
exact commit to `build/REVISION_SNAPSHOT.json` at sync time. We do not
pre-record a hash we have not observed.

## Rust toolchain

- rust-toolchain: stable (CI: `dtolnay/rust-toolchain@stable`)

Pinned to a specific minor release at Milestone 2 (cross-platform reliability),
when the CI matrix is frozen per-platform.

## GN / Ninja

- gn: provided by depot_tools at sync (in-tree, `src/buildtools/`)
- ninja: provided by depot_tools at sync

## Rules

1. A revision pin change is a standalone, reviewed commit with rationale.
2. `chromium-sha` must match `chromium-tag`; `build/bootstrap.sh` verifies.
3. No build is published from an unpinned or unverified tree.
