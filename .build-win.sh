#!/usr/bin/env bash
# Build/test the Windows-hosted tree from WSL via the VS toolchain.
# vcvars64.bat sets INCLUDE/LIB for cl.exe; WSL interop alone does not.
set -e
CTEST="/mnt/w/VStudio/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/ctest.exe"
# Inside the cmd.exe string the cmake path must be the Windows form; cmd
# cannot read /mnt/... paths.
CMAKE_WIN='W:\VStudio\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
PRESET="${1:-dev}"
cmd.exe /c "call W:\\VStudio\\VC\\Auxiliary\\Build\\vcvars64.bat >nul && $CMAKE_WIN --build --preset $PRESET"
"$CTEST" --test-dir "build/$PRESET" --output-on-failure
