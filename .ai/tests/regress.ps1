# Re-renders saved test projects with the installed build and compares every frame to the earlier renders (exact pixels).
$ErrorActionPreference = 'Stop'
$sf = 'C:\Program Files\Adobe\Adobe After Effects 2027\Support Files'
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @'
using System; using System.Drawing; using System.Drawing.Imaging; using System.Runtime.InteropServices;
public static class PixDiff {
  public static long Count(string a, string b) {
    using (var x = new Bitmap(a)) using (var y = new Bitmap(b)) {
      if (x.Width != y.Width || x.Height != y.Height) return -1;
      var r = new Rectangle(0, 0, x.Width, x.Height);
      var dx = x.LockBits(r, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb); var dy = y.LockBits(r, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
      int n = dx.Stride * x.Height; var ba = new byte[n]; var bb = new byte[n];
      Marshal.Copy(dx.Scan0, ba, 0, n); Marshal.Copy(dy.Scan0, bb, 0, n); x.UnlockBits(dx); y.UnlockBits(dy);
      long d = 0; for (int i = 0; i < n; i += 4) if (ba[i] != bb[i] || ba[i+1] != bb[i+1] || ba[i+2] != bb[i+2] || ba[i+3] != bb[i+3]) d++;
      return d;
    }
  }
}
'@ -ReferencedAssemblies System.Drawing
$cases = @(
  @{ name = 'test projects 8-bit (basic, look, merge, shape layer, clip alpha, wobble)'; proj = 'E:\AI\lgtest-temp\ae2027-fixed\lg_8bit.aepx'; old = 'E:\AI\lgtest-temp\ae2027-fixed' },
  @{ name = '16-bit project'; proj = 'E:\AI\lgtest-temp\ae2027-fixed\lg_16bit.aepx'; old = 'E:\AI\lgtest-temp\ae2027-fixed' },
  @{ name = '32-bit project'; proj = 'E:\AI\lgtest-temp\ae2027-fixed\lg_32bit.aepx'; old = 'E:\AI\lgtest-temp\ae2027-fixed' },
  @{ name = '0.8.0 direct-on-layer keynote (hidden backdrop helpers)'; proj = 'E:\AI\lgtest-temp\ab\direct\keynote.aepx'; old = 'E:\AI\lgtest-temp\ab\direct' }
)
foreach ($c in $cases) {
  $out = Join-Path $env:TEMP ('lgreg-' + [guid]::NewGuid().ToString('N')); New-Item -ItemType Directory $out | Out-Null
  $copy = Join-Path $out 'p.aepx'; Copy-Item $c.proj $copy
  # Same output names as before, into the new folder: point every output module at it by re-saving the paths in the XML copy.
  $xml = Get-Content $copy -Raw; $xml = $xml.Replace([IO.Path]::GetDirectoryName($c.proj).Replace('\', '/'), $out.Replace('\', '/')).Replace([IO.Path]::GetDirectoryName($c.proj), $out)
  [IO.File]::WriteAllText($copy, $xml)
  & "$sf\aerender.exe" -project $copy -v ERRORS | Out-Null
  $new = Get-ChildItem $out -Filter *.tif
  $same = 0; $diff = 0; $missing = 0; $worst = 0
  foreach ($f in $new) {
    $o = Join-Path $c.old $f.Name
    if (-not (Test-Path $o)) { $missing++; continue }
    $d = [PixDiff]::Count($o, $f.FullName)
    if ($d -eq 0) { $same++ } else { $diff++; if ($d -gt $worst) { $worst = $d } }
  }
  "{0}: {1} frames identical, {2} differ (worst {3} px), {4} without an old frame" -f $c.name, $same, $diff, $worst, $missing
  Remove-Item $out -Recurse -Force
}
