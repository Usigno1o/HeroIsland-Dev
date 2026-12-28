$ErrorActionPreference="Stop"
Set-Location $PSScriptRoot
$deps=(Resolve-Path ../../Packager工作区/deps/unpacked).Path
$cl=(Get-ChildItem "$deps/Tools.HostX64.TargetX86.base" -Filter cl.exe -Recurse|Select-Object -First 1).FullName
$crt=(Get-ChildItem "$deps/CRT.Headers.base" -Filter vcruntime.h -Recurse|Select-Object -First 1).DirectoryName
$inc="$deps/microsoft.windows.sdk.cpp/c/Include/10.0.26100.0"
$lib="$deps/microsoft.windows.sdk.cpp.x86/c/um/x86/kernel32.lib"
& $cl /nologo /O1 /GS- /Zl /I"$crt" /I"$inc/um" /I"$inc/shared" /I"$inc/ucrt" WebUI.cpp /link /dll /noentry /nodefaultlib /export:CreateSoSo /export:SkyDispatch /out:WebUI.dll $lib
if($LASTEXITCODE){throw 'native build failed'}


