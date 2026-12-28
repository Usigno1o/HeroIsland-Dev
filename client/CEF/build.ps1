$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$run="chromiumembeddedframework.runtime.win-x86/runtimes/win-x86/native"
Copy-Item cefsharp.common/lib/net462/*.dll,cefsharp.common/CefSharp/x86/*.dll,cefsharp.common/CefSharp/x86/*.exe,cefsharp.offscreen/lib/net462/*.dll,../WebView2测试/CanvasTrial/Trial.dll,../WebView2测试/CanvasTrial/Canvas.dll $run
& "$env:windir/Microsoft.NET/Framework64/v4.0.30319/csc.exe" /nologo /target:exe /platform:x86 /out:"$run/SkyOSR.exe" /r:"$run/CefSharp.dll" /r:"$run/CefSharp.Core.dll" /r:"$run/CefSharp.OffScreen.dll" SkyOSR.cs
if($LASTEXITCODE){throw 'build'}
Copy-Item chromiumembeddedframework.runtime.win-x86/CEF/win-x86/locales/en-US*.pak,chromiumembeddedframework.runtime.win-x86/CEF/win-x86/locales/zh-CN*.pak "$run/locales" -Force
