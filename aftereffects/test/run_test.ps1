# Builds and runs the SDK-free host and logging tests (needs VS C++ Build Tools).
$ErrorActionPreference = "Stop"
$cargoOut = "$PSScriptRoot\..\build\cargo"
cargo build -p glass_core --release --target-dir $cargoOut --manifest-path "$PSScriptRoot\..\..\Cargo.toml"
if ($LASTEXITCODE) { throw "cargo build failed" }
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -property installationPath
$out = "$PSScriptRoot\..\build\test"
New-Item -ItemType Directory -Force $out | Out-Null
$cmd = "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul && cd /d `"$PSScriptRoot`" && " +
  "cl /nologo /std:c++17 /EHsc /O2 /MD /DNOMINMAX /Fo`"$out/`" /Fe`"$out\param_test.exe`" param_test.cpp " +
  "`"$cargoOut\release\glass_core.lib`" kernel32.lib user32.lib ntdll.lib userenv.lib ws2_32.lib dbghelp.lib bcrypt.lib advapi32.lib && " +
  "cl /nologo /std:c++17 /EHsc /O2 /MD /W3 /DNOMINMAX /I`"$PSScriptRoot\..\..\native`" /Fo`"$out/`" /Fe`"$out\log_test.exe`" log_test.cpp dbghelp.lib version.lib && " +
  "cl /nologo /std:c++17 /EHsc /O2 /MD /W3 /DNOMINMAX /DLG_LOG_AI_TEST /I`"$PSScriptRoot\..\..\native`" /Fo`"$out/`" /Fe`"$out\log_test_ai.exe`" log_test.cpp dbghelp.lib version.lib"
cmd /c $cmd
if ($LASTEXITCODE) { throw "build failed" }
& "$out\param_test.exe"
if ($LASTEXITCODE) { throw "host tests failed" }

foreach ($hostName in 'AE', 'AI') {
    $exe = if ($hostName -eq 'AE') { 'log_test.exe' } else { 'log_test_ai.exe' }
    $scratch = New-Item -ItemType Directory (Join-Path $out ("log-test-$hostName-" + [guid]::NewGuid().ToString('N')))
    $env:LG_LOG_DIR = $scratch.FullName
    Remove-Item Env:LG_LOG_LEVEL -ErrorAction SilentlyContinue
    [IO.File]::WriteAllText((Join-Path $scratch.FullName 'loglevel.txt'), "warn`r`n")
    & "$out\$exe"
    if ($LASTEXITCODE) { throw "log tests failed" }

    $crashes = New-Item -ItemType Directory (Join-Path $scratch.FullName 'crashes')
    foreach ($day in 10..19) {
        New-Item -ItemType Directory (Join-Path $crashes.FullName "crash-200001${day}T000000000Z-0000000001-0000000001-000001") | Out-Null
    }
    & "$out\$exe" --crash
    if ($LASTEXITCODE) { throw "crash child failed" }
    $folders = @(Get-ChildItem -LiteralPath $crashes.FullName -Directory)
    $reports = @(Get-ChildItem -LiteralPath $crashes.FullName -Recurse -Filter 'crash-*.txt')
    if ($folders.Count -ne 10 -or $reports.Count -ne 1 -or ($folders.Name -match '^crash-20000110')) {
        throw "expected one local crash capture and ten retained folders"
    }
    $report = Get-Content -LiteralPath $reports[0].FullName -Raw -Encoding UTF8
    if ($report -notmatch "(?m)^Host: $hostName\r?$" -or $report -notmatch 'Exception: 0xC0000005' -or $report -notmatch '(?m)^Fault RVA: 0x[1-9A-F][0-9A-F]*\r?$' -or
        $report -notmatch 'Access: write at 0x0' -or $report -notmatch 'RIP=' -or $report -notmatch ([regex]::Escape($exe) + '\+0x') -or
        $report -notmatch 'PF_Cmd_EVENT selector=15 layer=1920x1080 comp=1920x1080 depth=32 params=110 event=draw tab=Lens hit=control\[3\]') {
        throw "crash report missing fault details or breadcrumb"
    }
    if ($hostName -eq 'AI' -and ($report -notmatch 'caller=Live Effect selector=Go' -or
        $report -notmatch 'lg_render art=125\.5x60 pt pixels=251x120 params=62')) {
        throw "Illustrator crash report missing selector or render dimensions"
    }
    $dump = [IO.File]::ReadAllBytes([IO.Path]::ChangeExtension($reports[0].FullName, '.dmp'))
    if ($dump.Length -lt 32 -or [Text.Encoding]::ASCII.GetString($dump, 0, 4) -ne 'MDMP') { throw "invalid minidump" }
    Write-Host "$hostName crash capture passed (local AV, foreign AV ignored, handler removed, RVA, registers, breadcrumb, dump, ten retained folders)"
    Write-Host "Test diagnostics $($scratch.FullName)"
}
