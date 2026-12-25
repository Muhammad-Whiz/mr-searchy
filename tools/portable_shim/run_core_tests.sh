#!/usr/bin/env bash
# Blackbox — portable C++ core-logic test gate.
#
# Compiles the verbatim product files (staged through build/apply_patches.py,
# the same pipeline the Chromium build consumes) against the minimal shim in
# tools/portable_shim/ and RUNS the same unit-test sources that will run as
# blackbox_unittests on the build host.
#
# Honest scope: pure decision logic only. Chromium-side behavior is verified
# on the approved build host (see tools/portable_shim/README.md).
#
# Skippable with SKIP_CPP=1. Exit 0 only when every binary runs green.
set -uo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SHIM="$REPO_ROOT/tools/portable_shim"
CXX="${CXX:-g++}"

fail() { printf '  FAIL  %s\n' "$1"; FAILURES=$((FAILURES + 1)); }

FAILURES=0
STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT

# 1. Stage the verbatim product layer into a tree-shaped root.
mkdir -p "$STAGE/tree/chrome/browser/blackbox"
if ! python3 "$REPO_ROOT/build/apply_patches.py" --repo-root "$REPO_ROOT" \
     --root "$STAGE/tree" apply >/dev/null; then
  fail "staging product layer (apply_patches apply)"
  exit 1
fi

TREE="$STAGE/tree"
echo "== portable C++ core-logic tests (g++ -std=c++20, shim: gtest/GURL/base subsets) =="

CASES=(
  "browser/blackbox_bookmark_store"
  "browser/blackbox_omnibox_resolver"
  "browser/blackbox_net_accelerator"
  "browser/blackbox_settings_store"
  "browser/blackbox_tab_lifecycle"
  "ui/blackbox_menu_model"
  "ui/blackbox_motion"
  "ui/blackbox_theme_engine"
  "ui/blackbox_toolbar_layout"
  "ui/blackbox_window_controls"
)

for case in "${CASES[@]}"; do
  name="$(basename "$case")"
  bin="$STAGE/$name"
  src="$TREE/chrome/browser/blackbox/$case.cc"
  test_src="$TREE/chrome/browser/blackbox/${case}_unittest.cc"
  if [[ ! -f "$src" || ! -f "$test_src" ]]; then
    fail "$name: staged sources missing"
    continue
  fi
  if ! $CXX -std=c++20 -Wall -I"$TREE" -I"$SHIM/include" \
       "$src" "$test_src" "$SHIM/src/gurl.cc" "$SHIM/src/main.cc" \
       -o "$bin" 2> "$STAGE/$name.err"; then
    fail "$name: compile"
    sed -n '1,12p' "$STAGE/$name.err"
    continue
  fi
  if "$bin" > "$STAGE/$name.out" 2>&1; then
    cases="$(grep -oE 'test cases: [0-9]+' "$STAGE/$name.out" | grep -oE '[0-9]+')"
    printf '  PASS  %-22s (%s cases)\n' "$name" "${cases:-?}"
  else
    fail "$name: run"
    sed -n '1,20p' "$STAGE/$name.out"
  fi
done

if (( FAILURES )); then
  printf 'portable core-logic gate: FAILED (%d)\n' "$FAILURES"
  exit 1
fi
printf 'portable core-logic gate: all modules green\n'
