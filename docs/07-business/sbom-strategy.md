# SBOM & Supply-Chain Strategy

> **Blackbox** Phase 1 · Doc D-2 · Status: ready for review

## 1. Goals
Every shipped artifact carries a complete, verifiable ingredient list; no dependency enters the build without a license verdict; vulnerabilities get an exploitability (VEX) statement.

## 2. Pipeline

```mermaid
flowchart LR
  B[Build per OS] --> SY[Syft scan of package] --> SB[CycloneDX 1.5 SBOM]
  CL[Cargo.lock / package-lock] --> SB
  SB --> G1{License gate: no GPL/AGPL linkage without sign-off}
  SB --> G2{Drift gate: diff vs signed manifest}
  VUL[vuln feeds: OSV] --> VEX[VEX statements per release]
  SB --> SIGN[Sign SBOM + manifest with release key] --> PUB[Publish with release]
```

## 3. Inventory tiers and owners
(as computed in repo-discovery-toolchain.md § inventory: engine tier inherited from Chromium `third_party/`, our Rust crates 80–150, filter data lists pending license, dev-only tooling unshipped.)

## 4. Practices adopted from inspected upstreams
- cargo-vet `supply-chain/` + `audits/` (verified present in tauri) for crate audit chains.
- REUSE-style license metadata per file (verified in rust-lang repo) for our own code.
- servo's `deny.toml` lint discipline (verified) as our crate-lint gate.
- adblock-rust's benchmark-suite discipline (nine benches verified) as the perf-gate model.

## 5. Cadence
SBOM regenerated every build; drift review weekly; full re-audit quarterly and at every Chromium rebase; VEX published with every security advisory.
