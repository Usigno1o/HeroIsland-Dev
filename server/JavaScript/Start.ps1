$ErrorActionPreference='Stop'
$server=(Resolve-Path "$PSScriptRoot/../GameServer.exe").Path
$game=@(Get-Process GameServer | Where-Object Path -eq $server)
if($game.Count -ne 1){throw 'Start the test GameServer first'}
$node=(Get-Command node.exe).Source
$child=Start-Process -FilePath $node -WorkingDirectory $PSScriptRoot -ArgumentList "runtime.js $($game[0].Id)" -WindowStyle Hidden -RedirectStandardOutput "$PSScriptRoot/run/runtime.log" -RedirectStandardError "$PSScriptRoot/run/stderr.log" -PassThru
"Node PID $($child.Id)"
