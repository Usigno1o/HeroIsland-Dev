$ErrorActionPreference = 'Stop'

$root = (Resolve-Path "$PSScriptRoot/../../..").Path
$original = Join-Path $root '工具及教程/英雄岛OL源码/code'
$packages = Join-Path $root 'Packager工作区/deps/unpacked'
$build = Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Force -Path $build | Out-Null

node "$PSScriptRoot/town-table.cjs"
if($LASTEXITCODE){throw "Cannot load town merchants"}
node "$PSScriptRoot/gear-table.cjs"
if($LASTEXITCODE){throw "Cannot load equipment effects"}
function Find-ToolFile($package, $file) {
    $result = Get-ChildItem -LiteralPath (Join-Path $packages $package) -Recurse -File -Filter $file |
        Select-Object -First 1
    if (-not $result) { throw "Missing $file in $package" }
    return $result
}

$compiler = Find-ToolFile 'Tools.HostX64.TargetX86.base' 'cl.exe'
$crtHeaders = (Find-ToolFile 'CRT.Headers.base' 'vcruntime.h').DirectoryName
$sdkHeaders = (Find-ToolFile 'microsoft.windows.sdk.cpp' 'Windows.h').Directory.Parent.FullName
$crtLib = (Find-ToolFile 'CRT.x86.Desktop.base' 'libcmt.lib').DirectoryName
$winLib = (Find-ToolFile 'microsoft.windows.sdk.cpp.x86' 'kernel32.lib').DirectoryName
$ucrtLib = (Find-ToolFile 'microsoft.windows.sdk.cpp.x86' 'libucrt.lib').DirectoryName
$env:INCLUDE=@($crtHeaders,"$sdkHeaders/um","$sdkHeaders/shared","$sdkHeaders/ucrt","$original/Common","$original/SrcServer/Include") -join ';'
$env:LIB=@($crtLib,$winLib,$ucrtLib) -join ';'
# Drop the obsolete std::hash specialization only in the test build.
$legacy=[IO.File]::ReadAllText("$original/Common/DHouseMsgDef.h",[Text.Encoding]::Latin1)
$legacy=$legacy -replace "(?s)struct std::hash<uint64>.*?\};",""
[IO.File]::WriteAllText("$build/DHouseMsgDef.h",$legacy,[Text.Encoding]::Latin1)
Push-Location $build
try {
 & $compiler.FullName /nologo /MT /EHsc /source-charset:.936 /D_USE_32BIT_TIME_T /D_CRT_SECURE_NO_WARNINGS ../StandTest.cpp user32.lib /link /NODEFAULTLIB:OLDNAMES *> test.log
 if($LASTEXITCODE){Get-Content test.log -First 12;throw 'Test build failed'}
 ./StandTest.exe
 if($LASTEXITCODE){throw 'Test failed'}
 & $compiler.FullName /nologo /W3 /MT /EHsc /source-charset:.936 /D_USE_32BIT_TIME_T /D_CRT_SECURE_NO_WARNINGS /LD ../Stand.cpp user32.lib /link /OUT:PlayerBot_Plug.dll /EXPORT:CreatePlugin /NODEFAULTLIB:OLDNAMES *> stand.log
 if($LASTEXITCODE){Get-Content stand.log -First 12;throw 'Build failed'}
} finally {Pop-Location}
