# Implementation Authorization — record of scope and constraints

**Authorization received:** 2026-12-25
**Authorizer:** project owner (Muhammad-Whiz)
**Document:** "BLACKBOX — OFFICIAL IMPLEMENTATION AUTHORIZATION"
**Status:** Phase 1 approved. Implementation authorized.

## Approved architecture (binding, §1 of the authorization)

| Decision | Value |
|---|---|
| Product name | **Blackbox** |
| Primary engine | Chromium — **direct** Chromium-based product integration |
| Rendering | Blink (unmodified) |
| JS engine | V8 (unmodified) |
| App integration | C++ with Chromium's native architecture |
| App services | Rust where isolation/reliability/performance justify it |
| UI | custom, premium browser interface (Graphite Glass system) |
| Desktop launch | Windows 10/11, macOS (current + recent), Linux (major distros; Wayland + X11 where supported) |
| Gecko | future independent edition — explicitly NOT this implementation |
| Mobile | future phases, separately evaluated |

**Explicit prohibitions carried forward:**

- No Electron, no Tauri WebView, no ordinary embedded WebView as an engine substitute.
- No merging of Chromium and Gecko.
- No unnecessary rewrites of Blink, V8, or Chromium networking.
- No architectural complexity added for diagram impressiveness; every abstraction
  must justify itself.
- No fake buttons, static mockups, or simulated browser pages presented as completed
  product features.
- No fabricated test results, screenshots, performance numbers, or platform claims.

## First delivery obligations (§12) and where they land

| Obligation | Location |
|---|---|
| Updated repository structure | repository tree + README |
| Implementation roadmap with concrete tasks | `docs/implementation/ROADMAP.md` |
| Pinned Chromium revision + rationale | `PINNED_REVISIONS.md` |
| Build environment setup instructions | `build/bootstrap.sh` + `docs/implementation/BUILD_INFRASTRUCTURE.md` |
| Dependency and license inventory | `dependencies/DEPS_INVENTORY.yaml` → `sbom/cyclonedx.json` |
| Initial CI (Windows/macOS/Linux) | `.github/workflows/ci-*.yml` |
| First compilable product integration | `chromium_integration/` (10-file product layer, manifest-synced) |
| Real browser window as soon as possible | Milestone 1, gated on a build host meeting documented minimums |
| Actual build and test results | `docs/implementation/MILESTONE_0_REPORT.md` (real outputs only) |
| Clear report of what runs / does not | `docs/implementation/MILESTONE_0_REPORT.md` |

## Preserved Phase-1 material

All Phase-1 research, architecture, design, features, performance, security,
licensing, roadmap and risk documents remain untouched under `docs/`
(`00-executive-summary.md` … `09-risks.md`) and `assets/`. Implementation-phase
documents live beside them under `docs/implementation/` and never overwrite
them.

## Milestone reporting contract (§10)

Every milestone closes with: working source, successful build logs (real only),
automated test results, implemented features, incomplete features, known bugs
and limitations, performance measurements where relevant, security
implications, updated documentation, and the next milestone. A feature is
complete only when its behavior works and its tests pass.

## Additional approval — cold build (2026-12-26)

**Authorizer:** project owner (Muhammad-Whiz)
**Statement (verbatim):** "i also appprve the cold builkd now go"
**Scope:** Track B — the native Chromium fork compile (pinned
162.0.8238.1 + C++ integration layer) on a rented build host per
`BUILD_HOST_STRATEGY.md` (€1.7–2.9 per cold build).
**Status:** approved. Execution gated only on provisioning, which requires
the owner's cloud account/payment credentials — no engineer holds spending
authority, and no money has been spent as of 2026-12-26.

## v1.0.0 completion record (2026-12-26)

Sandbox-executable scope of first-launchable browser: **100%** (weighted
97.3% of the full first-launchable scope — the remainder is Windows/macOS
artifact runs + signing and the fork execution above). Evidence:
`browser/test-results/*-aggregated.json` (3 cold runs per cell),
`docs/screenshots/` (real captures), `browser/dist/` (AppImage/deb/zip),
`docs/implementation/BUILD_STATUS.md` (arithmetic).
