# Builds and runs dialog_test.exe (needs VS C++ Build Tools and the WebView2 package; run build.ps1 first for build\panel.html).
param([string]$WebView2 = "E:\AI\SDK\webview2\pkg", [string]$Shot = "$PSScriptRoot\panel.bmp", [switch]$RenderOnly)
$ErrorActionPreference = "Stop"
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -property installationPath
$out = "$PSScriptRoot\..\build\test"
New-Item -ItemType Directory -Force $out | Out-Null
$cmd = "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul && cd /d `"$PSScriptRoot`" && rc /nologo /fo `"$out\test.res`" test.rc && " +
  "cl /nologo /std:c++17 /EHsc /O2 /MD /I`"$WebView2\build\native\include`" /Fo`"$out/`" /Fe`"$out\dialog_test.exe`" " +
  "dialog_test.cpp ..\Source\LiquidGlassDialog.cpp `"$out\test.res`" `"$WebView2\build\native\x64\WebView2LoaderStatic.lib`" " +
  "user32.lib gdi32.lib ole32.lib shell32.lib dwmapi.lib advapi32.lib dbghelp.lib version.lib"
cmd /c $cmd
if ($LASTEXITCODE) { throw "build failed" }
$scratch = New-Item -ItemType Directory (Join-Path $out ("dialog-test-" + [guid]::NewGuid().ToString('N')))
$previousLogDir = $env:LG_LOG_DIR
$previousLogLevel = $env:LG_LOG_LEVEL
try {
    $env:LG_LOG_DIR = $scratch.FullName
    $env:LG_LOG_LEVEL = 'debug'
    $arguments = if ($RenderOnly) { '--render-only' } else { '"' + $Shot + '"' }
    $test = [Diagnostics.ProcessStartInfo]::new("$out\dialog_test.exe", $arguments)
    $test.UseShellExecute = $false
    $test.CreateNoWindow = $true
    $test.RedirectStandardOutput = $true
    $test.RedirectStandardError = $true
    $process = [Diagnostics.Process]::Start($test)
    $stdout = $process.StandardOutput.ReadToEndAsync()
    $stderr = $process.StandardError.ReadToEndAsync()
    if (!$process.WaitForExit(30000)) {
        $process.Kill()
        $process.WaitForExit()
        Get-Content -LiteralPath (Join-Path $scratch.FullName 'ai.log') -Encoding UTF8 -ErrorAction SilentlyContinue
        throw 'Illustrator dialog test timed out waiting for WebView2.'
    }
    $result = $process.ExitCode
    if ($stdout.Result) { Write-Host $stdout.Result.TrimEnd() }
    if ($stderr.Result) { Write-Host $stderr.Result.TrimEnd() }
    if ($result) { Get-Content -LiteralPath (Join-Path $scratch.FullName 'ai.log') -Encoding UTF8 -ErrorAction SilentlyContinue }
} finally {
    $env:LG_LOG_DIR = $previousLogDir
    $env:LG_LOG_LEVEL = $previousLogLevel
}
exit $result
