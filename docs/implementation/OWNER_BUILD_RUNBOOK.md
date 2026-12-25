# Owner Build Runbook — first real Chromium build in ≤ 30 minutes of human time

**Status:** 2026-12-25 — the owner approved starting the build ("go now and start
building"). No money has been spent: the sandbox executing the project holds no
cloud credentials, so the provisioning step is owner-executed by design. This
runbook is the shortest honest path from that approval to a compiled, running
Blackbox browser. Every step after **Step 1 is scripted and verified**.

**Budget facts** (from [BUILD_HOST_STRATEGY.md](BUILD_HOST_STRATEGY.md)): Hetzner
CCX43 (16 vCPU AMD EPYC / 64 GB RAM / 360 GB NVMe) at ~€0.053/h in Falkenstein —
a cold full build (sync + compile, ~5–8 h) lands at **€1.7–2.9 per build run**;
expected M1/M2 iteration spend **€12–20 total**; spend stops the moment the
server is deleted. Approved ceiling: €40.

---

## Step 0 — what the owner needs (5 min, one time)

1. A [Hetzner Cloud](https://console.hetzner.cloud/) account (any plan; the
   console itself is free). Create a project named `blackbox`.
2. **SSH key** uploaded in Hetzner console → *Security → SSH keys*. Note its
   name (e.g. `my-laptop-key`).
3. **API token** (read/write) in → *Security → API tokens*. Treat it as a
   secret: it lives only in the owner's laptop environment, never in the repo.
4. `hcloud` CLI on the laptop: `brew install hcloud` / or download the binary
   from the Hetzner CLI releases page, then:
   `hcloud context create blackbox` (paste the token when asked).

## Step 1 — provision (one command)

```bash
BLACKBOX_BUDGET_APPROVED=1 BLACKBOX_SSH_KEY_NAME=<your-ssh-key-name> \
  bash tools/host/provision_build_host.sh
```

The script hard-refuses without `BLACKBOX_BUDGET_APPROVED=1`; it creates the
CCX43 in Falkenstein (Ubuntu 24.04), starts it, and prints the IPv4. It names
the server `blackbox-build-<date>-<time>` and prints the exact delete command for
later. Billing starts when the server starts and stops at deletion.

## Step 2 — attach the build runner (5 min, following printed instructions)

On the laptop:

```bash
ssh root@<IPv4-from-step-1>
```

On the host (copy-paste as a block):

```bash
mkdir -p /opt/actions-runner && cd /opt/actions-runner
curl -o runner.tar.gz -L https://github.com/actions/runner/releases/download/v2.323.0/actions-runner-linux-x64-2.323.0.tar.gz
tar xzf runner.tar.gz && ./bin/installdependencies.sh
./config.sh --url https://github.com/Muhammad-Whiz/blackbox \
            --token <registration-token-from-repo> \
            --labels chromium-build --unattended
./svc.sh install && ./svc.sh start
```

Get `<registration-token-from-repo>`: GitHub repo → *Settings → Actions →
Runners → New self-hosted runner* — the page shows the token inline. The label
`chromium-build` is what `.github/workflows/chromium-build.yml` waits for.

## Step 3 — build (one click, then coffee)

GitHub repo → *Actions → Chromium product build → Run workflow*. The job
executes `build/bootstrap.sh` on the runner: depot_tools → fetch the pinned
Chromium revision → **SHA verification against `PINNED_REVISIONS.md`** → sync →
apply the Blackbox patch manifest → `gn gen` → `autoninja`. Build logs are
captured as workflow artifacts. Expected wall time on CCX43: ~5–8 h cold,
~1–3 h warm.

When the workflow goes green, the artifacts contain the compiled browser and
the full build log — the Milestone 1 deliverables that have been impossible to
produce without this host.

## Step 4 — first window (on the host, via SSH + a desktop you can see)

Either run the binary on the host under Xvfb and screenshot it, or copy the
binary to a Linux desktop:

```bash
# on any Ubuntu 24.04 machine with X:
apt-get update && apt-get install -y xvfb imagemagick
Xvfb :99 -screen 0 1920x1080x24 & DISPLAY=:99 ./out/Default/chrome \
  --no-first-run --user-data-dir=/tmp/blackbox-profile about:blank &
sleep 8 && import -window root blackbox-first-window.png
```

That screenshot — produced by the real compiled binary — is the first
Phase C evidence. Real-website navigation, tabs, omnibox verification follows
[TEST_PLAN.md](TEST_PLAN.md) §2 row by row.

## Step 5 — teardown (stop the meter)

```bash
hcloud server delete <name-from-step-1>
# optional warm cache for the next build (≈ €1/mo):
hcloud server create-image --type snapshot --name blackbox-build-cache <name>
```

---

## What could go wrong, honestly

* **First build will hit real compiler/linker errors** — expected and planned
  for (directive Phase B step 12). The patch layer is additive and unit-tested;
  the likely fixups are API drift against the pinned tree (e.g. the
  `SkColorSetRGB` constexpr question flagged in the portable gate's shim note).
  Fix → rerun `autoninja`; each fixup is committed with its log excerpt.
* **Disk pressure:** CCX43's 360 GB NVMe holds the ~150 GB checkout + build
  artifacts with margin; if `autoninja` OOMs, the documented fallback is
  `ninja -j 12` (RAM-bound, slower).
* **Runner registration token expires after 1 h** — regenerate at
  Settings → Actions → Runners if Step 2 stalls.
* **No auto-purchase anywhere:** nothing in this repo can spend money without
  the owner running Step 1 on the owner's own machine with the owner's own
  token. That is deliberate.

## After the first green build

1. Commit build log + binary hash to `docs/implementation/` (M1 deliverable 4).
2. Fill `PERFORMANCE_BASELINE.md` with measured startup/RAM/CPU numbers —
   protocol already fixed; no invented numbers.
3. Row-by-row TEST_PLAN §2 execution → screenshots only from the real binary.
4. Then, and only then, the M2 cross-platform sequence per
   BUILD_HOST_STRATEGY §6.
