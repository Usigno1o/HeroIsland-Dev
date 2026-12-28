$ErrorActionPreference='Stop'
if($PSVersionTable.PSVersion.Major -lt 7){ throw '请使用 PowerShell 7 打开。' }
Set-Location $PSScriptRoot
if((Get-Content ../../build/TestDatabaseStatus.txt -Raw).Trim() -notmatch '^READY PID=\d+$'){ throw '请先启动测试数据库。' }
if(Get-NetTCPConnection -State Listen -LocalPort 14203 -ErrorAction SilentlyContinue){throw '端口 14203 已占用，请检查注册服务是否已经启动。'}
$file=(Resolve-Path ./start.ps1).Path
Start-Process -FilePath (Get-Process -Id $PID).Path -Verb RunAs -WindowStyle Hidden -ArgumentList @('-NoProfile','-File',('"' + $file + '"'))

