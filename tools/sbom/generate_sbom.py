#!/usr/bin/env python3
"""Blackbox — SBOM generation (CycloneDX 1.5).

Reads dependencies/DEPS_INVENTORY.yaml plus the Chromium pin from
PINNED_REVISIONS.md and emits sbom/cyclonedx.json. Fails (exit 1) if any
component lacks a license — the inventory is the gate, not a formality.
"""

from __future__ import annotations

import json
import sys
from datetime import datetime, timezone
from pathlib import Path

try:
    import yaml
except ImportError:  # pragma: no cover
    sys.exit("PyYAML required: pip install pyyaml")

REPO_ROOT = Path(__file__).resolve().parents[2]
INVENTORY = REPO_ROOT / "dependencies" / "DEPS_INVENTORY.yaml"
PINNED = REPO_ROOT / "PINNED_REVISIONS.md"
OUT = REPO_ROOT / "sbom" / "cyclonedx.json"


def read_pin(key: str) -> str:
    for line in PINNED.read_text(encoding="utf-8").splitlines():
        if line.startswith(f"- {key}: "):
            return line.removeprefix(f"- {key}: ").strip()
    sys.exit(f"FATAL: '{key}' not found in {PINNED}")


def main() -> int:
    inv = yaml.safe_load(INVENTORY.read_text(encoding="utf-8"))
    components = []
    problems = []

    for comp in inv.get("components", []):
        name = comp.get("name")
        if not name:
            problems.append("component without a name")
            continue
        license_field = comp.get("license")
        status = comp.get("license_status", "unknown")
        if not license_field:
            problems.append(f"{name}: missing license")
            continue

        version = "unversioned (planned)"
        if str(comp.get("stage", "")) == "active":
            if name == "chromium":
                version = f"{read_pin('chromium-tag')} @ {read_pin('chromium-sha')[:12]}"
            elif name == "rust-toolchain":
                version = read_pin("rust-toolchain")
            else:
                version = "bundled in pinned Chromium tree" if "bundled" in str(
                    comp.get("version_source", "")) else "host-provided"

        licenses = []
        for part in str(license_field).split(" or "):
            part = part.strip()
            if not part:
                continue
            lid = part.split()[0].strip(",")
            licenses.append({
                "license": {"name": lid if lid != "LicenseRef-Proprietary" else "Proprietary (Blackbox)"},
            })

        components.append({
            "type": "library" if comp.get("integration", "").startswith("as a") else "framework",
            "bom-ref": f"blackbox:dependency:{name}",
            "name": name,
            "version": version,
            "scope": "required" if comp.get("stage") == "active" else "optional",
            "licenses": licenses,
            "purl": f"pkg:generic/blackbox-dep/{name}",
            "externalReferences": [{"type": "distribution", "url": comp.get("origin", "")}]
            if comp.get("origin") else [],
            "properties": [
                {"name": "blackbox:license-status", "value": status},
                {"name": "blackbox:integration-stage", "value": str(comp.get("stage", "planned"))},
                {"name": "blackbox:proprietary-boundary", "value": str(
                    comp.get("proprietary_boundary", "n/a"))},
            ],
        })

    if problems:
        print("SBOM GATE FAILED:")
        for p in problems:
            print(f"  - {p}")
        return 1

    bom = {
        "bomFormat": "CycloneDX",
        "specVersion": "1.5",
        "serialNumber": f"urn:uuid:blackbox-{datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ')}",
        "version": 1,
        "metadata": {
            "timestamp": datetime.now(timezone.utc).isoformat(),
            "component": {
                "type": "application",
                "bom-ref": "blackbox:product",
                "name": "blackbox",
                "version": "0.1.0-alpha0",
            },
            "properties": [
                {"name": "blackbox:chromium-tag", "value": read_pin("chromium-tag")},
                {"name": "blackbox:chromium-sha", "value": read_pin("chromium-sha")},
            ],
        },
        "components": components,
    }

    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(json.dumps(bom, indent=2) + "\n", encoding="utf-8")
    print(f"SBOM written: {OUT} ({len(components)} components, all licensed)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
