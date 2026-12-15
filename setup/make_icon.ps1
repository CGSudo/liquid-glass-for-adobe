# Rasterise icon.svg with Windows WPF. No browser or external dependencies.
# Run: powershell -ExecutionPolicy Bypass -File setup/make_icon.ps1
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName PresentationCore,WindowsBase

$art = ([xml][IO.File]::ReadAllText((Join-Path $PSScriptRoot 'icon.svg'))).DocumentElement
$view = $art.viewBox.Split(' ')
$tile = $art.rect
$gradient = $art.defs.linearGradient
$merge = $art.path
$white = [Windows.Media.SolidColorBrush]::new($merge.fill)
$shape = [Windows.Media.Geometry]::Parse($merge.d)
$brush = [Windows.Media.LinearGradientBrush]::new(
    [Windows.Media.ColorConverter]::ConvertFromString($gradient.stop[0].'stop-color'),
    [Windows.Media.ColorConverter]::ConvertFromString($gradient.stop[1].'stop-color'),
    [Windows.Point]::new(0, 0), [Windows.Point]::new($gradient.x2, $gradient.y2))

$sizes = 16, 20, 24, 32, 40, 48, 64, 128, 256
$pngDir = Join-Path (Split-Path $PSScriptRoot) '.ai\brand\icon'
New-Item -ItemType Directory -Force $pngDir | Out-Null
$ico = [IO.MemoryStream]::new()
$writer = [IO.BinaryWriter]::new($ico)
$writer.Write([uint16]0)
$writer.Write([uint16]1) # ICO image type
$writer.Write([uint16]$sizes.Count)
$offset = 6 + 16 * $sizes.Count
$images = foreach ($size in $sizes) {
    $drawing = [Windows.Media.DrawingVisual]::new()
    $canvas = $drawing.RenderOpen()
    $canvas.PushTransform([Windows.Media.ScaleTransform]::new(($size / $view[2]), ($size / $view[3])))
    $canvas.DrawRoundedRectangle($brush, $null, [Windows.Rect]::new($tile.x, $tile.y, $tile.width, $tile.height), $tile.rx, $tile.rx)
    if ($size -le 24) {
        foreach ($circle in $art.g.circle) {
            $canvas.DrawEllipse($white, $null, [Windows.Point]::new($circle.cx, $circle.cy), $circle.r, $circle.r)
        }
    } else {
        $canvas.DrawGeometry($white, $null, $shape)
    }
    $canvas.Close()

    $bitmap = [Windows.Media.Imaging.RenderTargetBitmap]::new($size, $size, 96, 96, [Windows.Media.PixelFormats]::Pbgra32)
    $bitmap.Render($drawing)
    $encoder = [Windows.Media.Imaging.PngBitmapEncoder]::new()
    $encoder.Frames.Add([Windows.Media.Imaging.BitmapFrame]::Create($bitmap))
    $stream = [IO.MemoryStream]::new()
    $encoder.Save($stream)
    $png = $stream.ToArray()
    $stream.Dispose()
    [IO.File]::WriteAllBytes((Join-Path $pngDir "icon-$size.png"), $png)

    $writer.Write([byte]($size % 256)) # 0 represents 256 pixels
    $writer.Write([byte]($size % 256))
    $writer.Write([uint16]0)
    $writer.Write([uint16]1)
    $writer.Write([uint16]32)
    $writer.Write([uint32]$png.Length)
    $writer.Write([uint32]$offset)
    $offset += $png.Length
    ,$png
}
foreach ($png in $images) { $writer.Write($png) }
[IO.File]::WriteAllBytes((Join-Path $PSScriptRoot 'icon.ico'), $ico.ToArray())
$writer.Dispose()
Write-Host "Rendered $($sizes.Count) icon sizes."
