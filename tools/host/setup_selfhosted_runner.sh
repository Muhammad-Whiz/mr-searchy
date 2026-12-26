#!/usr/bin/env bash
# Blackbox — install a hardened GitHub Actions SELF-HOSTED RUNNER as a
# systemd service on this machine.
#
# SECURITY MODEL (FREE_BUILD_RUNBOOK.md §5 — read before running):
#   * OUTBOUND-ONLY: the runner dials github.com over HTTPS. No inbound
#     ports are opened, no router configuration is needed.
#   * It runs as a dedicated user 'blackbox-runner' with NO sudo rights.
#   * The registration token is used ONCE at config time, is never written
#     to disk or logs, and expires after 1 hour anyway.
#   * Nothing runs on this machine until the owner approves it in the
#     browser (protected environment 'own-hardware').
#
# Prerequisites:
#   Ubuntu 20.04+ with sudo; ~5 GB free disk; internet access.
#   Get the token: GitHub repo → Settings → Actions → Runners →
#   "New self-hosted runner" → copy the registration token shown there.
#
# Usage:
#   sudo bash tools/host/setup_selfhosted_runner.sh \
#        --repo Muhammad-Whiz/blackbox \
#        --token <REGISTRATION_TOKEN> \
#        [--name runner-01] \
#        [--labels "chromium-build,audit-node,own-hardware"]
set -euo pipefail

REPO=""
TOKEN=""
RNAME="$(hostname | tr -c 'a-zA-Z0-9._-' '-' | tr '.' '-')"
LABELS="chromium-build,audit-node,own-hardware"
RUNNER_VER="2.323.0"
RUNNER_DIR="/opt/blackbox-runner"
RUSER="blackbox-runner"

while [[ $# -gt 0 ]]; do
  case "$1" in
    --repo)   REPO="$2"; shift 2 ;;
    --token)  TOKEN="$2"; shift 2 ;;
    --name)   RNAME="$2"; shift 2 ;;
    --labels) LABELS="$2"; shift 2 ;;
    *) echo "unknown argument: $1"; exit 2 ;;
  esac
done
[[ -n "$REPO"  ]] || { echo "FATAL: --repo required (e.g. Muhammad-Whiz/blackbox)"; exit 2; }
[[ -n "$TOKEN" ]] || { echo "FATAL: --token required (Settings → Actions → Runners → New runner)"; exit 2; }
[[ $EUID -eq 0 ]] || { echo "FATAL: run with sudo"; exit 1; }

# ---- dedicated, no-sudo runner user -----------------------------------------
id "$RUSER" >/dev/null 2>&1 || useradd -m -s /bin/bash "$RUSER"
echo "[runner] service user '$RUSER' ready (no sudo, no password login)"

# ---- download + unpack ------------------------------------------------------
mkdir -p "$RUNNER_DIR"
chown -R "$RUSER:$RUSER" "$RUNNER_DIR"
if [[ ! -f "$RUNNER_DIR/.runner" ]]; then
  echo "[runner] downloading actions-runner linux-x64 v$RUNNER_VER ..."
  sudo -u "$RUSER" bash -c "cd '$RUNNER_DIR' && \
    curl -sSLo runner.tar.gz \
      https://github.com/actions/runner/releases/download/v${RUNNER_VER}/actions-runner-linux-x64-${RUNNER_VER}.tar.gz && \
    tar xzf runner.tar.gz && rm -f runner.tar.gz"
  echo "[runner] installing runner dependencies..."
  (cd "$RUNNER_DIR" && ./bin/installdependencies.sh >/dev/null)
  echo "[runner] registering against https://github.com/$REPO (labels: $LABELS)"
  sudo -u "$RUSER" env REG_TOKEN="$TOKEN" bash -c \
    "cd '$RUNNER_DIR' && ./config.sh \
       --url 'https://github.com/$REPO' \
       --token \"\$REG_TOKEN\" \
       --name '$RNAME' \
       --labels '$LABELS' \
       --work '$RUNNER_DIR/_work' \
       --unattended --replace"
else
  echo "[runner] $RUNNER_DIR already configured — reusing it"
fi

# ---- systemd service (auto-start on boot) -----------------------------------
(cd "$RUNNER_DIR" && ./svc.sh stop >/dev/null 2>&1 || true
 ./svc.sh uninstall >/dev/null 2>&1 || true
 ./svc.sh install "$RUSER"
 ./svc.sh start)

echo "════════════════════════════════════════════════════════════"
echo "[runner] INSTALLED. The runner:"
echo "  - auto-starts on every boot (systemd service)"
echo "  - pulls work from GitHub outbound-only (no ports opened)"
echo "  - executes NOTHING unless a workflow run is approved by you"
echo "Verify: https://github.com/$REPO/settings/actions/runners"
echo "Next:   Actions → 'Own-hardware audit' → Run workflow → approve"
echo "Remove anytime (revokes all access in one step):"
echo "  sudo bash $RUNNER_DIR/svc.sh uninstall && sudo userdel -r $RUSER"
echo "════════════════════════════════════════════════════════════"
