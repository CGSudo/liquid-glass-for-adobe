# Builds LiquidGlass.aip (Illustrator Live Effect) and installs it into Illustrator's Plug-ins folder.
#   powershell -ExecutionPolicy Bypass -File build.ps1 [-SDK <unzipped Illustrator SDK>] [-NoInstall]
param(
    [string]$SDK = "E:\AI\SDK\AI_2026_SDK_Win\Adobe Illustrator 2026 SDK",
    # Unpacked Microsoft.Web.WebView2 NuGet package (nuget.org/packages/Microsoft.Web.WebView2).
    [string]$WebView2 = "E:\AI\SDK\webview2\pkg",
    [switch]$NoInstall
)
$ErrorActionPreference = "Stop"
$here = $PSScriptRoot

# Rust engine as a static lib (MSVC, /MD).
cargo build -p glass_core --release --manifest-path (Join-Path $here "..\Cargo.toml")
if ($LASTEXITCODE) { throw "cargo build failed" }

# PIPL resource, same bytes as the SDK's tools/pipl/create_pipl.py (big-endian ints): kind SPEA, ivrs 2, entry PluginMain, name.
function New-Pipl($name, $out) {
    $ms = New-Object IO.MemoryStream
    function U32($v) { $b = [BitConverter]::GetBytes([uint32]$v); [Array]::Reverse($b); $ms.Write($b, 0, 4) }
    function Str($s) { $b = [Text.Encoding]::ASCII.GetBytes($s); $ms.Write($b, 0, $b.Length) }
    function Pad($s) { $s + ("`0" * ((4 - $s.Length % 4) % 4)) }
    U32 1; U32 0; U32 4
    Str "ADBEkind"; U32 0; U32 4; Str "SPEA"
    Str "ADBEivrs"; U32 0; U32 4; U32 2
    $e = Pad "PluginMain`0`0`0`0"; Str "ADBEwx86"; U32 0; U32 $e.Length; Str $e
    $n = Pad $name; Str "ADBEpinm"; U32 0; U32 $n.Length; Str $n
    [IO.File]::WriteAllBytes($out, $ms.ToArray())
}
New-Pipl "LiquidGlass" (Join-Path $here "plugin.pipl")

# Inline the settings panel assets as UTF-8. PowerShell 5.1 text cmdlets can corrupt Unicode.
$html = [IO.File]::ReadAllText((Join-Path $here "ui\panel.html"), [Text.Encoding]::UTF8)
$cssTag = '<link rel="stylesheet" href="../../photoshop/panel.css">'
if (-not $html.Contains($cssTag)) { throw "Missing Illustrator panel stylesheet link" }
$css = [IO.File]::ReadAllText((Join-Path $here "..\photoshop\panel.css"), [Text.Encoding]::UTF8)
$html = $html.Replace($cssTag, "<style>`n$css</style>")
New-Item -ItemType Directory -Force (Join-Path $here "build") | Out-Null
$helpFile = Join-Path $here "build\help.js"
& node (Join-Path $here "ui\gen_help.js") $helpFile
if ($LASTEXITCODE) { throw "Illustrator help generation failed" }
foreach ($name in "looks.js", "help.js", "panel.js") {
    $file = if ($name -eq "help.js") { $helpFile } else { Join-Path $here "..\photoshop\$name" }
    $source = [IO.File]::ReadAllText($file, [Text.Encoding]::UTF8)
    $tag = '<script src="../../photoshop/{0}"></script>' -f $name
    if (-not $html.Contains($tag)) { throw "Missing Illustrator panel script tag for $name" }
    $html = $html.Replace($tag, "<script>`n$source</script>")
}
[IO.File]::WriteAllText((Join-Path $here "build\panel.html"), $html, (New-Object Text.UTF8Encoding $false))

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msbuild = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find "MSBuild\**\Bin\MSBuild.exe" | Select-Object -First 1
$toolset = if ((& $vswhere -latest -products * -property catalog_productLineVersion) -ge 2022) { "v143" } else { "v142" }
$winsdk = (Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\Include" -Directory | Sort-Object Name | Select-Object -Last 1).Name
& $msbuild (Join-Path $here "LiquidGlass.vcxproj") /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=$toolset `
    /p:WindowsTargetPlatformVersion=$winsdk "/p:AISDK=$SDK" "/p:WV2=$WebView2" /m /v:m /nologo
if ($LASTEXITCODE) { throw "msbuild failed" }
$aip = Join-Path $here "build\LiquidGlass.aip"
Write-Host "Built $aip"
$versionHeader = Get-Content -LiteralPath (Join-Path $here "Source\LiquidGlassDialog.h") -Raw -Encoding UTF8
if ($versionHeader -notmatch 'kVersion = "([0-9]+\.[0-9]+\.[0-9]+)"') { throw "Missing plug-in version" }
$symbols = Join-Path $here "build\symbols\$($Matches[1])"
New-Item -ItemType Directory -Force $symbols | Out-Null
Copy-Item -LiteralPath (Join-Path $here "build\LiquidGlass.pdb"), (Join-Path $here "build\LiquidGlass.map") -Destination $symbols
Write-Host "Symbols $symbols"
if ($NoInstall) { return }

# Program Files needs admin: copy through one elevated process (UAC prompt). Also removes the old
# File > Scripts prototype, so the Effect menu is the only Liquid Glass in Illustrator.
foreach ($ai in Get-ChildItem "C:\Program Files\Adobe\Adobe Illustrator *" -Directory) {
    $dest = Join-Path $ai.FullName "Plug-ins\Liquid Glass"
    Start-Process powershell -Verb RunAs -Wait -ArgumentList "-NoProfile -Command New-Item -ItemType Directory -Force '$dest' | Out-Null; Copy-Item -LiteralPath '$aip' -Destination '$dest' -Force; Remove-Item -Force -ErrorAction SilentlyContinue '$($ai.FullName)\Presets\*\Scripts\Liquid Glass.jsx', '$($ai.FullName)\Presets\*\Scripts\lgcli.exe'"
    Write-Host "Installed -> $dest"
}
