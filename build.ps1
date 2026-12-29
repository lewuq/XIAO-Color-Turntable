$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$platformio=Join-Path $HOME '.platformio/penv/Scripts/platformio.exe'
$python=Join-Path $HOME '.platformio/penv/Scripts/python.exe'
if (!(Test-Path shared/private.h)){throw 'Restore shared/private.h first. Only run keys.py for a fresh USB provisioning.'}
foreach ($project in 'audio','STEP'){
 & $platformio run -d $project
 if ($LASTEXITCODE -ne 0){throw "Build failed: $project"}
}
& $python package_ota.py
if ($LASTEXITCODE -ne 0){throw 'OTA packaging failed'}
