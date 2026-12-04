# Legacy project reference

The Windows 8.1 project was added only after an actual installation verified MSBuild 12, v12 XAML C# targets, Windows 8.1 Windows.winmd, MakeAppx and SignTool.

- Installation: https://github.com/che5ya/NetflixRT/actions/runs/47293092162
- Evidence: `windows-toolchain-inspection.json`, status `BASE_TOOLS_VERIFIED`, installer exit 0, no reboot.
- Official reference repository: `microsoftarchive/msdn-code-gallery-microsoft`
- Revision: `21cb9b6bc0da3b234c5854ecac449cb3bd261f29`
- Reference directory: `Official Windows Platform Sample/Windows 8.1 Store app samples/99866-Windows 8.1 Store app samples/XAML media playback sample/C#`
- Inspected project and manifest: `BasicMediaPlayback.csproj`, `Package.appxmanifest`.

The matching official project establishes `AppContainerExe`, `TargetPlatformVersion=8.1`, Store project GUIDs, the v12 XAML targets import, XAML item types and manifest OS 6.3.0 structure. The previous rule's “project template” requirement is made explicit as inspection of this official project structure; no claim is made that a VS GUI template was launched. This repository's project, launch code and geometric assets are newly authored. No official sample framework code, images, SDK binaries or signing private keys are copied.

The app targets ARM explicitly and uses no Windows 10 references, modern .NET or PlayReady SDK dependency. The CI build must independently verify compiler success, package architecture, executable PE machine, OS prerequisites, dependencies and test signature before publishing a diagnostic artifact. Physical RT tests remain separate.
