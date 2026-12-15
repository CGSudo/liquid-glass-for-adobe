param([string]$FFmpeg = "ffmpeg")
$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot
$video = "out/liquid-glass-promo.mp4"
$webp = "out/liquid-glass-promo.webp"
New-Item -ItemType Directory -Force out/frames | Out-Null

function Invoke-Export([string[]]$Options) {
  & $FFmpeg -hide_banner -loglevel error -y @Options
  if ($LASTEXITCODE -ne 0) { throw "FFmpeg exited with code $LASTEXITCODE" }
}

foreach ($quality in 74, 66, 58) {
  Invoke-Export @("-i", $video, "-an", "-vf", "fps=15,scale=960:-2:flags=lanczos", "-c:v", "libwebp_anim", "-quality", "$quality", "-compression_level", "5", "-loop", "0", $webp)
  if ((Get-Item -LiteralPath $webp).Length -lt 5000000) { break }
}
if ((Get-Item -LiteralPath $webp).Length -ge 5000000) { throw "The animated WebP exceeds 5 MB" }

$frames = [ordered]@{
  "01-reveal" = "2.800"
  "02-pain" = "7.700"
  "03-apply" = "14.100"
  "04-merge" = "20.900"
  "05-hosts" = "25.500"
  "06-end" = "31.000"
}
foreach ($beat in $frames.Keys) {
  Invoke-Export @("-ss", $frames[$beat], "-i", $video, "-frames:v", "1", "-update", "1", "out/frames/$beat.png")
}
Copy-Item -LiteralPath "out/frames/01-reveal.png" -Destination "out/poster.png" -Force
