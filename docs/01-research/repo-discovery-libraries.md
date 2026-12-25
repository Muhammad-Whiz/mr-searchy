# Repository Discovery — Content Libraries

> **Blackbox** Phase 1 · Doc A-2 · Status: ready for review
> Same nine-item template; verified by direct repo inspection on 2026-12-25.

## 1. brave/adblock-rust

1. **Purpose.** Brave's native Rust ad/tracker filtering engine implementing Adblock Plus syntax (EasyList/EasyPrivacy compatible) — our candidate core for the Privacy Shield's filter engine.
2. **Internal architecture.** Pure Rust crate `adblock` v0.14.0 (verified from `Cargo.toml`): filter parsing, network-rule matching engine (regex/bitflags/flatbuffers-backed), cosmetic filtering (optional `css-validation` feature), resource assembly, embedded public-suffix domain resolution (`addr` crate, optional feature), plus `js/` npm workspace exposing it to Node, `fuzz/`, and **nine dedicated benchmarks** (`bench_matching`, `bench_url`, `bench_memory`, `bench_serialization`, `bench_cosmetic_matching`, `bench_redirect_performance`, …).
3. **Key modules.** Engine (network + cosmetic), filter list formats, resource registry, serialization (fast cold start via flatbuffers).
4. **Reusable.** Directly: integrate as the filter core (compile to C-ABI via cbindgen, or run as an isolated Rust service). Feature-flagged features let us adopt cosmetic filtering incrementally.
5. **Must build ourselves.** Orchestration above it: per-workspace policies, evidence UI ("what was blocked and why"), update pipeline for lists, and the anti-phishing layer (separate concern).
6. **License & distribution.** **MPL-2.0 declared in Cargo.toml (verified).** MPL is file-level copyleft: using it unmodified inside a proprietary product is permitted with notices; if we modify MPL files, those files must be published under MPL. Plan: vendor as unmodified dependency + publish any local patches as a public patch repo.
7. **Integration complexity.** Medium: FFI boundary + list-update pipeline; Chromium already has an internal filter engine (`components/subresource_filter`) we can bypass in favor of this richer engine.
8. **Maintenance cost.** Low–medium: upstream is active and benchmarked; our cost is list provisioning + regression testing (Playwright-driven, see below).
9. **Security impact.** Filtering reduces attack surface (malicious ad domains); the engine parses untrusted filter-list input — upstream fuzzing exists and we add our own list-signing to stop malicious list injection.

## 2. easylist/easylist

1. **Purpose.** The canonical filter lists (EasyList, EasyPrivacy, Fanboy variants) — data consumed by our filter engine.
2. **Internal architecture.** Verified tree: list directories `easylist/`, `easyprivacy/`, `easylist_cookie/`, `fanboy-*`, template files for per-platform derivatives, `FOP.py` (list optimizer), `dispute_resolution.md`, `WEBCOMPAT.md`, `COOKIE_CONSENTS.md`. **No LICENSE file at repo root (verified).**
3. **Key modules.** The `.txt` rule files themselves; templates.
4. **Reusable.** Yes, as filter data — subject to the license check below.
5. **Must build ourselves.** List update/signing pipeline, per-region list bundles, telemetry-free breakage reporting (opt-in).
6. **License & distribution.** No root LICENSE found in inspection; EasyList's terms have historically been documented inside list headers/project pages. **Action before shipping: extract and legal-review the header terms and any stated license; if unlicensed, obtain written permission or use alternatives.** This is an open decision item (see risks doc).
7. **Integration complexity.** Low (data pipeline).
8. **Maintenance cost.** Low: scheduled downloads + diff + sign.
9. **Security impact.** Lists are untrusted input that influences network decisions — we verify signatures and pin trusted mirrors.

## 3. pdfium/pdfium

1. **Purpose.** Chrome's PDF engine — first-choice renderer for our Document/PDF Studio.
2. **Internal architecture.** Verified tree: `core/` (parsing/rendering), `fpdfsdk/` (public embedding API: `FPDF_*` C functions), `samples/`, `third_party/`, GN build (`BUILD.gn`).
3. **Key modules.** `core/fpdfapi` (document model), `core/fxge` (graphics abstraction), `fpdfsdk` (embedder API: load, render, forms, annotations, text extraction).
4. **Reusable.** Everything: rendering, form filling, annotation model, text extraction (feeds OCR-free search), printing.
5. **Must build ourselves.** Studio UX (annotation tooling, merge/split orchestration, signing UX), export pipeline (PDF→DOCX), AI access layer (pages → local model context).
6. **License & distribution.** BSD-3 ("Copyright 2014 PDFium Authors", verified). Commercial distribution fine; notices required.
7. **Integration complexity.** Medium-high: Chromium bundles pdfium already (`components/pdf` verified in chromium tree) — inside our fork we get it nearly free; the Studio is app-layer work.
8. **Maintenance cost.** Low: rides Chromium updates.
9. **Security impact.** PDF is a classic attack vector; keeping pdfium inside Chromium's sandboxed pdf viewer architecture (and not customizing rendering) keeps upstream hardening intact.

## 4. microsoft/playwright

1. **Purpose.** Browser automation/test framework — used **only as our test and benchmarking harness**, not shipped.
2. **Internal architecture.** Verified tree: `packages/` (playwright, playwright-core), `browser_patches/` (per-browser protocol patches), `tests/`, `docs/`, `NOTICE` + `LICENSE` (Apache-2.0 files present).
3. **Key modules.** Protocol client, browser_patches, test runner.
4. **Reusable.** Baseline benchmark runs (Chrome/Firefox/Brave/Vivaldi vs our builds), perf regression gates in CI, update smoke tests.
5. **Must build ourselves.** Our metric instrumentation inside Blackbox (Playwright drives outside-in).
6. **License & distribution.** Apache-2.0 (LICENSE + NOTICE present) — no distribution obligations since it's not shipped.
7. **Integration complexity.** Low.
8. **Maintenance cost.** Low.
9. **Security impact.** None (dev-only); must never run with production profile data.
