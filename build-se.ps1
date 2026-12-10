# Build Growl_transformFix for Skyrim SE 1.5.97.
# Configure then build, both logged. Prints DONE_<code> as the last line.
# NOTE: do not set ErrorActionPreference to Stop here. cmake writes its option dump to
# stderr, PowerShell turns that into a NativeCommandError, and Stop would abort mid-configure.
$ErrorActionPreference = 'Continue'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

if (-not $env:VCPKG_ROOT) { throw 'VCPKG_ROOT is not set' }

& cmake --preset se 2>&1 | Tee-Object -FilePath (Join-Path $root 'build-configure.log')
if ($LASTEXITCODE -ne 0) { "DONE_$LASTEXITCODE"; exit $LASTEXITCODE }

& cmake --build build/se --config Release -- /m 2>&1 | Tee-Object -FilePath (Join-Path $root 'build.log')
$code = $LASTEXITCODE

$dll = Join-Path $root 'dist\Growl_transformFix.dll'
if (Test-Path -LiteralPath $dll) {
    $file = Get-Item -LiteralPath $dll
    $hash = (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash
    "dist: $($file.Length) bytes  sha256 $hash"
}

"DONE_$code"
exit $code