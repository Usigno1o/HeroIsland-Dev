$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
node travel.cjs
if($LASTEXITCODE){throw 'travel validation'}
./native.ps1
./panel.ps1
$dir=(Resolve-Path ../本地实测/英雄岛CEF).Path
$ui=Join-Path $dir Data/WebUI
$run="chromiumembeddedframework.runtime.win-x86/runtimes/win-x86/native"
$ml=(Get-ChildItem ../../Packager工作区/deps/unpacked/Tools.HostX64.TargetX86.base -Filter ml.exe -Recurse|Select-Object -First 1).FullName
& $ml /nologo /c /coff Bridge.asm
if($LASTEXITCODE){throw 'bridge build'}
node patch.cjs
if($LASTEXITCODE){throw 'client version'}
./align.ps1
if($LASTEXITCODE){throw 'progress build'}
Copy-Item WebUI.dll,WndMgr_New.dll $dir
Copy-Item SkyRpc.exe,game.js,index.html $ui
Get-ChildItem $run -File|Where-Object {$_.Name -notin 'Canvas.dll','Trial.dll','SkyOSR.exe','ProbeTravel.exe' -and $_.Extension -in '.exe','.dll','.bin','.pak','.dat','.json'} |Copy-Item -Destination $ui
Copy-Item "$run/locales" -Destination $ui -Recurse -Force
Copy-Item inside.js $ui
$file=Join-Path (Split-Path $dir) '天空城CEF单鼠标测试.lnk'
$shell=New-Object -ComObject WScript.Shell
$link=$shell.CreateShortcut($file)
$link.TargetPath=Join-Path $dir 'GameNew.exe'
$link.Arguments='-h forheros'
$link.WorkingDirectory=$dir
$link.Description='天空城 CEF 离屏测试'
$link.Save()




