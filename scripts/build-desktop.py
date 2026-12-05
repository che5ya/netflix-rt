#!/usr/bin/env python3
"""Build and validate a native ARM32 Windows RT diagnostic on Linux."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--media", action="store_const", dest="target", const="Media", help="Build the clear MP4 playback diagnostic")
    group.add_argument("--pmp", action="store_const", dest="target", const="Pmp", help="Build the protected media session diagnostic")
    group.add_argument("--pmp-topology", action="store_const", dest="target", const="PmpTopology", help="Build the protected video topology diagnostic")
    group.add_argument("--playready", action="store_const", dest="target", const="PlayReady", help="Build the PlayReady source compatibility diagnostic")
    group.add_argument("--license", action="store_const", dest="target", const="License", help="Build the Microsoft PlayReady test license diagnostic")
    parser.set_defaults(target="Probe")
    args = parser.parse_args()
    suffix = args.target
    resource = "pmp-topology" if suffix == "PmpTopology" else suffix.lower()
    config = json.loads((ROOT / "scripts/desktop-toolchain.json").read_text())
    toolchain = Path(os.environ.get("NETFLIXRT_LLVM_ROOT", ROOT / ".tools" / config["archive_root"]))
    marker = toolchain / ".netflixrt-verified-sha256"
    if not marker.exists() or marker.read_text().strip() != config["sha256"]:
        raise SystemExit("Run install-desktop-tools.py first; the pinned compiler must be verified.")
    tools = toolchain / "bin"
    libraries = toolchain / "armv7-w64-mingw32/lib"
    output = ROOT / f"artifacts/desktop-{resource}"
    objects = output / "build"
    package = output / "package"
    objects.mkdir(parents=True, exist_ok=True)
    package.mkdir(parents=True, exist_ok=True)
    source = ROOT / f"samples/Desktop{suffix}"
    policy_name = "desktop-imports.json" if suffix == "Probe" else f"desktop-{resource}-imports.json"
    policy = ROOT / "scripts" / policy_name
    rc = source / f"{resource}.rc"
    manifest = source / f"{resource}.manifest"
    resource_object = objects / f"{resource}.res.obj"
    quickstart = ROOT / "docs" / {"Probe": "DESKTOP_QUICKSTART.md", "Media": "DESKTOP_MEDIA_TEST.md",
                                   "Pmp": "DESKTOP_PMP_TEST.md", "PlayReady": "DESKTOP_PLAYREADY_TEST.md",
                                   "License": "DESKTOP_LICENSE_TEST.md",
                                   "PmpTopology": "DESKTOP_PMP_TOPOLOGY_TEST.md"}[suffix]
    library_names = {"Probe": ("kernel32", "user32", "gdi32"),
                     "Media": ("kernel32", "user32", "gdi32", "ole32", "comdlg32", "uuid"),
                     "Pmp": ("kernel32", "user32", "ole32"),
                     "PmpTopology": ("kernel32", "user32", "ole32", "comdlg32", "mfuuid", "uuid", "crypt32", "winhttp"),
                     "PlayReady": ("kernel32", "user32", "ole32", "oleaut32", "comdlg32", "mfuuid"),
                     "License": ("kernel32", "user32", "ole32", "oleaut32", "comdlg32", "mfuuid", "uuid",
                                 "shell32", "crypt32", "winhttp")}[suffix]
    import_libraries = [libraries / f"lib{name}.a" for name in library_names]

    def run(arguments):
        subprocess.run([str(arg) for arg in arguments], cwd=ROOT, check=True, timeout=120)

    run([tools / "armv7-w64-mingw32-clang", "-std=c11", "-Os", "-Wall", "-Wextra", "-Werror",
         "-ffreestanding", "-fno-builtin", "-funwind-tables", "-mthumb", "-march=armv7-a",
         "-mfpu=vfpv3-d16", "-mfloat-abi=hard", "-c", source / "main.c", "-o", objects / "main.obj"])
    run([tools / "armv7-w64-mingw32-windres", "-I", source, "-i", rc, "-o", resource_object, "-O", "coff"])
    exe = package / f"NetflixRT.Desktop{suffix}.exe"
    run([tools / "lld-link", "/machine:arm", "/subsystem:windows,6.3", "/osversion:6.3",
         f"/entry:{suffix}Entry", "/nodefaultlib", "/dynamicbase", "/nxcompat", "/appcontainer:no",
         "/manifest:no", "/timestamp:0", "/out:" + str(exe), objects / "main.obj", resource_object, *import_libraries])
    inspect = runpy.run_path(str(ROOT / "scripts/inspect-desktop-pe.py"))["inspect"]
    report = inspect(exe.read_bytes(), json.loads(policy.read_text()), manifest.read_bytes())
    report["toolchain"] = config
    report["source_commit"] = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    report["source_dirty"] = bool(subprocess.check_output(["git", "status", "--porcelain"], cwd=ROOT, text=True).strip())
    shared = [ROOT / "samples/shared" / name
              for name in ("content_protection.h", "protected_fixture.h", "verified_download.h", "tears_video_fixture.h")]
    source_headers = sorted(source.glob("*.h")) + (shared if suffix in ("License", "PmpTopology") else [])
    report["source_sha256"] = {str(path.relative_to(ROOT)): hashlib.sha256(path.read_bytes()).hexdigest()
        for path in [source / "main.c", *source_headers, rc, manifest, ROOT / "scripts/build-desktop.py",
                     ROOT / "scripts/inspect-desktop-pe.py", policy]}
    (package / "build-report.json").write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n")
    shutil.copyfile(quickstart, package / "README.md")
    shutil.copyfile(ROOT / "docs/licenses/COPYING.MinGW-w64-runtime.txt", package / "COPYING.MinGW-w64-runtime.txt")
    names = [exe.name, "build-report.json", "README.md", "COPYING.MinGW-w64-runtime.txt"]
    (package / "SHA256SUMS.txt").write_text("".join(hashlib.sha256((package / name).read_bytes()).hexdigest()
        + "  " + name + "\n" for name in names), encoding="ascii")
    archive = output / f"NetflixRT-Desktop{suffix}-ARM32.zip"
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as bundle:
        for name in names + ["SHA256SUMS.txt"]:
            bundle.write(package / name, name)
    with zipfile.ZipFile(archive) as bundle:
        if bundle.testzip() is not None or set(bundle.namelist()) != set(names + ["SHA256SUMS.txt"]):
            raise SystemExit("Deliverable ZIP validation failed.")
        assert bundle.read(exe.name) == exe.read_bytes()
    (archive.with_suffix(".zip.sha256")).write_text(hashlib.sha256(archive.read_bytes()).hexdigest() + "  " + archive.name + "\n")
    print(json.dumps({key: report[key] for key in ["status", "machine", "os_version", "appcontainer", "bytes", "sha256", "rt_desktop_launch"]}, indent=2))
    print(archive)


if __name__ == "__main__":
    main()
