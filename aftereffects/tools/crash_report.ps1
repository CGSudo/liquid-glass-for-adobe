# Compatibility for older support links.
param(
    [string]$Out,
    [string[]]$SentryMap,
    [string]$App
)
& (Join-Path $PSScriptRoot '..\..\tools\crash_report.ps1') @PSBoundParameters
