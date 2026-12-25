# Rust services

Original Blackbox application services, written in **safe Rust by default**
(`#![forbid(unsafe_code)]` in every crate). Each crate is dependency-free
standard-library code at this stage so the whole workspace compiles and tests
fast on every CI runner; focused external dependencies are added only when a
service contract demands them (e.g. `adblock-rust` for Privacy Shield, per
`dependencies/DEPS_INVENTORY.yaml`).

| Crate | Owns | Chromium boundary |
|---|---|---|
| `blackbox-workspace-core` | workspace domain model + tab sleep eligibility policy | in-process service behind `kWorkspaceServiceBridge` (M3+) |
| `blackbox-download-queue` | bounded download job lifecycle (queue/active/pause/resume) | orchestrates Chromium download controller via explicit commands (M3+) |
| `blackbox-net-accel` | predictive preconnect/DNS policy for slow networks (budget-capped plans, HTTPS-only, no private origins) | plan consumer behind `kNetAccelerator` (M2); in-process twin in `browser/blackbox_net_accelerator.cc` |

## Engineering rules

- No `unsafe`; any future FFI boundary is an isolated, documented crate.
- Every queue/cache is bounded; every method that can fail returns a typed
  error — no panics on bad input.
- Pure domain logic is unit-tested here; IPC/persistence layers arrive with
  their own integration tests (M3).

Run everything locally: `bash tools/verify/run_all.sh` (CI runs the same).
