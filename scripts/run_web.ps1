param(
    [string]$DataDir = "data/sample",
    [int]$Port = 8080
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root

if (-not (Test-Path "build\registration_cli.exe")) {
    Write-Host "Dang bien dich C++17 registration_cli..."
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j
}

$env:PORT = "$Port"
python frontend\server.py $DataDir
