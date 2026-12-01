# PowerShell 5.1+; execute from any directory. Existing Qt 6.9.1 Xmake setup is reused.
param(
    [ValidateSet('debug','release')][string]$Configuration = 'release',
    [switch]$Run,
    [switch]$Diagnose,
    [switch]$Probe
)
$ErrorActionPreference = 'Stop'
Set-Location (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if (-not (Get-Command xmake -ErrorAction SilentlyContinue)) {
    throw 'Xmake is not installed or not on PATH. Install Xmake and reopen PowerShell.'
}
function Invoke-CheckedXmake {
    & xmake @args
    if ($LASTEXITCODE -ne 0) { throw "xmake $($args -join ' ') failed (exit $LASTEXITCODE)" }
}
Invoke-CheckedXmake f -p windows -a x64 -m $Configuration -y
Invoke-CheckedXmake -y
Invoke-CheckedXmake run ssdhealth_tests
if ($Probe) { Invoke-CheckedXmake run ssdhealth_probe }
if ($Diagnose) { Invoke-CheckedXmake run SSDHealth --diagnose }
if ($Run) { Invoke-CheckedXmake run SSDHealth }
