$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root
$env:PATH = "F:\tools\winlibs\mingw64\bin;" + $env:PATH
New-Item -ItemType Directory -Force -Path build | Out-Null

g++ -O2 -std=c++17 -Wall -Wextra -Iinclude `
    src/data_loader.cpp src/serial.cpp src/reductions.cpp src/forecasting.cpp src/main.cpp `
    -o build/smogcast.exe
if ($LASTEXITCODE -ne 0) { throw "Failed to compile smogcast" }

g++ -O2 -std=c++17 -Wall -Wextra -Iinclude `
    src/data_loader.cpp src/serial.cpp src/reductions.cpp src/forecasting.cpp tests/test_serial.cpp `
    -o build/test_serial.exe
if ($LASTEXITCODE -ne 0) { throw "Failed to compile tests" }

Write-Host "Direct MinGW build finished."
