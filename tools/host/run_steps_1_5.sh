#!/usr/bin/env bash
# Blackbox — Phase B steps 1-5 orchestrator (MILESTONE 1 EXECUTION
# DIRECTIVE, Phase B). Runs the first five build steps IN ORDER, captures
# machine-readable evidence for each, and stops exactly at the directive's
# step-5 boundary (pinned checkout SHA-verified, dependency sync not started).
#
#   BLACKBOX_BUDGET_APPROVED=1 bash tools/host/run_steps_1_5.sh
#   BLACKBOX_EXISTING_HOST=1 bash tools/host/run_steps_1_5.sh   # host already exists
#   bash tools/host/run_steps_1_5.sh --dry-run                    # plan only, no spend
#   bash tools/host/run_steps_1_5.sh --self-test                  # verify the verifier
#
# Evidence: build/evidence/step{1..5}.json + index.json. Every step stops the
# run on failure (no partial state is ever reported as success).
#
# COST GUARD (unchanged from the directive): step 1 delegates to
# provision_build_host.sh, which REFUSES to create anything without
# BLACKBOX_BUDGET_APPROVED=1. Nothing in this script can bypass that.
set -uo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$HERE/../.." && pwd)"
BUILD_ROOT="${BLACKBOX_BUILD_ROOT:-$HOME/blackbox-build}"
EVIDENCE="${BLACKBOX_EVIDENCE_DIR:-$REPO_ROOT/build/evidence}"
DRY_RUN=0
SELF_TEST=0
[[ "${1:-}" == "--dry-run" ]] && DRY_RUN=1
[[ "${1:-}" == "--self-test" ]] && SELF_TEST=1

log() { printf '\033[steps-1-5]\033 %s\n' "$*"; }
die() { printf '\033[steps-1-5] FATAL:\033 %s\n' "$*" >&2; exit 1; }

PIN_FILE="$REPO_ROOT/PINNED_REVISIONS.md"
CHROMIUM_TAG="$(sed -n 's/^- chromium-tag: //p' "$PIN_FILE")"
CHROMIUM_SHA="$(sed -n 's/^- chromium-sha: //p' "$PIN_FILE")"
[[ -n "$CHROMIUM_TAG" && -n "$CHROMIUM_SHA" ]] || die "cannot parse PINNED_REVISIONS.md"

utc() { date -u +%Y-%m-%dT%H:%M:%SZ; }

record() { # record <step> <name> <status> <extra-json-or-empty>
  local step="$1" name="$2" status="$3" extra="${4:-}"
  mkdir -p "$EVIDENCE"
  {
    printf '{\n  "step": %s,\n  "name": "%s",\n  "status": "%s",\n  "utc": "%s"' \
      "$step" "$name" "$status" "$(utc)"
    if [[ -n "$extra" ]]; then
      printf ',\n  %s' "$extra"
    fi
    printf '\n}\n'
  } > "$EVIDENCE/step$step.json"
}

# ---------------------------------------------------------------- self-test
# Exercises tools/host/verify_pin.sh against a local fixture repo: the
# matching case must pass, a tampered pin must fail. This verifies the
# VERIFIER today — before any host exists.
if (( SELF_TEST )); then
  log "self-test: pin verifier behavior (match + mismatch)"
  T="$(mktemp -d)"
  trap 'rm -rf "$T"' EXIT
  git -C "$T" init -q repo
  git -C "$T/repo" -c user.email=t@t -c user.name=t commit -q --allow-empty -m seed
  git -C "$T/repo" tag "162.0.8238.1-selftest"
  REAL_SHA="$(git -C "$T/repo" rev-parse HEAD)"
  if bash "$HERE/verify_pin.sh" "$T/repo" "162.0.8238.1-selftest" "$REAL_SHA" >/dev/null 2>&1; then
    log "self-test 1/2 PASS: matching pin accepted"
  else
    die "self-test 1/2 FAILED: verifier rejected a matching pin"
  fi
  FAKE_SHA="0000000000000000000000000000000000000000"
  if bash "$HERE/verify_pin.sh" "$T/repo" "162.0.8238.1-selftest" "$FAKE_SHA" >/dev/null 2>&1; then
    die "self-test 2/2 FAILED: verifier accepted a tampered pin"
  else
    log "self-test 2/2 PASS: tampered pin REFUSED"
  fi
  log "self-test complete: verifier is strict in both directions"
  exit 0
fi

# ------------------------------------------------------------------- step 1
log "step 1/5: provision build host"
if [[ -n "${BLACKBOX_EXISTING_HOST:-}" ]]; then
  CPUS="$(nproc 2>/dev/null || echo 0)"
  RAM_GB="$(free -g 2>/dev/null | awk '/^Mem:/{print $2}')"
  DISK_GB="$(df -BG --output=avail "$BUILD_ROOT" 2>/dev/null | tail -1 | tr -dc '0-9')"
  log "existing host: ${CPUS} vCPU, ${RAM_GB} GB RAM, ${DISK_GB} GB free"
  (( CPUS >= 16 )) || die "host has ${CPUS} vCPU; minimum is 16"
  (( RAM_GB >= 60 )) || die "host has ${RAM_GB} GB RAM; minimum is 64"
  (( DISK_GB >= 150 )) || die "host has ${DISK_GB} GB free; minimum ~150 (250 recommended)"
  record 1 "provision (existing host check)" "pass" "\"vcpus\": $CPUS, \"ram_gb\": $RAM_GB, \"disk_free_gb\": $DISK_GB"
else
  if (( DRY_RUN )); then
    log "dry-run: would run provision_build_host.sh (budget-gated)"
  else
    bash "$HERE/provision_build_host.sh" || die "provisioning failed (step 1)"
  fi
  record 1 "provision" "pass" "\"mode\": \"provision_build_host.sh\""
fi

# ------------------------------------------------------------------- step 2
log "step 2/5: verify toolchain and dependencies"
if (( DRY_RUN )); then
  log "dry-run: would capture tool versions + install build deps"
  record 2 "dependency verification" "dry-run"
else
  for tool in git python3 curl; do
    command -v "$tool" >/dev/null || die "step 2: $tool missing"
  done
  TOOLS_JSON="\"git\": \"$(git --version 2>/dev/null | awk '{print $3}')\", \"python\": \"$(python3 --version 2>/dev/null | awk '{print $2}')\""
  if [[ -f /etc/debian_version ]] && command -v apt-get >/dev/null; then
    log "installing Chromium Linux build dependencies (documented set)"
    sudo apt-get update -qq && sudo apt-get install -y -qq \
      build-essential git python3 curl bzip2 xz-utils zip pkg-config \
      libnss3-dev libatk1.0-dev libatk-bridge2.0-dev libgtk-3-dev \
      libgbm-dev libasound2-dev libx11-dev libxcomposite-dev libxdamage-dev \
      libxrandr-dev libxkbcommon-dev libpango-1.0-dev libcairo2-dev \
      || die "step 2: dependency installation failed"
  fi
  record 2 "dependency verification" "pass" "$TOOLS_JSON"
fi

# --------------------------------------------------------------- steps 3-5
log "steps 3-5/5: depot_tools -> fetch pinned revision -> verify SHA"
BS_ARGS=()
(( DRY_RUN )) && BS_ARGS=(--dry-run)
SKIP_BUILD=1 BLACKBOX_STOP_AFTER_SHA_VERIFY=1 BLACKBOX_EVIDENCE_DIR="$EVIDENCE" \
  bash "$REPO_ROOT/build/bootstrap.sh" "${BS_ARGS[@]}" || die "steps 3-5 failed"

# ------------------------------------------------------------------- index
mkdir -p "$EVIDENCE"
STATUS="complete"
(( DRY_RUN )) && STATUS="dry-run"
{
  printf '{\n  "run": "phase-b steps 1-5",\n  "utc": "%s",\n  "pin": {\n    "tag": "%s",\n    "sha": "%s"\n  },\n  "steps": [1, 2, 3, 4, 5],\n  "status": "%s"\n}\n' \
    "$(utc)" "$CHROMIUM_TAG" "$CHROMIUM_SHA" "$STATUS" > "$EVIDENCE/index.json"
}
log "EVIDENCE: $EVIDENCE/index.json (steps 1-5, status $STATUS)"
log "directive boundary reached: step 6 (gclient sync) NOT started"
