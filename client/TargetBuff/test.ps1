. ./build.ps1
$src=(Get-Content target.asm -Raw).Split(".code")[1]
$src=$src -replace 'db 0e8h\s+dd 11111111h','call factory' -replace 'db 0e8h\s+dd 22222222h','call makeIcon' -replace 'db 0e9h\s+dd 33333333h','jmp bad'
(Get-Content test.inc -Raw)+"`n"+$src|Set-Content check.asm -Encoding ascii
& $ml /nologo /c /coff check.asm
if($LASTEXITCODE){throw 'assemble'}
$lib=(Resolve-Path ../../../Packager工作区/deps/unpacked/microsoft.windows.sdk.cpp.x86/c/um/x86/kernel32.lib).Path
& "$(Split-Path $ml)/link.exe" /nologo /entry:entry /nodefaultlib /subsystem:console /safeseh:no check.obj $lib
if($LASTEXITCODE){throw 'link'}
./check.exe
if($LASTEXITCODE){throw 'check'}
'PASS: 32 target icons and shrink 32 to 0'
