# Stage a Windows Qt application after a successful local Xmake build.
# Requires the Qt 6.9.1 windeployqt from the SAME Qt SDK used for compilation.
param(
    [Parameter(Mandatory=$true)][string]$Executable,
    [Parameter(Mandatory=$true)][string]$WinDeployQt,
    [string]$Output = 'dist/SSDHealth-windows-x64'
)
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path -LiteralPath $Executable).Path
$deploy = (Resolve-Path -LiteralPath $WinDeployQt).Path
if ([IO.Path]::GetFileName($exe) -ne 'SSDHealth.exe') { throw 'Expected SSDHealth.exe' }
if ([IO.Path]::GetFileName($deploy) -ne 'windeployqt.exe') { throw 'Expected windeployqt.exe' }
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$dest = [IO.Path]::GetFullPath((Join-Path $root $Output))
New-Item -ItemType Directory -Force -Path $dest | Out-Null
Copy-Item -LiteralPath $exe -Destination (Join-Path $dest 'SSDHealth.exe') -Force
& $deploy --qmldir (Join-Path $root 'src/qml') --qmldir (Join-Path $root '../SharedUI') --dir $dest (Join-Path $dest 'SSDHealth.exe')
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed ($LASTEXITCODE)" }
Write-Host "Staged to $dest. Run SSDHealth.exe on a clean Windows 11 user profile to verify deployment."
