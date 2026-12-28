$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$csc="$env:windir/Microsoft.NET/Framework64/v4.0.30319/csc.exe"
& $csc /nologo /codepage:65001 /optimize+ /target:winexe /win32manifest:Studio.manifest /out:英雄岛资源管理器.exe Archive.cs Sprite.cs Images.cs Studio.cs
if($LASTEXITCODE){throw 'Build failed'}
if(Test-Path ../sample/test-garment.msp){Copy-Item ../sample/test-garment.msp 示例动作.msp -Force}
& $csc /nologo /codepage:65001 /optimize+ /out:Check.exe Check.cs Archive.cs Sprite.cs Images.cs
if($LASTEXITCODE){throw 'Test build failed'}
