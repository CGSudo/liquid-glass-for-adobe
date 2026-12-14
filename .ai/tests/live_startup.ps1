$ErrorActionPreference = 'Stop'
$sf='C:\Program Files\Adobe\Adobe After Effects 2027\Support Files'; $d='E:\AI\lgtest-temp\live'; $done="$d\done.flag"
New-Item -ItemType Directory -Force $d | Out-Null; Get-ChildItem $d -File | Remove-Item -Force
$guard = Start-Process powershell -Verb RunAs -PassThru -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File',"$PSScriptRoot\startup_guard.ps1",'-Src',"$PSScriptRoot\live.jsx",'-Done',$done
$dst = 'C:\Program Files\Adobe\Adobe After Effects 2027\Support Files\Scripts\Startup\zz_lg_live_test.jsx'
for ($i=0; $i -lt 30 -and -not (Test-Path $dst); $i++) { Start-Sleep 1 }
if (-not (Test-Path $dst)) { New-Item $done -ItemType File | Out-Null; throw 'startup script not installed (UAC declined?)' }
$env:LG_TEST_INSTANCE='1'; $env:LG_TEST_DIR=$d
$p = Start-Process "$sf\AfterFX.exe" -ArgumentList '-m' -WindowStyle Minimized -PassThru
for ($i=0; $i -lt 60; $i++) { Start-Sleep 3; if ($p.HasExited -or (Test-Path "$d\live.aepx")) { break } }
"after {0}s: AE exited={1} result saved={2}" -f (($i+1)*3), $p.HasExited, (Test-Path "$d\live.aepx")
if (Test-Path "$d\live.aepx") { [regex]::Match((Get-Content "$d\live.aepx" -Raw), 'LOGSTART[^<]*LOGEND').Value }
if (-not $p.HasExited) { Start-Sleep 2; $p.Refresh(); $h = $p.MainWindowHandle
  Add-Type -Namespace LG -Name Win -MemberDefinition '[DllImport("user32.dll")] public static extern bool PostThreadMessage(uint t, uint m, IntPtr w, IntPtr l); [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, IntPtr p);'
  if ($h -and $h -ne [IntPtr]::Zero) { [LG.Win]::PostThreadMessage([LG.Win]::GetWindowThreadProcessId($h, [IntPtr]::Zero), 0x12, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null }
  "quit sent; exited cleanly: $($p.WaitForExit(90000))" }
New-Item $done -ItemType File -Force | Out-Null
$guard.WaitForExit(30000) | Out-Null
"startup script removed: $(-not (Test-Path $dst))"
if (Test-Path "$d\live.aepx") { & "$sf\aerender.exe" -project "$d\live.aepx" -v ERRORS | Out-Null; "render exit $LASTEXITCODE, frames $((Get-ChildItem $d -Filter *.tif).Count)" }
