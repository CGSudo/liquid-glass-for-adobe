# Renders looklab.jsx once per look (hidden AE 2027) and tiles the results side by side into <Out>\<Scene>.png.
param([string]$Scene = 'discs', [string]$LooksFile, [string]$Out = 'E:\AI\lgtest-temp\lab')
$Looks = @((Get-Content $LooksFile -Raw | ConvertFrom-Json) | ForEach-Object { $_ | ConvertTo-Json -Compress })
$ErrorActionPreference = 'Stop'
if (Get-Process AfterFX -ErrorAction SilentlyContinue) { throw 'After Effects already running' }
$sf = 'C:\Program Files\Adobe\Adobe After Effects 2027\Support Files'
$ff = 'C:\Users\IT\AppData\Local\Microsoft\WinGet\Packages\Gyan.FFmpeg_Microsoft.Winget.Source_8wekyb3d8bbwe\ffmpeg-9.0.2-full_build\bin\ffmpeg.exe'
$pngs = @()
for ($i = 0; $i -lt $Looks.Count; $i++) {
    $d = Join-Path $Out "$Scene-$i"; New-Item -ItemType Directory -Force $d | Out-Null; Get-ChildItem $d -File | Remove-Item -Force
    $env:LG_TEST_INSTANCE = '1'; $env:LG_TEST_DIR = $d; $env:LG_SCENE = $Scene; $env:LG_LOOK = $Looks[$i]
    $p = Start-Process "$sf\AfterFX.exe" -ArgumentList '-noui', '-m', '-r', "$PSScriptRoot\looklab.jsx" -PassThru
    if (-not $p.WaitForExit(180000)) { throw 'build instance hung' }
    $log = [regex]::Match((Get-Content "$d\keynote.aepx" -Raw), 'LOGSTART[^<]*LOGEND').Value
    & "$sf\aerender.exe" -project "$d\keynote.aepx" -v ERRORS | Out-Null
    $tif = Get-ChildItem $d -Filter *.tif | Select-Object -First 1
    & $ff -v error -y -i $tif.FullName -vf 'scale=540:-1,format=rgb24' "$d\lab.png"
    $pngs += "$d\lab.png"; "look $i $log"
}
$inputs = $pngs | ForEach-Object { '-i'; $_ }
& $ff -v error -y @inputs -filter_complex ("hstack=inputs={0}" -f $pngs.Count) (Join-Path $Out "$Scene.png")
"tiled $($pngs.Count) into $(Join-Path $Out "$Scene.png")"
