param([switch]$Check)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$node=Join-Path $env:ProgramFiles 'nodejs\node.exe'
$env:ISLAND_PWSH=(Get-Process -Id $PID).Path
if($Check){
 & $node server.cjs --check *> check.txt
 if($LASTEXITCODE){exit $LASTEXITCODE}
}
if(Test-Path stop.flag){Remove-Item -LiteralPath ./stop.flag}
& $node server.cjs

