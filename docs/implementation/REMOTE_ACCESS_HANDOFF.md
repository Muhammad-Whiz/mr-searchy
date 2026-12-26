# Remote Access Handoff — "give the assistant my computers" safely, step by step

The owner asked: *step by step, with links, how to hand the computers over so
the builds happen — without giving away passwords or keys.* The answer: you
never hand over ownership. You grant narrow, revocable permissions. The
canonical mechanism is already built and documented in
[FREE_BUILD_RUNBOOK.md](../FREE_BUILD_RUNBOOK.md) §5; this page is the plain
step-by-step walkthrough with links, plus optional extras.

---

## Layer 1 (canonical): the self-hosted GitHub runner — no shell access ever

The assistant never logs into your PC. A small agent installed on the machine
makes outbound HTTPS calls to GitHub, pulls a job ONLY when you approve it,
and reports logs back. Nothing listens on your machine, no ports are opened,
no keys are shared.

Step by step (per machine, ~10 minutes):

1. Audit the machine first (read-only, no root):
   `bash tools/host/diagnose_host.sh` (see FREE_BUILD_RUNBOOK §4).
2. Open the repo → **Settings → Actions → Runners → New self-hosted runner**,
   choose Linux / x64, copy the registration token shown there (valid ~1 h).
   Official guide:
   https://docs.github.com/en/actions/hosting-your-own-runners/managing-self-hosted-runners/adding-self-hosted-runners
3. On the machine, run the canonical hardened installer:

```bash
sudo bash tools/host/setup_selfhosted_runner.sh \
     --repo Muhammad-Whiz/blackbox \
     --token <PASTE-TOKEN>
```

   It creates a no-sudo user `blackbox-runner`, registers the runner with
   labels `chromium-build, audit-node, own-hardware`, and installs it as a
   systemd service that auto-starts on boot.

4. Turn on the manual-approval gate (once, 2 minutes): repo → **Settings →
   Environments → New environment → name it `own-hardware` → add yourself as
   required reviewer.** Official docs:
   https://docs.github.com/en/actions/deployment/targeting-different-environments/using-environments-for-deployment
   After this, EVERY run on your machines sits at "Waiting" until YOU click
   Review → Approve. No approval = no execution — including anything the
   assistant dispatches.
5. Verify: the runner shows **Idle** under Settings → Actions → Runners; a
   test dispatch of "Own-hardware audit" waits for your approval and runs it
   after you click.

What the assistant can then do: push workflow runs that execute on your
machines, each one individually approved by you, each one permanently logged.

Revoke in 60 seconds, two ways:

```bash
sudo /opt/blackbox-runner/svc.sh uninstall && sudo userdel -r blackbox-runner
```
or simply remove the runner in Settings → Actions → Runners. Access gone.

## Layer 2 (optional, only for interactive debugging): Tailscale + Tailscale SSH

Needed only if something must be fixed interactively. Tailscale builds a
private mesh network under your account; devices wait for YOUR approval; no
port forwarding; access is revocable per device.

1. Free account (free plan: 3 users / 100 devices): https://tailscale.com/pricing
2. Install: `curl -fsSL https://tailscale.com/install.sh | sh`
   (official: https://tailscale.com/kb/1031/install-linux)
3. `sudo tailscale up --hostname=blackbox-main` — open the printed login link.
4. Approve the device: https://login.tailscale.com/admin/machines
   (new devices sit in "pending" until you approve — the approval you asked for).
5. Use Tailscale SSH so access is by tailnet identity, NOT passwords:
   https://tailscale.com/kb/1193/tailscale-ssh
6. Restrict who can reach what with ACLs (least access by default):
   https://tailscale.com/kb/1018/acls
7. Revoke = remove the device or tighten the ACL in the admin console.

Alternative with the same properties: Cloudflare Tunnel
https://developers.cloudflare.com/cloudflare-one/connections/connect-networks/

## Layer 3: connecting a cloud account (only if ever needed)

Create a SCOPED token in the provider's console yourself → paste it into repo
**Secrets** (Settings → Secrets and variables → Actions) → workflows read it
as `${{ secrets.NAME }}`. It never goes into the repo, code, or chat.
Official guide:
https://docs.github.com/en/actions/security-for-github-actions/security-guides/using-secrets-in-github-actions
Revoke = delete the token in the provider console. (The zero-cost plan needs
no cloud account at all; this is documented for completeness.)

## What we deliberately never do

* No SSH passwords; no private keys shared anywhere.
* No TeamViewer/AnyDesk-style full-desktop sharing on build machines.
* No router port forwarding — the runner and Tailscale replace it.
* No repository-visibility changes to earn free CI minutes.
* No disabling of sudo passwords or firewalls for convenience.

## Summary

| Layer | Assistant gets | You control | Revocation |
|---|---|---|---|
| Runner (canonical) | runs approved jobs on your machines | one approval click per run; power button | svc uninstall / remove runner |
| Tailscale SSH | interactive terminal for fixes | device approval + ACLs in console | remove device / ACL |
| Cloud secret | one scoped token via GitHub Secrets | secret creation | delete token |
