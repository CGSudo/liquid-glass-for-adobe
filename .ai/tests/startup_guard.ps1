# Elevated: puts the live test in AE's Startup scripts folder, waits for the test to finish (or 6 min), then removes it.
param([string]$Src, [string]$Done)
$dst = 'C:\Program Files\Adobe\Adobe After Effects 2027\Support Files\Scripts\Startup\zz_lg_live_test.jsx'
Copy-Item $Src $dst -Force
$sw = [Diagnostics.Stopwatch]::StartNew()
while (-not (Test-Path $Done) -and $sw.Elapsed.TotalMinutes -lt 6) { Start-Sleep 2 }
Remove-Item $dst -Force
