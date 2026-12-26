#!/usr/bin/env bash
# =====================================================================
# Blackbox WORKER HOST preparation (Ubuntu / Ubuntu-based, x86_64).
#
# For the OTHER machines in the fleet (complements FREE_BUILD_RUNBOOK.md):
#   * the second/third/fourth 8 GB Ubuntu PCs (future compile/CI workers)
#   * the 4 GB Linux Lite PCs (light workers / reserve — allowed here
#     with a warning; they can NEVER host the main build)
#
# This is the lighter sibling of tools/host/prepare_own_host.sh:
#   * smaller dependency set (full Chromium deps are not needed on workers)
#   * 8 GB swap instead of 48 GB (workers only run 1-2 compile jobs)
#
# SAFE BY DESIGN — touches only the host:
#   * installs host prerequisites and OS tuning only
#   * does NOT download Chromium source
#   * does NOT start any build
#   * does NOT modify any file inside any repository
#
# Usage (run as your normal user; sudo is used internally):
#   bash prepare_worker_host.sh [options]
#
# Options:
#   --swap-size GB    swap file size in GB (default: 8, max: 24)
#   --icecc           install Icecream (icecc) as a distributed-compile
#                     worker (PHASE 3 — only after the first green build,
#                     see FREE_BUILD_RUNBOOK.md §7)
#   --with-runner     install the GitHub runner as a convenience service
#                     (for the canonical hardened install with the
#                     own-hardware approval gate, use
#                     tools/host/setup_selfhosted_runner.sh instead)
# =====================================================================
set -u

REPO_URL="https://github.com/Muhammad-Whiz/blackbox"
SWAP_SIZE_GB=8
WITH_ICECC=0
WITH_RUNNER=0

while [ $# -gt 0 ]; do
  case "$1" in
    --swap-size)   SWAP_SIZE_GB="${2:-8}"; shift 2 ;;
    --icecc)       WITH_ICECC=1; shift ;;
    --with-runner) WITH_RUNNER=1; shift ;;
    *) echo "Unknown option: $1"; exit 1 ;;
  esac
done
[ "$SWAP_SIZE_GB" -gt 24 ] && SWAP_SIZE_GB=24

say()  { printf '\n== %s\n' "$*"; }
fail() { printf 'ERROR: %s\n' "$*"; exit 1; }

[ "$(id -u)" -eq 0 ] && fail "Run as your normal user (not root). sudo is used internally."
sudo -v || fail "sudo is required."

# ---------- base checks (lenient: workers may be 4 GB Linux Lite) ----------
ARCH=$(uname -m)
[ "$ARCH" = "x86_64" ] || fail "Need a 64-bit (x86_64) machine, found: $ARCH"

OS_ID=""; OS_IDLIKE=""; OS_VER=""
[ -r /etc/os-release ] && . /etc/os-release
OS_ID="${ID:-}"; OS_IDLIKE="${ID_LIKE:-}"; OS_VER="${VERSION_ID:-0}"
case "$OS_ID|$OS_IDLIKE" in
  *ubuntu*) : ;;
  *) fail "Not Ubuntu-based (ID=$OS_ID, ID_LIKE=$OS_IDLIKE). Ubuntu and Linux Lite both pass." ;;
esac
MAJOR=${OS_VER%%.*}
[ "$MAJOR" -ge 20 ] 2>/dev/null || fail "Ubuntu base must be 20.04 or newer, found: $OS_VER"

RAM_GB=$(awk '/^MemTotal:/{printf "%.1f", $2/1024/1024}' /proc/meminfo)
say "Machine check: RAM=${RAM_GB}GB  base=$OS_ID $OS_VER"
if awk -v r="$RAM_GB" 'BEGIN{exit !(r+0 >= 7.0)}'; then
  ROLE="full worker (8GB-class)"
elif awk -v r="$RAM_GB" 'BEGIN{exit !(r+0 >= 3.5)}'; then
  ROLE="light worker (4GB-class) — icecc 1-job duty and CI chores; NEVER the main builder"
else
  ROLE="too small for any build role"
  echo "WARNING: ${RAM_GB} GB RAM is below even light-worker duty."
fi
echo "Assigned tentative role: $ROLE"
echo "NOTE for phase 3 (icecc): every compile worker must run the SAME Ubuntu"
echo "base as the main host — check the audit JSON (diagnose_host.sh) first."

# ---------- prerequisites ----------
say "Installing host prerequisites"
sudo apt-get update -qq
sudo DEBIAN_FRONTEND=noninteractive apt-get install -y -qq \
  git python3 curl ca-certificates rsync xz-utils unzip bzip2 tmux file \
  || fail "apt install failed"

# ---------- swap (same convention as prepare_own_host.sh: /swapfile) ----------
say "Swap setup"
CUR_SWAP_KB=$(awk '/^SwapTotal:/{print $2}' /proc/meminfo)
CUR_SWAP_GB=$(( ${CUR_SWAP_KB:-0} / 1024 / 1024 ))
SWAP_FILE=/swapfile
if [ "$CUR_SWAP_GB" -lt 8 ]; then
  if swapon --show=NAME --noheadings 2>/dev/null | grep -qx "$SWAP_FILE"; then
    echo "Swap file already active."
  elif [ -e "$SWAP_FILE" ]; then
    sudo swapon "$SWAP_FILE" || true
  else
    echo "Creating ${SWAP_SIZE_GB} GB swap file..."
    sudo fallocate -l "${SWAP_SIZE_GB}G" "$SWAP_FILE" \
      || sudo dd if=/dev/zero of="$SWAP_FILE" bs=1M count=$((SWAP_SIZE_GB * 1024)) status=none
    sudo chmod 600 "$SWAP_FILE"
    sudo mkswap "$SWAP_FILE" >/dev/null
    sudo swapon "$SWAP_FILE" || fail "swapon failed"
  fi
  grep -q "$SWAP_FILE" /etc/fstab || echo "$SWAP_FILE none swap sw 0 0" | sudo tee -a /etc/fstab >/dev/null
  echo "Swap file is active and persistent."
else
  echo "Existing swap is ${CUR_SWAP_GB} GB — enough (prepare_own_host.sh may have run here)."
fi

# ---------- sysctl: same philosophy as the main host (prefer swap over OOM) ----------
if [ ! -f /etc/sysctl.d/99-blackbox-build.conf ]; then
  sudo tee /etc/sysctl.d/99-blackbox-build.conf >/dev/null <<'EOF'
# Blackbox build tuning: tolerate compiler/linker memory pressure instead of OOM-killing
vm.swappiness = 90
EOF
  sudo sysctl --system >/dev/null 2>&1 || true
  echo "Wrote /etc/sysctl.d/99-blackbox-build.conf (swappiness 90)."
else
  echo "/etc/sysctl.d/99-blackbox-build.conf already present — left untouched."
fi

# ---------- keep awake (same as prepare_own_host.sh) ----------
say "Keep-awake setup"
for t in sleep.target suspend.target hibernate.target hybrid-sleep.target; do
  sudo systemctl mask "$t" >/dev/null 2>&1 && echo "masked $t"
done

# ---------- phase 3: Icecream compile worker (only after first green build) ----------
if [ "$WITH_ICECC" = "1" ]; then
  say "Icecream (icecc) compile worker — PHASE 3, EXPERIMENTAL"
  sudo DEBIAN_FRONTEND=noninteractive apt-get install -y -qq icecream \
    || fail "icecream install failed"
  CONF=/etc/icecc/icecc.conf
  sudo sed -i 's/^#\?ICECC_NETNAME=.*/ICECC_NETNAME="blackbox"/' "$CONF" 2>/dev/null || true
  grep -q '^ICECC_NETNAME="blackbox"' "$CONF" 2>/dev/null \
    || echo 'ICECC_NETNAME="blackbox"' | sudo tee -a "$CONF" >/dev/null
  if awk -v r="$RAM_GB" 'BEGIN{exit !(r+0 < 7.0)}'; then
    # 4 GB machines get ONE concurrent compile job max
    sudo sed -i 's/^#\?ICECC_MAX_JOBS=.*/ICECC_MAX_JOBS="1"/' "$CONF" 2>/dev/null || true
    grep -q '^ICECC_MAX_JOBS="1"' "$CONF" 2>/dev/null \
      || echo 'ICECC_MAX_JOBS="1"' | sudo tee -a "$CONF" >/dev/null
  fi
  sudo systemctl enable --now iceccd || true
  echo "Worker joined icecc network 'blackbox'. The scheduler runs on the MAIN host."
fi

# ---------- optional: GitHub runner convenience install ----------
if [ "$WITH_RUNNER" = "1" ]; then
  say "GitHub runner (convenience install, runs as $USER)"
  RUNNER_DIR="$HOME/actions-runner"
  if [ ! -x "$RUNNER_DIR/config.sh" ]; then
    VER=$(curl -fsSL https://api.github.com/repos/actions/runner/releases/latest \
          | sed -n 's/.*"tag_name": *"v\([^"]*\)".*/\1/p' | head -1)
    [ -z "$VER" ] && VER="2.325.0"
    curl -fsSL "https://github.com/actions/runner/releases/download/v${VER}/actions-runner-linux-x64-${VER}.zip" \
      -o /tmp/actions-runner.zip || fail "runner download failed"
    mkdir -p "$RUNNER_DIR"
    unzip -o /tmp/actions-runner.zip -d "$RUNNER_DIR" >/dev/null || fail "unzip failed"
    rm -f /tmp/actions-runner.zip
  fi
  echo "Get a registration token: $REPO_URL/settings/actions/runners/new?arch=x64&os=linux"
  read -r -s -p "Paste registration token (input hidden, empty = skip): " REG_TOKEN; echo
  if [ -n "$REG_TOKEN" ]; then
    (cd "$RUNNER_DIR" && ./config.sh --url "$REPO_URL" --token "$REG_TOKEN" \
        --labels audit-node,ci-worker --unattended) || fail "runner config failed"
    (cd "$RUNNER_DIR" && sudo ./svc.sh install "$USER" && sudo ./svc.sh start) \
      || fail "runner service install failed"
    echo "Runner online (labels: audit-node, ci-worker)."
  else
    echo "Skipped config (no token given)."
  fi
  echo
  echo "For the CANONICAL hardened install (dedicated no-sudo user +"
  echo "own-hardware approval gate), use instead:"
  echo "  sudo bash tools/host/setup_selfhosted_runner.sh --repo Muhammad-Whiz/blackbox --token TOKEN"
fi

say "WORKER READY — nothing built, nothing fetched (preparation only)."
echo "Checks:  free -h   |   systemctl is-active iceccd (if --icecc)"
