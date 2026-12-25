#!/usr/bin/env bash
# Blackbox — generate reviewable upstream patch files from a synced tree.
#
# After build/bootstrap.sh has applied the product layer to $BUILD_ROOT/src,
# this script turns the one-line startup patch area into real .patch files that
# are committed under patches/ so every deviation from upstream Chromium is a
# reviewable, rebase-able artifact.
#
# Usage:  bash build/make_patches.sh [path/to/chromium/src]
set -euo pipefail
SRC="${1:-${BLACKBOX_BUILD_ROOT:-$HOME/blackbox-build}/src}"
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if [[ ! -d "$SRC/.git" ]]; then
  echo "FATAL: not a git tree: $SRC" >&2; exit 1
fi

mkdir -p "$REPO_ROOT/patches"
STAMP="$(date -u +%Y%m%d)"

# Diff of tracked-file modifications (the startup patch and any in-file edits).
if ! git -C "$SRC" diff --quiet; then
  OUT="$REPO_ROOT/patches/${STAMP}-product-tree.patch"
  git -C "$SRC" diff > "$OUT"
  echo "wrote $OUT ($(wc -l < "$OUT") lines)"
else
  echo "no tracked-file modifications in $SRC (product layer is additive files only)"
fi

# Untracked additive files are owned by the manifest sync, not by patches.
echo "Reminder: additive files under chrome/browser/blackbox/ are synced by"
echo "build/apply_patches.py from chromium_integration/ — they are not patched."
