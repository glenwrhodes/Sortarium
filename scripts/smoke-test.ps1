# Unzips the release zip into a new, empty temporary folder and runs the
# programs from there, the way someone who downloaded it would:
#   pwsh scripts/smoke-test.ps1 dist/Sortarium-windows-x64.zip
# Nothing here opens a window: --check and --frames never start video.
param([Parameter(Mandatory = $true)][string]$Zip)
$ErrorActionPreference = 'Stop'

$zipPath = (Resolve-Path $Zip).Path
$dir = Join-Path ([IO.Path]::GetTempPath()) ("sortarium-smoke-" + [guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory $dir | Out-Null
Expand-Archive $zipPath -DestinationPath $dir
$app = Join-Path $dir 'Sortarium'
Write-Host "unzipped into $app"

Push-Location $app
try {
    foreach ($f in 'sortarium.exe', 'sortarium.com', 'README.md', 'examples/demo.keys') {
        if (-not (Test-Path $f)) { throw "the zip is missing $f" }
    }

    # Only Windows' own DLLs: no Visual C++ runtime, no SDL2.dll.
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    $dumpbin = if (Test-Path $vswhere) {
        & $vswhere -latest -find "VC\Tools\MSVC\**\bin\Hostx64\x64\dumpbin.exe" | Select-Object -First 1
    }
    if ($dumpbin) {
        foreach ($f in 'sortarium.exe', 'sortarium.com') {
            $deps = & $dumpbin /nologo /dependents $f | Where-Object { $_ -match '\.dll' } | ForEach-Object { $_.Trim() }
            $bad = $deps | Where-Object { $_ -match 'vcruntime|msvcp|ucrtbase|api-ms-win-crt|SDL2' }
            if ($bad) { throw "$f needs DLLs that aren't part of Windows: $($bad -join ', ')" }
            Write-Host "$f imports only: $($deps -join ', ')"
        }
    } else {
        Write-Warning "dumpbin not found; skipping the DLL check"
    }

    # The console build, as a terminal runs it.
    & .\sortarium.com --check
    if ($LASTEXITCODE -ne 0) { throw "sortarium.com --check failed with exit code $LASTEXITCODE" }

    # The windowed build: waited for, with its output captured.
    $p = Start-Process .\sortarium.exe -ArgumentList '--check' -Wait -PassThru -NoNewWindow -RedirectStandardOutput check.txt
    $out = Get-Content check.txt -Raw
    if ($p.ExitCode -ne 0 -or $out -notmatch 'Sortarium check OK') {
        throw "sortarium.exe --check failed (exit code $($p.ExitCode)): $out"
    }
    Write-Host "sortarium.exe --check: OK"

    # A few frames of the race, as PNG files.
    & .\sortarium.com --frames frames --view race --count 3
    if ($LASTEXITCODE -ne 0) { throw "--frames failed with exit code $LASTEXITCODE" }
    $pngs = @(Get-ChildItem frames -Filter *.png)
    if ($pngs.Count -ne 3) { throw "expected 3 frames, got $($pngs.Count)" }
    Write-Host "smoke test passed"
} finally {
    Pop-Location
    Remove-Item -Recurse -Force $dir
}
