# Builds the keynote with each glass route in a hidden AE 2027, renders each with aerender, and reports peak memory, CPU and time.
param([string[]]$Routes = @('direct', 'adjust'), [string]$Root = 'E:\AI\lgtest-temp\ab', [string]$Script = 'E:\AI\liquid-glass\aftereffects\templates\LiquidGlass-Keynote.jsx')
$ErrorActionPreference = 'Stop'
if (Get-Process AfterFX -ErrorAction SilentlyContinue) { throw 'After Effects already running' }
$sf = 'C:\Program Files\Adobe\Adobe After Effects 2027\Support Files'
$rows = foreach ($r in $Routes) {
    $out = Join-Path $Root $r; New-Item -ItemType Directory -Force $out | Out-Null; Get-ChildItem $out -File | Remove-Item -Force
    $env:LG_TEST_INSTANCE = '1'; $env:LG_TEST_DIR = $out; $env:LG_TEMPLATE = ''; $env:LG_ROUTE = $r
    $p = Start-Process "$sf\AfterFX.exe" -ArgumentList '-noui', '-m', '-r', $Script -PassThru
    if (-not $p.WaitForExit(180000)) { throw "build instance $($p.Id) still running" }
    if (-not (Test-Path "$out\keynote.aepx")) { throw "$r project not written" }
    $log = [regex]::Match((Get-Content "$out\keynote.aepx" -Raw), 'LOGSTART[^<]*LOGEND').Value
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $a = Start-Process "$sf\aerender.exe" -ArgumentList '-project', "`"$out\keynote.aepx`"", '-mfr', 'OFF', '100', '-v', 'ERRORS' -PassThru -WindowStyle Hidden
    $peak = 0; $cpu = 0
    while (-not $a.HasExited) {
        foreach ($q in Get-CimInstance Win32_Process -Filter "Name='AfterFX.com'") { $pk = [int64]$q.PeakWorkingSetSize * 1KB; if ($pk -gt $peak) { $peak = $pk }; $cpu = ($q.KernelModeTime + $q.UserModeTime) / 1e7 }
        Start-Sleep -Milliseconds 250
    }
    [pscustomobject]@{ route = $r; seconds = [math]::Round($sw.Elapsed.TotalSeconds, 1); peakMB = [math]::Round($peak / 1MB); cpuSec = [math]::Round($cpu, 1); frames = (Get-ChildItem $out -Filter *.tif).Count; log = $log }
}
$rows | Format-Table -AutoSize -Wrap | Out-String -Width 220
