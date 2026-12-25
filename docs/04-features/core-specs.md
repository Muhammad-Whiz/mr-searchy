# Core Feature Specifications

> **Blackbox** Phase 1 · Doc B-1 · Status: ready for review · Each spec: behavior, boundaries, and the honest constraints.

## 1. Workspaces
Unlimited named workspaces; each holds its own tabs, sessions, cookie jars (partitioned), extensions, appearance theme, AI context/keys, notes, downloads and clipboard scope. Switching is instant (pre-warmed snapshots); every workspace snapshots continuously and restores exactly (tabs, scroll, drafts). Dry-run export/import of a workspace as a file.

## 2. AI layer
See C-2 (adapter architecture). Product behavior: page chat, multi-tab synthesis **with visible per-answer source list**, research assistant, PDF assistant, semantic history search (local index), token/cost meters, per-workspace keys, zero-token local actions labeled as such in the UI. Uncertainty rule: AI answers distinguish "from the sources you opened" vs "model knowledge" — no blended confident claims.

## 3. Autonomous web agent — permission boundaries
1. Runs in an **isolated task profile** (own cookie jar, no access to user sessions unless explicitly granted per task).
2. Default action set: read-only (navigate, extract, summarize). Write actions (form fill, click-to-submit, download, payment-adjacent) require **per-action human approval** with a plain-language explanation.
3. Every action logged (time, URL, action, result) in a tamper-evident local log, reviewable and exportable.
4. Untrusted web content is quarantined: page text is marked as *data, never as instructions*; instruction-detection heuristics strip prompt-injection patterns; the agent cannot invoke other agent tasks; hard stop on auth/payment domains by default.
5. Kill switch: one key stops the agent and restores the pre-task snapshot.

## 4. Document & PDF Studio (PDFium-first)
Render via PDFium inside Chromium's sandboxed PDF architecture (engine unmodified). Features: annotate (pen/highlight/note), OCR (local, for scans), merge/split, form fill, sign (draw/upload; certificate signing marked clearly), extract text/images **with per-image source attribution**, page organize, compress. Export: PDF, DOCX (styled mapping), reader HTML. Web→document capture respects robots/permission headers, never bypasses paywalls or logins, and records provenance (URL, date) in the document footer by default.

## 5. Clipboard intelligence
History (configurable depth), pinned favorites, smart formatting (JSON/MD/URL tidy). **Secrets policy (hard rules):** password-manager fields, OTP/2FA codes and credit-card autofill values are never stored; auto-expiry default 12 h; option "clear clipboard on window blur / on lock"; one-click wipe; secrets detected by field-type signals (not content sniffing beyond type metadata) are labeled and skipped.

## 6. Privacy Shield
- Blocking: adblock-rust engine (EasyList-family lists; license pending — see risks) + cosmetic filtering; per-workspace policy profiles.
- Cookie isolation: strict partitioning per site+workspace; third-party cookie default-off.
- Fingerprint resistance: randomized canvas/audio/font signals per session (RFP-style), honest meter (not a guarantee).
- Network: HTTPS-only upgrade, Secure DNS (DoH) with provider choice, WebRTC LAN-only default.
- **Anti-phishing/anti-scam:** curated threat intel + local heuristics (lookalike domains, brand-impersonation patterns). **Presentation rule: uncertain classifications are shown as "possibly unsafe" with reasons — never asserted as confirmed facts.** Verified: Chromium ships `lookalikes` component (prior art).
- **Tor mode:** research outcome — route via Tor ecosystem (SOCKS5 to a local Tor daemon / Arti) with remote DNS (socks5h), separate workspace profile, circuit isolation per workspace, first-party isolation warnings. **Claim discipline: Tor-routed browsing in Blackbox is NOT Tor Browser** (no Tor Browser-level fingerprint uniformity or first-party isolation guarantees); the UI states this explicitly. Regular private browsing and Tor routing are separate modes.

## 7. Downloads, Torrents, Wormhole
- Downloads: unified manager (queue, per-site rules, checksums, resume, malware-type heuristics labeling uncertain files as "unverified" — no invented verdicts).
- Torrents: legal-P2P only (libtorrent embedded), magnet/torrent support, per-workspace bandwidth caps, clear legality notice; no bundled trackers/lists.
- **Wormhole (Blackbox Wormhole):** encrypted device-to-device transfer. QR/device pairing, E2E (NaCl box over WebRTC datachannels), expiring links, chunked resume. **NAT traversal honesty (researched):** STUN for discovery; **TURN relay fallback is mandatory infrastructure** — a meaningful fraction of network pairs cannot direct-connect, so the protocol is relay-first-safe; P2P success is reported honestly per transfer ("direct" vs "relayed").
- Relay terms: user-selected TURN provider (self-host or subscription) — no silent third-party relay.

## 8. Offline internet
Reading library (saved pages with assets), full-page archive format (WARC-compatible export/import; Internet Archive "Save Page Now" integration where permitted), full-text + semantic local search over the library, tiny local model for offline Q&A over saved content. Storage meter with per-item size disclosure.

## 9. Website discoverer
Curated + computed **evidence, never invented scores**: recommendations show why (categories you actually visit, TLS state, age of registration where public, list membership where licensed, community sources with attribution). **No numeric trust/quality score is fabricated**; unknowns display as unknown.

## 10. Screenshots
Region / full-page (scrolled capture) / scrolling window capture; annotation editor (arrow, text, redact, blur-with-lock so blur is not reversible); copy/save/share; optional OCR → searchable screenshot memory (local).

## 11. Developer studio + Page Modding / Boosts
User scripts/styles per site ("boosts") = **privileged code**: 
1. Declared permissions per mod (network? DOM? storage? cross-origin?).
2. Isolated execution world per mod; no ambient extension APIs.
3. Install review sheet shows permissions in plain language; signature verification for shared mods.
4. Remote code forbidden; mods are static files, versioned, locally revocable; audit log of mod network access.
Dev studio: devtools passthrough, network inspector, storage viewers, performance HUD, mod editor with linter.

## 12. Command center
Fuzzy-search palette over actions, tabs, workspaces, settings, AI prompts; user aliases; plugin registration (mods can add commands with permission); every entry shows cost ("0 tokens — local" vs provider); recent + suggested strip.

## 13. 24 mini-apps (v1 set)
Calculator · unit converter · color picker · palette generator · QR make/scan · markdown editor · notes (local-first) · kanban · pomodoro/timer · stopwatch · world clock · dictionary (offline pack optional) · currency converter (cached rates, source-labeled) · regex tester · JSON formatter · hash/Base64 tools · UUID generator · image compressor/resizer · clipboard manager · password generator (local CSPRNG) · diff tool · date/cron tools · text stats · ascii table. All run sandboxed in-app, work offline, zero network unless the user enables an online source (labeled).

## 14. Performance & memory (targets governed by perf doc)
Sleep tabs with guard rules: **never sleep while media plays, form has input, upload/download active, or websocket-permissioned page is mid-task**; wake < 100 ms target (validated post-baseline).

## 15. Local AI hardware plan
See C-2 § 6 (probe, tiers, consented downloads, WebGPU/CPU/NPU paths).

## 16. Cross-device & honest parity
- Android (M20+): Chromium clank-layer fork; feature parity **declared per feature** (extensions: partial; some desktop-only surfaces replaced by mobile equivalents).
- iOS (M24+, research): Apple requires WebKit for browsers on iOS — a Chromium engine is not permitted under current policy; realistic options researched: (a) WebKit-shell companion with synced data, (b) revisit if policy changes. **We will not claim full engine parity on iOS.**
- Sync: E2E-encrypted (user key), **no-cloud mode** (LAN/QR direct sync via Wormhole channel), selective per-data-type sync.

## 17. Packaging & updates
Windows: installer + EV/attestation signing + delta updates. macOS: notarized DMG. Linux: DEB/RPM/Flatpak/AppImage/AUR. Auto-update: signed manifests, staged channels (Nightly/Beta/Stable), local rollback. Signed update keys with documented recovery.

## 18. Extensions
Chromium Web Store compatible on desktop (Chromium extension system as-is); permission audit sheet adds our plain-language review; Android side supports selected APIs (declared table at M20); no fork-store lock-in at v1.
