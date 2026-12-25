# Patch Management — upstream Chromium discipline

Blackbox integrates **directly** into Chromium (approved decision). This
document is the rulebook that keeps that integration reviewable, rebasable,
and honest.

## Layered integration model

1. **Additive files** (the default): everything under `chromium_integration/`
   is synced verbatim into `chrome/browser/blackbox/` by
   `build/apply_patches.py` from `patches/PATCH_MANIFEST.yaml`. Zero upstream
   files touched. The pipeline is exercised by CI (fixture apply+verify on
   every push).
2. **Startup patch** (the exception, one line): installing
   `blackbox::BlackboxBrowserClient` at the browser-client construction
   site. Generated as a real `.patch` by `build/make_patches.sh`, committed
   under `patches/`, reviewed before every rebase. `status: pending-generation`
   in the manifest until the first pinned-tree build produces it.
3. **Never:** hand-edit upstream files ad hoc. If M1+ needs more upstream
   touchpoints, each one becomes its own manifest-tracked, generated,
   reviewed patch — with a documented reason in the same commit.

## Rebase procedure (every ~4 weeks; upstream stable cadence)

1. Pick the new upstream tag (stable channel preferred); record tag+SHA in
   `PINNED_REVISIONS.md` as a standalone reviewed commit.
2. `build/bootstrap.sh` fetches and checks out the new pin (SHA verification
   is built in — a mismatched tag fails loudly).
3. Re-apply the manifest sync; regenerate the startup patch against the new
   tree; resolve any conflicts in the product layer only.
4. Rebuild `sbom/cyclonedx.json` (`tools/sbom/generate_sbom.py`) and run the
   full `tools/verify/run_all.sh`.
5. Reconcile upstream security releases before any published build (see
   `SECURITY.md`).
6. Record the rebase (date, old→new tag, patch deltas) in the milestone report.

## Upstream-first policy

If a product need requires a generic Chromium capability (e.g. a hook we
otherwise would patch), the first option is an upstream contribution; a local
patch is a documented fallback with a rebase-cost note.

## Invariants

- `chromium-sha` always equals the `chromium-tag` resolution; the bootstrap
  refuses to proceed otherwise.
- Every deviation from upstream is: additive-file (manifest-tracked) or
  committed `.patch` (reviewable). Nothing else exists.
- The Chromium checkout never lives inside this repository (`.gitignore`
  enforces; `BUILD_INFRASTRUCTURE.md` documents why).
