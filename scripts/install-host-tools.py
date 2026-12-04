#!/usr/bin/env python3
"""Install the pinned Linux x64 HOST TEST SDK with official SHA-512 verification."""
import argparse
import hashlib
import json
import platform
import subprocess
import tarfile
import tempfile
import urllib.request
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--destination", type=Path,
                        default=Path(__file__).resolve().parents[1] / ".tools" / "dotnet")
    args = parser.parse_args()
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        parser.error("This installer supports Linux x64 host tests only, not Windows/ARM app builds.")
    info = json.loads(Path(__file__).with_name("host-sdk.json").read_text())
    destination = args.destination.resolve()
    if destination.exists() and any(destination.iterdir()):
        dotnet = destination / "dotnet"
        if dotnet.is_file():
            sdks = subprocess.check_output([str(dotnet), "--list-sdks"], text=True)
            if any(line.startswith(info["version"] + " ") for line in sdks.splitlines()):
                print("Reusing installed host SDK " + info["version"])
                return
        raise SystemExit("Destination is nonempty without the required SDK; choose an empty directory.")
    # Retain inherited proxy, TLS verification and trust configuration.
    with tempfile.TemporaryDirectory(prefix="netflixrt-sdk-") as temporary:
        archive = Path(temporary) / "sdk.tar.gz"
        digest = hashlib.sha512()
        with urllib.request.urlopen(info["url"], timeout=60) as response, archive.open("wb") as output:
            while chunk := response.read(1024 * 1024):
                digest.update(chunk)
                output.write(chunk)
        if digest.hexdigest() != info["sha512"]:
            raise SystemExit("SDK SHA-512 verification failed; no extraction performed.")
        destination.mkdir(parents=True, exist_ok=True)
        with tarfile.open(archive) as bundle:
            bundle.extractall(destination, filter="data")
    print("Installed verified host-only SDK " + info["version"])


if __name__ == "__main__":
    main()
