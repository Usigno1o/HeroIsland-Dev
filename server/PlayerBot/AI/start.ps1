$ErrorActionPreference='Stop'
$node=(Get-Command node.exe).Source
$process=Start-Process -FilePath $node -WorkingDirectory $PSScriptRoot -ArgumentList 'server.cjs' -WindowStyle Hidden -PassThru -RedirectStandardError "$PSScriptRoot/server-$([guid]::NewGuid().ToString('N')).err"
Start-Sleep -Seconds 3
if($process.HasExited){throw 'AI exited, check server error log'}
$state=Get-Content "$PSScriptRoot/status.json" -Raw|ConvertFrom-Json
if($state.ai.pid -ne $process.Id){throw 'No fresh AI status'}
$state.ai
$state.link|Format-List
