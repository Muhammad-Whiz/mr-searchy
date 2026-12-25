#!/usr/bin/env bash
# Blackbox — Phase B step 1: provision the approved Linux build host.
#
# This script is the ONLY path to spending money in this project, and it
# refuses to do anything unless the owner exported BLACKBOX_BUDGET_APPROVED=1
# (see docs/implementation/BUILD_HOST_STRATEGY.md section 5 for the approved
# ceiling and guardrails).
#
# Usage:
#   BLACKBOX_BUDGET_APPROVED=1 bash tools/host/provision_build_host.sh
#
# Driver: Hetzner Cloud (hcloud CLI). Driver "gcloud" is the documented
# fallback (BUILD_HOST_STRATEGY.md section 4) — set BLACKBOX_DRIVER=gcloud.
set -euo pipefail

DRIVER="${BLACKBOX_DRIVER:-hcloud}"
SERVER_TYPE="${BLACKBOX_SERVER_TYPE:-ccx43}"        # 16 vCPU / 64 GB / 360 GB NVMe
LOCATION="${BLACKBOX_LOCATION:-fsn1}"               # Falkenstein: cheapest CCX stock
NAME="blackbox-build-$(date -u +%Y%m%d-%H%M)"
SSH_KEY="${BLACKBOX_SSH_KEY_NAME:?set BLACKBOX_SSH_KEY_NAME to an existing hcloud SSH key name}"
IMAGE="ubuntu-24.04"

log()  { printf '[provision] %s\n' "$*"; }
die()  { printf '[provision] FATAL: %s\n' "$*" >&2; exit 1; }

# ---- hard guard: no spend without explicit approval -------------------------
if [[ "${BLACKBOX_BUDGET_APPROVED:-0}" != "1" ]]; then
  die "refusing to provision: BLACKBOX_BUDGET_APPROVED=1 not set. \
Spending money requires the owner's explicit approval (BUILD_HOST_STRATEGY.md §5)."
fi

command -v "$DRIVER" >/dev/null 2>&1 || die "$DRIVER CLI not found (see provider docs; the token is a CI/host secret, never committed)"

log "provisioning $SERVER_TYPE ($DRIVER, $LOCATION) as '$NAME'"

case "$DRIVER" in
  hcloud)
    # --start-after-create=false is deliberate: we start it only when ready to
    # bill, and the same CLI deletes it (billing stops) after artifact upload.
    hcloud server create --name "$NAME" \
      --type "$SERVER_TYPE" --image "$IMAGE" --location "$LOCATION" \
      --ssh-key "$SSH_KEY" --start-after-create=false
    hcloud server start "$NAME"
    IPV4="$(hcloud server ip "$NAME")"
    log "created. IPv4: $IPV4 — next: install the GitHub Actions runner agent"
    log "  (label 'chromium-build'), then: bash build/bootstrap.sh"
    log "delete when done to stop billing:  hcloud server delete $NAME"
    ;;
  gcloud)
    gcloud compute instances create "$NAME" \
      --machine-type=c4-standard-32 --zone="${BLACKBOX_GCP_ZONE:-us-central1-a}" \
      --image-family=ubuntu-2404-lts-amd64 --image-project=ubuntu-os-cloud \
      --boot-disk-size=300GB --boot-disk-type=hyperdisk-balanced --no-shutdown
    log "created '$NAME' — delete when done to stop billing:  gcloud compute instances delete $NAME"
    ;;
  *) die "unknown driver $DRIVER" ;;
esac

log "reminder: attach the runner with label 'chromium-build'; .github/workflows/chromium-build.yml consumes it."
