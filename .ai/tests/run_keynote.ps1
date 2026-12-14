# Builds keynote.aepx in a hidden AE 2027, renders it, makes PNG stills + MP4. Never touches a running AE.
param([string]$Template = "", [string]$Frames = "00045,00090,00179")
$ErrorActionPreference = "Stop"
if (Get-Process AfterFX -ErrorAction SilentlyContinue) { throw "After Effects already running" }
$out = 'E:\AI\lgtest-temp\keynote'; New-Item -ItemType Directory -Force $out | Out-Null; Get-ChildItem $out -File | Remove-Item -Force
$env:LG_TEST_INSTANCE = '1'; $env:LG_TEST_DIR = $out; $env:LG_TEMPLATE = $Template
$sf = 'C:\Program Files\Adobe\Adobe After Effects 2027\Support Files'
$p = Start-Process "$sf\AfterFX.exe" -ArgumentList '-noui', '-m', '-r', "E:\AI\liquid-glass\aftereffects\templates\LiquidGlass-Keynote.jsx" -PassThru
if (-not $p.WaitForExit(180000)) { throw "instance $($p.Id) still running" }
if (-not (Test-Path "$out\keynote.aepx")) { throw "project not written" }
[regex]::Match((Get-Content "$out\keynote.aepx" -Raw), 'LOGSTART[^<]*LOGEND').Value
& "$sf\aerender.exe" -project "$out\keynote.aepx" -v ERRORS -log "$out\keynote.log" | Out-Null
"aerender exit $LASTEXITCODE; frames: $((Get-ChildItem $out -Filter *.tif).Count)"
$ff = 'C:\Users\IT\AppData\Local\Microsoft\WinGet\Packages\Gyan.FFmpeg_Microsoft.Winget.Source_8wekyb3d8bbwe\ffmpeg-9.0.2-full_build\bin\ffmpeg.exe'
foreach ($f in $Frames.Split(',')) { & $ff -v error -y -i "$out\keynote_$f.tif" -vf format=rgb24 "$out\keynote_$f.png" }
& $ff -v error -y -framerate 30 -i "$out\keynote_%05d.tif" -vf "scale=1280:-2,format=yuv420p" -c:v libx264 -crf 18 "$out\keynote.mp4"
if (Get-Process AfterFX, aerender -ErrorAction SilentlyContinue) { 'AE still running' } else { 'done, no AE left running' }
