# NetflixRT Agent Instructions

## Target and scope
- Target Windows RT 8.1, ARM32/ARMv7, first-generation Surface RT (Tegra 3, 2 GB RAM).
- Never change the target to Windows 10, ARM64, UWP-only APIs or modern .NET to simplify a build.
- User decision on 2026-12-05 overrides the original Store App proposal: ship a native ARM32 Windows desktop EXE for Windows RT 8.1, not APPX/AppContainer, UWP, ARM64 or an EXE merely extracted from an APPX. Do not restart the archived Store CI.
- Use native C/C++ and verified Windows 8.1 desktop APIs. The first new gate is a small desktop launch probe on the user's existing device; compilation alone does not prove it will launch. Do not change device signing, boot or OS policy.
- The existing C# 5/XAML app and Store-only PlayReady SDK research are historical references. Do not presume that their UI, SDK activation or protected-media path works from a desktop process. Desktop DRM feasibility is BLOCKED until independently demonstrated through an authorized path.
- First gate: authorized Microsoft test content on physical Surface RT. Netflix service code and product UI are gated by M4. No multi-service framework.
- No Kodi, browser engine, Python, Widevine or heavy framework in the shipped app. Python and modern .NET under tests/scripts are host tools only.

## Implementation
- Check API availability against Windows 8.1 SDK metadata and ARM build results. Archived samples establish historical use, not build verification.
- Keep pure logic separate from WinRT. Use small interfaces, asynchronous I/O, cancellation, bounded state and safe diagnostics.
- Add meaningful tests for pure logic and failure paths. Do not introduce speculative architecture.
- Preserve existing work. Use the existing isolated checkout; do not create a worktree unless asked.

## Access, licenses and data
- Use authorized authentication, licenses and protected media paths only. No bypasses, device impersonation or key extraction.
- Do not commit credentials, cookies, tokens, license challenges/responses, private signing keys, protected media or restricted SDK binaries.
- Log allowlisted stage/error identifiers and numeric error codes, never arbitrary exception text or URLs.
- Check upstream per-file licenses and SDK redistribution terms before copying. See NOTICE and docs/UPSTREAM_ANALYSIS.md.
- Do not create accounts, publish the repository, change its visibility or modify device/OS state without explicit authorization.

## Verification
- Separate SOURCE_REVIEWED, HOST_TESTED, ARM_BUILD_VERIFIED, RT_INSTALL_VERIFIED, RT_MEDIA_VERIFIED, RT_DRM_VERIFIED and NETFLIX_PLAYBACK_VERIFIED.
- Use PASS, FAIL, BLOCKED or NOT_RUN for each check. A host simulation never establishes device playback or DRM success.
- A documented LLVM/MinGW cross-build may produce the native desktop probe without installing Visual Studio. Pin the host toolchain, inspect the PE architecture/subsystem/AppContainer flag/imports, and do not pull in UCRT, .NET or Windows 10 APIs accidentally. No SDK calls or physical results may be fabricated.
- Record exact reference SHAs, commands, results, blockers and next gates. Run `bash scripts/test-host.sh` for host logic changes.
- Keep historical Store build evidence separate from the new desktop build and desktop launch evidence. Source output and packaged files must be named for their actual stage (for example DesktopProbe, not a working Netflix client).
