# Native ARM32 desktop probe

`main.c` is a freestanding C/Win32 application, built for Windows RT 8.1 / ARMNT. It uses a native entry point, UTF-16 window APIs, Thumb-2, ARM unwind metadata and a Win32 manifest. It does not reference the C# project, AppContainer, UWP, .NET or any CRT runtime.

It displays a desktop window and optionally loads four OS media DLLs **from System32 only** to check documented exports. It does not initialize DRM, play media, install packages, collect credentials or change device policy. Existence of an export proves only that observation.

Build: `python3 scripts/install-desktop-tools.py` then `python3 scripts/build-desktop.py` from the repository root. The compiler is a pinned Linux host dependency; none of its runtime DLLs are distributed with the probe.

The resulting EXE is unsigned. Its successful loading on the user's existing RT environment remains a separate device test. See [device instructions](../../docs/DESKTOP_QUICKSTART.md) and [binary validation](../../scripts/inspect-desktop-pe.py).
