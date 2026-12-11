<#
.SYNOPSIS
    Configure and build Growl_transformFix for Skyrim SE 1.5.97.

.EXAMPLE
    .\build-se.ps1
    .\build-se.ps1 -Config Debug
#>

param(
    [ValidateSet('Release', 'Debug')]
    [string]$Config = 'Release'
)

# cmake writes its option dump to stderr, and PowerShell turns that into a terminating error
# under 'Stop'. Check $LASTEXITCODE instead.
$ErrorActionPreference = 'Continue'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

if (-not $env:VCPKG_ROOT) { throw 'VCPKG_ROOT is not set' }

& cmake --preset se 2>&1 | Tee-Object -FilePath 'build-configure.log'
if ($LASTEXITCODE -ne 0) { "DONE_$LASTEXITCODE"; exit $LASTEXITCODE }

& cmake --build build/se --config $Config -- /m 2>&1 | Tee-Object -FilePath 'build.log'
$code = $LASTEXITCODE

$dll = Join-Path $root 'dist\Growl_transformFix.dll'
if (Test-Path -LiteralPath $dll) {
    $file = Get-Item -LiteralPath $dll
    $hash = (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash
    "dist: $($file.Length) bytes  sha256 $hash"
}

"DONE_$code"
exit $code