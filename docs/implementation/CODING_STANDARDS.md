# Coding Standards — implementation phase

Condensed from the authorization (§3) into the rules every commit is measured
against. CI enforces what it can (tests, syntax gates, SBOM license gate,
`#![forbid(unsafe_code)]` via compile failure); the rest is review discipline.

## Universal

- Strong typing, small functions, explicit error handling — errors are values
  or checked returns, never swallowed.
- Structured logging, no secrets/tokens/page content in logs.
- Secure defaults; every new process/bridge documents its trust boundary.
- Bounded everything: caches, queues, thread pools have explicit caps.
- No blocking work on UI threads; no uncontrolled background tasks; no global
  mutable state.
- Dependency pinning; reproducible scripts; dependency changes update
  `dependencies/DEPS_INVENTORY.yaml` in the same commit.
- No hardcoded credentials — ever.

## Rust (services/)

- `#![forbid(unsafe_code)]` in every crate (compile-enforced).
- Async only where a service contract needs it; explicit timeouts and resource
  limits on anything unbounded-capable.
- Typed error enums implementing `Display + std::error::Error`; no `unwrap()`
  on external input paths; tests cover every state machine transition.

## C++ (chromium_integration/)

- Chromium style guide; Chromium ownership/lifetime rules respected.
- Product code lives in `chrome/browser/blackbox/` (via manifest); upstream
  modifications only through reviewed generated patches.
- UI and I/O strictly separated; sandbox/site isolation never touched.
- Feature flags declared in `common/blackbox_features.*` — no hidden
  behavior toggles.

## UI (from Milestone 1)

- Reusable components, design tokens from `ui/blackbox_theme.*` — no
  hard-coded colors outside the token resolver.
- Keyboard navigation and accessibility are entry criteria, not follow-ups.
- Animations respect `prefers-reduced-motion`; animation work stays off the
  critical rendering path; blur/transparency must not degrade integrated-GPU
  machines (measured in the M4 performance pass, never assumed).

## Test-first definition of done

A feature is complete only when: its behavior demonstrably works, its tests
pass in CI on the platforms it claims, and its docs/inventory entries are
updated. "The UI exists" is never completion. Fabricating any result is
grounds for reverting the milestone.
