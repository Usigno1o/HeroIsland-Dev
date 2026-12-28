$ErrorActionPreference='Stop'
$state=Get-Content "$PSScriptRoot/status.json" -Raw|ConvertFrom-Json
if($state.link.state -eq 'stopped'){return}
New-Item -ItemType File "$PSScriptRoot/stop-$($state.ai.pid)"|Out-Null
Start-Sleep -Seconds 2
if((Get-Content "$PSScriptRoot/status.json" -Raw|ConvertFrom-Json).link.state -ne 'stopped'){throw 'Stop not confirmed'}
