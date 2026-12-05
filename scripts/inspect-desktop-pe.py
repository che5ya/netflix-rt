#!/usr/bin/env python3
"""Validate this probe's actual PE headers/imports; never claim device execution."""
import argparse
import hashlib
import json
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parents[1]


def inspect(data, policy, manifest):
    def need(condition, message):
        if not condition:
            raise ValueError(message)

    def unpack(fmt, offset):
        need(0 <= offset <= len(data) - struct.calcsize(fmt), "Truncated PE field")
        return struct.unpack_from(fmt, data, offset)

    def u16(offset):
        return unpack("<H", offset)[0]

    def u32(offset):
        return unpack("<I", offset)[0]

    need(data[:2] == b"MZ", "Not an MZ executable")
    pe = u32(0x3C)
    need(data[pe:pe + 4] == b"PE\0\0", "Missing PE signature")
    need(u16(pe + 4) == 0x1C4, "Expected ARMNT / ARM32, not x86 or ARM64")
    count = u16(pe + 6)
    need(0 < count <= 96, "Invalid section count")
    optional_size = u16(pe + 20)
    flags = u16(pe + 22)
    need(flags & 2 and not flags & 0x2000, "Expected an EXE, not a DLL")
    optional = pe + 24
    need(optional_size >= 224 and u16(optional) == 0x10B, "Expected PE32")
    need(unpack("<HH", optional + 40) == (6, 3), "OS version must be 6.3")
    need(unpack("<HH", optional + 48) == (6, 3), "Subsystem version must be 6.3")
    need(u16(optional + 68) == 2, "Expected Windows GUI subsystem")
    dll_flags = u16(optional + 70)
    need(not dll_flags & 0x1000, "AppContainer is forbidden for the desktop target")
    need(dll_flags & 0x140 == 0x140, "ASLR and NX flags are required")
    need(u32(optional + 92) >= 16, "Missing PE data directories")
    sections = []
    for index in range(count):
        offset = optional + optional_size + index * 40
        virtual_size, address, size, raw = unpack("<IIII", offset + 8)
        need(raw + size <= len(data), "Truncated section")
        sections.append((address, size, raw, u32(offset + 36)))

    def rva(address, length=1):
        for start, size, raw, _flags in sections:
            delta = address - start
            if 0 <= delta and delta + length <= size:
                return raw + delta
        raise ValueError("RVA is outside file-backed sections")

    def string_at(address):
        offset = rva(address)
        end = data.find(b"\0", offset, min(offset + 512, len(data)))
        need(end >= offset, "Unterminated import name")
        rva(address, end - offset + 1)
        return data[offset:end].decode("ascii")

    def directory(index):
        return unpack("<II", optional + 96 + index * 8)

    entry = u32(optional + 16)
    need(entry & 1, "ARM entry point must select Thumb code")
    need(any(start <= (entry & ~1) < start + size and flags & 0x20000000
             for start, size, _raw, flags in sections), "Entry point must be executable")
    need(directory(14) == (0, 0), ".NET CLR dependency is forbidden")
    need(directory(13) == (0, 0), "Unexpected delayed imports")
    need(directory(9) == (0, 0), "Unexpected TLS runtime directory")
    need(directory(4) == (0, 0), "This unsigned probe must not claim a certificate")
    for index, label in [(2, "manifest resources"), (3, "ARM unwind metadata"), (5, "relocations")]:
        address, size = directory(index)
        need(address != 0 and size > 0, "Missing " + label)
        rva(address, size)
    need(manifest in data, "Expected manifest is not embedded")
    imports = {}
    address, size = directory(1)
    need(address != 0 and size >= 40, "Missing imports")
    table = rva(address, size)
    terminated = False
    for offset in range(table, table + size - 19, 20):
        lookup, timestamp, forwarder, name_rva, first = unpack("<IIIII", offset)
        if (lookup, timestamp, forwarder, name_rva, first) == (0, 0, 0, 0, 0):
            terminated = True
            break
        name = string_at(name_rva).lower()
        need(name in policy and name not in imports, "Unexpected/duplicate DLL: " + name)
        symbols = []
        for index in range(256):
            thunk = u32(rva((lookup or first) + index * 4, 4))
            if thunk == 0:
                break
            need(not thunk & 0x80000000, "Ordinal import cannot be audited by name")
            symbol = string_at(thunk + 2)
            need(symbol in policy[name], "Unexpected API: " + name + "!" + symbol)
            symbols.append(symbol)
        else:
            raise ValueError("Unterminated import thunk table")
        imports[name] = sorted(symbols)
    need(terminated, "Unterminated import descriptor table")
    need(set(imports) == set(policy), "Missing expected system DLL imports")
    return {
        "status": "DESKTOP_BINARY_STRUCTURE_VERIFIED",
        "machine": "ARMNT (0x01C4)", "format": "PE32 / Thumb-2", "subsystem": "Windows GUI",
        "os_version": "6.3", "subsystem_version": "6.3", "appcontainer": False,
        "clr": False, "crt_runtime_dependency": False, "aslr": True, "nx": True,
        "arm_unwind_metadata": True, "embedded_manifest": True, "signature": "UNSIGNED",
        "imports": imports, "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest(),
        "rt_desktop_launch": "NOT_RUN", "rt_media": "NOT_RUN", "rt_drm": "NOT_RUN",
        "netflix_playback": "NOT_RUN",
        "limit": "PE structure/import validation does not prove RT loader policy, API availability or execution."
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("exe", type=Path)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--media", action="store_true", help="Validate the clear MP4 playback diagnostic")
    group.add_argument("--pmp", action="store_true", help="Validate the protected media session diagnostic")
    group.add_argument("--playready", action="store_true", help="Validate the PlayReady source compatibility diagnostic")
    group.add_argument("--license", action="store_true", help="Validate the PlayReady test license diagnostic")
    args = parser.parse_args()
    if args.license:
        imports, manifest = "desktop-license-imports.json", "DesktopLicense/license.manifest"
    elif args.playready:
        imports, manifest = "desktop-playready-imports.json", "DesktopPlayReady/playready.manifest"
    elif args.pmp:
        imports, manifest = "desktop-pmp-imports.json", "DesktopPmp/pmp.manifest"
    elif args.media:
        imports, manifest = "desktop-media-imports.json", "DesktopMedia/media.manifest"
    else:
        imports, manifest = "desktop-imports.json", "DesktopProbe/probe.manifest"
    print(json.dumps(inspect(args.exe.read_bytes(),
        json.loads((ROOT / "scripts" / imports).read_text()),
        (ROOT / "samples" / manifest).read_bytes()), indent=2))
