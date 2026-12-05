$ErrorActionPreference = "Stop"
Push-Location $PSScriptRoot
try {
    $cli = Get-Command wokwi-cli -ErrorAction SilentlyContinue
    if (-not $cli) { throw "Install Wokwi CLI first: https://docs.wokwi.com/wokwi-ci/cli-installation ; reopen PowerShell." }
    & $cli.Source chip compile chips/people-gate.chip.c -o chips/people-gate.chip.wasm
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path chips/people-gate.chip.wasm)) { throw "Custom Chip WASM build failed." }
    $pio = Join-Path $env:USERPROFILE ".platformio\penv\Scripts\platformio.exe"
    if (-not (Test-Path $pio)) { $pio = (Get-Command pio -ErrorAction Stop).Source }
    & $pio run
    if ($LASTEXITCODE -ne 0) { throw "ESP32 build failed." }
    Write-Host "Build OK. Open this folder in VS Code; Wokwi: Start Simulator." -ForegroundColor Green
} finally { Pop-Location }
