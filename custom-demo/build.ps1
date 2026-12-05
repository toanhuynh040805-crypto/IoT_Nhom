$ErrorActionPreference = "Stop"
Push-Location $PSScriptRoot
try {
    $pio = Join-Path $env:USERPROFILE ".platformio\penv\Scripts\platformio.exe"
    if (-not (Test-Path $pio)) { $pio = (Get-Command pio -ErrorAction Stop).Source }
    & $pio run
    if ($LASTEXITCODE -ne 0) { throw "ESP32 build failed." }
    Write-Host "Build OK. Open this folder in VS Code; Wokwi: Start Simulator." -ForegroundColor Green
} finally { Pop-Location }
