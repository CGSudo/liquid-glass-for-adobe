# Tests the collector with fake app data, build maps and Windows events in the same scratch tree.
$ErrorActionPreference = 'Stop'
$temp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd('\') + '\'
$root = Join-Path $temp ('glass-report-test-' + [guid]::NewGuid().ToString('N'))
$previous = @{}
foreach ($name in 'APPDATA', 'LOCALAPPDATA', 'LG_LOG_DIR') { $previous[$name] = [Environment]::GetEnvironmentVariable($name) }
$env:APPDATA = Join-Path $root 'roaming'
$env:LOCALAPPDATA = Join-Path $root 'local'
$env:LG_LOG_DIR = Join-Path $root 'native'

function Fixture($path, $text, $encoding = [Text.Encoding]::UTF8) {
    $file = Join-Path $root $path
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file)) | Out-Null
    [IO.File]::WriteAllText($file, $text, $encoding)
}

function Test-Map($project, $module, $stamp, $symbol) {
    Fixture "$project\build\symbols\1.2.3\$module.map" @"
 $module

 Timestamp is $stamp

 Preferred load address is 0000000180000000

 0001:00000000 00000200H .text CODE
 0001:00000010 $symbol 0000000180001010 f test.obj
"@
}

function Test-Event($id, $message, $fields) {
    $data = foreach ($key in $fields.Keys) {
        '<Data Name="{0}">{1}</Data>' -f $key, [Security.SecurityElement]::Escape($fields[$key])
    }
    [pscustomobject]@{ Id = $id; ProviderName = 'fixture'; Message = $message; TimeCreated = Get-Date
        Xml = '<Event><EventData>' + ($data -join '') + '</EventData></Event>' } |
        Add-Member -MemberType ScriptMethod -Name ToXml -Value { $this.Xml } -PassThru
}

function Get-WinEvent {
    [CmdletBinding()] param([hashtable]$FilterHashtable)
    if ($FilterHashtable.LogName -ne 'Application' -or ($FilterHashtable.Id -join ',') -ne '1000,1001') { throw 'Unexpected event filter' }
    Test-Event 1000 'fixture AE application error' @{
        AppName = 'AfterFX.exe'; ModuleName = 'LiquidGlassBrightness.aex'; ModuleTimeStamp = '89ABCDEF'; FaultingOffset = '00001011'
    }
    Test-Event 1001 'fixture AI plug-in WER' @{
        P1 = 'Illustrator.exe'; P4 = 'LiquidGlass.aip'; P6 = '12345678'; P7 = '00001014'; P8 = 'c0000005'; EventName = 'BEX64'
    }
    Test-Event 1001 'fixture PS application error' @{
        P1 = 'Photoshop.exe'; P4 = 'LiquidGlass.aex'; P6 = '12345678'; P8 = '00001015'; EventName = 'APPCRASH'
    }
    Test-Event 1001 'fixture AI host crash' @{
        P1 = 'Illustrator.exe'; P4 = 'Illustrator.exe'; EventName = 'APPCRASH'; StorePath = (Join-Path (Split-Path $env:APPDATA -Parent) 'WER\ai')
    }
    Test-Event 1000 'unrelated crash' @{ AppName = 'Photoshop.exe'; ModuleName = 'another.dll' }
}

function Require-Text($reportText, $expected) {
    if (!$reportText.Contains($expected)) { throw "Missing report text: $expected" }
}

try {
    $ps = 'roaming\Adobe\UXP\PluginsStorage\PHSP'
    $external = "$ps\27\External\com.liquidglass.photoshop\PluginData"
    $developer = "$ps\28\Developer\com.liquidglass.photoshop\PluginData"
    Fixture "$external\ps.log" ('PS current caf' + [char]0xe9)
    Fixture "$external\ps.1.log" 'PS rotated fixture'
    Fixture "$external\crashes\err-123.txt" 'PS error fixture'
    Fixture "$external\steps.txt" 'PS steps fixture'
    Fixture "$external\session.open" 'PS open fixture'
    Fixture "$developer\ps.log" 'PS developer fixture'
    Fixture 'native\ae.log' 'AE current fixture'
    Fixture 'native\ae.1.log' 'AE rotated fixture'
    Fixture 'native\ai.log' 'AI current fixture'
    Fixture 'native\ai.1.log' 'AI rotated fixture'
    Fixture 'native\crashes\crash-ae\crash-ae.txt' "Image timestamp: 12345678`n  #00 LiquidGlass.aex+0x1012"
    Fixture 'native\crashes\crash-ae\crash-ae.dmp' 'MDMP'
    Fixture 'native\crashes\crash-ai\crash-ai.txt' "Host: AI`n  #00 LiquidGlass.aip+0x1013 [image timestamp 12345678]"
    Fixture 'WER\ai\Report.wer' 'AI WER archive fixture' ([Text.Encoding]::Unicode)
    $sentry = 'local\Temp\Adobe\After Effects\27.0\SentryIO-db'
    Fixture "$sentry\fresh.run\__sentry-event" '{"debug_meta":{"images":[{"code_file":"LiquidGlass.aex","code_id":"1234567800230000"}]}}' ([Text.UTF8Encoding]::new($false))
    Fixture "$sentry\fresh.run\__sentry-breadcrumb1" 'selector 15 LiquidGlass.aex+0x00001017' ([Text.Encoding]::Unicode)
    Fixture "$sentry\older.run\__sentry-breadcrumb1" 'LiquidGlass.aex+0x0003EA93' ([Text.Encoding]::Unicode)
    Test-Map 'aftereffects' 'LiquidGlass' '12345678' 'AeRender'
    Test-Map 'aftereffects' 'LiquidGlassBrightness' '89ABCDEF' 'BrightnessRender'
    Test-Map 'illustrator' 'LiquidGlass' '12345678' 'AiRender'
    $tool = Join-Path $root 'tools\crash_report.ps1'
    Fixture 'tools\empty' ''
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'crash_report.ps1') -Destination $tool

    $out = Join-Path $root 'report.md'
    & $tool -Out $out
    $reportText = Get-Content -LiteralPath $out -Encoding UTF8 -Raw
    foreach ($token in ('PS current caf' + [char]0xe9), 'PS rotated fixture', 'PS error fixture', 'PS steps fixture',
        'Photoshop session did not close', 'PS developer fixture', 'AE current fixture', 'AE rotated fixture',
        'AI current fixture', 'AI rotated fixture', 'crash-ae.dmp', 'AI WER archive fixture', 'fixture AI host crash',
        'LiquidGlass.aex+0x1017 (image timestamp 12345678) = AeRender+0x7', 'LiquidGlass.aex+0x3EA93 = no matching map',
        'LiquidGlass.aex+0x1012 (image timestamp 12345678) = AeRender+0x2', 'LiquidGlass.aip+0x1013 (image timestamp 12345678) = AiRender+0x3',
        'LiquidGlass.aip+0x1014 (image timestamp 12345678) = AiRender+0x4', 'LiquidGlass.aex+0x1015 (image timestamp 12345678) = AeRender+0x5',
        'LiquidGlassBrightness.aex+0x1011 (image timestamp 89ABCDEF) = BrightnessRender+0x1') { Require-Text $reportText $token }
    if ($reportText.Contains('unrelated crash')) { throw 'Included unrelated Windows event' }

    foreach ($app in 'AE', 'AI', 'PS') {
        & $tool -App $app -Out $out
        $reportText = Get-Content -LiteralPath $out -Encoding UTF8 -Raw
        if ($reportText.Contains('AE current fixture') -ne ($app -eq 'AE') -or
            $reportText.Contains('AI current fixture') -ne ($app -eq 'AI')) { throw "Wrong native logs for $app" }
        if ($reportText.Contains('PS steps fixture') -ne ($app -eq 'PS') -or
            $reportText.Contains('## After Effects Sentry') -ne ($app -eq 'AE') -or
            $reportText.Contains('fixture AI host crash') -ne ($app -eq 'AI')) { throw "Wrong sections for $app" }
    }
    Write-Host 'PASS crash reports for All, AE, AI, PS, Windows events and matching maps'
} finally {
    foreach ($name in $previous.Keys) { [Environment]::SetEnvironmentVariable($name, $previous[$name]) }
    $full = [IO.Path]::GetFullPath($root)
    if ($full.StartsWith($temp, [StringComparison]::OrdinalIgnoreCase) -and (Split-Path $full -Leaf) -match '^glass-report-test-[0-9a-f]{32}$') {
        Remove-Item -LiteralPath $full -Recurse -Force -ErrorAction SilentlyContinue
    }
}
