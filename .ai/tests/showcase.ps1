# Builds LiquidGlass-Showcase.jsx in a hidden AE 2027, renders one frame per comp and tiles them for review.
# Logs a JSON line per run to E:\AI\lgtest-temp\runs.jsonl. -Only <comp> builds one scene; -Frame picks the frame.
param([string]$Only = '', [int]$Frame = 90, [string]$Out = 'E:\AI\lgtest-temp\showcase', [string]$Template = '')
$ErrorActionPreference = 'Stop'
$sf = 'C:\Program Files\Adobe\Adobe After Effects 2027\Support Files'
$ff = 'C:\Users\IT\AppData\Local\Microsoft\WinGet\Packages\Gyan.FFmpeg_Microsoft.Winget.Source_8wekyb3d8bbwe\ffmpeg-9.0.2-full_build\bin\ffmpeg.exe'
New-Item -ItemType Directory -Force $Out | Out-Null; Get-ChildItem $Out -File | Remove-Item -Force
$env:LG_TEST_INSTANCE = '1'; $env:LG_TEST_DIR = $Out; $env:LG_ONLY = $Only; $env:LG_TEMPLATE = $Template
$p = Start-Process "$sf\AfterFX.exe" -ArgumentList '-noui', '-m', '-r', (Resolve-Path "$PSScriptRoot\..\..\aftereffects\templates\LiquidGlass-Showcase.jsx").Path -PassThru
$built = $p.WaitForExit(240000) -and (Test-Path "$Out\keynote.aepx")
$log = if ($built) { [regex]::Match((Get-Content "$Out\keynote.aepx" -Raw), 'LOGSTART[^<]*LOGEND').Value } else { 'build failed (no project)' }
"build: $log"
$comps = ($log -replace "LOGSTART|LOGEND", "") -split ";" | ForEach-Object { $_.Trim() } | Where-Object { $_ -match " ok$" } | ForEach-Object { $_ -replace " ok$", "" }
$pngs = @(); $fails = @()
foreach ($c in $comps) {
  $safe = $c -replace ' ', '_'
  & "$sf\aerender.exe" -project "$Out\keynote.aepx" -comp $c -s $Frame -e $Frame -RStemplate 'Best Settings' -OMtemplate 'TIFF Sequence with Alpha' -output "$Out\r_${safe}_[#####].tif" -v ERRORS | Out-Null
  $code = $LASTEXITCODE; $tif = Get-ChildItem $Out -Filter "r_${safe}_*.tif" | Select-Object -First 1
  if ($code -ne 0 -or -not $tif) { $fails += "$c (exit $code)"; continue }
  & $ff -v error -y -i $tif.FullName -vf 'scale=-1:540,format=rgb24' "$Out\$safe.png"; $pngs += "$Out\$safe.png"
}
if ($pngs.Count -gt 1) { $in = $pngs | ForEach-Object { '-i'; $_ }; & $ff -v error -y @in -filter_complex ("hstack=inputs={0}" -f $pngs.Count) "$Out\sheet.png" 2>$null } elseif ($pngs.Count -eq 1) { Copy-Item $pngs[0] "$Out\sheet.png" -Force }
$rec = @{ when = (Get-Date).ToString('s'); test = 'showcase'; pass = ($built -and -not $fails -and $log -notmatch 'ERROR'); details = "$log | fails: $($fails -join ', ')" } | ConvertTo-Json -Compress
Add-Content -Path 'E:\AI\lgtest-temp\runs.jsonl' -Value $rec -Encoding UTF8
"rendered $($pngs.Count) comps; fails: $($fails -join ', ')"
