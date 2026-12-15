# Collects existing diagnostics. -SentryMap identifies a known matching build for older Sentry events.
param(
    [string]$Out = (Join-Path ([IO.Path]::GetTempPath()) 'liquid-glass-crash-report.md'),
    [string[]]$SentryMap = @(),
    [ValidateSet('All', 'AE', 'AI', 'PS')][string]$App = 'All'
)
$ErrorActionPreference = 'Stop'
$root = if ($env:LG_LOG_DIR) { $env:LG_LOG_DIR } else { Join-Path $env:APPDATA 'Sudo Liquid Glass' }
$repo = Split-Path $PSScriptRoot -Parent
$apps = @{ AE = 'AfterFX.exe'; AI = 'Illustrator.exe'; PS = 'Photoshop.exe' }
$selected = if ($App -eq 'All') { 'AE', 'AI', 'PS' } else { $App }
$modulePattern = 'LiquidGlass(?:Brightness\.aex|\.(?:aex|aip))'
$offsetPattern = "(?i)\b($modulePattern)\+0x([0-9a-f]{1,16})(?![0-9a-f])(?:\s+\[image timestamp ([0-9a-f]{8})\])?"

function Read-MapHeader($file, $extension) {
    $header = (Get-Content -LiteralPath $file.FullName -Encoding UTF8 -TotalCount 6) -join "`n"
    if ($header -notmatch '(?im)^\s*(LiquidGlass(?:Brightness)?)(\.(?:aex|aip))?\s*$') { return }
    $module = $Matches[1] + $(if ($Matches[2]) { $Matches[2] } else { $extension })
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

$maps = @(foreach ($project in 'aftereffects', 'illustrator') {
    $symbols = Join-Path $repo "$project\build\symbols"
    $extension = if ($project -eq 'illustrator') { '.aip' } else { '.aex' }
    Get-ChildItem -LiteralPath $symbols -Recurse -File -Filter '*.map' -ErrorAction SilentlyContinue |
        ForEach-Object { Read-MapHeader $_ $extension }
})
$manualMaps = @($SentryMap | ForEach-Object {
    $map = Read-MapHeader (Get-Item -LiteralPath $_) '.aex'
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
            $rva = [Convert]::ToUInt64($match.Groups[2].Value, 16)
            $address = '{0}+0x{1:X}' -f $module, $rva
            $key = if ($stamp) { "$address (image timestamp $stamp)" } else { $address }
            if ($resolutions.Contains($key)) { continue }
            $matching = @($overrides | Where-Object { $_.Module -eq $module -and (!$stamp -or $_.Stamp -eq $stamp) })
            if (!$matching.Count -and $stamp) { $matching = @($maps | Where-Object { $_.Module -eq $module -and $_.Stamp -eq $stamp }) }
            $resolutions[$key] = if ($matching.Count -eq 1) {
                Find-Function $matching[0] $rva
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
function Add-Section($heading) {
    $report.Add('')
    $report.Add('## ' + $heading)
    $report.Add('')
}

function Add-Lines($lines) {
    foreach ($line in $lines) { $report.Add('    ' + $line) }
}

function Read-Diagnostic($file) {
    $report.Add('File `' + $file.FullName + '`')
    $report.Add('')
    try { Get-Content -LiteralPath $file.FullName -Encoding UTF8 -ErrorAction Stop }
    catch { $report.Add('Could not read file (' + $_.Exception.Message + ').') }
}

function Add-File($file) {
    $lines = @(Read-Diagnostic $file)
    Add-Lines $lines
    Add-Offsets $lines @{} @()
    $report.Add('')
}

function Add-Native($appName) {
    $stem = $appName.ToLowerInvariant()
    Add-Section "$appName plug-in logs and crashes"
    foreach ($name in "$stem.log", "$stem.1.log") {
        $file = Get-Item -LiteralPath (Join-Path $root $name) -ErrorAction SilentlyContinue
        if ($file) { Add-File $file } else { $report.Add("No $name found.") }
    }
    $found = $false
    $crashDir = Join-Path $root 'crashes'
    foreach ($crash in Get-ChildItem -LiteralPath $crashDir -Recurse -File -Filter 'crash-*.txt' -ErrorAction SilentlyContinue |
        Sort-Object Name -Descending) {
        try { $lines = @(Get-Content -LiteralPath $crash.FullName -Encoding UTF8 -ErrorAction Stop) }
        catch { $report.Add('Could not read ' + $crash.FullName + '.'); continue }
        $crashApp = 'AE' # Reports from before the Host header were written by After Effects.
        $header = $lines -join "`n"
        if ($header -match '(?m)^Host: (AE|AI)\s*$') { $crashApp = $Matches[1] }
        elseif ($header -match '(?im)^\s*#00 LiquidGlass\.aip\+0x') { $crashApp = 'AI' }
        if ($crashApp -ne $appName) { continue }

        $found = $true
        $report.Add('')
        $report.Add('Crash text `' + $crash.FullName + '`')
        $dump = Get-Item -LiteralPath ([IO.Path]::ChangeExtension($crash.FullName, '.dmp')) -ErrorAction SilentlyContinue
        if ($dump) { $report.Add('Minidump `' + $dump.FullName + '` (' + $dump.Length + ' bytes)') }
        $report.Add('')
        Add-Lines $lines
        $stamps = @{}
        if ($header -match '(?im)^Image timestamp: ([0-9a-f]{8})\s*$') {
            $stamp = $Matches[1]
            if ($header -match "(?im)^\s*#00 ($modulePattern)\+0x") { $stamps[$Matches[1]] = $stamp }
        }
        Add-Offsets $lines $stamps @()
    }
    if (!$found) { $report.Add("No $appName plug-in crash text found.") }
}

function Add-Photoshop {
    Add-Section 'Photoshop UXP diagnostics'
    $storage = Join-Path $env:APPDATA 'Adobe\UXP\PluginsStorage\PHSP'
    $versions = @(Get-ChildItem -LiteralPath $storage -Directory -ErrorAction SilentlyContinue -ErrorVariable storageErrors)
    foreach ($problem in $storageErrors) {
        if ($problem.CategoryInfo.Category -eq 'PermissionDenied') {
            $report.Add('Photoshop PluginData search was denied at `' + $storage + '`.')
        }
    }
    $folders = @(foreach ($version in $versions) {
        foreach ($kind in 'External', 'Developer') {
            Get-Item -LiteralPath (Join-Path $version.FullName "$kind\com.liquidglass.photoshop\PluginData") -ErrorAction SilentlyContinue
        }
    })
    if (!$folders.Count) { $report.Add('No Photoshop PluginData found.'); return }
    foreach ($folder in $folders) {
        $report.Add('PluginData `' + $folder.FullName + '`')
        foreach ($name in 'ps.log', 'ps.1.log', 'steps.txt') {
            $file = Get-Item -LiteralPath (Join-Path $folder.FullName $name) -ErrorAction SilentlyContinue
            if ($file) { Add-File $file }
        }
        $marker = Get-Item -LiteralPath (Join-Path $folder.FullName 'session.open') -ErrorAction SilentlyContinue
        if ($marker) {
            $report.Add('Photoshop session did not close. The marker can also remain while the panel is open.')
            Add-File $marker
        }
        foreach ($file in Get-ChildItem -LiteralPath (Join-Path $folder.FullName 'crashes') -Recurse -File -ErrorAction SilentlyContinue) {
            if ($file.Extension -eq '.txt') { Add-File $file }
            else { $report.Add('Crash artifact `' + $file.FullName + '`') }
        }
    }
}

function Add-Sentry {
    Add-Section 'After Effects Sentry'
    $path = Join-Path $env:LOCALAPPDATA 'Temp\Adobe\After Effects\*\SentryIO-db\*.run'
    $files = @(Get-ChildItem -Path "$path\__sentry-event", "$path\__sentry-breadcrumb*" -File -Force -ErrorAction SilentlyContinue)
    if (!$files.Count) { $report.Add('No After Effects Sentry run found.'); return }
    foreach ($run in $files | Group-Object DirectoryName) {
        $report.Add('Run `' + $run.Name + '`')
        $report.Add('')
        $stamps = @{}
        $lines = @(foreach ($file in $run.Group) {
            try {
                $raw = Read-Sentry $file
                Get-SentryStrings $raw
                if ($file.Name -eq '__sentry-event' -and $raw.TrimStart().StartsWith('{')) {
                    try { $event = ConvertFrom-Json -InputObject $raw } catch { $event = $null }
                    foreach ($image in $event.debug_meta.images) {
                        if ($image.code_file -match "(?i)\b($modulePattern)$") {
                            $module = $Matches[1]
                            if ($image.code_id -match '^([0-9a-f]{8})[0-9a-f]+$') { $stamps[$module] = $Matches[1] }
                        }
                    }
                }
            } catch { $report.Add('Could not read `' + $file.Name + '` (' + $_.Exception.Message + ').') }
        })
        $lines = @($lines | Select-Object -Unique)
        if ($lines.Count) {
            Add-Lines $lines
            Add-Offsets $lines $stamps $manualMaps
        } else { $report.Add('No Liquid Glass or selector strings found in this run.') }
        $report.Add('')
    }
}

function Add-WindowsRecord($item) {
    $event = $item.Event
    $report.Add(('{0:u} {1} ID {2} ({3})' -f $event.TimeCreated.ToUniversalTime(), $item.Exe, $event.Id, $event.ProviderName))
    $report.Add('')
    $lines = @($event.Message -split '\r?\n')
    $stamps = @{}
    if ($item.Module -and $item.Stamp -match '^(?:0x)?([0-9a-f]{8})$') { $stamps[$item.Module] = $Matches[1] }
    if ($item.Module -and $item.Offset -match '^(?:0x)?([0-9a-f]{1,16})$') {
        $lines += $item.Module + '+0x' + $Matches[1]
    }
    Add-Lines $lines
    Add-Offsets $lines $stamps @()
    $report.Add('')
}

function Add-WindowsEvents {
    Add-Section 'Windows Application events naming Liquid Glass'
    $pluginEvents = [Collections.Generic.List[object]]::new()
    $illustratorCrashes = [Collections.Generic.List[object]]::new()
    $errors = @()
    Get-WinEvent -FilterHashtable @{ LogName = 'Application'; Id = 1000, 1001 } -ErrorAction SilentlyContinue -ErrorVariable errors |
        ForEach-Object {
            $event = $_
            $fields = @{}
            foreach ($field in ([xml]$event.ToXml()).Event.EventData.Data) {
                if ($field.Name) { $fields[$field.Name] = $field.'#text' }
            }
            $exe, $module, $stamp, $offset = if ($event.Id -eq 1000) {
                $fields.AppName, $fields.ModuleName, $fields.ModuleTimeStamp, $fields.FaultingOffset
            } else {
                $werOffset = if ($fields.EventName -match '^BEX') { $fields.P7 } else { $fields.P8 }
                $fields.P1, $fields.P4, $fields.P6, $werOffset
            }
            $exe = $exe -replace '^.*[\\/]', ''
            if ($exe -notin @($apps[$selected])) { return }

            $namedModule = if ($module -match "(?i)\b($modulePattern)$") { $Matches[1] }
            $item = @{ Event = $event; Exe = $exe; Fields = $fields; Module = $namedModule; Stamp = $stamp; Offset = $offset }
            if ($namedModule -or ($fields.Values -join ' ') -match "(?i)\b$modulePattern\b" -or $event.Message -match "(?i)\b$modulePattern\b") {
                $pluginEvents.Add($item)
            } elseif ($exe -eq $apps.AI -and ($event.Id -eq 1000 -or $fields.EventName -match '^(AppCrash|BEX)')) {
                $illustratorCrashes.Add($item)
            }
        }
    foreach ($errorRecord in $errors) {
        if ($errorRecord.FullyQualifiedErrorId -notlike 'NoMatchingEventsFound*') {
            $report.Add('Could not read the Windows Application log (' + $errorRecord.Exception.Message + ').')
        }
    }
    if (!$pluginEvents.Count) { $report.Add('No matching plug-in events found.') }
    foreach ($item in $pluginEvents) { Add-WindowsRecord $item }

    if ('AI' -in $selected) {
        Add-Section 'Illustrator host crash records'
        # Windows Error Reporting gives the archive path for each retained host report.
        $seen = @{}
        foreach ($item in $illustratorCrashes) { Add-WindowsRecord $item }
        foreach ($item in $illustratorCrashes.ToArray() + @($pluginEvents | Where-Object Exe -eq $apps.AI)) {
            if ($item.Fields.StorePath) {
                $dir = $item.Fields.StorePath -replace '^\\\\\?\\', ''
                $file = Get-Item -LiteralPath (Join-Path $dir 'Report.wer') -ErrorAction SilentlyContinue
                if ($file -and !$seen.ContainsKey($file.FullName)) { $seen[$file.FullName] = $true; Add-File $file }
            }
        }
        if (!$illustratorCrashes.Count) { $report.Add('No Windows crash entries for Illustrator itself found.') }
        if (!$seen.Count) { $report.Add('No retained Illustrator WER files found at the paths recorded in the events.') }
    }
}

$report = [Collections.Generic.List[string]]::new()
$report.Add('# Liquid Glass for Adobe crash report')
if ('AE' -in $selected) { Add-Native 'AE'; Add-Sentry }
if ('AI' -in $selected) { Add-Native 'AI' }
if ('PS' -in $selected) { Add-Photoshop }
Add-WindowsEvents

$destination = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Out)
[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destination)) | Out-Null
[IO.File]::WriteAllLines($destination, $report)
Write-Host "Report $destination"

