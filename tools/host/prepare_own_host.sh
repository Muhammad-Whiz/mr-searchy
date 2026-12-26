#!/usr/bin/env bash
# Blackbox — prepare an OWNED machine as the MAIN build host (zero-cost path).
#
# Additive tool: the existing Hetzner path (tools/host/provision_build_host.sh)
# stays untouched; this script instead prepares a machine the owner already
# owns, spending €0. It is IDEMPOTENT — safe to re-run.
#
# What it does:
#   1. installs the documented Chromium build dependencies (same package set
#      build/bootstrap.sh expects, plus runner basics)
#   2. creates a large SSD-backed swapfile — CRITICAL on 8 GB RAM hosts, the
#      link step peaks far above physical RAM
#   3. kernel tuning so the box swaps instead of OOM-killing clang/lld
#   4. disables sleep/suspend so a long build cannot be interrupted
#
# Usage (needs root):
#   sudo bash tools/host/prepare_own_host.sh                 # 48 GB swap default
#   sudo bash tools/host/prepare_own_host.sh --swap-gb 64
#   sudo bash tools/host/prepare_own_host.sh --skip-swap     # RAM >= 32 GB
set -euo pipefail

SWAP_GB=48
SKIP_SWAP=0
while [[ $# -gt 0 ]]; do
  case "$1" in
    --swap-gb)   SWAP_GB="$2"; shift 2 ;;
    --skip-swap) SKIP_SWAP=1; shift ;;
    *) echo "unknown argument: $1"; exit 2 ;;
  esac
done

[[ $EUID -eq 0 ]] || { echo "FATAL: run with sudo"; exit 1; }
[[ -r /etc/os-release ]] && { . /etc/os-release; echo "[prep] host OS: ${PRETTY_NAME:-unknown}"; }

# ---- 1. build dependencies -------------------------------------------------
echo "[prep] installing build dependencies (a few minutes)..."
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq \
  build-essential git python3 curl bzip2 xz-utils zip unzip pkg-config \
  ca-certificates lsb-release \
  libnss3-dev libatk1.0-dev libatk-bridge2.0-dev libgtk-3-dev libgbm-dev \
  libasound2-dev libx11-dev libxcomposite-dev libxdamage-dev libxrandr-dev \
  libxkbcommon-dev libpango-1.0-dev libcairo2-dev
echo "[prep] dependencies installed"

# ---- 2. swap ---------------------------------------------------------------
if [[ "$SKIP_SWAP" != 1 ]]; then
  if swapon --show=NAME --noheadings 2>/dev/null | grep -qx '/swapfile'; then
    echo "[prep] /swapfile already active"
  elif [[ -e /swapfile ]]; then
    echo "[prep] /swapfile exists but inactive — enabling"
    chmod 600 /swapfile; mkswap /swapfile >/dev/null; swapon /swapfile || true
    grep -q '^/swapfile ' /etc/fstab || echo '/swapfile none swap sw 0 0' >> /etc/fstab
  else
    echo "[prep] creating ${SWAP_GB} GB /swapfile — takes a few minutes on SSD, please wait"
    fallocate -l "${SWAP_GB}G" /swapfile
    chmod 600 /swapfile
    mkswap /swapfile >/dev/null
    swapon /swapfile
    grep -q '^/swapfile ' /etc/fstab || echo '/swapfile none swap sw 0 0' >> /etc/fstab
    echo "[prep] swap enabled and persisted in /etc/fstab"
  fi
  free -h
else
  echo "[prep] --skip-swap set: assuming this host has >= 32 GB RAM"
fi

# ---- 3. kernel tuning (prefer swapping over OOM-killing the compiler) ------
cat > /etc/sysctl.d/99-blackbox-build.conf <<'EOF'
# Blackbox low-RAM build tuning (FREE_BUILD_RUNBOOK.md §3)
vm.swappiness = 90          # push inactive pages to swap before OOM
vm.vfs_cache_pressure = 50  # keep dentry/inode caches longer (compiles stat a lot)
vm.min_free_kbytes = 65536  # keep a reserve so the OOM path stays healthy
vm.overcommit_memory = 1    # allow large linker reservations; swap absorbs it
EOF
sysctl --system >/dev/null
echo "[prep] kernel tuning applied (/etc/sysctl.d/99-blackbox-build.conf)"

# ---- 4. keep the machine awake ---------------------------------------------
systemctl mask --quiet sleep.target suspend.target hibernate.target hybrid-sleep.target 2>/dev/null || true
echo "[prep] suspend/hibernate masked — the machine will not sleep mid-build"
if [[ -d /sys/class/power_supply/BAT0 ]]; then
  mkdir -p /etc/systemd/logind.conf.d
  cat > /etc/systemd/logind.conf.d/99-blackbox-nosuspend.conf <<'EOF'
[Login]
HandleLidSwitch=ignore
HandleLidSwitchExternalPower=ignore
IdleAction=ignore
EOF
  systemctl restart systemd-logind
  echo "[prep] laptop detected: lid-close suspend disabled too"
fi

# ---- 5. summary ------------------------------------------------------------
echo "════════════════════════════════════════════════════════════"
echo "[prep] DONE. Next steps:"
echo "  1. audit this machine:      bash tools/host/diagnose_host.sh"
echo "  2. install the runner:      sudo bash tools/host/setup_selfhosted_runner.sh \\"
echo "         --repo Muhammad-Whiz/blackbox --token <REGISTRATION_TOKEN>"
echo "  3. from GitHub: Actions → Own-hardware audit → Run workflow → approve"
echo "════════════════════════════════════════════════════════════"
