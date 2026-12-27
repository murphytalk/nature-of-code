# Build and test with the Visual Studio toolchain.
#
# Runs natively on Windows, or from WSL through interop:
#   WSLENV=VS_ROOT VS_ROOT='<vs root>' powershell.exe -NoProfile `
#       -ExecutionPolicy Bypass -File ./build-win.ps1 dev
#
# VS_ROOT must point at the Visual Studio install root, e.g.
# C:\Program Files\Microsoft Visual Studio\2022\Community. No machine-specific
# path is hard-coded here.

param(
    [string]$Preset = 'dev'
)

$ErrorActionPreference = 'Stop'

if ([string]::IsNullOrWhiteSpace($env:VS_ROOT)) {
    throw 'VS_ROOT is not set. Point it at the Visual Studio install root, e.g. ' +
          '$env:VS_ROOT = "C:\Program Files\Microsoft Visual Studio\2022\Community"'
}

$cmakeBin = Join-Path $env:VS_ROOT 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
$cmake = Join-Path $cmakeBin 'cmake.exe'
$ctest = Join-Path $cmakeBin 'ctest.exe'
$vcvars = Join-Path $env:VS_ROOT 'VC\Auxiliary\Build\vcvars64.bat'

# cl.exe only works inside the VS developer environment (INCLUDE/LIB), so the
# build goes through cmd.exe with vcvars64.bat applied first.
$buildCmd = "call `"$vcvars`" >nul && `"$cmake`" --build --preset $Preset"
& cmd.exe /c $buildCmd
if ($LASTEXITCODE -ne 0) {
    throw "build failed (exit $LASTEXITCODE)"
}

& $ctest --test-dir "build/$Preset" --output-on-failure
if ($LASTEXITCODE -ne 0) {
    throw "tests failed (exit $LASTEXITCODE)"
}
