#!/usr/bin/env bash
# Blackbox — fleet hardware diagnostic for the owner's 26-machine build fleet.
#
# Runs WITHOUT root. Every probe degrades gracefully when a tool or sysfs node
# is missing. Produces:
#   1. a human-readable report on stdout
#   2. hardware-audit/<hostname>.json — machine-parsable, uploaded as a
#      workflow artifact by .github/workflows/own-hardware-audit.yml
#
# Usage:
#   bash tools/host/diagnose_host.sh
#   AUDIT_OUT_DIR=/tmp bash tools/host/diagnose_host.sh   # custom output dir
set -u

HN="$(hostname)"
OUT_DIR="${AUDIT_OUT_DIR:-hardware-audit}"
mkdir -p "$OUT_DIR" 2>/dev/null || OUT_DIR="/tmp/hardware-audit"
JSON="$OUT_DIR/$HN.json"
PROPS="$(mktemp)"; DISKS="$(mktemp)"; NETIFS="$(mktemp)"; TOOLS="$(mktemp)"
trap 'rm -f "$PROPS" "$DISKS" "$NETIFS" "$TOOLS"' EXIT

prop() { printf '%s=%s\n' "$1" "$2" >> "$PROPS"; }
line() { printf '%-26s %s\n' "$1" "$2"; }

# ------------------------------------------------------------- OS / kernel
OS_PRETTY="unknown"; OS_ID="unknown"; OS_VER="unknown"
if [[ -r /etc/os-release ]]; then
  # shellcheck disable=SC1091
  . /etc/os-release
  OS_PRETTY="${PRETTY_NAME:-unknown}"; OS_ID="${ID:-unknown}"; OS_VER="${VERSION_ID:-unknown}"
fi
KERNEL="$(uname -r)"; ARCH="$(uname -m)"
UPTIME_DAYS="$(awk '{printf "%.1f", $1/86400}' /proc/uptime 2>/dev/null || echo 0)"

# --------------------------------------------------------------------- CPU
CPU_MODEL="unknown"; LOGICAL=0; CORES_PHYS=0; SOCKETS=1; CPU_MHZ_MAX=0
CPU_VIRT_CAP="unknown"; HYPERVISOR="bare-metal"
if command -v lscpu >/dev/null 2>&1; then
  CPU_MODEL="$(lscpu | awk -F': *' '/^Model name/{print $2; exit}')"
  LOGICAL="$(lscpu | awk -F': *' '/^CPU\(s\)/{print $2; exit}')"
  CPS="$(lscpu | awk -F': *' '/^Core\(s\) per socket/{print $2; exit}')"
  SOCKETS="$(lscpu | awk -F': *' '/^Socket\(s\)/{print $2; exit}')"
  [[ "${CPS:-0}" =~ ^[0-9]+$ ]] && CORES_PHYS=$(( CPS * SOCKETS ))
  CPU_MHZ_MAX="$(lscpu | awk -F': *' '/^CPU max MHz/{print $2; exit}')"
  CPU_VIRT_CAP="$(lscpu | awk -F': *' '/^Virtualization/{print $2; exit}')"
  HV="$(lscpu | awk -F': *' '/^Hypervisor vendor/{print $2; exit}')"
  [[ -n "$HV" ]] && HYPERVISOR="$HV"
else
  LOGICAL="$(nproc 2>/dev/null || echo 0)"
fi
prop hostname "$HN"; prop os "$OS_PRETTY"; prop os_id "$OS_ID"; prop os_version "$OS_VER"
prop kernel "$KERNEL"; prop arch "$ARCH"; prop uptime_days "$UPTIME_DAYS"
prop cpu_model "$CPU_MODEL"; prop cpu_cores_physical "$CORES_PHYS"
prop cpu_threads_logical "$LOGICAL"; prop cpu_sockets "$SOCKETS"
prop cpu_max_mhz "$CPU_MHZ_MAX"; prop cpu_virtualization "$CPU_VIRT_CAP"
prop hypervisor "$HYPERVISOR"

# --------------------------------------------------------------------- RAM
MEM_TOTAL_KB=$(awk '/^MemTotal:/{print $2}' /proc/meminfo)
MEM_AVAIL_KB=$(awk '/^MemAvailable:/{print $2}' /proc/meminfo)
SWAP_TOTAL_KB=$(awk '/^SwapTotal:/{print $2}' /proc/meminfo)
prop ram_total_gb "$(awk -v k="$MEM_TOTAL_KB" 'BEGIN{printf "%.1f", k/1048576}')"
prop ram_available_gb "$(awk -v k="$MEM_AVAIL_KB" 'BEGIN{printf "%.1f", k/1048576}')"
prop swap_total_gb "$(awk -v k="$SWAP_TOTAL_KB" 'BEGIN{printf "%.1f", k/1048576}')"

# --------------------------------------------------------------- Disks
lsblk -d -n -P -o NAME,SIZE,ROTA,MODEL,TRAN 2>/dev/null | while read -r entry; do
  kv() { sed -n "s/\\(.* \\)\?${1}=\"\([^\"]*\)\".*/\\2/p" <<<"$entry"; }
  name=$(kv NAME); [[ -z "$name" ]] && continue
  [[ "$name" =~ ^(zram|loop|ram|sr|fd) ]] && continue
  size=$(kv SIZE); rota=$(kv ROTA); model=$(kv MODEL); tran=$(kv TRAN)
  dtype="SSD"; [[ "${rota:-0}" == "1" ]] && dtype="HDD"
  [[ "$name" == nvme* ]] && dtype="NVMe-SSD" && tran="nvme"
  printf '{"device":"%s","size":"%s","type":"%s","model":"%s","transport":"%s"}\n' \
    "$name" "${size:-?}" "$dtype" "${model:-n/a}" "${tran:-unknown}" >> "$DISKS"
done
ROOT_AVAIL_B=$(df -B1 --output=avail / | tail -1 | tr -dc '0-9')
HOME_AVAIL_B=$(df -B1 --output=avail "$HOME" 2>/dev/null | tail -1 | tr -dc '0-9')
ROOT_DEV="$(df --output=source / | tail -1)"
prop root_device "$ROOT_DEV"
prop root_free_gb "$(awk -v b="$ROOT_AVAIL_B" 'BEGIN{printf "%.1f", b/1073741824}')"
prop home_free_gb "$(awk -v b="$HOME_AVAIL_B" 'BEGIN{printf "%.1f", b/1073741824}')"
prop swap_on_disk "$(swapon --show=NAME,SIZE --noheadings 2>/dev/null | tr '\n' ';' || echo none)"

# ---------------------------------------------------------------- Network
ip route show default 2>/dev/null | head -1 > /dev/null && \
  prop default_route "$(ip route show default 2>/dev/null | head -1)"
for i in /sys/class/net/*; do
  dev="$(basename "$i")"; [[ "$dev" == "lo" ]] && continue
  mac="$(cat "$i/address" 2>/dev/null || echo unknown)"
  ip4="$(ip -4 -o addr show dev "$dev" 2>/dev/null | awk '{print $4}' | head -1)"
  state="$(cat "$i/operstate" 2>/dev/null || echo unknown)"
  printf '{"interface":"%s","ipv4":"%s","mac":"%s","state":"%s"}\n' \
    "$dev" "${ip4:-none}" "$mac" "$state" >> "$NETIFS"
done
PING_AVG=""
PING_OUT=$(ping -c 4 -W 2 -q 1.1.1.1 2>/dev/null | tail -1 || true)
PING_AVG=$(sed -n 's|.*= [0-9.]*/\([0-9.]*\)/.*|\1|p' <<<"$PING_OUT")
prop ping_1.1.1.1_avg_ms "${PING_AVG:-unreachable}"
SPEED_BPS=$(curl -sS -o /dev/null --max-time 25 -w '%{speed_download}' \
  'https://speed.cloudflare.com/__down?bytes=10000000' 2>/dev/null || echo 0)
prop download_mbps "$(awk -v b="$SPEED_BPS" 'BEGIN{printf "%.1f", b*8/1000000}')"

# --------------------------------------------------------------------- GPU
GPU="$(lspci 2>/dev/null | grep -Ei 'vga|3d controller|display' | head -2 | tr '\n' ';')"
prop gpu "${GPU:-lspci-unavailable}"

# ------------------------------------------------------------------- Power
prop product_name "$(cat /sys/class/dmi/id/product_name 2>/dev/null || echo unknown)"
prop has_battery "$([[ -d /sys/class/power_supply/BAT0 ]] && echo yes || echo no)"
prop suspend_target_state "$(systemctl is-enabled suspend.target 2>/dev/null || echo unavailable)"
prop swap_ready "$(( SWAP_TOTAL_KB > 31457280 ? 1 : 0 ))"   # >30 GB swap?

# --------------------------------------------------------------- Toolchain
for t in git python3 curl gcc g++ clang ninja; do
  if command -v "$t" >/dev/null 2>&1; then
    v="$($t --version 2>/dev/null | head -1 | awk '{for(i=1;i<=NF;i++) if ($i ~ /^[0-9]+\./) {print $i; exit}}')"
    printf '{"%s":"%s"}\n' "$t" "${v:-present}" >> "$TOOLS"
  else
    printf '{"%s":"missing"}\n' "$t" >> "$TOOLS"
  fi
done

# ------------------------------------------------------------ Emit JSON
python3 - "$JSON" "$PROPS" "$DISKS" "$NETIFS" "$TOOLS" <<'PY'
import json, sys
out, props_f, disks_f, net_f, tools_f = sys.argv[1:6]
data = {}
for line in open(props_f):
    line = line.rstrip("\n")
    if line and not line.startswith("#"):
        k, _, v = line.partition("=")
        data[k] = v
data["disks"] = [json.loads(l) for l in open(disks_f) if l.strip()]
data["network_interfaces"] = [json.loads(l) for l in open(net_f) if l.strip()]
tools = {}
for l in open(tools_f):
    if l.strip():
        tools.update(json.loads(l))
data["tools"] = tools
json.dump(data, open(out, "w"), indent=2, sort_keys=True)
PY

# ------------------------------------------------------------ Human report
echo "════════════════════════════════════════════════════════════"
echo " BLACKBOX HARDWARE AUDIT — $HN"
echo "════════════════════════════════════════════════════════════"
line "OS" "$OS_PRETTY ($KERNEL, $ARCH)"
line "CPU" "$CPU_MODEL — $CORES_PHYS cores / $LOGICAL threads"
line "RAM" "$(awk -v k="$MEM_TOTAL_KB" 'BEGIN{printf "%.1f", k/1048576}') GB total, swap ${SWAP_TOTAL_KB} KB"
line "GPU" "${GPU:-n/a}"
while IFS= read -r d; do
  [[ -z "$d" ]] && continue
  jget() { sed -n 's/.*"'"${1}"'":"\([^" ]*\)".*/\1/p' <<<"$d"; }
  line "Disk $(jget device)" "$(jget size) - $(jget type) ($(jget model))"
done < "$DISKS"
line "Free space /" "$(df -BG --output=avail / | tail -1 | tr -d ' ')"
line "Default route" "$(ip route show default 2>/dev/null | head -1 || echo unknown)"
line "Ping 1.1.1.1" "${PING_AVG:-unreachable} ms avg"
line "Download speed" "$(awk -v b="$SPEED_BPS" 'BEGIN{printf "%.1f", b*8/1000000}') Mbps (10 MB test)"
line "Suspend policy" "$(systemctl is-enabled suspend.target 2>/dev/null || echo unavailable)"
echo "════════════════════════════════════════════════════════════"
echo "JSON report: $JSON"
exit 0
