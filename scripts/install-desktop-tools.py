#!/usr/bin/env python3
"""Install the pinned Linux x64 cross compiler in a user-owned directory."""
import argparse
import hashlib
import json
from pathlib import Path
import platform
import tarfile
import tempfile
import urllib.request

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--destination", type=Path, default=ROOT / ".tools")
    args = parser.parse_args()
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        raise SystemExit("This pinned compiler runs on Linux x64 only.")
    config = json.loads((ROOT / "scripts/desktop-toolchain.json").read_text())
    destination = args.destination.resolve()
    installed = destination / config["archive_root"]
    marker = installed / ".netflixrt-verified-sha256"
    if marker.exists() and marker.read_text().strip() == config["sha256"]:
        if (installed / "bin/armv7-w64-mingw32-clang").is_file():
            print(installed)
            return
    destination.mkdir(parents=True, exist_ok=True)
    if installed.exists():
        raise SystemExit("Unverified existing toolchain directory: preserve it and choose a new destination.")
    with tempfile.TemporaryDirectory(prefix="netflixrt-llvm-", dir=destination) as temporary:
        archive = Path(temporary) / "toolchain.tar.xz"
        digest = hashlib.sha256()
        total = 0
        with urllib.request.urlopen(config["url"], timeout=120) as source, archive.open("wb") as target:
            while block := source.read(1024 * 1024):
                total += len(block)
                if total > config["bytes"]:
                    raise SystemExit("Unexpected archive size.")
                digest.update(block)
                target.write(block)
        if total != config["bytes"] or digest.hexdigest() != config["sha256"]:
            raise SystemExit("Compiler archive digest/size mismatch; nothing executed.")
        with tarfile.open(archive, "r:xz") as bundle:
            if any(Path(member.name).parts[0] != config["archive_root"] for member in bundle.getmembers()):
                raise SystemExit("Unexpected archive root.")
            bundle.extractall(destination, filter="data")
    marker.write_text(config["sha256"] + "\n")
    print(installed)


if __name__ == "__main__":
    main()
