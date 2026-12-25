# Rust Subsystems — What Moves to Rust, and What Must Not Be Rewritten

> **Blackbox** Phase 1 · Doc C-3 · Status: ready for review

## 0. Standing rule

**The Chromium rendering engine is not rewritten** — no Blink/V8/compositor forks without a documented, benchmark-proven reason approved by the user. Rust work targets *app services*, where safety and iteration speed pay off.

## 1. Candidate subsystems (Phase 1 scope)

| # | Subsystem | Why Rust | Boundary | Risk |
|---|---|---|---|---|
| 1 | Privacy filter orchestration | wraps adblock-rust (already Rust); list mgmt, per-workspace policies | Mojo service; C-ABI to chromium net stack hooks | Low — engine exists |
| 2 | Workspace manager | new, state-heavy, crash-critical | owns snapshots/restore; called via EAL traits | Medium |
| 3 | Tab lifecycle + sleep controller | policy logic (media/upload/form guards), timers | exposes sleep/signal decisions to Chromium's lifecycle hooks | Medium — must respect guard rules |
| 4 | History + local search index | Tantivy-style index, embeddings cache | own SQLite/segment store; query API | Medium |
| 5 | Clipboard intelligence | store, format rules, secret-scrub rules | OS clipboard hooks + UI bridge | Low |
| 6 | Download coordinator | unified HTTP/torrent/wormhole queue | libtorrent + Wormhole (WebRTC datachannels) | Medium-high (P2P) |
| 7 | Sync engine (E2E) | crypto-critical (NaCl/libsodium) | key mgmt + encrypted blobs; no plaintext storage | High care, isolated |
| 8 | Wormhole device transfer | QUIC/WebRTC + NAT traversal | STUN/TURN config, QR pairing | Medium-high |
| 9 | Local AI runtime host | llama.cpp/WebGPU orchestration | model registry, hardware probe | Medium |
| 10 | Bookmark/reading-list services | pure logic | CRUD + decay policies | Low |

## 2. Explicitly NOT moving to Rust (Phase 1)

Browser UI toolkit glue, network stack, renderer, extension system, Omnibox internals — all stay Chromium-owned; we extend via `chromium_src` overrides and components where needed.

## 3. Interop & quality gates

- FFI via cbindgen (C headers) at Mojo utility-process boundaries; no Rust in renderer processes.
- `unsafe` requires two-reviewer signoff; `cargo vet` supply-chain audits (pattern verified in tauri's `supply-chain/`); deny.toml lint gate (pattern verified in servo).
- Every subsystem ships with a benchmark harness (adblock-rust's nine-bench suite verified as the discipline model) — no optimization PR merges without before/after numbers.
- Memory budgets per subsystem (4 GB tier enforced), surfaced in the in-product task manager.
