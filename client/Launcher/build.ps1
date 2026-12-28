$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$out=(Resolve-Path ../统一客户端).Path
& "$env:windir/Microsoft.NET/Framework64/v4.0.30319/csc.exe" /nologo /codepage:65001 /target:winexe /win32manifest:Launcher.manifest /optimize+ /r:System.Web.Extensions.dll "/resource:$out/profiles.tsv,profiles.tsv" "/out:$out/英雄岛启动器.exe" Launcher.cs
if($LASTEXITCODE){throw 'Compiler error'}

