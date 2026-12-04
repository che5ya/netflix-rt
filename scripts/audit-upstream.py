#!/usr/bin/env python3
"""Read pinned reference checkouts; print a license/dependency inventory, never run them."""
import argparse
import ast
import hashlib
import json
import re
import subprocess
from pathlib import Path
from xml.etree import ElementTree

REFERENCES = [
    ("CastagnaIT", "master", "7accc24cfbf2bf798c037996119e08e6334d64cb"),
    ("lekma", "master", "3c5767d364c4f7f2e00850e2f4411f7aafa432c9"),
    ("atrHusK", "master", "bf91b55089b06bd892eb6cd1457b3a87341fb5bf"),
    ("SchapplM", "htpc-fixes", "57b3d7abf8e4e7e9359408a8412f99ac5b10a81f"),
]
FILES = [
    "services/nfsession/session/" + name + ".py"
    for name in ("access", "cookie", "http_requests", "path_requests")
] + [
    "services/nfsession/msl/" + name + ".py"
    for name in ("msl_requests", "msl_request_builder", "default_crypto", "profiles",
                 "msl_handler", "converter", "events_handler")
] + ["services/http_server.py", "navigation/player.py", "globals.py"]


def audit(root):
    records = []
    for owner, branch, expected in REFERENCES:
        checkout = root / owner
        actual = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=checkout, text=True).strip()
        if actual != expected:
            raise ValueError("Reference revision mismatch: " + owner)
        if subprocess.check_output(["git", "status", "--porcelain"], cwd=checkout):
            raise ValueError("Reference checkout has local changes: " + owner)
        addon = ElementTree.parse(checkout / "addon.xml").getroot()
        files = []
        for name in FILES:
            path = "resources/lib/" + name
            data = (checkout / path).read_bytes()
            source = data.decode("utf-8")
            tree = ast.parse(source)
            imports = set()
            for node in ast.walk(tree):
                if isinstance(node, ast.Import):
                    imports.update(alias.name for alias in node.names)
                elif isinstance(node, ast.ImportFrom):
                    imports.add("." * node.level + (node.module or ""))
            files.append({"path": path, "sha256": hashlib.sha256(data).hexdigest(),
                          "spdx": re.findall(r"SPDX-License-Identifier:\s*([^\r\n]+)", source),
                          "imports": sorted(imports)})
        records.append({"repository": owner + "/plugin.video.netflix", "branch_observed": branch,
                        "commit": actual, "addon_version": addon.attrib["version"],
                        "dependencies": [node.attrib for node in addon.findall("./requires/import")],
                        "license_files": sorted(str(p.relative_to(checkout)) for p in checkout.rglob("*")
                                                if p.is_file() and (p.name == "LICENSE.md" or "LICENSES" in p.parts)),
                        "reviewed_files": files})
    return {"schema_version": 1, "observed_date_kst": "2026-12-04", "references": records}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="parent directory containing owner-named reference checkouts")
    args = parser.parse_args()
    print(json.dumps(audit(args.root), indent=2, ensure_ascii=False))
