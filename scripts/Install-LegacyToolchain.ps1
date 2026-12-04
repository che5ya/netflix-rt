# Runs only in the disposable, authorized Windows CI job. No paid VM is provisioned.
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
# Inspect native exit codes ourselves, including a transient curl failure.
$PSNativeCommandUseErrorActionPreference = $false
$out = Join-Path $PSScriptRoot '..\artifacts\toolchain'
New-Item -ItemType Directory -Force -Path $out | Out-Null
$work = Join-Path $env:RUNNER_TEMP ('netflixrt-vs2013-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null
$report = [ordered]@{
    schema_version = 1; source_commit = $env:GITHUB_SHA
    status = 'BLOCKED'; stage = 'resources'; arm_build = 'NOT_RUN'
    media_source = 'https://download.microsoft.com/download/A/A/D/AAD1AA11-FF9A-4B3C-8601-054E89260B78/vs2013.5_ce_enu.iso'
    expected_sha256 = '7de2340d9570895451c5f5d9f2081db860a4f753e7596e31b2742390a6d0e6bc'
    checksum_reference = 'sous-chefs/visualstudio@adff1478de6f048af0f4119d94263b03f8bdcaad:attributes/vs2013.rb'
}
$iso = Join-Path $work 'vs2013.5_ce_enu.iso'
$mounted = $false
try {
    $drive = Get-PSDrive -Name ([IO.Path]::GetPathRoot($work).Substring(0, 1))
    $report.free_disk_gib = [Math]::Round($drive.Free / 1GB, 2)
    $report.memory_gib = [Math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB, 2)
    $report.processors = [Environment]::ProcessorCount
    if ($drive.Free -lt 15GB) { throw 'Insufficient free disk for legacy media and installation.' }

    $report.stage = 'download-official-iso'
    $downloadLog = Join-Path $work 'download.log'
    $downloadMetrics = & curl.exe --silent --show-error --stderr $downloadLog --fail --location --retry 2 --retry-all-errors --retry-max-time 900 --connect-timeout 20 --max-time 600 --proto '=https' --proto-redir '=https' --write-out '%{http_code} %{size_download}' --output $iso $report.media_source
    $report.download_exit = $LASTEXITCODE
    $report.download_metrics = [string]$downloadMetrics
    if (Test-Path $downloadLog) {
        $report.download_diagnostics = @(Get-Content $downloadLog | Select-Object -Last 10 | ForEach-Object {
            $_ -replace 'https?://\S+', '[URL omitted]' -replace '[A-Za-z]:\\[^\s,;]+', '[path omitted]'
        })
    }
    if ($report.download_exit -ne 0) { throw 'Official media download failed.' }
    $report.stage = 'verify-media'
    $report.bytes = (Get-Item -LiteralPath $iso).Length
    $report.actual_sha256 = (Get-FileHash -LiteralPath $iso -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($report.actual_sha256 -ne $report.expected_sha256) { throw 'ISO checksum mismatch; do not install.' }
    Mount-DiskImage -ImagePath $iso | Out-Null
    $mounted = $true
    $volume = Get-DiskImage -ImagePath $iso | Get-Volume
    $setup = Join-Path ($volume.DriveLetter + ':\') 'vs_community.exe'
    $signature = Get-AuthenticodeSignature -LiteralPath $setup
    $report.installer_signature = $signature.Status.ToString()
    $report.installer_signer = $signature.SignerCertificate.Subject
    if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch 'O=Microsoft Corporation') {
        throw 'Installer is not a verified Microsoft binary.'
    }

    $report.stage = 'install-community-2013'
    $log = Join-Path $work 'vs-install.log'
    # Standard offline install; keep Windows/package signature checks enabled.
    # No reboot, compatibility shims, license-key injection or OS changes.
    $process = Start-Process -FilePath $setup -ArgumentList @('/Quiet', '/NoRestart', '/NoWeb', '/NoRefresh', '/Log', ('"' + $log + '"')) -PassThru
    if (-not $process.WaitForExit(1500000)) {
        $report.installer_timeout = $true
        throw 'Installer exceeded the bounded CI window.'
    }
    $process.Refresh()
    $report.installer_exit = $process.ExitCode
    $report.reboot_required = $process.ExitCode -eq 3010
    if (Test-Path -LiteralPath $log) {
        # Keep only error/result lines; never upload full installer/environment logs.
        $errors = @(Select-String -LiteralPath $log -Pattern 'error 0x|Error code|Final Result|Blocker|Apply complete' |
            Select-Object -Last 20 | ForEach-Object {
                $_.Line -replace 'https?://\S+', '[URL omitted]' -replace '[A-Za-z]:\\[^\s,;]+', '[path omitted]'
            })
        $report.installer_diagnostics = $errors
    }
    if ($process.ExitCode -notin @(0, 3010)) { throw 'Legacy installer failed.' }

    $report.stage = 'verify-installed-targets'
    & powershell.exe -NoProfile -File (Join-Path $PSScriptRoot 'Test-LegacyPrerequisites.ps1') 2>&1 |
        Out-File (Join-Path $out 'base-tools.txt') -Encoding utf8
    $report.preflight_exit = $LASTEXITCODE
    $pf = ${env:ProgramFiles(x86)}
    $ide = Join-Path $pf 'Microsoft Visual Studio 12.0\Common7\IDE'
    $templateRoot = Join-Path $ide 'ProjectTemplates\CSharp'
    if (Test-Path -LiteralPath $templateRoot) {
        $report.template_candidates = @(Get-ChildItem -LiteralPath $templateRoot -Recurse -Filter '*.zip' |
            Where-Object { $_.FullName -match 'Windows|Store|Metro|Blank' } |
            ForEach-Object { [IO.Path]::GetRelativePath($ide, $_.FullName) })
    }
    if ($report.preflight_exit -eq 0 -and -not $report.reboot_required) {
        $report.status = 'BASE_TOOLS_VERIFIED'
    }
} catch {
    $report.error_type = $_.Exception.GetType().FullName
    $report.error_hresult = ('0x{0:X8}' -f $_.Exception.HResult)
} finally {
    if ($mounted) { Dismount-DiskImage -ImagePath $iso -ErrorAction SilentlyContinue }
    $report | ConvertTo-Json -Depth 8 | Set-Content (Join-Path $out 'report.json') -Encoding utf8
    $json = $report | ConvertTo-Json -Depth 8 -Compress
    $size = 2800
    $parts = [int][Math]::Ceiling($json.Length / [double]$size)
    for ($part = 0; $part -lt $parts; $part++) {
        $offset = $part * $size
        $chunk = $json.Substring($offset, [Math]::Min($size, $json.Length - $offset))
        $chunk = $chunk.Replace('%', '%25').Replace("`r", '%0D').Replace("`n", '%0A')
        Write-Host ('::notice title=Legacy toolchain {0:D3}/{1:D3}::{2}' -f ($part + 1), $parts, $chunk)
    }
    @('# Legacy toolchain', ('Status: **' + $report.status + '**'), ('Last stage: ' + $report.stage),
        'ARM APPX: NOT_RUN. Installation is not an ARM build or device test.') |
        Out-File $env:GITHUB_STEP_SUMMARY -Encoding utf8 -Append
}
