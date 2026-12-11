$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$dir=Join-Path $root '.runtime/node-red'
New-Item -ItemType Directory -Force $dir | Out-Null
if (Get-NetTCPConnection -LocalPort 12880 -State Listen -ErrorAction SilentlyContinue) { throw 'Port 12880 already in use; no process was stopped.' }
Copy-Item "$root/node-red/package.json" "$dir/package.json" -Force
if (!(Test-Path "$dir/node_modules/node-red/red.js")) { npm.cmd --prefix "$dir" install --no-audit --no-fund; if ($LASTEXITCODE) {throw 'npm install failed'} }
Copy-Item "$root/node-red/flow.json" "$dir/flows.json" -Force
Write-Host 'Open http://127.0.0.1:12880/people-gate | Stop with Ctrl+C'
node "$dir/node_modules/node-red/red.js" --userDir "$dir" --settings "$root/node-red/settings.js" "$dir/flows.json"
