# Windows 8.1 / ARM32 only. The signing private key stays in this disposable runner.
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$evidence = Join-Path $root 'artifacts\arm-build'
$deliverable = Join-Path $root 'artifacts\arm-appx'
$work = Join-Path $env:RUNNER_TEMP ('netflixrt-arm-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $evidence, $deliverable, $work | Out-Null
$report = [ordered]@{
    schema_version = 1; source_commit = $env:GITHUB_SHA; run_id = $env:GITHUB_RUN_ID
    status = 'BLOCKED'; stage = 'preflight'; target = 'Windows RT 8.1 / ARM32'
    rt_install = 'NOT_RUN'; rt_media = 'NOT_RUN'; rt_drm = 'NOT_RUN'; netflix_playback = 'NOT_RUN'
}
$certificate = $null
$trustedCertificate = $null
function Save-BuildProgress([string]$Stage) {
    $report.stage = $Stage
    $report.last_update_utc = [DateTime]::UtcNow.ToString('o')
    $report | ConvertTo-Json -Depth 8 | Set-Content (Join-Path $evidence 'report.json') -Encoding utf8
    Write-Host ('Build stage: ' + $Stage)
}
try {
    Save-BuildProgress 'preflight'
    $toolsReport = Get-Content (Join-Path $root 'artifacts\toolchain\report.json') -Raw | ConvertFrom-Json
    if ($toolsReport.status -ne 'BASE_TOOLS_VERIFIED') { throw 'Verified legacy tools are required.' }
    $pf = ${env:ProgramFiles(x86)}
    $msbuild = Join-Path $pf 'MSBuild\12.0\Bin\MSBuild.exe'
    $kit = Join-Path $pf 'Windows Kits\8.1\bin\x86'
    $makeappx = Join-Path $kit 'makeappx.exe'
    $signtool = Join-Path $kit 'signtool.exe'
    $report.msbuild_version = (Get-Item $msbuild).VersionInfo.FileVersion
    $report.makeappx_version = (Get-Item $makeappx).VersionInfo.FileVersion
    $report.signtool_version = (Get-Item $signtool).VersionInfo.FileVersion

    $report.status = 'IN_PROGRESS'
    Save-BuildProgress 'compile-and-package'
    $packages = Join-Path $work 'packages'
    $project = Join-Path $root 'samples\PlayReadyPoC\NetflixRT.Poc.Sample.csproj'
    $log = Join-Path $evidence 'msbuild.log'
    & $msbuild $project /nologo /t:Rebuild /p:Configuration=Release /p:Platform=ARM /p:VisualStudioVersion=12.0 /p:AppxPackage=true /p:AppxPackageSigningEnabled=false /p:AppxBundle=Never /p:GenerateAppxPackageOnBuild=true ('/p:AppxPackageDir=' + $packages + '\') /m:2 /nr:false /verbosity:minimal 2>&1 |
        Tee-Object -FilePath $log
    $report.msbuild_exit = $LASTEXITCODE
    $report.compiler_diagnostics = @(Select-String -Path $log -Pattern ': (error|warning) |error [A-Z]+[0-9]+' |
        Select-Object -First 20 | ForEach-Object { $_.Line.Replace($root, '[repo]') })
    if ($report.msbuild_exit -ne 0) { throw 'Legacy ARM compilation failed.' }
    $appxs = @(Get-ChildItem $packages -Recurse -Filter '*.appx' | Where-Object { $_.FullName -notmatch '[\\/]Dependencies[\\/]' })
    if ($appxs.Count -ne 1) { throw 'Expected exactly one application APPX.' }
    $package = Join-Path $deliverable 'NetflixRT.MediaPoC_1.0.0.0_ARM.appx'
    Copy-Item -LiteralPath $appxs[0].FullName -Destination $package

    Save-BuildProgress 'inspect-package'
    $unpacked = Join-Path $work 'unpacked'
    & $makeappx unpack /p $package /d $unpacked /o 2>&1 | Out-File (Join-Path $evidence 'makeappx.log') -Encoding utf8
    $report.makeappx_exit = $LASTEXITCODE
    if ($report.makeappx_exit -ne 0) { throw 'Windows 8.1 MakeAppx inspection failed.' }
    [xml]$manifest = Get-Content (Join-Path $unpacked 'AppxManifest.xml') -Raw
    $report.identity = [ordered]@{
        name = [string]$manifest.Package.Identity.Name
        publisher = [string]$manifest.Package.Identity.Publisher
        architecture = [string]$manifest.Package.Identity.ProcessorArchitecture
        version = [string]$manifest.Package.Identity.Version
        os_min = [string]$manifest.Package.Prerequisites.OSMinVersion
        os_max_tested = [string]$manifest.Package.Prerequisites.OSMaxVersionTested
    }
    if ($report.identity.architecture -ne 'arm' -or $report.identity.os_min -ne '6.3.0' -or $report.identity.publisher -ne 'CN=NetflixRT.LocalTest') {
        throw 'Unexpected package architecture, OS version or publisher.'
    }
    $report.dependencies = @($manifest.Package.Dependencies.PackageDependency | Where-Object { $_ } | ForEach-Object {
        [ordered]@{ name = [string]$_.Name; min_version = [string]$_.MinVersion; publisher = [string]$_.Publisher }
    })
    if ($report.dependencies.Count -ne 0) { throw 'Unexpected framework dependency; do not deliver an incomplete package.' }
    $exe = Join-Path $unpacked 'NetflixRT.Poc.Sample.exe'
    $stream = [IO.File]::OpenRead($exe)
    $reader = New-Object IO.BinaryReader($stream)
    try {
        if ($reader.ReadUInt16() -ne 0x5A4D) { throw 'Missing MZ header.' }
        $stream.Position = 0x3C
        $pe = $reader.ReadInt32()
        $stream.Position = $pe
        if ($reader.ReadUInt32() -ne 0x00004550) { throw 'Missing PE header.' }
        $machine = $reader.ReadUInt16()
        $report.pe_machine = ('0x{0:X4}' -f $machine)
        if ($machine -ne 0x01C4) { throw 'Executable is not ARMNT.' }
    } finally { $reader.Dispose(); $stream.Dispose() }
    Copy-Item (Join-Path $unpacked 'AppxManifest.xml') (Join-Path $evidence 'AppxManifest.xml')

    Save-BuildProgress 'create-test-certificate'
    $certificate = New-SelfSignedCertificate -Type CodeSigningCert -Subject 'CN=NetflixRT.LocalTest' -CertStoreLocation 'Cert:\CurrentUser\My' -KeyAlgorithm RSA -KeyLength 2048 -HashAlgorithm SHA256 -KeyExportPolicy NonExportable -KeySpec Signature -Provider 'Microsoft Enhanced RSA and AES Cryptographic Provider' -NotAfter (Get-Date).AddYears(1)
    $cer = Join-Path $deliverable 'NetflixRT.LocalTest.cer'
    Export-Certificate -Cert $certificate -FilePath $cer -Type CERT | Out-Null
    Save-BuildProgress 'sign-package'
    & $signtool sign /fd SHA256 /s My /sha1 $certificate.Thumbprint $package 2>&1 | Out-File (Join-Path $evidence 'sign.log') -Encoding utf8
    $report.sign_exit = $LASTEXITCODE
    if ($report.sign_exit -ne 0) { throw 'Windows 8.1 SignTool signing failed.' }
    Save-BuildProgress 'trust-test-certificate-in-disposable-runner'
    # The elevated disposable runner permits a silent machine-store import.
    # CurrentUser\Root may display a trust confirmation that unattended CI cannot answer.
    # Never run this CI-only trust operation on the user's device.
    $trustedCertificate = Import-Certificate -FilePath $cer -CertStoreLocation 'Cert:\LocalMachine\Root'
    Save-BuildProgress 'verify-test-signature'
    & $signtool verify /pa /v $package 2>&1 | Out-File (Join-Path $evidence 'verify.log') -Encoding utf8
    $report.verify_exit = $LASTEXITCODE
    if ($report.verify_exit -ne 0) { throw 'Windows 8.1 SignTool verification failed.' }
    $report.certificate = [ordered]@{
        subject = $certificate.Subject; thumbprint = $certificate.Thumbprint
        not_before_utc = $certificate.NotBefore.ToUniversalTime().ToString('o')
        not_after_utc = $certificate.NotAfter.ToUniversalTime().ToString('o')
        trust = 'Self-signed development certificate; trusted only in disposable CI for verification'
        private_key_exported = $false
    }
    $report.package_sha256 = (Get-FileHash $package -Algorithm SHA256).Hash.ToLowerInvariant()
    $report.certificate_sha256 = (Get-FileHash $cer -Algorithm SHA256).Hash.ToLowerInvariant()
    $report.package_bytes = (Get-Item $package).Length
    Save-BuildProgress 'write-deliverable'
    Copy-Item (Join-Path $root 'docs\RT_QUICKSTART.md') (Join-Path $deliverable 'README.md')
    Copy-Item (Join-Path $root 'docs\research\clear-fixture.json') $deliverable
    @(($report.package_sha256 + '  ' + (Split-Path $package -Leaf)), ($report.certificate_sha256 + '  ' + (Split-Path $cer -Leaf))) |
        Set-Content (Join-Path $deliverable 'SHA256SUMS.txt') -Encoding ascii
    $report.stage = 'complete'
    $report.status = 'ARM_BUILD_VERIFIED'
} catch {
    if ($report.status -eq 'IN_PROGRESS') { $report.status = 'FAIL' }
    $report.error_type = $_.Exception.GetType().FullName
    $report.error_hresult = ('0x{0:X8}' -f $_.Exception.HResult)
    # Messages here are our fixed build errors or tool paths; report no environment/secrets.
} finally {
    if ($trustedCertificate) { Remove-Item ('Cert:\LocalMachine\Root\' + $trustedCertificate.Thumbprint) -ErrorAction SilentlyContinue }
    if ($certificate) { Remove-Item ('Cert:\CurrentUser\My\' + $certificate.Thumbprint) -DeleteKey -ErrorAction SilentlyContinue }
    $report | ConvertTo-Json -Depth 8 | Set-Content (Join-Path $evidence 'report.json') -Encoding utf8
    if ($report.status -eq 'ARM_BUILD_VERIFIED') { Copy-Item (Join-Path $evidence 'report.json') $deliverable }
    $json = $report | ConvertTo-Json -Depth 8 -Compress
    $size = 2800
    $parts = [int][Math]::Ceiling($json.Length / [double]$size)
    for ($part = 0; $part -lt $parts; $part++) {
        $offset = $part * $size
        $chunk = $json.Substring($offset, [Math]::Min($size, $json.Length - $offset))
        $chunk = $chunk.Replace('%', '%25').Replace("`r", '%0D').Replace("`n", '%0A')
        Write-Host ('::notice title=ARM build {0:D3}/{1:D3}::{2}' -f ($part + 1), $parts, $chunk)
    }
    @('# ARM media diagnostic build', ('Status: **' + $report.status + '**'), ('Last stage: ' + $report.stage),
        'Device installation/media/DRM/Netflix: NOT_RUN. Test signing is not device sideload authorization.') |
        Out-File $env:GITHUB_STEP_SUMMARY -Append -Encoding utf8
}
if ($report.status -ne 'ARM_BUILD_VERIFIED') { exit 2 }
