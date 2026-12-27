#!/usr/bin/env bash
# Build/test the Windows-hosted tree from WSL via the VS toolchain.
# vcvars64.bat sets INCLUDE/LIB for cl.exe; WSL interop alone does not.
set -e
VS="/mnt/w/VStudio"
CMAKE="$VS/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
CTEST="$VS/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/ctest.exe"
PRESET="${1:-dev}"
cmd.exe /c "call W:\\VStudio\\VC\\Auxiliary\\Build\\vcvars64.bat >nul && $CMAKE --build --preset $PRESET"
"$CTEST" --test-dir "build/$PRESET" --output-on-failure
