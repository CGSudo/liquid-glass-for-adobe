# Opens a saved .aep in a hidden AE 2027, runs dump_settings.jsx and writes the raw facts to <Out>\<name>.txt.
param([string]$Project, [string]$Out = 'E:\AI\lgtest-temp\dump')
$ErrorActionPreference = 'Stop'
$sf = 'C:\Program Files\Adobe\Adobe After Effects 2027\Support Files'
New-Item -ItemType Directory -Force $Out | Out-Null; Remove-Item "$Out\dump.aepx" -ErrorAction SilentlyContinue
$env:LG_TEST_INSTANCE = '1'; $env:LG_TEST_DIR = $Out; $env:LG_DUMP_PROJECT = $Project
$p = Start-Process "$sf\AfterFX.exe" -ArgumentList '-noui', '-m', '-r', "$PSScriptRoot\dump_settings.jsx" -PassThru
if (-not $p.WaitForExit(300000) -or -not (Test-Path "$Out\dump.aepx")) { throw "dump failed for $Project" }
$xml = Get-Content "$Out\dump.aepx" -Raw -Encoding UTF8
$parts = [regex]::Matches($xml, 'LOGSTART(.*?)LOGEND', 'Singleline') | ForEach-Object { $_.Groups[1].Value }
$text = [System.Net.WebUtility]::HtmlDecode(($parts -join "`n")) -creplace '\s+(?=[CLPEX]\|)', "`n"
$name = [IO.Path]::GetFileNameWithoutExtension($Project)
[IO.File]::WriteAllText("$Out\$name.txt", $text, (New-Object Text.UTF8Encoding $false))
"$name : $(($text -split "`n" | Where-Object { $_ -match '^\w\|' }).Count) facts"
