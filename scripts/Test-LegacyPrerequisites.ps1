# Read-only inventory. Does not install SDKs, change execution policy or trust certificates.
# Run with Windows PowerShell 3+ on the user's Windows x64 build PC.
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$checks = @()
function Add-Check([string]$Name, [bool]$Present, [string]$Detail) {
    $script:checks += [pscustomobject]@{ name = $Name; present = $Present; detail = $Detail }
}

if ([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT) {
    Write-Output 'BLOCKED: Windows x64 build host required; no changes made.'
    exit 2
}
Add-Check 'Windows x64' ([Environment]::Is64BitOperatingSystem) ([Environment]::OSVersion.Version.ToString())
$pf = ${env:ProgramFiles(x86)}
if ([string]::IsNullOrEmpty($pf)) { $pf = $env:ProgramFiles }
$msbuild = Join-Path $pf 'MSBuild\12.0\Bin\MSBuild.exe'
$targets = Join-Path $pf 'MSBuild\Microsoft\WindowsXaml\v12.0\Microsoft.Windows.UI.Xaml.CSharp.targets'
$winmd = Join-Path $pf 'Windows Kits\8.1\References\CommonConfiguration\Neutral\Windows.winmd'
$makeappx = Join-Path $pf 'Windows Kits\8.1\bin\x86\makeappx.exe'
$signtool = Join-Path $pf 'Windows Kits\8.1\bin\x86\signtool.exe'
Add-Check 'MSBuild 12.0' (Test-Path -LiteralPath $msbuild -PathType Leaf) 'Conventional VS 2013 path; verify version in VS developer prompt.'
Add-Check 'Windows 8.1 XAML C# targets' (Test-Path -LiteralPath $targets -PathType Leaf) 'Store App build targets, not UWP.'
Add-Check 'Windows 8.1 metadata' (Test-Path -LiteralPath $winmd -PathType Leaf) 'Windows.winmd; inspect actual installed API signatures.'
Add-Check 'MakeAppx 8.1' (Test-Path -LiteralPath $makeappx -PathType Leaf) 'x86 packaging host tool.'
Add-Check 'SignTool 8.1' (Test-Path -LiteralPath $signtool -PathType Leaf) 'Signing eligibility and device trust still need separate checks.'

$extensionRoot = Join-Path $pf 'Microsoft SDKs\Windows\v8.1\ExtensionSDKs'
$extensions = @()
if (Test-Path -LiteralPath $extensionRoot -PathType Container) {
    $extensions = @(Get-ChildItem -LiteralPath $extensionRoot -Filter SDKManifest.xml -Recurse |
        Where-Object { $_.FullName -match 'PlayReady|Smooth' } |
        ForEach-Object {
            [pscustomobject]@{ sdk = $_.Directory.Parent.Name; version = $_.Directory.Name }
        })
}
$checks | ConvertTo-Json -Depth 3
Write-Output 'Extension SDK candidates (presence does not prove ARM support or licensing):'
ConvertTo-Json -InputObject $extensions -Depth 3
if (@($checks | Where-Object { -not $_.present }).Count -gt 0) {
    Write-Output 'BLOCKED: missing build prerequisites; see docs/BUILD_GUIDE.md. No changes made.'
    exit 2
}
Write-Output 'BASE_TOOLS_PRESENT: inspect SDKManifest/ARM files, EULA, template and signing before building. ARM_BUILD_VERIFIED remains NOT_RUN.'
exit 0
