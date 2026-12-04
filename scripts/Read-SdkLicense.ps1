# Windows PowerShell 5: use the platform RTF reader, without displaying a window.
$ErrorActionPreference = 'Stop'
$out = Join-Path $PSScriptRoot '..\artifacts\windows-probe'
$license = Get-ChildItem -LiteralPath $out -Filter '*-EULA.rtf' | Select-Object -First 1
if (-not $license) { throw 'No SDK EULA was extracted; licensing remains unverified.' }
Add-Type -AssemblyName System.Windows.Forms
$box = New-Object System.Windows.Forms.RichTextBox
try {
    $box.Rtf = [IO.File]::ReadAllText($license.FullName)
    $text = $box.Text
} finally { $box.Dispose() }
$text | Set-Content (Join-Path $out 'sdk-license.txt') -Encoding UTF8
$size = 2800
$parts = [int][Math]::Ceiling($text.Length / [double]$size)
if ($parts -gt 10) { throw 'License exceeds the annotation limit; review the complete artifact.' }
for ($part = 0; $part -lt $parts; $part++) {
    $offset = $part * $size
    $chunk = $text.Substring($offset, [Math]::Min($size, $text.Length - $offset))
    $chunk = $chunk.Replace('%', '%25').Replace("`r", '%0D').Replace("`n", '%0A')
    Write-Host ('::notice title=PlayReady EULA {0:D3}/{1:D3}::{2}' -f ($part + 1), $parts, $chunk)
}
