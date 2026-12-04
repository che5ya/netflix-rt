#!/usr/bin/env python3
"""Create original geometric diagnostic-app assets; no third-party artwork."""
from pathlib import Path
import struct
import zlib


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def png(width, height):
    rows = bytearray()
    size = min(width, height) * 0.5
    left, top = (width - size) / 2, (height - size) / 2
    for y in range(height):
        rows.append(0)
        for x in range(width):
            dx, dy = (x - left) / size, (y - top) / size
            inside = 0.0 <= dx <= 1.0 and abs(dy - 0.5) <= (1.0 - dx) * 0.5
            rows.extend((82, 190, 211) if inside else (21, 21, 21))
    header = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b"")


if __name__ == "__main__":
    destination = Path(__file__).resolve().parents[1] / "samples/PlayReadyPoC/Assets"
    destination.mkdir(parents=True, exist_ok=True)
    for name, size in {"Logo": (150, 150), "SmallLogo": (30, 30), "StoreLogo": (50, 50), "SplashScreen": (620, 300)}.items():
        (destination / (name + ".png")).write_bytes(png(*size))
