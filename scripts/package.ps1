# Packs the release zip: dist/Sortarium-windows-x64.zip containing a
# Sortarium folder with both programs, the README and the example key script.
# Run from the repository root after a Release build:
#   pwsh scripts/package.ps1 [-BuildDir build] [-OutDir dist]
param(
    [string]$BuildDir = "build",
    [string]$OutDir = "dist"
)
$ErrorActionPreference = 'Stop'

$bin = Join-Path $BuildDir "bin/Release"
foreach ($f in 'sortarium.exe', 'sortarium.com') {
    if (-not (Test-Path (Join-Path $bin $f))) { throw "missing $bin/$f - build the Release configuration first" }
}

$stage = Join-Path $OutDir "Sortarium"
$zip = Join-Path $OutDir "Sortarium-windows-x64.zip"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
if (Test-Path $zip) { Remove-Item -Force $zip }
New-Item -ItemType Directory -Force (Join-Path $stage "examples") | Out-Null

Copy-Item (Join-Path $bin 'sortarium.exe'), (Join-Path $bin 'sortarium.com') $stage
Copy-Item README.md $stage
Copy-Item examples/demo.keys (Join-Path $stage "examples")

Compress-Archive -Path $stage -DestinationPath $zip
Write-Host "packed $zip"
Get-ChildItem -Recurse $stage | ForEach-Object { Write-Host "  $($_.FullName.Substring((Resolve-Path $stage).Path.Length + 1))" }
