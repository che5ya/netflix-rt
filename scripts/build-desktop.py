#!/usr/bin/env python3
"""Build and validate a native ARM32 desktop probe on Linux; no Windows VM."""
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
    config = json.loads((ROOT / "scripts/desktop-toolchain.json").read_text())
    toolchain = Path(os.environ.get("NETFLIXRT_LLVM_ROOT", ROOT / ".tools" / config["archive_root"]))
    marker = toolchain / ".netflixrt-verified-sha256"
    if not marker.exists() or marker.read_text().strip() != config["sha256"]:
        raise SystemExit("Run install-desktop-tools.py first; the pinned compiler must be verified.")
    tools = toolchain / "bin"
    libraries = toolchain / "armv7-w64-mingw32/lib"
    output = ROOT / "artifacts/desktop-probe"
    objects = output / "build"
    package = output / "package"
    objects.mkdir(parents=True, exist_ok=True)
    package.mkdir(parents=True, exist_ok=True)
    source = ROOT / "samples/DesktopProbe"

    def run(arguments):
        subprocess.run([str(arg) for arg in arguments], cwd=ROOT, check=True, timeout=120)

    run([tools / "armv7-w64-mingw32-clang", "-std=c11", "-Os", "-Wall", "-Wextra", "-Werror",
         "-ffreestanding", "-fno-builtin", "-funwind-tables", "-mthumb", "-march=armv7-a",
         "-mfpu=vfpv3-d16", "-mfloat-abi=hard", "-c", source / "main.c", "-o", objects / "main.obj"])
    run([tools / "armv7-w64-mingw32-windres", "-I", source, "-i", source / "probe.rc",
         "-o", objects / "probe.res.obj", "-O", "coff"])
    exe = package / "NetflixRT.DesktopProbe.exe"
    run([tools / "lld-link", "/machine:arm", "/subsystem:windows,6.3", "/osversion:6.3",
         "/entry:ProbeEntry", "/nodefaultlib", "/dynamicbase", "/nxcompat", "/appcontainer:no",
         "/manifest:no", "/timestamp:0", "/out:" + str(exe), objects / "main.obj", objects / "probe.res.obj",
         libraries / "libkernel32.a", libraries / "libuser32.a", libraries / "libgdi32.a"])
    inspect = runpy.run_path(str(ROOT / "scripts/inspect-desktop-pe.py"))["inspect"]
    report = inspect(exe.read_bytes(), json.loads((ROOT / "scripts/desktop-imports.json").read_text()),
                     (source / "probe.manifest").read_bytes())
    report["toolchain"] = config
    report["source_commit"] = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    report["source_dirty"] = bool(subprocess.check_output(["git", "status", "--porcelain"], cwd=ROOT, text=True).strip())
    report["source_sha256"] = {str(path.relative_to(ROOT)): hashlib.sha256(path.read_bytes()).hexdigest()
        for path in [source / "main.c", source / "probe.rc", source / "probe.manifest",
                     ROOT / "scripts/build-desktop.py", ROOT / "scripts/inspect-desktop-pe.py",
                     ROOT / "scripts/desktop-imports.json"]}
    (package / "build-report.json").write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n")
    shutil.copyfile(ROOT / "docs/DESKTOP_QUICKSTART.md", package / "README.md")
    shutil.copyfile(ROOT / "docs/licenses/COPYING.MinGW-w64-runtime.txt", package / "COPYING.MinGW-w64-runtime.txt")
    names = ["NetflixRT.DesktopProbe.exe", "build-report.json", "README.md", "COPYING.MinGW-w64-runtime.txt"]
    (package / "SHA256SUMS.txt").write_text("".join(hashlib.sha256((package / name).read_bytes()).hexdigest()
        + "  " + name + "\n" for name in names), encoding="ascii")
    archive = output / "NetflixRT-DesktopProbe-ARM32.zip"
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
