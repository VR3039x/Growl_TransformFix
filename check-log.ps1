# Read Growl_transformFix.log and print only what matters.
# The log folder defaults to the standard Documents path for the current user.
#
#   .\check-log.ps1              last run, summary plus audit blocks
#   .\check-log.ps1 -Raw         also dump every line we matched
#   .\check-log.ps1 -Wait 300    poll up to 300 s for a fresh run, then print
#   .\check-log.ps1 -LogDir 'D:\somewhere\SKSE'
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
            $age = (Get-Date) - (Get-Item -LiteralPath $log).LastWriteTime
            if ($age.TotalSeconds -lt 90) { break }
        }
        Start-Sleep -Seconds 5
    }
}

if (-not (Test-Path -LiteralPath $log)) {
    "no log at $log"
    'the plugin did not load, or the game has not been launched since deploying'
    exit 1
}

$file = Get-Item -LiteralPath $log
"log   : $($file.FullName)"
"size  : $($file.Length) bytes"
"wrote : $($file.LastWriteTime)"

$lines = Get-Content -LiteralPath $log

"plugin: " + (@($lines | Where-Object { $_ -match 'Growl_transformFix .* loading' }) | Select-Object -First 1)
"runtime: " + (@($lines | Where-Object { $_ -match 'Game version|Skyrim version' }) | Select-Object -First 1)

''
'--- init ---'
$init = $lines | Where-Object { $_ -match '\[init\]|\[cfg\]|\[gate\]' }
if ($init) { $init } else { 'none, the plugin never reached kDataLoaded' }

''
'--- casts and audits ---'
$audits = $lines | Where-Object { $_ -match '\[cast\]|\[audit\]|\[watch\]' }
if ($audits) { $audits } else { 'none, Beast Form was not pressed since this log was opened' }

''
'--- problems ---'
$bad = $lines | Where-Object { $_ -match '\[error\]|\[warning\]|NOT FOUND|inert' }
if ($bad) { $bad } else { 'none' }

''
'--- verdicts ---'
$verdicts = $lines | Where-Object { $_ -match '\[audit\] verdict=' }
if ($verdicts) {
    $verdicts | ForEach-Object { $_ }
} else {
    'no verdict line, so no press has been audited yet'
}

if ($Raw) {
    ''
    '--- all matched lines ---'
    $lines | Where-Object { $_ -match 'Growl_transformFix|\[init\]|\[cfg\]|\[gate\]|\[cast\]|\[audit\]|\[watch\]' }
}