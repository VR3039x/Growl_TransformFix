# Deploy Growl_transformFix into a mod folder.
# Archives the previous DLL and INI first, copies both, then verifies the hash.
# Does not touch any mod manager profile. Enable the folder yourself.
#
# The target has no built-in default, because it is machine specific. Provide it one of three ways:
#   1. a local file next to this script, deploy.local.ps1, containing:  $Target = 'C:\path\to\SKSE\Plugins'
#   2. the environment variable  GROWLFIX_DEPLOY_TARGET
#   3. the -Target parameter
# deploy.local.ps1 is gitignored, so a personal path never ends up in the repo.
#
#   .\deploy.ps1                 deploy DLL + INI
#   .\deploy.ps1 -KeepIni        deploy DLL only, leave an edited INI alone
param(
    [string]$Target,
    [string]$Version = '0.1.0',
    [switch]$KeepIni
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path

# Resolve the target: parameter, then local file, then environment variable.
$local = Join-Path $root 'deploy.local.ps1'
if (-not $Target -and (Test-Path -LiteralPath $local)) {
    . $local
}
if (-not $Target) { $Target = $env:GROWLFIX_DEPLOY_TARGET }
if (-not $Target) {
    throw @'
No deploy target. Pick one:
  create deploy.local.ps1 next to this script containing:  $Target = '<mod folder>\SKSE\Plugins'
  or set the environment variable GROWLFIX_DEPLOY_TARGET
  or pass -Target
'@
}

$dll = Join-Path $root 'dist\Growl_transformFix.dll'
$ini = Join-Path $root 'package\SKSE\Plugins\Growl_transformFix.ini'

if (-not (Test-Path -LiteralPath $dll)) { throw "no build output at $dll, run .\build-se.ps1" }
if (-not (Test-Path -LiteralPath $ini)) { throw "no INI at $ini" }

New-Item -ItemType Directory -Path $Target -Force | Out-Null

# A just-built DLL is often still being scanned by Defender, so the first copy can fail with
# "being used by another process". Retry briefly instead of aborting a deploy.
function Copy-WithRetry {
    param([string]$Source, [string]$Destination, [int]$Tries = 6)
    for ($i = 1; $i -le $Tries; $i++) {
        try {
            Copy-Item -LiteralPath $Source -Destination $Destination -Force -ErrorAction Stop
            return
        } catch {
            if ($i -eq $Tries) { throw }
            Start-Sleep -Milliseconds 400
        }
    }
}

# archive whatever is deployed now
if (Test-Path -LiteralPath (Join-Path $Target 'Growl_transformFix.dll')) {
    $stamp = Get-Date -Format 'yyyy-MM-dd_HHmmss'
    $archive = Join-Path $root "archive\${stamp}_v$Version"
    # two deploys inside one second must not share a folder, or the older rollback target is lost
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
    "archived previous build to $archive"
}

Copy-WithRetry -Source $dll -Destination (Join-Path $Target 'Growl_transformFix.dll')
if ($KeepIni) {
    if (Test-Path -LiteralPath (Join-Path $Target 'Growl_transformFix.ini')) {
        'INI left untouched (-KeepIni)'
    } else {
        Copy-WithRetry -Source $ini -Destination (Join-Path $Target 'Growl_transformFix.ini')
        'INI was missing, deployed the packaged copy'
    }
} else {
    Copy-WithRetry -Source $ini -Destination (Join-Path $Target 'Growl_transformFix.ini')
    'INI deployed'
}

$built = (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash
$deployed = (Get-FileHash -LiteralPath (Join-Path $Target 'Growl_transformFix.dll') -Algorithm SHA256).Hash
"built    $built"
"deployed $deployed"
if ($built -ne $deployed) { throw 'deployed hash does not match the build' }
if (-not (Test-Path -LiteralPath (Join-Path $Target 'Growl_transformFix.ini'))) {
    throw 'INI is still missing after deploy'
}
'deploy ok'
