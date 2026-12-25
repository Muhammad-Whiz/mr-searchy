# Portable C++ shim — pure-logic tests that run TODAY

## What this is

The Blackbox product layer keeps its decision logic in **pure C++**
(omnibox resolution, net-accelerator scoring, tab-sleep policy, theme and
motion tokens) with no Chromium dependencies. Its unit tests use the gtest
API, and the authoritative run of those tests is `blackbox_unittests` —
real gtest, real `//base`, real `url::GURL` — on the approved build host.

This directory lets the **same test source files** compile and run in any
environment with a C++20 compiler, so CI verifies the logic on every push
instead of deferring all verification to the first host build:

* a minimal gtest-compatible macro set (`tools/portable_shim/include/
  testing/gtest/...`),
* a minimal `url::GURL` subset (`scheme://host[:port]/path?query#ref`,
  lower-cased scheme/host, origin with default ports omitted),
* the small `base/strings` subset the modules use (case folding,
  prefix/suffix tests, `SplitString`, `StringToInt`, URL query escaping),
* a minimal `SkColor` (bit layout identical to Skia: `0xAARRGGBB`),
* a runner main (`src/main.cc`).

## What it is NOT

* Not gtest, not GURL, not `//base`. Only the used subset exists; missing
  API is a compile error, never a silent wrong answer by design.
* Not a replacement for the host build. Chromium-side behavior (real
  canonicalization, IDN, percent normalization, net/ integration, views
  bindings) is verified on the approved build host, per
  `docs/implementation/TEST_PLAN.md`.

## How it runs

`tools/portable_shim/run_core_tests.sh`:

1. stages the **verbatim product files** through
   `build/apply_patches.py apply` into a temporary tree (the same bytes the
   patch manifest ships into the Chromium tree — no copies, no drift),
2. compiles each module + its unit test against the shim with
   `g++ -std=c++20 -Wall`,
3. runs every binary and reports totals.

Modules covered: `blackbox_omnibox_resolver`, `blackbox_net_accelerator`,
`blackbox_tab_lifecycle`, `blackbox_theme_engine`, `blackbox_motion`.
Deliberately excluded (need real Chromium APIs): `blackbox_browser_client`,
`blackbox_startup_metrics`, `blackbox_theme` (M0 legacy, superseded by
the theme engine).

Set `SKIP_CPP=1` to skip the gate in constrained environments.
