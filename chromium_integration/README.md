# Chromium product integration layer

This directory holds **original Blackbox product code** that is synced into
the pinned Chromium tree (`chrome/browser/blackbox/`) by
`build/apply_patches.py`, driven by `patches/PATCH_MANIFEST.yaml`.

## Layout

| File | Role |
|---|---|
| `blackbox/BUILD.gn` | GN targets; wired into the chrome build by the startup patch's `deps` registration (first build task) |
| `common/blackbox_version.h` | Product version constant |
| `common/blackbox_features.{h,cc}` | `base::Feature` flags — the product's runtime switchboard |
| `browser/blackbox_browser_client.{h,cc}` | Product `ChromeBrowserClient` subclass; first override adds the product token to the UA |
| `browser/blackbox_startup_metrics.{h,cc}` | Startup critical-path timestamps → UMA histograms (gated by feature flag) |
| `ui/blackbox_theme.{h,cc}` | Graphite Glass design tokens as C++ (`SkColor` resolution, dark/light) |

## Rules

1. **Additive first.** New capability lands as new files here + a manifest
   entry. Modifications to upstream files require a generated, committed,
   reviewed `.patch` (see `build/make_patches.sh`).
2. **Chromium conventions.** Chromium style guide, `//base` primitives, no
   blocking I/O on the UI thread, ownership per Chromium rules.
3. **No engine changes.** This layer does not touch Blink/V8/network internals.
   Engine behavior stays stock Chromium for Milestone 1.
4. **Security boundaries.** Nothing here may widen renderer privileges or
   weaken sandbox/site isolation. `SECURITY.md` governs.

## API pinning

Code targets the pinned revision in `PINNED_REVISIONS.md` (Chromium
`162.0.8238.1`). The first CI build against the pinned tag is the gate that
validates every API signature used here; any drift found at build time is fixed
in this layer (never by editing upstream files ad hoc).
