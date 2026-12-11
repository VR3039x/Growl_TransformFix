<#
.SYNOPSIS
    Copy the plugin and its INI into a mod folder, archiving what was there.

.DESCRIPTION
    The target comes from -Target, a deploy.local.ps1 beside this script, or the
    GROWLFIX_DEPLOY_TARGET environment variable.

.EXAMPLE
    .\deploy.ps1
    .\deploy.ps1 -KeepIni
#>

param(
    [string]$Target,
    [string]$Version = '0.1.0',
    [switch]$KeepIni
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$local = Join-Path $root 'deploy.local.ps1'

if (-not $Target -and (Test-Path -LiteralPath $local)) { . $local }
if (-not $Target) { $Target = $env:GROWLFIX_DEPLOY_TARGET }
if (-not $Target) { throw 'No target: use -Target, deploy.local.ps1, or GROWLFIX_DEPLOY_TARGET' }

$dll = Join-Path $root 'dist\Growl_transformFix.dll'
$ini = Join-Path $root 'package\SKSE\Plugins\Growl_transformFix.ini'
if (-not (Test-Path -LiteralPath $dll)) { throw "no build at $dll" }
if (-not (Test-Path -LiteralPath $ini)) { throw "no INI at $ini" }

New-Item -ItemType Directory -Path $Target -Force | Out-Null

if (Test-Path -LiteralPath (Join-Path $Target 'Growl_transformFix.dll')) {
    $stamp = Get-Date -Format 'yyyy-MM-dd_HHmmss'
    $archive = Join-Path $root "archive\${stamp}_v$Version"
    $n = 2
    while (Test-Path -LiteralPath $archive) {
        $archive = Join-Path $root "archive\${stamp}_v$Version-$n"
        $n++
    }
    New-Item -ItemType Directory -Path $archive -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $Target 'Growl_transformFix.dll') -Destination $archive
    if (Test-Path -LiteralPath (Join-Path $Target 'Growl_transformFix.ini')) {
        Copy-Item -LiteralPath (Join-Path $Target 'Growl_transformFix.ini') -Destination $archive
    }
    "archived to $archive"
}

# A freshly built DLL is often still open in the virus scanner, so the first copy can fail.
function Copy-Retry {
    param([string]$From, [string]$To, [int]$Tries = 6)
    for ($i = 1; $i -le $Tries; $i++) {
        try {
            Copy-Item -LiteralPath $From -Destination $To -Force -ErrorAction Stop
            return
        } catch {
            if ($i -eq $Tries) { throw }
            Start-Sleep -Milliseconds 400
        }
    }
}

Copy-Retry -From $dll -To (Join-Path $Target 'Growl_transformFix.dll')

if ($KeepIni -and (Test-Path -LiteralPath (Join-Path $Target 'Growl_transformFix.ini'))) {
    'INI left alone'
} else {
    Copy-Retry -From $ini -To (Join-Path $Target 'Growl_transformFix.ini')
    'INI written'
}

$built = (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash
$deployed = (Get-FileHash -LiteralPath (Join-Path $Target 'Growl_transformFix.dll') -Algorithm SHA256).Hash
"built    $built"
"deployed $deployed"
if ($built -ne $deployed) { throw 'hash mismatch' }
if (-not (Test-Path -LiteralPath (Join-Path $Target 'Growl_transformFix.ini'))) { throw 'INI missing' }
'ok'