#!/usr/bin/env bash
# Blackbox — one entrypoint for every cheap, real verification gate.
# CI (all three OSes) and local development run the SAME script, so "green CI"
# always means exactly what a developer can reproduce locally.
#
# Gates:
#   1. shell syntax      (bash -n over every .sh)
#   2. python syntax     (compileall over tools/)
#   3. YAML validity     (tools/verify/check_yaml.py)
#   4. patch pipeline    (apply_patches.py apply+verify into a temp fixture tree)
#   5. SBOM generation   (fails if any dependency lacks a license)
#   6. theme tokens      (tools/verify/check_themes.py — WCAG AA + preset sync)
#   7. Rust tests        (cargo test --workspace) — skipped with SKIP_RUST=1
#   8. C++ core logic    (portable shim: the verbatim product sources compile
#                         against a minimal gtest/GURL/base subset and RUN
#                         their unit tests — skipped with SKIP_CPP=1)
#   9. theme showcase    (assets/ui/themes must match blackbox_theme_engine.cc)
set -uo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$REPO_ROOT"
FAIL=0

ok()   { printf '  \033[1;32mPASS\033[0m %s\n' "$1"; }
bad()  { printf '  \033[1;31mFAIL\033[0m %s\n' "$1"; FAIL=1; }
head() { printf '\n== %s ==\n' "$1"; }

# 1. shell syntax -------------------------------------------------------------
head "shell syntax"
SH_FAIL=0
for f in build/*.sh tools/verify/*.sh tools/host/*.sh; do
  [[ -e "$f" ]] || continue
  if bash -n "$f" 2>/dev/null; then ok "bash -n $f"; else bad "bash -n $f"; SH_FAIL=1; fi
done

# 1b. pin-verifier behavior (steps 1-5 orchestrator self-test) ----------------
head "pin verifier self-test (steps 1-5)"
if bash tools/host/run_steps_1_5.sh --self-test > /dev/null 2>&1; then
  ok "verify_pin strict both directions"
else
  bad "pin verifier self-test"
fi

# 2. python syntax ------------------------------------------------------------
head "python syntax"
if python3 -m compileall -q tools build 2>/dev/null; then ok "compileall tools build"; else bad "compileall tools build"; fi

# 3. YAML ---------------------------------------------------------------------
head "YAML validity"
if python3 tools/verify/check_yaml.py; then ok "check_yaml"; else bad "check_yaml"; fi

# 4. patch pipeline against the fixture tree ----------------------------------
head "patch pipeline (fixture tree)"
FIX_BASE="$(mktemp -d)"
cp -r tools/fixtures/fake-chromium "$FIX_BASE/tree"
if python3 build/apply_patches.py --repo-root "$REPO_ROOT" --root "$FIX_BASE/tree" plan \
   && python3 build/apply_patches.py --repo-root "$REPO_ROOT" --root "$FIX_BASE/tree" apply \
   && python3 build/apply_patches.py --repo-root "$REPO_ROOT" --root "$FIX_BASE/tree" verify; then
  ok "apply+verify round-trip into fixture"
  ls "$FIX_BASE/tree/chrome/browser/blackbox" >/dev/null 2>&1 \
    && ok "product layer present at chrome/browser/blackbox/" \
    || bad "product layer missing after apply"
else
  bad "patch pipeline"
fi
rm -rf "$FIX_BASE"

# 5. SBOM ---------------------------------------------------------------------
head "SBOM generation"
if python3 tools/sbom/generate_sbom.py; then ok "generate_sbom"; else bad "generate_sbom"; fi

# 6. theme tokens ---------------------------------------------------------------
head "theme tokens (WCAG + preset sync)"
if python3 tools/verify/check_themes.py; then ok "check_themes"; else bad "check_themes"; fi

# 7. Rust ---------------------------------------------------------------------
head "Rust tests"
if [[ "${SKIP_RUST:-0}" == "1" ]]; then
  printf '  SKIP  cargo (SKIP_RUST=1)\n'
elif command -v cargo >/dev/null 2>&1; then
  if cargo test --manifest-path services/Cargo.toml --workspace; then
    ok "cargo test --workspace"
  else
    bad "cargo test --workspace"
  fi
else
  printf '  SKIP  cargo not installed in this environment (CI runners install Rust)\n'
fi

# 8. portable C++ core-logic tests ---------------------------------------------
head "C++ core logic (portable shim, verbatim product sources)"
if [[ "${SKIP_CPP:-0}" == "1" ]]; then
  printf '  SKIP  cpp (SKIP_CPP=1)\n'
elif command -v g++ >/dev/null 2>&1 || command -v clang++ >/dev/null 2>&1; then
  if bash tools/portable_shim/run_core_tests.sh; then
    ok "portable core-logic tests"
  else
    bad "portable core-logic tests"
  fi
else
  printf '  SKIP  no C++ compiler in this environment (CI runners install one)\n'
fi

# 9. theme showcase sync ------------------------------------------------------
head "theme showcase (generated vs engine presets)"
if python3 tools/assets/generate_theme_showcase.py --check; then
  ok "theme showcase in sync"
else
  bad "theme showcase in sync"
fi

# 10. ui preview sync (design/preview must match engine presets) --------------
head "ui preview (generated vs engine presets)"
if python3 tools/assets/generate_ui_preview.py --check; then
  ok "ui preview in sync"
else
  bad "ui preview in sync"
fi

printf '\n'
if (( FAIL )); then
  printf '\033[1;31mrun_all: FAILURES PRESENT\033[0m\n'
  exit 1
fi
printf '\033[1;32mrun_all: all executed gates passed\033[0m\n'
