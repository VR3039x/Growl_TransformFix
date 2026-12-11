<#
.SYNOPSIS
    Print the useful lines from Growl_transformFix.log.

.DESCRIPTION
    The log folder defaults to Documents\My Games\Skyrim Special Edition\SKSE.

.EXAMPLE
    .\check-log.ps1
    .\check-log.ps1 -Wait 300
    .\check-log.ps1 -Raw
#>

param(
    [string]$LogDir,
    [string]$Name = 'Growl_transformFix.log',
    [switch]$Raw,
    [int]$Wait = 0
)

$ErrorActionPreference = 'Continue'

if (-not $LogDir) {
    $docs = [Environment]::GetFolderPath('MyDocuments')
    $LogDir = Join-Path $docs 'My Games\Skyrim Special Edition\SKSE'
}
$log = Join-Path $LogDir $Name

if ($Wait -gt 0) {
    $deadline = (Get-Date).AddSeconds($Wait)
    while ((Get-Date) -lt $deadline) {
        if (Test-Path -LiteralPath $log) {
            if (((Get-Date) - (Get-Item -LiteralPath $log).LastWriteTime).TotalSeconds -lt 90) { break }
        }
        Start-Sleep -Seconds 5
    }
}

if (-not (Test-Path -LiteralPath $log)) {
    "no log at $log"
    exit 1
}

$file = Get-Item -LiteralPath $log
"log   : $($file.FullName)"
"size  : $($file.Length) bytes"
"wrote : $($file.LastWriteTime)"

$lines = Get-Content -LiteralPath $log

function Show {
    param([string]$Pattern)
    $hit = $lines | Where-Object { $_ -match $Pattern }
    if ($hit) { $hit } else { 'none' }
}

''
'--- init ---'
Show '\[init\]|\[cfg\]|\[gate\]'
''
'--- casts and audits ---'
Show '\[cast\]|\[audit\]|\[watch\]'
''
'--- problems ---'
Show '\[error\]|\[warning\]|NOT FOUND|inert'
''
'--- verdicts ---'
Show '\[audit\] verdict='

if ($Raw) {
    ''
    '--- all matched ---'
    Show 'Growl_transformFix|\[init\]|\[cfg\]|\[gate\]|\[cast\]|\[audit\]|\[watch\]'
}