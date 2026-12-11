[CmdletBinding()]
param([switch]$SkipBuild)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$runtime=Join-Path $root '.runtime'
$nr=Join-Path $runtime 'node-red'
function PortOpen([int]$p) {
    $client=New-Object System.Net.Sockets.TcpClient
    try { $task=$client.ConnectAsync('127.0.0.1',$p); return ($task.Wait(600) -and $client.Connected) }
    catch {return $false} finally {$client.Dispose()}
}
function Require-Exe([string]$name) {
    $c=Get-Command $name -ErrorAction SilentlyContinue
    if (!$c) {throw "Missing $name. Install Node.js LTS / VS Code / PlatformIO as applicable."}
    return $c.Source
}
New-Item -ItemType Directory -Force $runtime,$nr | Out-Null
if (PortOpen 11880) {throw 'Port 11880 is already in use. Run STOP.bat if People Gate is already running. No unrelated process will be stopped.'}
$node=Require-Exe 'node.exe'
$npm=Require-Exe 'npm.cmd'
$code=Get-Command code -ErrorAction SilentlyContinue
$version=& $node -p "process.versions.node.split('.')[0]"
if ([int]$version -lt 18) {throw 'Node.js 18+ required; LTS 22 recommended.'}
if (!$SkipBuild) {& (Join-Path $root 'build.ps1')}
if (!(Test-Path (Join-Path $root '.pio\build\esp32dev\firmware.bin')) -or !(Test-Path (Join-Path $root '.pio\build\esp32dev\firmware.elf'))) {throw 'ESP32 firmware missing. Run without -SkipBuild.'}
$manifest=Join-Path $root 'node-red\package.json'
$dest=Join-Path $nr 'package.json'
$changed=!(Test-Path $dest)
if (!$changed) {$changed=(Get-FileHash $manifest).Hash -ne (Get-FileHash $dest).Hash}
if ($changed) {Copy-Item $manifest $dest -Force}
$red=Join-Path $nr 'node_modules\node-red\red.js'
$dashboard=Join-Path $nr 'node_modules\@flowfuse\node-red-dashboard\package.json'
if ($changed -or !(Test-Path $red) -or !(Test-Path $dashboard)){
    Write-Host 'Installing isolated Node-RED and Dashboard packages (first run)...'
    & $npm --prefix $nr install --no-audit --no-fund
    if ($LASTEXITCODE -ne 0 -or !(Test-Path $red) -or !(Test-Path $dashboard)){throw 'npm install failed. Check Internet and Node.js.'}
}
if (!(PortOpen 1883)){
    $mos=Get-Command mosquitto.exe -ErrorAction SilentlyContinue
    $mosPath=if ($mos) {$mos.Source} else {Join-Path $env:ProgramFiles 'mosquitto\mosquitto.exe'}
    if (!(Test-Path $mosPath)){throw 'Mosquitto not found. Install or start your existing MQTT broker on 1883.'}
    $broker=Start-Process -FilePath $mosPath -ArgumentList '-v' -RedirectStandardOutput (Join-Path $runtime 'mqtt.log') -RedirectStandardError (Join-Path $runtime 'mqtt-error.log') -PassThru
    Set-Content (Join-Path $runtime 'mqtt.pid') $broker.Id
    for($i=0;$i -lt 30 -and !(PortOpen 1883);$i++){Start-Sleep -Milliseconds 300}
    if (!(PortOpen 1883)){throw 'Mosquitto failed. Check .runtime\mqtt-error.log.'}
} else {Write-Host 'Reusing existing service on port 1883 (must be MQTT).'}
Copy-Item (Join-Path $root 'node-red\flow.json') (Join-Path $nr 'flows.json') -Force
$settings=Join-Path $root 'node-red\settings.local.js'
$argsList=@(('"' + $red + '"'),'--userDir',('"' + $nr + '"'),'--settings',('"' + $settings + '"'),'flows.json')
$proc=Start-Process -FilePath $node -ArgumentList $argsList -WorkingDirectory $nr -RedirectStandardOutput (Join-Path $runtime 'node-red.log') -RedirectStandardError (Join-Path $runtime 'node-red-error.log') -PassThru
Set-Content (Join-Path $runtime 'node-red.pid') $proc.Id
$health=$null
for($i=0;$i -lt 60;$i++){
    $proc.Refresh();if($proc.HasExited){break}
    try {$health=Invoke-RestMethod 'http://127.0.0.1:11880/people-gate-api/health' -TimeoutSec 2}catch{$health=$null}
    if($health -and $health.app -eq 'people-gate-v3'){break}
    Start-Sleep -Milliseconds 500
}
if (!$health -or $health.app -ne 'people-gate-v3'){
    Write-Host 'Health check failed: expected JSON from /people-gate-api/health.' -ForegroundColor Red
    if ($health -is [string]) {Write-Host 'Received a text/HTML response instead of People Gate JSON.' -ForegroundColor Yellow}
    Get-Content (Join-Path $runtime 'node-red.log') -Tail 12 -ErrorAction SilentlyContinue
    Get-Content (Join-Path $runtime 'node-red-error.log') -Tail 12 -ErrorAction SilentlyContinue
    throw 'Node-RED API not ready. Run STOP.bat before retry.'
}
Write-Host 'Dashboard: http://127.0.0.1:11880/people-lab/van-hanh' -ForegroundColor Green
Write-Host 'Node-RED editor: http://127.0.0.1:11880/' -ForegroundColor Green
Write-Host 'In VS Code: F1 > Wokwi: Start Simulator.' -ForegroundColor Yellow
if ($code){& $code.Source -n $root} else {Write-Host "Open VS Code folder $root manually."}
Start-Process 'http://127.0.0.1:11880/people-lab/van-hanh'
