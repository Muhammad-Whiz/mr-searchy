#!/usr/bin/env bash
# Blackbox — reproducible Chromium bootstrap.
#
# Fetches depot_tools + the pinned Chromium revision, applies the product
# layer, and generates the build directory. Designed to run on build hosts that
# meet the minimums in docs/implementation/BUILD_INFRASTRUCTURE.md
# (~250 GB NVMe, >=16 vCPU, >=64 GB RAM for a full chrome target).
#
# Usage:
#   bash build/bootstrap.sh                 # full flow
#   bash build/bootstrap.sh --dry-run       # print the plan, execute nothing
#   SKIP_BUILD=1 bash build/bootstrap.sh    # fetch+sync+apply+gn gen, skip ninja
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$HERE/.." && pwd)"
BUILD_ROOT="${BLACKBOX_BUILD_ROOT:-$HOME/blackbox-build}"
DRY_RUN=0
[[ "${1:-}" == "--dry-run" ]] && DRY_RUN=1

log()  { printf '\033[1;36m[bootstrap]\033[0m %s\n' "$*"; }
warn() { printf '\033[1;33m[bootstrap]\033[0m %s\n' "$*"; }
die()  { printf '\033[1;31m[bootstrap] FATAL:\033[0m %s\n' "$*" >&2; exit 1; }

run() {
  log "+ $*"
  if (( DRY_RUN )); then return 0; fi
  "$@"
}

# ---- 1. Read the pin --------------------------------------------------------
PIN_FILE="$REPO_ROOT/PINNED_REVISIONS.md"
CHROMIUM_TAG="$(sed -n 's/^- chromium-tag: //p' "$PIN_FILE")"
CHROMIUM_SHA="$(sed -n 's/^- chromium-sha: //p' "$PIN_FILE")"
[[ -n "$CHROMIUM_TAG" && -n "$CHROMIUM_SHA" ]] || die "could not parse PINNED_REVISIONS.md"
log "pinned Chromium: $CHROMIUM_TAG @ ${CHROMIUM_SHA:0:12}"

# ---- 2. Host preconditions --------------------------------------------------
log "host preconditions"
FREE_GB=$(df -BG --output=avail "$HOME" 2>/dev/null | tail -1 | tr -dc '0-9' || echo 0)
if (( FREE_GB < 150 )); then
  warn "only ${FREE_GB} GB free — a Chromium checkout+build needs ~150-250 GB. Continuing, but this WILL fail."
fi
if (( DRY_RUN )); then
  warn "dry-run: skipping tool checks"
else
  command -v git >/dev/null    || die "git missing"
  command -v python3 >/dev/null || die "python3 missing"
  if [[ -z "${SKIP_DEPS_INSTALL:-}" && -f /etc/debian_version ]] && command -v apt-get >/dev/null; then
    # Install documented Chromium build deps for Linux (no-op if already present).
    if ! dpkg -s build-essential >/dev/null 2>&1; then
      warn "installing Linux build dependencies (build/install-build-deps.sh also covers this upstream)"
      sudo apt-get update -qq && sudo apt-get install -y -qq \
        build-essential git python3 curl bzip2 xz-utils zip pkg-config \
        libnss3-dev libatk1.0-dev libatk-bridge2.0-dev libgtk-3-dev \
        libgbm-dev libasound2-dev libx11-dev libxcomposite-dev libxdamage-dev \
        libxrandr-dev libxkbcommon-dev libpango-1.0-dev libcairo2-dev
    fi
  fi
fi

# ---- 3. depot_tools ---------------------------------------------------------
mkdir -p "$BUILD_ROOT"
DEPOT="$BUILD_ROOT/depot_tools"
if [[ ! -d "$DEPOT/.git" ]]; then
  run git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git "$DEPOT"
fi
if (( ! DRY_RUN )); then
  export PATH="$DEPOT:$PATH"
  DEPOT_SHA="$(git -C "$DEPOT" rev-parse HEAD)"
  printf '{\n  "depot_tools_commit": "%s",\n  "recorded_at": "%s",\n  "chromium_tag": "%s",\n  "chromium_sha": "%s"\n}\n' \
    "$DEPOT_SHA" "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$CHROMIUM_TAG" "$CHROMIUM_SHA" \
    > "$REPO_ROOT/build/REVISION_SNAPSHOT.json"
  log "depot_tools pinned at ${DEPOT_SHA:0:12} -> build/REVISION_SNAPSHOT.json"
else
  log "+ record depot_tools commit to build/REVISION_SNAPSHOT.json"
fi

# ---- 4. Chromium checkout at the pin ----------------------------------------
SRC="$BUILD_ROOT/src"
if [[ ! -d "$SRC/.git" ]]; then
  run fetch --no-history chromium "$BUILD_ROOT" || run fetch chromium "$BUILD_ROOT"
fi
run git -C "$SRC" fetch --tags origin
if (( DRY_RUN )); then
  log "+ verify tag $CHROMIUM_TAG resolves to ${CHROMIUM_SHA:0:12} (tools/host/verify_pin.sh)"
else
  bash "$REPO_ROOT/tools/host/verify_pin.sh" "$SRC" "$CHROMIUM_TAG" "$CHROMIUM_SHA" \
    || die "pin verification failed (step 5)"
fi
run git -C "$SRC" -c advice.detachedHead=false checkout "$CHROMIUM_SHA"

if [[ "${BLACKBOX_STOP_AFTER_SHA_VERIFY:-0}" == "1" ]]; then
  # Phase B steps 1-5 run: stop exactly where the directive's step 5 ends
  # (after the pinned checkout is SHA-verified), before dependency sync
  # (step 6). Evidence is written by the caller's orchestrator too, but the
  # authoritative per-step records land here when an evidence dir is given.
  # Dry-run NEVER writes evidence: a rehearsal must not look like a result.
  if [[ -n "${BLACKBOX_EVIDENCE_DIR:-}" && ! "$DRY_RUN" ]]; then
    E="$BLACKBOX_EVIDENCE_DIR"
    mkdir -p "$E"
    NOW="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    printf '{\n  "step": 3,\n  "name": "bootstrap depot_tools",\n  "status": "pass",\n  "depot_tools_commit": "%s",\n  "utc": "%s"\n}\n' \
      "$(git -C "$DEPOT" rev-parse HEAD)" "$NOW" > "$E/step3.json"
    printf '{\n  "step": 4,\n  "name": "fetch pinned revision",\n  "status": "pass",\n  "tag": "%s",\n  "utc": "%s"\n}\n' \
      "$CHROMIUM_TAG" "$NOW" > "$E/step4.json"
    printf '{\n  "step": 5,\n  "name": "verify pin SHA",\n  "status": "pass",\n  "tag": "%s",\n  "expected_sha": "%s",\n  "observed_sha": "%s",\n  "utc": "%s"\n}\n' \
      "$CHROMIUM_TAG" "$CHROMIUM_SHA" \
      "$(git -C "$SRC" rev-parse HEAD)" "$NOW" > "$E/step5.json"
  fi
  log "STEPS 1-5 COMPLETE: pinned checkout verified at ${CHROMIUM_SHA:0:12}"
  log "next: step 6 (gclient sync) — run bootstrap.sh without BLACKBOX_STOP_AFTER_SHA_VERIFY"
  exit 0
fi

run gclient sync -D --with_branch_heads --jobs 16

# ---- 5. Apply the product layer (manifest-driven, reviewable) ---------------
run python3 "$REPO_ROOT/build/apply_patches.py" --repo-root "$REPO_ROOT" --root "$SRC" apply

# ---- 6. GN + Ninja ----------------------------------------------------------
GN_ARGS="$(tr -d '\n' < "$REPO_ROOT/build/gn_args/blackbox.gn")"
run gn gen "$SRC/out/Blackbox" --args="$GN_ARGS"
if [[ "${SKIP_BUILD:-0}" != "1" ]]; then
  run autoninja -C "$SRC/out/Blackbox" chrome
  log "BUILD COMPLETE: $SRC/out/Blackbox"
  log "run the product binary:  $SRC/out/Blackbox/chrome"
else
  log "SKIP_BUILD=1 -> ninja step skipped"
fi

log "bootstrap finished $( (( DRY_RUN )) && echo '(dry-run)' )"
