# Security Document

> **Blackbox** Phase 1 · Doc H-1 · Status: ready for review

## 1. Threat model (summary)

| Adversary | Goal | Primary defenses |
|---|---|---|
| Malicious web content | XSS/Sandbox escape/prompt injection | Chromium sandbox + site isolation (unmodified); renderer never hosts our services |
| Malicious extension / page mod | Data theft | Permission declarations, isolated worlds, plain-language review, audit log, remote-code ban |
| Network attacker | MITM | HSTS/HTTPS-only, cert transparency (Chromium components verified: `certificate_transparency`, `ssl_errors`) |
| Malicious filter list | Censorship/injection | Signed lists, pinned mirrors, diff review on updates |
| Local attacker | Steal keys/data | OS keychain, per-workspace key separation, E2E sync, no plaintext secrets on disk |
| Malicious AI provider / injected instructions | Exfiltrate context | Source-quarantine (page text = data, not instructions), per-workspace keys, egress disclosure per answer |
| Supply chain | Backdoored dependency | SBOM + cargo vet + signed updates (C-3, SBOM doc) |

## 2. Permission model

Capability-based, per workspace: every powerful API (agent actions, page mods, local AI, sync, wormhole, microphone etc.) is a grant with scope, expiry, ledger entry (B-2 #11). Grants are human-readable, revocable in one place, and remembered per workspace not globally.

## 3. Update & distribution security

Signed update manifests (Ed25519), staged rollout channels, mandatory notarization/EV signing per OS, rollback slot; update client verifies channel pinning; compromise-response runbook (key rotation) documented before beta.

## 4. AI safety controls

1. Agent default read-only; write actions need per-action approval (B-1 § 3).
2. Isolated task profile; no ambient credentials; auth/payment domains blocked by default.
3. Prompt-injection defenses: content provenance tags, instruction stripping heuristics, cross-agent invocation ban, full action log, snapshot-restore kill switch.
4. Provider egress disclosure: each answer shows which provider/model saw which context; a "local-only" mode disables all cloud calls.

## 5. Clipboard secrets policy
Passwords/OTPs/card fields excluded by default; auto-expiry; blur/lock wipe (core-specs § 5). Clipboard store is a separate least-privilege process.

## 6. Vulnerability response
SECURITY.md with contact + 90-day coordinated disclosure; security.txt; bounty program deferred to revenue (documented); Chromium CVE merge SLA: critical < 72 h from upstream release, high < 7 days — measured and published in release notes.

## 7. Open security questions (tracked in risks doc)
- EasyList-family list licensing & signing chain; TURN relay trust model; Tor-mode claim boundary reviews; iOS shell scope.
