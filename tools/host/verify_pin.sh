#!/usr/bin/env bash
# Blackbox — Phase B step 5: pin verification, as a standalone command.
#
# verify_pin.sh <checkout_dir> <tag> <expected_sha>
#
# Exits 0 when the tag in the checkout resolves to EXACTLY the pinned SHA
# from PINNED_REVISIONS.md; exits 1 (with a loud diagnostic) on any
# mismatch, missing tag, or missing checkout. bootstrap.sh (step 4) and
# run_steps_1_5.sh --self-test both call THIS file — one implementation of
# the verification, exercised in two contexts.
#
# The check is deliberately strict: a tag that moved upstream, or a pin that
# was edited without a reviewed commit, fails the build BEFORE any
# compilation happens. The directive forbids silently moving the pin.
set -euo pipefail

SRC_DIR="${1:-}"
TAG="${2:-}"
EXPECTED_SHA="${3:-}"

if [[ -z "$SRC_DIR" || -z "$TAG" || -z "$EXPECTED_SHA" ]]; then
  echo "[verify-pin] usage: verify_pin.sh <checkout_dir> <tag> <expected_sha>" >&2
  exit 1
fi
if [[ ! -d "$SRC_DIR/.git" ]]; then
  echo "[verify-pin] FAIL: $SRC_DIR is not a git checkout" >&2
  exit 1
fi

OBSERVED="$(git -C "$SRC_DIR" rev-parse "refs/tags/$TAG^{commit}" 2>/dev/null || true)"
if [[ -z "$OBSERVED" ]]; then
  echo "[verify-pin] FAIL: tag $TAG not found in $SRC_DIR" >&2
  exit 1
fi
if [[ "$OBSERVED" != "$EXPECTED_SHA" ]]; then
  echo "[verify-pin] FAIL: tag $TAG resolves to $OBSERVED" >&2
  echo "[verify-pin]        expected pin:  $EXPECTED_SHA (PINNED_REVISIONS.md)" >&2
  echo "[verify-pin] REFUSING TO CONTINUE — the pin must never move silently." >&2
  exit 1
fi
echo "[verify-pin] OK: tag $TAG resolves to ${OBSERVED:0:12} (matches pin)"
