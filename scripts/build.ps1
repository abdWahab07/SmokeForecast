$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

function Find-Tool($name) {
    $cmd = Get-Command $name -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    return $null
}

$cmake = Find-Tool "cmake"
if (-not $cmake) {
    $candidates = @(
        "$env:LOCALAPPDATA\Programs\CMake\bin\cmake.exe",
        "$env:ProgramFiles\CMake\bin\cmake.exe",
        "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\Kitware.CMake_Microsoft.Winget.Source_8wekyb3d8bbwe\cmake-4.4.4-windows-x86_64\bin\cmake.exe"
    )
    foreach ($c in $candidates) { if (Test-Path $c) { $cmake = $c; break } }
}
if (-not $cmake) { throw "cmake not found. Install CMake and re-run." }

$gxx = Find-Tool "g++"
if (-not $gxx) {
    $portable = @(
        "F:\tools\winlibs\mingw64\bin\g++.exe",
        "F:\tools\mingw64\bin\g++.exe"
    )
    foreach ($c in $portable) { if (Test-Path $c) { $gxx = $c; break } }
}
if (-not $gxx) {
    $wingetRoot = Join-Path $env:LOCALAPPDATA "Microsoft\WinGet\Packages"
    if (Test-Path $wingetRoot) {
        $found = Get-ChildItem $wingetRoot -Recurse -Filter g++.exe -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($found) { $gxx = $found.FullName }
    }
}
if (-not $gxx -and (Test-Path "F:\tools\winlibs")) {
    $found = Get-ChildItem "F:\tools\winlibs" -Recurse -Filter g++.exe -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($found) { $gxx = $found.FullName }
}
if (-not $gxx) { throw "g++ not found. Install a MinGW-w64 toolchain and re-run." }

$mingwBin = Split-Path $gxx
$env:PATH = "$mingwBin;" + $env:PATH
$env:TEMP = Join-Path $root ".tmp"
$env:TMP = $env:TEMP
New-Item -ItemType Directory -Force -Path $env:TEMP | Out-Null

Write-Host "Using cmake: $cmake"
Write-Host "Using g++:   $gxx"
& $gxx --version | Select-Object -First 1

if (Test-Path build) { Remove-Item build -Recurse -Force }
New-Item -ItemType Directory -Force -Path build | Out-Null
& $cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="$gxx" -DCMAKE_MAKE_PROGRAM="$mingwBin\mingw32-make.exe"
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }
& $cmake --build build -j
if ($LASTEXITCODE -ne 0) { throw "Build failed" }
Write-Host "Build finished."
