# Architecture decision — sandbox-first build track (ADR-001)

**Date:** 2026-12-25 · **Status:** accepted under owner directive
· **Supersedes (temporarily):** the "no engine runtime" clause of Phase-1
for the purpose of in-sandbox execution only.

## Context

The authorized architecture (APPROVAL.md) is a direct Chromium fork:
`chromium_integration/` C++ layer synced into a pinned Chromium tree
(162.0.8238.1, tag + SHA), built with GN/Ninja on a qualifying host
(16 vCPU / 64 GB RAM / 250 GB NVMe). That constraint is physical, not
preferential: compiling Chromium cannot fit this sandbox
(2 vCPU / 3.9 GB RAM / 7 GB free disk).

The owner then directed: *"we need to build this browser in this sandbox
no matter what."*

## Decision

Open a second build track — **the engine-runtime track** — alongside the
native fork track:

- The browser application (`browser/`) runs on the **real Chromium engine**
  shipped by the Electron runtime (Blink renderer, V8, Chromium network
  stack, multi-process architecture with site isolation).
- **100% of the browser shell is our code:** chrome UI, tab lifecycle,
  omnibox policy, theme engine, stores, Net Accelerator, internal pages.
- The shell logic is a **direct port of the C++ modules** already verified
  in M0/M1 (`blackbox_theme_engine`, `blackbox_omnibox_resolver`, `blackbox_tab_lifecycle`,
  `blackbox_net_accelerator`, stores) — palette values, glass params and policy
  semantics are copied verbatim, so the two tracks cannot drift.

## Why this is not the forbidden "WebView shell"

The Phase-1 ban targeted *relabeling a system webview as a product* — no
browser logic of our own. This track is the opposite: the engine is
commodity, the browser is ours. Every feature demonstrated in the
screenshots (tabs, omnibox, 9-theme glass system, error pages, history,
downloads, Lite Mode) is implemented in this repository.

## Consequences

**Positive**
- A working, demonstrable, testable browser exists today at zero cost.
- Product logic is proven before the expensive native port.
- The C++ port becomes mechanical: same modules, same semantics.

**Negative / risks**
- Two tracks must be kept aligned (mitigated: shared constants, and the
  C++ validator `tools/verify/check_themes.py` gates the same palette).
- The engine runtime ships its own Chromium release cadence (138 today)
  while the fork track pins 162 — versions will differ until the tracks
  converge.
- Container-specific switches (`--no-sandbox --no-zygote`) are required
  in this sandbox only.

**Reversal condition:** when the owner approves a build host, the fork
track executes tasks 1.1–1.9 (`PROGRESS_REPORT.md`); the port map in
this repo defines module-by-module targets. The engine track remains as
the fast-iteration product line; nothing is discarded.
