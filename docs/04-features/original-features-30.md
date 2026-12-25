# 30 Original Feature Proposals

> **Blackbox** Phase 1 · Doc B-2 · Status: ready for review
> Each proposal: user problem / solution / technical feasibility / complexity / privacy / performance / why existing browsers don't solve it / ship phase. Gimmicks excluded — every item survives the "does it change a real workflow" test.

**1. Context Graph** — local knowledge graph of visited pages (entities, links, time).
Problem: "I saw this somewhere last week" is unsearchable. Solution: on-device graph over history + page entities. Feasible: local index + embeddings. Complexity: M. Privacy: local-only. Perf: background indexing budgeted. Others: Chrome's history clusters are shallow groups, not queries. Phase: 1 (v1.1).

**2. Session Provenance** — every AI answer carries a "built from these tabs" receipt.
Problem: AI answers hide sources. Solution: enforce per-answer source list with links. Feasible: orchestration change. Complexity: S. Privacy: none. Perf: negligible. Others: assistants blend sources invisibly. Phase: 1 (day one).

**3. Tab Time Machine** — per-tab snapshots (scroll, form drafts) restorable any time.
Problem: losing a half-written comment/draft. Solution: 5-min rolling drafts + manual pins. Feasible: session store extension. Complexity: M. Privacy: local. Perf: bounded snapshots. Others: browsers restore sessions, not moments. Phase: 1 (v1.1).

**4. Focus Sommelier** — workspace suggests the right tabs to reopen for the current task.
Problem: context re-building costs minutes. Solution: deterministic signals (recent workspace use patterns) + optional local model. Complexity: M. Privacy: local. Phase: 2.

**5. Honest Access Labels** — paywall/login walls labeled honestly, never bypassed.
Problem: mystery blocks. Solution: page-classifier labels "requires subscription/login", suggests archive-if-publicly-permitted. Complexity: S. Privacy: none. Others: extensions bypass (unacceptable); we label. Phase: 1 (v1.1).

**6. Privacy Diff** — "what this site changed since your last visit" report.
Problem: silent policy/cookie changes. Solution: per-site ledger of tracker/cookie count diffs. Complexity: M. Privacy: local. Phase: 2.

**7. Zero-Click Tidy** — nightly deterministic cleanup with dry-run report.
Problem: tab/bookmark rot. Solution: scheduled zero-token actions (C-2 § 5) + morning digest. Complexity: S. Phase: 1 (beta).

**8. Whisper Mode** — trivial prompts answered locally before any cloud call.
Problem: cloud dependency + cost for small asks. Solution: router classifies size/privacy, tiny local model answers, meter shows tokens saved. Complexity: M. Phase: 1 (beta).

**9. Cost Meter** — live token/spend per provider key.
Problem: BYOK costs invisible. Solution: per-key meters + budgets + alerts. Complexity: S. Phase: 1 (beta).

**10. Research Canvas** — pin findings from tabs into a cited local board.
Problem: research scattered across tabs/notes. Solution: canvas items auto-carry URL+quote+time. Complexity: M. Phase: 2.

**11. Permission Ledger** — human-readable log of every capability grant.
Problem: permissions vanish into settings. Solution: append-only ledger + one-click revoke everywhere. Complexity: S. Phase: 1 (beta).

**12. Screenshot Memory** — screenshots become searchable via local OCR.
Problem: screenshots are write-only. Solution: OCR index + fuzzy find. Complexity: M. Privacy: local. Phase: 2.

**13. Offline Digest** — scheduled WARC-style snapshots of chosen sites.
Problem: content vanishes; no honest archiving. Solution: scheduled captures to the offline library with provenance. Complexity: M. Phase: 2.

**14. Mute Map** — one panel for per-site sound/autoplay/notification state.
Problem: site policies scattered. Solution: aggregated map + bulk rules. Complexity: S. Phase: 1 (beta).

**15. Form Vault** — encrypted local drafts for non-password forms.
Problem: long forms die on reload. Solution: field-draft store, E2E if synced. Complexity: S. Phase: 1 (v1.1).

**16. Download Semantics** — intent-aware naming/organization rules.
Problem: download folders chaos. Solution: rule engine (site/type/date patterns) + preview. Complexity: S. Phase: 1 (beta).

**17. Wormhole Handoff** — send tab/session to a device with QR + expiry.
Problem: sending myself links is clunky. Solution: direct E2E transfer with relay fallback honesty (core-specs § 7). Complexity: M. Phase: 1 (beta).

**18. Battery Guardian** — detect high-drain sites, offer throttle profiles.
Problem: laptops die. Solution: energy probes + per-site "eco mode" (limits JS timers/media rate). Complexity: M. Perf: net positive. Phase: 2.

**19. Latency Budget HUD** — explain "why is this slow" in user terms.
Problem: users see a spinner, not causes. Solution: staged budget bars (network/render/script) from tracing, plain-language summary. Complexity: M. Phase: 2.

**20. Bookmark Sonar** — detect dead links, suggest archive.org fallbacks.
Problem: bookmarks rot. Solution: scheduled link checks + snapshot suggestions. Complexity: S. Phase: 2.

**21. Tab Lineage** — visual tree of how you reached a tab.
Problem: losing navigation context. Solution: record referrer chains, hover-tree in tab strip. Complexity: S. Privacy: local. Phase: 1 (v1.1).

**22. Site Contracts** — per-site policy declarations (JS, downloads, popups) enforced.
Problem: site behavior feels unconsented. Solution: declarative per-site contract sheet with enforce + audit. Complexity: M. Phase: 2.

**23. Sleep List** — reading items auto-demote unless reaffirmed.
Problem: reading list guilt pile. Solution: decay + gentle "still relevant?" prompts. Complexity: S. Phase: 1 (v1.1).

**24. Cross-Profile Unifier** — search across profiles/workspaces without merging isolation.
Problem: data silos frustrate search. Solution: federated query over isolated stores, results labeled by source, no data movement. Complexity: M. Privacy: preserves isolation. Phase: 2.

**25. Linked Notes** — local-first notes with backlinks tied to pages.
Problem: notes about pages live elsewhere. Solution: per-page note pane + backlink graph (shares Context Graph). Complexity: S. Phase: 1 (beta).

**26. Extension Sandbox Auditor** — pre-install static review summary.
Problem: extension risk invisible. Solution: manifest/permission analysis + plain-language summary; **labeled as heuristics, not verdicts**. Complexity: M. Phase: 2.

**27. Command Macros** — record/replay internal command sequences.
Problem: repeated flows. Solution: macro recorder for internal commands only (no web automation — that's the guarded agent). Complexity: S. Phase: 2.

**28. Print-Perfect** — reading-mode PDF export with citations.
Problem: ugly prints/exports. Solution: typographic reader → PDF with source footer. Complexity: S. Phase: 1 (v1.1).

**29. Task Continuity** — end-of-day digest of unfinished flows (deterministic).
Problem: losing the thread across days. Solution: local heuristics list half-finished forms/queries/reads; no AI needed. Complexity: S. Privacy: local. Phase: 1 (beta).

**30. Clarity Mode** — instant flat-render toggle for low-vision/motion-sensitive users.
Problem: glassmorphism can hurt accessibility. Solution: one keystroke flattens transparency/motion globally (design tokens have a flat theme). Complexity: S. Phase: 1 (day one).
