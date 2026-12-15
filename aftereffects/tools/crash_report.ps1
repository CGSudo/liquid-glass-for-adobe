# Collects existing diagnostics. -SentryMap identifies a known matching build for older Sentry events.
param(
    [string]$Out = (Join-Path ([IO.Path]::GetTempPath()) 'liquid-glass-crash-report.md'),
    [string[]]$SentryMap = @()
)
$ErrorActionPreference = 'Stop'
$root = if ($env:LG_LOG_DIR) { $env:LG_LOG_DIR } else { Join-Path $env:APPDATA 'Sudo Liquid Glass' }
$symbols = Join-Path $PSScriptRoot '..\build\symbols'
$offsetPattern = '(?i)(LiquidGlass(?:Brightness)?\.aex)\+0x([0-9a-f]{1,16})(?![0-9a-f])(?:\s+\[image timestamp ([0-9a-f]{8})\])?'

function Read-MapHeader($file) {
    $header = (Get-Content -LiteralPath $file.FullName -Encoding UTF8 -TotalCount 6) -join "`n"
    if ($header -notmatch '(?im)^\s*(LiquidGlass(?:Brightness)?)(?:\.aex)?\s*$') { return }
    $module = $Matches[1] + '.aex'
    if ($header -notmatch '(?im)^\s*Timestamp is ([0-9a-f]{8})\b') { return }
    $stamp = $Matches[1]
    if ($header -notmatch '(?im)^\s*Preferred load address is ([0-9a-f]+)\b') { return }
    [pscustomobject]@{ File = $file.FullName; Module = $module; Stamp = $stamp
        Base = [Convert]::ToUInt64($Matches[1], 16); Symbols = $null; Regions = $null }
}

function Read-MapSymbols($map) {
    $map.Symbols = [Collections.Generic.List[object]]::new()
    $ranges = @{}
    $bases = @{}
    foreach ($line in Get-Content -LiteralPath $map.File -Encoding UTF8) {
        if ($line -match '^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+([0-9a-f]+)H\s+\S+\s+CODE\s*$') {
            $section = $Matches[1]
            $start = [Convert]::ToUInt64($Matches[2], 16)
            $end = $start + [Convert]::ToUInt64($Matches[3], 16)
            if (!$ranges.ContainsKey($section)) { $ranges[$section] = [Collections.Generic.List[object]]::new() }
            $ranges[$section].Add(@{ Start = $start; End = $end })
        } elseif ($line -match '^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]+)\s+f\s+') {
            $section = $Matches[1]
            if (!$ranges.ContainsKey($section)) { continue }
            $offset = [Convert]::ToUInt64($Matches[2], 16)
            $name = $Matches[3]
            $rva = [Convert]::ToUInt64($Matches[4], 16) - $map.Base
            $bases[$section] = $rva - $offset
            if ($name -match '^\?([a-z_]\w*(?:@[a-z_]\w*)*)@@') {
                $parts = $Matches[1].Split('@')
                [array]::Reverse($parts)
                $name = $parts -join '::'
            }
            $map.Symbols.Add(@{ Section = $section; RVA = $rva; Name = $name })
        }
    }
    $map.Regions = @(foreach ($section in $bases.Keys) {
        foreach ($range in $ranges[$section]) {
            @{ Section = $section; Start = $bases[$section] + $range.Start; End = $bases[$section] + $range.End }
        }
    })
}

function Find-Function($map, [uint64]$rva) {
    if ($null -eq $map.Symbols) { Read-MapSymbols $map }
    $range = $map.Regions | Where-Object { $rva -ge $_.Start -and $rva -lt $_.End } | Select-Object -First 1
    if (!$range) { return 'offset outside mapped code' }
    $nearest = $null
    foreach ($symbol in $map.Symbols) {
        if ($symbol.Section -eq $range.Section -and $symbol.RVA -ge $range.Start -and $symbol.RVA -le $rva -and
            (!$nearest -or $symbol.RVA -gt $nearest.RVA)) { $nearest = $symbol }
    }
    if (!$nearest) { return 'no function in map' }
    '{0}+0x{1:X} ({2})' -f $nearest.Name, ($rva - $nearest.RVA), (Split-Path $map.File -Leaf)
}

$maps = @(Get-ChildItem -LiteralPath $symbols -Recurse -File -Filter '*.map' -ErrorAction SilentlyContinue | ForEach-Object { Read-MapHeader $_ })
$manualMaps = @($SentryMap | ForEach-Object {
    $map = Read-MapHeader (Get-Item -LiteralPath $_)
    if (!$map) { throw "Invalid Liquid Glass map: $_" }
    $map
})

function Add-Offsets($lines, $stamps, $overrides) {
    $resolutions = [ordered]@{}
    foreach ($line in $lines) {
        foreach ($match in [regex]::Matches($line, $offsetPattern)) {
            $module = $match.Groups[1].Value
            $stamp = $match.Groups[3].Value
            if (!$stamp) { $stamp = $stamps[$module] }
            $address = $module + '+0x' + $match.Groups[2].Value.ToUpperInvariant()
            $key = if ($stamp) { "$address (image timestamp $stamp)" } else { $address }
            if ($resolutions.Contains($key)) { continue }
            $matching = @($overrides | Where-Object { $_.Module -eq $module -and (!$stamp -or $_.Stamp -eq $stamp) })
            if (!$matching.Count -and $stamp) { $matching = @($maps | Where-Object { $_.Module -eq $module -and $_.Stamp -eq $stamp }) }
            $resolutions[$key] = if ($matching.Count -eq 1) {
                Find-Function $matching[0] ([Convert]::ToUInt64($match.Groups[2].Value, 16))
            } elseif ($matching.Count -gt 1) { 'ambiguous matching maps' } else { 'no matching map' }
        }
    }
    if ($resolutions.Count) {
        $report.Add('')
        $report.Add('Mapped offsets (nearest function in the same code range)')
        $report.Add('')
        foreach ($key in $resolutions.Keys) { $report.Add(('    {0} = {1}' -f $key, $resolutions[$key])) }
    }
}

function Read-Sentry($file) {
    $stream = [IO.File]::Open($file.FullName, 'Open', 'Read', [IO.FileShare]'ReadWrite,Delete')
    try {
        $reader = [IO.BinaryReader]::new($stream)
        return [Text.Encoding]::GetEncoding(28591).GetString($reader.ReadBytes(4MB))
    } finally { $stream.Dispose() }
}

function Get-SentryStrings($raw) {
    foreach ($match in [regex]::Matches($raw, '(?:[ -~]\x00){4,}|[ -~]{4,}')) {
        $value = $match.Value.Replace("`0", '')
        foreach ($field in ($value -split '"')) {
            if ($field -match '(?i)Liquid[ _-]*Glass|selector') { $field }
        }
    }
    foreach ($match in [regex]::Matches($raw, '(?i)\bselector[^a-z0-9\r\n]{1,12}(\d+)')) {
        'selector ' + $match.Groups[1].Value
    }
}

$report = [Collections.Generic.List[string]]::new()
$report.Add('# Liquid Glass for Adobe crash report')
$report.Add('')
$report.Add('## Plug-in crash')
$report.Add('')
$crashDir = Join-Path $root 'crashes'
$crash = Get-ChildItem -LiteralPath $crashDir -File -Recurse -Filter 'crash-*.txt' -ErrorAction SilentlyContinue |
    Sort-Object Name -Descending | Select-Object -First 1
if ($crash) {
    $lines = @(Get-Content -LiteralPath $crash.FullName -Encoding UTF8)
    $report.Add('Text file `' + $crash.FullName + '`')
    $dump = Get-Item -LiteralPath ([IO.Path]::ChangeExtension($crash.FullName, '.dmp')) -ErrorAction SilentlyContinue
    if ($dump) { $report.Add('Minidump `' + $dump.FullName + '` (' + $dump.Length + ' bytes)') }
    $report.Add('')
    $lines | ForEach-Object { $report.Add('    ' + $_) }
    $crashStamps = @{}
    $header = $lines -join "`n"
    if ($header -match '(?m)^Image timestamp: ([0-9a-f]{8})\s*$') {
        $stamp = $Matches[1]
        if ($header -match '(?m)^\s*#00 (LiquidGlass(?:Brightness)?\.aex)\+0x') { $crashStamps[$Matches[1]] = $stamp }
    }
    Add-Offsets $lines $crashStamps @()
} else { $report.Add('No plug-in crash text found.') }

$report.Add('')
$report.Add('## ae.log tail')
$report.Add('')
$log = Join-Path $root 'ae.log'
if (Test-Path -LiteralPath $log) {
    $lines = @(Get-Content -LiteralPath $log -Tail 100 -Encoding UTF8)
    $lines | ForEach-Object { $report.Add('    ' + $_) }
    Add-Offsets $lines @{} @()
} else { $report.Add('No ae.log found.') }

$report.Add('')
$report.Add('## After Effects Sentry')
$report.Add('')
$sentryPath = Join-Path $env:LOCALAPPDATA 'Temp\Adobe\After Effects\*\SentryIO-db\*.run'
$latest = Get-ChildItem -Path "$sentryPath\__sentry-event" -File -Force -ErrorAction SilentlyContinue |
    Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
if (!$latest) {
    $latest = Get-ChildItem -Path "$sentryPath\__sentry-breadcrumb*" -File -Force -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
}
if ($latest) {
    $report.Add('Latest run `' + $latest.DirectoryName + '`')
    $report.Add('')
    $stamps = @{}
    $sentryLines = @(Get-ChildItem -LiteralPath $latest.DirectoryName -File -Force | Where-Object {
        $_.Name -eq '__sentry-event' -or $_.Name -like '__sentry-breadcrumb*'
    } | ForEach-Object {
        $file = $_
        try {
            $raw = Read-Sentry $file
            Get-SentryStrings $raw
            if ($file.Name -eq '__sentry-event' -and $raw.TrimStart().StartsWith('{')) {
                try { $event = ConvertFrom-Json -InputObject $raw } catch { $event = $null }
                foreach ($image in $event.debug_meta.images) {
                    if ($image.code_file -match '(?i)(LiquidGlass(?:Brightness)?\.aex)$') {
                        $module = $Matches[1]
                        if ($image.code_id -match '^([0-9a-f]{8})[0-9a-f]+$') { $stamps[$module] = $Matches[1] }
                    }
                }
            }
        } catch { $report.Add('Could not read `' + $file.Name + '` (' + $_.Exception.Message + ').') }
    } | Select-Object -Unique)
    if ($sentryLines.Count) {
        $sentryLines | ForEach-Object { $report.Add('    ' + $_) }
        Add-Offsets $sentryLines $stamps $manualMaps
    } else { $report.Add('No Liquid Glass or selector strings found in this run.') }
} else { $report.Add('No After Effects Sentry run found.') }

$destination = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Out)
[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destination)) | Out-Null
[IO.File]::WriteAllLines($destination, $report)
Write-Host "Report $destination"
