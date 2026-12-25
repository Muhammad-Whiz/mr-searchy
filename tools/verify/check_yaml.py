#!/usr/bin/env python3
"""Blackbox — YAML sanity gate.

Parses every .yml/.yaml file in the repository (skips tool/fixture internals
that are intentionally not YAML) and fails on the first parse error. Workflows
that GitHub Actions would silently reject are caught here, on every runner.
"""

from __future__ import annotations

import sys
from pathlib import Path

try:
    import yaml
except ImportError:  # pragma: no cover
    sys.exit("PyYAML required: pip install pyyaml")

SKIP_PARTS = {"target", "node_modules", ".git", "__pycache__", "fixtures"}


def main() -> int:
    repo_root = Path(__file__).resolve().parents[2]
    failures = 0
    checked = 0
    for path in sorted(repo_root.rglob("*.y*ml")):
        if any(part in SKIP_PARTS for part in path.parts):
            continue
        try:
            with path.open("r", encoding="utf-8") as fh:
                yaml.safe_load(fh)
            checked += 1
            print(f"yaml ok: {path.relative_to(repo_root)}")
        except yaml.YAMLError as exc:
            failures += 1
            print(f"yaml FAIL: {path.relative_to(repo_root)}: {exc}")
    print(f"yaml: {checked} checked, {failures} failed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
