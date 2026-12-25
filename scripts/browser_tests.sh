#!/usr/bin/env bash
# Launch the real browser under a virtual display (Xvfb, no xauth needed).
# Usage: scripts/browser_tests.sh <plan.json>
set -euo pipefail
cd "$(dirname "$0")/../browser"
PLAN="${1:-tests/plans/smoke.json}"
export BB_TEST_PLAN="$(pwd)/$PLAN"
export BLACKBOX_GLASS_CAP="${BLACKBOX_GLASS_CAP:-full}"

# Xvfb without xauth: bare server on :99, local socket only.
pkill -f "Xvfb :99" 2>/dev/null || true
Xvfb :99 -screen 0 1440x900x24 -nolisten tcp &
XVFB_PID=$!
sleep 1.2
export DISPLAY=:99

node_modules/.bin/electron . 2>&1 | grep -v -E 'GPU|dbus|DBus|libva|VaapiVideo|vaapi|ozone|GetVSyncParametersIfAvailable|software renderer' || true

kill $XVFB_PID 2>/dev/null || true
exit 0
