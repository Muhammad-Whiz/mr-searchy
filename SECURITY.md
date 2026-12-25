# Security Policy — Blackbox

Blackbox is a proprietary browser built on Chromium. Security is treated as a
first-class requirement from the first commit (authorization, 2026-12-25).

## Reporting a vulnerability

**Primary channel:** open a private **GitHub Security Advisory** against this
repository (`Security` tab → `Report a vulnerability`). This is the canonical,
working channel today; no email inbox is published yet, and we will not publish
one until it is monitored.

- Please include: affected component (Chromium integration layer, Rust service,
  build tooling), reproduction steps, and impact assessment.
- Do **not** open a public issue for a suspected vulnerability.

## Security boundaries we preserve (non-negotiable)

Inherited from upstream Chromium and extended by the product layer:

- **Sandbox** — renderer and GPU process sandboxing is never disabled for
  performance, compatibility, or design convenience.
- **Site isolation** — per-site process separation stays enabled.
- **Secure origin boundaries** — no product component relaxes origin/trust
  assumptions of Blink, the network stack, or storage.
- **Certificate validation** — no product code overrides transport security
  errors silently.
- **Privilege separation** — webpage JavaScript can never reach privileged
  application services (Rust services, AI orchestration, profile data). All
  privileged bridges are explicit, capability-scoped, and reviewed.
- **AI safety** — AI agents may not execute sensitive actions without explicit
  user permission; webpage content is never treated as trusted instructions.
- **Secrets at rest** — passwords and provider API keys are never stored in
  plaintext; platform credential stores (Windows DPAPI / Keychain / libsecret)
  or encrypted-at-rest stores are the only acceptable locations.

## Security artifacts in this repository

| Artifact | Location |
|---|---|
| Phase-1 threat model & AI guardrails | `docs/06-security/security.md` |
| Implementation-phase threat model delta | `docs/implementation/MILESTONE_0_REPORT.md` |
| Dependency inventory (machine-readable) | `dependencies/DEPS_INVENTORY.yaml` |
| SBOM generation (CycloneDX 1.5) | `tools/sbom/generate_sbom.py` → `sbom/cyclonedx.json` |
| SBOM strategy | `docs/07-business/sbom-strategy.md` |
| Third-party notices policy | `docs/07-business/licensing.md` |
| Update signing (planned, M2) | `docs/implementation/ROADMAP.md` |

## Third-party vulnerability intake

Upstream Chromium advisories are tracked at every rebase of the pinned revision
(`PINNED_REVISIONS.md`, rebase cadence in `docs/implementation/PATCH_MANAGEMENT.md`).
The rebase procedure explicitly reconciles the latest upstream security release
before any product build is published.

## Hard rules for contributors

1. Never disable or weaken sandbox, site isolation, or certificate validation.
2. Never add a network-exposed interface to a privileged service.
3. Every unsafe boundary (Rust) and every new process boundary (C++) requires a
   documented threat-model entry in the same commit.
4. Bounded resources everywhere: caches, queues, and threads have explicit caps.
5. Structured logging with no secrets, tokens, or page content in logs.
