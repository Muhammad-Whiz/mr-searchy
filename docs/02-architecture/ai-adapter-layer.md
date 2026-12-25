# AI Adapter Layer — 1,000+ Providers Without 1,000 Integrations

> **Blackbox** Phase 1 · Doc C-2 · Status: ready for review

## 1. Principle

Provider breadth is achieved by **configuration, not code**. We ship ~8 native adapters and 2 generic endpoint types; everything else — including the 1,000+ configurations the product spec requires — is a *catalog entry* pointing at one of the generic endpoint types.

## 2. Architecture

```mermaid
flowchart LR
  A[Feature surface: chat, tab synthesis, PDF QA, research, agent] --> O[Orchestrator: routing, budgets, consent, logging]
  O --> AD[Adapter registry]
  subgraph AD["Adapter registry"]
    N1[Native: OpenAI] --- N2[Native: Anthropic] --- N3[Native: Gemini]
    N4[Native: Mistral / Cohere] --- N5[Native: local runtimes]
  end
  AD --> G1["Generic: OpenAI-compatible HTTP endpoint"]
  AD --> G2["Generic: custom HTTP + JSON-path mapping"]
  AD --> L["Local: Ollama / LM Studio / llama.cpp (WebGPU/CPU/NPU)"]
  O --> K[(Keychain: per-workspace keys, never synced in plaintext)]
```

- **Model catalog** (data file): `{ provider, endpoint_type, base_url, auth_style, models[{id, ctx, modalities, cost_hint}], rate_limits }`. Community-extensible; signed for defaults.
- **Coverage from the spec** maps as: OpenAI/Anthropic/Gemini → native; OpenRouter/DeepSeek/Groq/Together/Fireworks → OpenAI-compatible entries; Mistral/Cohere → native (divergent APIs); Ollama/LM Studio/llama.cpp → local adapter; anything else → custom-HTTP adapter. One OpenRouter entry alone exposes hundreds of routed models; the 1,000+ number is therefore a catalog-growth property, not a code-count claim.
- **Fallbacks:** provider → catalog alternate → local model, declared per feature; a failed cloud call never silently leaks content to a different provider.

## 3. Governance

1. Keys live in the OS keychain, scoped per workspace; keys are never included in sync payloads (user re-enters or syncs via their own encrypted vault).
2. Every request carries a visible provider badge in the AI panel; every answer lists sources used (tabs/pages) and the model+provider identity.
3. Token/cost meter per key (live), monthly budget alerts, per-workspace caps.
4. No telemetry about prompts, ever. Crash reports never contain conversation data.
5. BYOK-only at v1: the product does not proxy user traffic through a Blackbox server; optional hosted relay is a later, opt-in subscription feature.

## 4. Features riding the layer (from the product spec)

Page chat · multi-tab synthesis with citations · research assistant (plans, extracts, cites) · PDF assistant · semantic history search · writing help · agent mode (guarded, security doc § 4) · translations · screenshot Q&A. Each feature declares: required modalities, minimum context, privacy tier (cloud-allowed / local-only / never-AI).

## 5. Zero-token local actions (deterministic, no model calls)

Close duplicate tabs (URL-normalization + fuzzy title hash) · strip tracking parameters (linking-decay ruleset, local list) · tidy bookmarks (decay + duplicate detection) · organize downloads (extension/type rules) · history dedupe · clipboard format cleanup · session tidy-up (crash leftovers) · find tab-by-content (cached local index) · sort reading list by staleness. Each ships with a dry-run preview; the rule is: **if a deterministic algorithm suffices, no model is invoked.**

## 6. Local inference & hardware awareness

1. Probe: CPU cores/AVX, GPU (Vulkan/Metal/D3D12 → WebGPU adapter), NPU presence (Windows Studio Effects / Apple ANE signals), RAM tier.
2. Model tiers: tiny (1–3B, CPU/NPU), mid (3–8B, WebGPU), large (cloud or explicit local download).
3. **No silent model downloads**: download = explicit user action with size, disk target, and network-condition warning (respects metered connections).
4. Execution: WebGPU first for GPU tiers; CPU path via llama.cpp; NPU path behind capability flags (honest fallback to CPU when unsupported).
5. Offline guarantee: history semantic search + zero-token actions + tiny local model = core AI value works with no network and no cloud account.
