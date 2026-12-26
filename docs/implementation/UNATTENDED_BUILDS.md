# Unattended Builds — keep the PC on, build without manual steps

The owner asked: *step by step, how do I keep the PC on so everything is built
without my manual work?* This is the checklist. It assumes the canonical
tooling already documented in [FREE_BUILD_RUNBOOK.md](../FREE_BUILD_RUNBOOK.md)
(§3 prepare_own_host.sh, §5 runner, §6 hands-free operation) and answers it
with exact commands. References: systemd services
(https://www.freedesktop.org/software/systemd/man/latest/systemd.service.html),
loginctl linger
(https://www.freedesktop.org/software/systemd/man/latest/loginctl.html),
tmux (https://man7.org/linux/man-pages/man1/tmux.1.html),
ninja (https://ninja-build.org/manual.html).

## 0. What the scripts already did (nothing left for you there)

`prepare_own_host.sh` (main host) and `setup_selfhosted_runner.sh` already
handle: 48 GB swap + swappiness, `systemctl mask sleep/suspend/hibernate`,
lid-close suspend disabled, runner installed as a systemd service that starts
on boot as user `blackbox-runner`. Verify per machine:

| Check | Command | Expected |
|---|---|---|
| No suspend | `systemctl status suspend.target` | masked |
| Swap active | `free -h` | Swap ≥ 8 GB (main host: 48 GB) |
| Runner service | `systemctl is-active blackbox-runner.service` | active |
| Runner online | repo → Settings → Actions → Runners | Idle (green) |
| tmux available | `tmux -V` | prints version |

## 1. BIOS: power back on after an outage (the ONE manual step, per machine)

Enter BIOS/UEFI (usually Del, F2 or F12 right after power-on) → look under
*Advanced / Power / APM* for one of these names and set it to **Power On**:

* "Restore on AC Power Loss" → Power On (ASUS, ASRock, Gigabyte)
* "After Power Loss" → Power On (MSI)
* "AC Back / Restore AC Power State" → Power On (older boards)

Why it matters: after a blackout the machine boots itself; the runner service
reconnects automatically; `ninja` resumes the build where it stopped (ninja
skips completed steps, so an interrupted build is not lost).

## 2. Routine unattended loop (after setup)

* Every build run waits for your approval in the `own-hardware` environment —
  you click **Review → Approve** from your phone or any browser; no terminal
  needed (see REMOTE_ACCESS_HANDOFF.md Layer 1).
* Long jobs run inside `tmux` so a dropped session cannot kill them:

```bash
tmux new -s build 'bash build/bootstrap.sh'
# detach: Ctrl-b then d        reattach later:  tmux attach -t build
```

* The machine being powered on is the only requirement; everything else
  (fetch, sync, patch-apply, gn, ninja) is scripted in `build/bootstrap.sh`.

## 3. Optional: scheduled runs with zero clicks

The build workflow is `workflow_dispatch`-only by design — your click is your
approval. If you later want fully scheduled night builds, two free options
(both still gated on hardware you control):

* **cron on the machine:**

```bash
crontab -e
# attempt a staged build every night at 02:00, logged:
0 2 * * * cd ~/blackbox && bash build/bootstrap.sh >> ~/build-cron.log 2>&1
```

* **systemd user timer** (better logging/restart behavior): create
  `~/.config/systemd/user/blackbox-build.service` and `.timer`, then
  `systemctl --user enable --now blackbox-build.timer` and
  `sudo loginctl enable-linger $USER` (linger runs your user services without
  login).

Every attempt logs its real outcome; failures are recorded as failures —
never marked as success.

## 4. Auto-shutdown after long jobs (optional)

```bash
cd ~/blackbox && bash build/bootstrap.sh >> ~/build-cron.log 2>&1; \
  grep -q "BUILD COMPLETE" ~/build-cron.log && sudo shutdown -h now
```

Only useful for machines that do not need to receive scheduled jobs later —
the BIOS setting (§1) guarantees the machine returns after a power cut, not
after a clean shutdown.

## 5. Wake-on-LAN (optional alternative to BIOS auto-on)

Enable "Wake on LAN / Power on by PCI-E" in BIOS, then from any always-on
machine on the same LAN: `wakeonlan <machine-MAC>` (get the MAC from the
audit JSON, `hardware-audit/<hostname>.json`). Details:
https://wiki.debian.org/WakeOnLAN

## 6. Final checklist (per machine, 5 minutes)

1. BIOS "Restore AC Power Loss" = Power On.
2. `systemctl status suspend.target` → masked.
3. `free -h` → swap present.
4. Runner service active and online (Idle in repo settings).
5. Power plug secured where nobody trips it; laptops stay plugged in.
6. First rehearsal run approved once (skip_ninja) to prove the pipeline.

With all six green, the machine builds unattended: power events resume
automatically, long jobs survive disconnects, and your only routine act is
the approval click (or the schedule you set in §3).
