# Risks & Open Decisions

> **Blackbox** Phase 1 · Doc J-1 · Status: ready for review

## Top risks

| # | Risk | Impact | Mitigation |
|---|---|---|---|
| 1 | Chromium rebase churn outpaces feature work | Schedule slip | Layered fork pattern; 1–2 dedicated hygiene engineers from M0; rebase automation |
| 2 | Funding gap mid-program (M8–M14) | Project death | Scenario commitment through M14 before beta claims; staged scope gates |
| 3 | EasyList-family licensing unresolved | Shield feature blocked | Legal review now; substitute lists / direct licenses pre-identified |
| 4 | AI provider API churn / ToS changes | Feature breakage | Adapter layer isolates change; catalog versioning; local-model fallback |
| 5 | Wormhole NAT traversal reliability | Broken transfer UX | Relay-first protocol (TURN mandatory infra), honest direct/relayed reporting |
| 6 | iOS engine policy | No iOS browser as specified | Researched options (WebKit companion vs wait); parity claims declared only |
| 7 | Perf targets missed on 4 GB tier | Brand damage | Baseline-first targets; per-subsystem budgets; CI memory gates |
| 8 | Prompt-injection abuse of agent | User harm | Read-only default, approval gates, quarantine, kill switch (security § 4) |
| 9 | Solo/lean staffing vs 26-section scope | Burnout/scope collapse | Phase gates allow honest descoping; Scenario B recommended |
| 10 | closed-source trust perception vs privacy branding | Adoption friction | Verifiable claims: SBOM publication, credits, no-telemetry auditability, optional open engine layer |

## Open decisions requiring the owner's call

1. **Budget scenario A vs B** (and the honest scope each implies).
2. **EasyList licensing path** (license / substitute lists).
3. **Gecko variant model** (open engine layer vs open variant) — after Phase 2 research spike.
4. **Tor mode wording** final legal review (claim discipline already drafted: not Tor Browser).
5. **TURN relay provider** (self-host vs subscription) before Wormhole beta.
6. **Subscription pricing** and which features sit behind it.
