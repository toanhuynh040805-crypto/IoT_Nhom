$ErrorActionPreference='Stop'
$runtime=Join-Path $PSScriptRoot '.runtime'
$pidPath=Join-Path $runtime 'node-red.pid'
if(Test-Path $pidPath){
    $id=[int](Get-Content $pidPath -Raw)
    $proc=Get-CimInstance Win32_Process -Filter "ProcessId=$id" -ErrorAction SilentlyContinue
    $nr=Join-Path $runtime 'node-red'
    if($proc -and $proc.Name -eq 'node.exe' -and $proc.CommandLine -and $proc.CommandLine.Contains($nr) -and $proc.CommandLine.Contains('red.js')){
        Write-Host 'Stopping isolated Node-RED. Recent unflushed history may be lost.'
        Stop-Process -Id $id -ErrorAction Stop
    } elseif($proc){Write-Warning 'Saved PID belongs to another process; not stopping it.'}
    Remove-Item $pidPath -Force
}
Write-Host 'Mosquitto stays running for other IoT projects. Stop Wokwi in VS Code.'
