# Diagnostic only: no VS/SDK installation, signing, account or billing changes.
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$out = Join-Path $PSScriptRoot '..\artifacts\windows-probe'
New-Item -ItemType Directory -Force -Path $out | Out-Null
$report = [ordered]@{
    schema_version = 1
    os = [Environment]::OSVersion.Version.ToString()
    image = $env:ImageVersion
    source_commit = $env:GITHUB_SHA
    build_readiness = 'BLOCKED'
    arm_build = 'NOT_RUN'
    sdk = [ordered]@{ status = 'NOT_RUN'; version = '2.11.2154.0' }
}
try {
    $preflight = Join-Path $PSScriptRoot 'Test-LegacyPrerequisites.ps1'
    & powershell.exe -NoProfile -File $preflight 2>&1 |
        Out-File (Join-Path $out 'base-tools.txt') -Encoding utf8
    $report.preflight_exit = $LASTEXITCODE
    if ($LASTEXITCODE -eq 0) { $report.build_readiness = 'BASE_TOOLS_PRESENT' }

    $pf = ${env:ProgramFiles(x86)}
    $vswhere = Join-Path $pf 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $instances = & $vswhere -all -products '*' -format json | ConvertFrom-Json
        $report.visual_studio = @($instances | ForEach-Object {
            [ordered]@{ name = $_.displayName; version = $_.installationVersion }
        })
    }

    # Official Marketplace item/version verified in its published page.
    $url = 'https://marketplace.visualstudio.com/_apis/public/gallery/publishers/MicrosoftPlayReadyTeam/vsextensions/MicrosoftPlayReadyClientSDKforWindows81StoreApps/2.11.2154.0/vspackage'
    $work = Join-Path $env:RUNNER_TEMP ('netflixrt-sdk-' + [Guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $work | Out-Null
    $package = Join-Path $work 'package.bin'
    Invoke-WebRequest -Uri $url -OutFile $package -TimeoutSec 90
    $report.sdk.sha256 = (Get-FileHash -LiteralPath $package -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($report.sdk.sha256 -ne 'f4e7fe938dea96ab282407cd79ff82621227adc895a31ef54f655680070f99f3') {
        throw 'Official SDK package changed from the inspected SHA-256; review before use.'
    }
    $report.sdk.bytes = (Get-Item -LiteralPath $package).Length
    $header = [IO.File]::ReadAllBytes($package)
    $extract = Join-Path $work 'contents'
    if ($header.Length -ge 4 -and $header[0] -eq 0x50 -and $header[1] -eq 0x4b) {
        $report.sdk.container = 'ZIP_OR_VSIX'
        Copy-Item -LiteralPath $package -Destination (Join-Path $work 'package.zip')
        Expand-Archive -LiteralPath (Join-Path $work 'package.zip') -DestinationPath $extract
        $report.sdk.status = 'DOWNLOADED_AND_INSPECTED_NOT_INSTALLED'
    } elseif ($header.Length -ge 8 -and $header[0] -eq 0xD0 -and $header[1] -eq 0xCF) {
        $report.sdk.container = 'MSI_CANDIDATE'
        $msi = Join-Path $work 'package.msi'
        Copy-Item -LiteralPath $package -Destination $msi
        $signature = Get-AuthenticodeSignature -LiteralPath $msi
        $report.sdk.signature_status = $signature.Status.ToString()
        $report.sdk.signer = $signature.SignerCertificate.Subject
        if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch 'O=Microsoft Corporation') {
            throw 'Package signature is not a verified Microsoft signature.'
        }
        # Administrative extraction only; does not install/register this SDK.
        $arguments = @('/a', ('"' + $msi + '"'), '/qn', ('TARGETDIR="' + $extract + '"'))
        $process = Start-Process msiexec.exe -ArgumentList $arguments -Wait -PassThru
        $report.sdk.extract_exit = $process.ExitCode
        if ($process.ExitCode -ne 0) { throw 'Administrative extraction failed.' }
        $report.sdk.status = 'DOWNLOADED_AND_INSPECTED_NOT_INSTALLED'
    } else {
        $report.sdk.container = 'UNRECOGNIZED'
        throw 'The official response was not a supported archive.'
    }

    $files = @(Get-ChildItem -LiteralPath $extract -Recurse -File)
    $report.sdk.file_count = $files.Count
    $report.sdk.arm_candidates = @($files | Where-Object {
        $_.FullName -match '[\\/]arm[\\/]'
    } | ForEach-Object { [IO.Path]::GetRelativePath($extract, $_.FullName) })
    $report.sdk.metadata_candidates = @($files | Where-Object {
        $_.Extension -eq '.winmd' -or $_.Name -match 'manifest|license|eula|redist'
    } | ForEach-Object { [IO.Path]::GetRelativePath($extract, $_.FullName) })
    $sdkManifest = $files | Where-Object { $_.Name -eq 'SDKManifest.xml' } | Select-Object -First 1
    if ($sdkManifest) {
        $report.sdk.manifest_xml = Get-Content -LiteralPath $sdkManifest.FullName -Raw
    }
    $vsixManifest = $files | Where-Object { $_.Name -eq 'extension.vsixmanifest' } | Select-Object -First 1
    if ($vsixManifest) {
        $report.sdk.vsix_manifest_xml = Get-Content -LiteralPath $vsixManifest.FullName -Raw
    }
    $license = $files | Where-Object { $_.Name -eq 'EULA.rtf' } | Select-Object -First 1
    if ($license -and $license.Length -lt 100000) {
        $report.sdk.license_rtf = Get-Content -LiteralPath $license.FullName -Raw
    }
    # Read WinMD as PE metadata; do not load or execute the SDK's native code.
    $winmd = $files | Where-Object { $_.Extension -eq '.winmd' } | Select-Object -First 1
    if ($winmd) {
        $stream = $null
        $reader = $null
        try {
            $stream = [IO.File]::OpenRead($winmd.FullName)
            $reader = [System.Reflection.PortableExecutable.PEReader]::new($stream)
            $metadata = [System.Reflection.Metadata.PEReaderExtensions]::GetMetadataReader($reader)
            $report.sdk.metadata_types = @($metadata.TypeDefinitions | ForEach-Object {
                $type = $metadata.GetTypeDefinition($_)
                $namespace = $metadata.GetString($type.Namespace)
                if ($namespace -eq 'Microsoft.Media.PlayReadyClient') {
                    [ordered]@{
                        name = $metadata.GetString($type.Name)
                        methods = @($type.GetMethods() | ForEach-Object {
                            $metadata.GetString($metadata.GetMethodDefinition($_).Name)
                        })
                    }
                }
            })
        } catch {
            $report.sdk.metadata_read_error = $_.Exception.GetType().FullName
        } finally {
            if ($reader) { $reader.Dispose() }
            if ($stream) { $stream.Dispose() }
        }
    }
    # Only publicly distributed metadata/license text, never binary or media files.
    $texts = @($files | Where-Object {
        $_.Name -in @('SDKManifest.xml', 'extension.vsixmanifest') -or
        ($_.Name -match 'license|eula|redist' -and $_.Extension -in @('.txt', '.rtf', '.html'))
    })
    $index = 0
    foreach ($file in $texts) {
        if ($file.Length -lt 1048576) {
            $index++
            Copy-Item -LiteralPath $file.FullName -Destination (Join-Path $out ('sdk-metadata-' + $index + '-' + $file.Name))
        }
    }
} catch {
    $report.sdk.status = 'BLOCKED'
    $report.error_type = $_.Exception.GetType().FullName
    $report.error_hresult = ('0x{0:X8}' -f $_.Exception.HResult)
    # Do not print arbitrary exception messages, headers, response bodies or environment values.
} finally {
    $report | ConvertTo-Json -Depth 8 | Set-Content (Join-Path $out 'report.json') -Encoding utf8
    # Raw RTF stays in the artifact; a separate step emits readable license text.
    $report.sdk.Remove('license_rtf')
    # Keep a small, credential-free result visible through the Checks API as well.
    $json = $report | ConvertTo-Json -Depth 8 -Compress
    # GitHub truncates long annotation messages; keep each part below that limit.
    $chunkSize = 2800
    $parts = [int][Math]::Ceiling($json.Length / [double]$chunkSize)
    for ($part = 0; $part -lt $parts; $part++) {
        $offset = $part * $chunkSize
        $notice = $json.Substring($offset, [Math]::Min($chunkSize, $json.Length - $offset))
        $notice = $notice.Replace('%', '%25').Replace("`r", '%0D').Replace("`n", '%0A')
        Write-Host ('::notice title=Legacy SDK inspection {0:D3}/{1:D3}::{2}' -f ($part + 1), $parts, $notice)
    }
    @(
        '# Windows legacy build probe',
        ('Base tools: **' + $report.build_readiness + '**'),
        ('Official SDK inspection: **' + $report.sdk.status + '**'),
        '**ARM APPX: NOT_RUN. No installation or DRM test was performed.**'
    ) | Out-File $env:GITHUB_STEP_SUMMARY -Encoding utf8 -Append
}
