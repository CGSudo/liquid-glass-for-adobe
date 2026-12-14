# Liquid Group test matrix: builds matrix.jsx projects in a hidden AE 2027, renders each, checks results. Prints PASS/FAIL lines.
$ErrorActionPreference = 'Stop'
$sf = 'C:\Program Files\Adobe\Adobe After Effects 2027\Support Files'
$d = 'E:\AI\lgtest-temp\matrix'; New-Item -ItemType Directory -Force $d | Out-Null; Get-ChildItem $d -Recurse -File | Remove-Item -Force
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @'
using System; using System.Drawing; using System.Drawing.Drawing2D; using System.Drawing.Imaging; using System.Runtime.InteropServices;
public static class Cmp {
  static byte[] Bytes(Bitmap b, out int stride) { var r = new Rectangle(0, 0, b.Width, b.Height); var d = b.LockBits(r, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
    stride = d.Stride; var a = new byte[d.Stride * b.Height]; Marshal.Copy(d.Scan0, a, 0, a.Length); b.UnlockBits(d); return a; }
  public static long Exact(string a, string b) { using (var x = new Bitmap(a)) using (var y = new Bitmap(b)) { int s; var p = Bytes(x, out s); var q = Bytes(y, out s); long n = 0; for (int i = 0; i < p.Length; i += 4) if (p[i] != q[i] || p[i+1] != q[i+1] || p[i+2] != q[i+2]) n++; return n; } }
  // Mean absolute RGB difference (0..255); `a` is scaled to b's size first when they differ.
  public static double Mean(string a, string b) { using (var x0 = new Bitmap(a)) using (var y = new Bitmap(b)) using (var x = new Bitmap(y.Width, y.Height)) {
      using (var g = Graphics.FromImage(x)) { g.InterpolationMode = InterpolationMode.HighQualityBilinear; g.DrawImage(x0, 0, 0, y.Width, y.Height); }
      int s; var p = Bytes(x, out s); var q = Bytes(y, out s); double t = 0; for (int i = 0; i < p.Length; i += 4) t += Math.Abs(p[i] - q[i]) + Math.Abs(p[i+1] - q[i+1]) + Math.Abs(p[i+2] - q[i+2]); return t / (p.Length / 4 * 3.0); } }
}
'@ -ReferencedAssemblies System.Drawing
function Check($ok, $what) { if ($ok) { "PASS  $what" } else { "FAIL  $what" } }

$env:LG_TEST_INSTANCE = '1'; $env:LG_TEST_DIR = $d
$p = Start-Process "$sf\AfterFX.exe" -ArgumentList '-noui', '-m', '-r', "$PSScriptRoot\matrix.jsx" -PassThru
if (-not $p.WaitForExit(240000)) { throw 'build instance hung' }
$log = [regex]::Match((Get-Content "$d\log.aepx" -Raw), 'LOGSTART[^<]*LOGEND').Value
"build log: $log"
Check ($log -notmatch 'ERROR|fail') 'scripts ran without errors'
Check ($log -match 'groups=1 layers=7') 'four drops (3 shapes + text) -> one Liquid Glass group'
Check ($log -match 'nine groups=2') 'nine drops -> second group after 8 slots'

foreach ($n in 'm8', 'm16', 'm32', 'mhalf', 'mdel', 'nine') {
  $t = [Diagnostics.Stopwatch]::StartNew()
  & "$sf\aerender.exe" -project "$d\$n.aepx" -v ERRORS -log "$d\$n.log" | Out-Null
  $code = $LASTEXITCODE; $frames = (Get-ChildItem $d -Filter "${n}_*.tif").Count
  $want = if ($n -eq 'nine') { 1 } else { 60 }
  Check ($code -eq 0 -and $frames -eq $want) ("{0}: exit {1}, {2}/{3} frames, {4:n0} s" -f $n, $code, $frames, $want, $t.Elapsed.TotalSeconds)
}
# MFR on must equal MFR off, every frame.
$mo = Join-Path $d 'mfr'; New-Item -ItemType Directory -Force $mo | Out-Null
& "$sf\aerender.exe" -project "$d\m8.aepx" -comp 'matrix' -mfr ON 100 -RStemplate 'Best Settings' -OMtemplate 'TIFF Sequence with Alpha' -output "$mo\m8_[#####].tif" -v ERRORS | Out-Null
$bad = 0; $cnt = 0
foreach ($f in Get-ChildItem $d -Filter 'm8_*.tif') { $o = Join-Path $mo $f.Name; if (-not (Test-Path $o)) { $bad++; continue }; $cnt++; if ([Cmp]::Exact($f.FullName, $o) -ne 0) { $bad++ } }
Check ($bad -eq 0 -and $cnt -eq 60) "MFR on = MFR off ($cnt frames compared, $bad differ)"
# Bit depths and half resolution look the same as 8-bit full.
foreach ($fr in '00000', '00030', '00045') {
  $a = "$d\m8_$fr.tif"
  $m16 = [Cmp]::Mean($a, "$d\m16_$fr.tif"); $m32 = [Cmp]::Mean($a, "$d\m32_$fr.tif"); $mh = [Cmp]::Mean($a, "$d\mhalf_$fr.tif")
  Check ($m16 -lt 2) ("frame {0}: 16-bit vs 8-bit mean diff {1:n2}" -f $fr, $m16)
  Check ($m32 -lt 2) ("frame {0}: 32-bit vs 8-bit mean diff {1:n2}" -f $fr, $m32)
  Check ($mh -lt 6) ("frame {0}: half-res vs full mean diff {1:n2}" -f $fr, $mh)
}
