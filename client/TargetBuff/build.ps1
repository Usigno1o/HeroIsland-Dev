$ErrorActionPreference="Stop"
$ml=(Get-ChildItem ../../../Packager工作区/deps/unpacked/Tools.HostX64.TargetX86.base -Filter ml.exe -Recurse|Select-Object -First 1).FullName
& $ml /nologo /c /coff target.asm
if($LASTEXITCODE){throw "assemble"}
node build.cjs
if($LASTEXITCODE){throw "build"}
