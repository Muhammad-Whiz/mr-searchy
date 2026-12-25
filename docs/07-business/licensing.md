# Commercial & Legal — Licensing Strategy

> **Blackbox** Phase 1 · Doc D-1 · Status: ready for review (legal sign-off required before implementation)

## 1. Product licensing posture

Blackbox is a **closed-source commercial product** (free download + optional subscription). This posture is compatible with the verified licenses below — with the obligations stated per row.

## 2. Component license table (all rows verified by direct file inspection, 2026-12-25)

| Component | License (verified) | Obligation for us | Closed-source OK? |
|---|---|---|---|
| chromium/chromium | BSD-3-style, "Copyright 2015 The Chromium Authors" | Retain notices; no Chromium/Google marks in promo; ship credits | Yes |
| pdfium | BSD-3 ("Copyright 2014 PDFium Authors") | Notices | Yes |
| cef | BSD-3 (Marshall A. Greenblatt) | Notices (reference-only use) | Yes |
| gecko-dev / zen / Floorp / servo | MPL-2.0 (Zen LICENSE full text verified) | Publish source of MPL files we modify (file-level copyleft) | Yes **if** engine-layer changes are published |
| brave-core | MPL-2.0 (declared) | Do not copy MPL code into proprietary layer; reference-only | Pattern-only |
| adblock-rust | MPL-2.0 (Cargo.toml `license = "MPL-2.0"` verified) | Unmodified vendoring OK + notices; publish any local patches under MPL | Yes |
| rust-lang/rust | MIT OR Apache-2.0 (both LICENSE files verified) | Notices; Apache side preferred for patent grant | Yes |
| tauri | MIT OR Apache-2.0 (files verified) | Reference-only | Yes |
| playwright | Apache-2.0 (LICENSE+NOTICE present) | Dev-only, not shipped | n/a |
| easylist family | **No root LICENSE found (verified)** | Extract header terms + legal review; obtain permission or substitute | Pending — blocker for shipping lists |
| ungoogled-chromium | LICENSE present; content not extracted | Reference-only; verify before any reuse | n/a |

## 3. Proprietary boundary (the Brave-pattern)

1. `blackbox-app/` — our closed module: UI, AI orchestration, workspaces, all original code.
2. `chromium_src/` overrides — our files replacing Chromium files (our copyright, closed).
3. `patches/` — path-mirrored patch series (our copyright, closed), kept minimal for rebasability.
4. **Any MPL-2.0 file we modify (e.g., adblock-rust patches) is published in a public patch repository** under MPL — clean separation, zero contamination risk.

## 4. Third-party credits & SBOM

`blackbox://credits` generated from Chromium's license metadata + our crates; CycloneDX SBOM per release (see sbom-strategy.md); GPL/AGPL linkage blocked by CI gate without legal sign-off.

## 5. Gecko variant licensing (Phase 2 decision)

Shipping a Gecko build requires publishing our engine-layer modifications (MPL). Options: (a) publish the Gecko adapter + engine patches as an open-source repo while the app layer stays closed; (b) ship the Gecko build as an open variant. Recommendation: (a). Recorded as an open business decision (risks doc).

## 6. Distribution duties

Per-OS signing (EV/attestation, notarization), export-control review (crypto: NaCl/libsodium, WebRTC), privacy-policy and EULA for the closed layers, filter-list attribution if licensed, trademark hygiene (do not use Chromium/Firefox marks), macOS/iOS platform rules (core-specs § 16 honesty table).
