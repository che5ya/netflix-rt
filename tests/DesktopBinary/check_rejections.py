#!/usr/bin/env python3
"""Regression gate for the exact wrong-target artifacts reported by the user."""
import json
from pathlib import Path
import runpy
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
inspect = runpy.run_path(str(ROOT / "scripts/inspect-desktop-pe.py"))["inspect"]
if "--pmp-topology" in sys.argv:
    sys.argv.remove("--pmp-topology")
    POLICY = json.loads((ROOT / "scripts/desktop-pmp-topology-imports.json").read_text())
    MANIFEST = (ROOT / "samples/DesktopPmpTopology/pmp-topology.manifest").read_bytes()
    EXE = ROOT / "artifacts/desktop-pmp-topology/package/NetflixRT.DesktopPmpTopology.exe"
elif "--license" in sys.argv:
    sys.argv.remove("--license")
    POLICY = json.loads((ROOT / "scripts/desktop-license-imports.json").read_text())
    MANIFEST = (ROOT / "samples/DesktopLicense/license.manifest").read_bytes()
    EXE = ROOT / "artifacts/desktop-license/package/NetflixRT.DesktopLicense.exe"
elif "--playready" in sys.argv:
    sys.argv.remove("--playready")
    POLICY = json.loads((ROOT / "scripts/desktop-playready-imports.json").read_text())
    MANIFEST = (ROOT / "samples/DesktopPlayReady/playready.manifest").read_bytes()
    EXE = ROOT / "artifacts/desktop-playready/package/NetflixRT.DesktopPlayReady.exe"
elif "--pmp" in sys.argv:
    sys.argv.remove("--pmp")
    POLICY = json.loads((ROOT / "scripts/desktop-pmp-imports.json").read_text())
    MANIFEST = (ROOT / "samples/DesktopPmp/pmp.manifest").read_bytes()
    EXE = ROOT / "artifacts/desktop-pmp/package/NetflixRT.DesktopPmp.exe"
elif "--media" in sys.argv:
    sys.argv.remove("--media")
    POLICY = json.loads((ROOT / "scripts/desktop-media-imports.json").read_text())
    MANIFEST = (ROOT / "samples/DesktopMedia/media.manifest").read_bytes()
    EXE = ROOT / "artifacts/desktop-media/package/NetflixRT.DesktopMedia.exe"
else:
    POLICY = json.loads((ROOT / "scripts/desktop-imports.json").read_text())
    MANIFEST = (ROOT / "samples/DesktopProbe/probe.manifest").read_bytes()
    EXE = ROOT / "artifacts/desktop-probe/package/NetflixRT.DesktopProbe.exe"


class WrongTargetArtifactTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.original = EXE.read_bytes()
        cls.pe = struct.unpack_from("<I", cls.original, 0x3C)[0]
        cls.optional = cls.pe + 24

    def reject_change(self, offset, fmt, value, message):
        changed = bytearray(self.original)
        struct.pack_into(fmt, changed, offset, value)
        with self.assertRaisesRegex(ValueError, message):
            inspect(changed, POLICY, MANIFEST)

    def test_real_native_arm32_probe_passes(self):
        report = inspect(self.original, POLICY, MANIFEST)
        self.assertEqual(report["status"], "DESKTOP_BINARY_STRUCTURE_VERIFIED")
        self.assertEqual(report["rt_desktop_launch"], "NOT_RUN")

    def test_arm64_is_rejected(self):
        self.reject_change(self.pe + 4, "<H", 0xAA64, "ARMNT")

    def test_store_appcontainer_is_rejected(self):
        flags = struct.unpack_from("<H", self.original, self.optional + 70)[0]
        self.reject_change(self.optional + 70, "<H", flags | 0x1000, "AppContainer")

    def test_windows_10_subsystem_is_rejected(self):
        self.reject_change(self.optional + 48, "<H", 10, "Subsystem version")

    def test_managed_executable_is_rejected(self):
        self.reject_change(self.optional + 96 + 14 * 8, "<I", 0x2000, "CLR")

    def test_unexpected_ucrt_import_is_rejected(self):
        changed = self.original.replace(b"KERNEL32.dll\0", b"ucrtbase.dll\0")
        self.assertNotEqual(changed, self.original)
        with self.assertRaisesRegex(ValueError, "Unexpected/duplicate DLL"):
            inspect(changed, POLICY, MANIFEST)


if __name__ == "__main__":
    unittest.main(verbosity=2)
