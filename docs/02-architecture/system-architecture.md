# System Architecture

> **Blackbox** Phase 1 · Doc C-1 · Status: ready for review

## 1. Layered view

```mermaid
flowchart TB
  subgraph UI["Presentation (ours, closed)"]
    UI1["App shell: tab strips (horizontal/vertical), workspace rail, docks, floating panels"]
    UI2["Surfaces: workspaces switcher, command palette, AI panel, PDF studio, privacy dashboard, theme editor"]
    UI3["Appearance engine: glassmorphism tokens, live theme editor, motion system"]
  end
  subgraph APP["Application services (ours, Rust-first)"]
    S1["Workspace engine"]
    S2["Tab lifecycle + sleep manager"]
    S3["AI orchestration + adapter layer"]
    S4["Privacy orchestration (adblock-rust core)"]
    S5["Downloads, Torrent, Wormhole"]
    S6["Clipboard intelligence"]
    S7["History + local search index"]
    S8["Sync engine (E2E, no-cloud mode)"]
  end
  subgraph EAL["Engine Abstraction Layer (traits)"]
    E1["Chromium adapter"]
    E2["Gecko adapter (Phase 2)"]
  end
  subgraph ENG["Engines"]
    G1["Blink + V8"]
    G2["Gecko + SpiderMonkey (Phase 2)"]
  end
  UI --> APP --> EAL --> ENG
```

## 2. Process model

We keep Chromium's process/sandbox model untouched (browser, renderers, GPU, network, storage, utilities). Our services run:

1. **In-browser process:** workspace/tab/session services as Chromium `KeyedServices` (thin C++ shims) delegating across the EAL.
2. **Rust service hosts:** dedicated utility processes for privacy filtering, history indexing, local search, clipboard store, sync crypto — isolated, restartable, memory-budgeted (pattern: Chromium utility processes; interop via Mojo/Mojo-FFI bridge).
3. **Never** in renderer processes (untrusted).

## 3. Workspace engine (core object model)

- `Workspace = { id, profile, tab_tree, session_state, appearance_override, ai_context, privacy_policy, notes, downloads, clipboard_scope }`.
- Unlimited workspaces; instant switching via pre-warmed state snapshots; full snapshot/restore (serialize + zerocopy mmap).
- Isolation options per workspace: cookie jar partition, proxy (incl. Tor routing), extension set, DNS (DoH) config, appearance theme, AI provider keys.
- Prior art verified: Chromium `saved_tab_groups` + `sessions`; Firefox `contextualidentity` containers; Chromium `profiles`.

## 4. AI orchestration

- **Adapter layer** (doc C-2): 1,000+ provider configurations via adapter pattern + model catalog + OpenAI-compatible endpoint type; no per-provider bespoke integrations beyond native adapters for ~8 majors.
- **Zero-token local actions** (deterministic, no model): duplicate-tab closing, tracking-param stripping, bookmark tidy, download sorting, history dedupe — listed in C-2 § 5.
- **Autonomous web agent**: isolated task profile, action whitelist, human approval gates, full action log, untrusted-content quarantine (prompt-injection defenses) — security doc § 4.
- **Local inference**: hardware-aware (CPU/GPU/NPU/WebGPU), explicit user consent before any model download, size disclosure, hardware tier selection — C-2 § 6.

## 5. Data & storage

- Per-workspace SQLite stores; E2E-encrypted sync payloads (user key; optional no-cloud mode = LAN/QR device pairing only).
- History index (Rust, Tantivy-style inverted + vector index) is local-only; semantic search runs on-device embeddings or provider embeddings **only if the user opts in**, with per-provider disclosure.
- Downloads unified: browser downloads + legal torrents (libtorrent) + Wormhole device transfers, one coordinator service.

## 6. Cross-platform shape (declared parity, not assumed)

| Platform | Engine | Extensions | Notes |
|---|---|---|---|
| Windows | Chromium | Yes (Chromium APIs) | EV/attestation signing, auto-update |
| macOS | Chromium | Yes | Notarization; Apple engine rules researched in core-specs § 16 |
| Linux | Chromium | Yes | deb/rpm/Flatpak/AppImage/AUR |
| Android | Chromium (clank layer) | Partial parity — declared | Phase: M20+ |
| iOS | Restricted by Apple policy — researched separately | No store extensions | Phase: M24+, honest capability table |

## 7. Failure & recovery

- Crash-only design: all service state is journaled (WAL) → kill -9 safe.
- Workspace snapshots every N minutes + on navigation; crash recovery restores the last snapshot set.
- Update safety: signed manifests, staged rollout channels, local rollback slot.
