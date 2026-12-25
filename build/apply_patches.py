#!/usr/bin/env python3
"""Blackbox — manifest-driven product-layer sync into the Chromium tree.

Reads patches/PATCH_MANIFEST.yaml and applies the declared file syncs from
chromium_integration/ into a Chromium checkout (or any target root — the CI
uses a small fixture tree to execute a REAL end-to-end test of this pipeline).

Modes:
  apply   copy every manifest source into --root at its declared destination
  verify  byte-compare every destination against its source (exit 1 on drift)
  plan    print what apply would do, change nothing

The Chromium startup patch (replacing the default ChromeBrowserClient) is NOT
applied here: it is generated as a real git patch by build/make_patches.sh from
a synced tree, so upstream diffs stay reviewable per commit.
"""

from __future__ import annotations

import argparse
import filecmp
import json
import shutil
import sys
from datetime import datetime, timezone
from pathlib import Path

try:
    import yaml
except ImportError:  # pragma: no cover
    sys.exit("PyYAML required: pip install pyyaml")


def load_manifest(repo_root: Path) -> dict:
    manifest_path = repo_root / "patches" / "PATCH_MANIFEST.yaml"
    if not manifest_path.exists():
        sys.exit(f"FATAL: manifest missing: {manifest_path}")
    with manifest_path.open("r", encoding="utf-8") as fh:
        manifest = yaml.safe_load(fh)
    if manifest.get("manifest_version") != 1:
        sys.exit("FATAL: unsupported manifest_version")
    if not isinstance(manifest.get("sync"), list) or not manifest["sync"]:
        sys.exit("FATAL: manifest has no sync entries")
    return manifest


def iter_entries(manifest: dict, repo_root: Path):
    for entry in manifest["sync"]:
        src = repo_root / entry["source"]
        dst = entry["dest"]
        if not src.is_file():
            sys.exit(f"FATAL: manifest source missing on disk: {src}")
        if dst.startswith("/") or ".." in Path(dst).parts:
            sys.exit(f"FATAL: unsafe dest path: {dst}")
        yield src, dst


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("mode", choices=["apply", "verify", "plan"])
    ap.add_argument("--repo-root", type=Path, default=Path.cwd())
    ap.add_argument("--root", type=Path, required=True,
                    help="target tree root (a Chromium checkout, or a fixture)")
    args = ap.parse_args()

    manifest = load_manifest(args.repo_root)
    entries = list(iter_entries(manifest, args.repo_root))
    log_entries: list[dict] = []

    if args.mode == "plan":
        for src, dst in entries:
            print(f"plan: {src.relative_to(args.repo_root)} -> {args.root / dst}")
        print(f"plan: {len(entries)} file(s), mode=plan, nothing written")
        return 0

    for src, dst in entries:
        target = args.root / dst
        if args.mode == "apply":
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, target)
            log_entries.append({
                "source": str(src.relative_to(args.repo_root)),
                "dest": dst,
                "sha256_observed": _short_hash(src),
            })
        else:  # verify
            if not target.is_file():
                print(f"VERIFY FAIL (missing): {target}")
                return 1
            if not filecmp.cmp(src, target, shallow=False):
                print(f"VERIFY FAIL (content drift): {target}")
                return 1
            log_entries.append({"dest": dst, "status": "ok"})

    state_dir = args.root / ".blackbox"
    state_dir.mkdir(parents=True, exist_ok=True)
    payload = {
        "mode": args.mode,
        "recorded_at": datetime.now(timezone.utc).isoformat(),
        "files": log_entries,
    }
    (state_dir / "patches-applied.json").write_text(
        json.dumps(payload, indent=2) + "\n", encoding="utf-8")

    verb = "applied" if args.mode == "apply" else "verified"
    print(f"{verb}: {len(entries)} file(s) into {args.root}")
    return 0


def _short_hash(path: Path) -> str:
    import hashlib
    return hashlib.sha256(path.read_bytes()).hexdigest()[:16]


if __name__ == "__main__":
    sys.exit(main())
