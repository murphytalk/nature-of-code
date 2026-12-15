Inspired by https://natureofcode.com/

## Build

Requirements: CMake 3.24 or newer, Ninja, and a C++20 compiler. CMake fetches
the project dependencies during configuration, so the first configure needs
network access.

The presets keep development, ASan/UBSan, and TSan builds in separate
directories under `build/`:

| Preset | Purpose | Sanitizers |
| --- | --- | --- |
| `dev` | Debug build with compiler warnings enabled | None |
| `asan` | Find memory and undefined-behavior errors | ASan + UBSan (GCC/Clang); ASan (MSVC) |
| `tsan` | Find data races | ThreadSanitizer (not supported with MSVC) |

Configure and build a preset with:

```sh
cmake --preset dev
cmake --build --preset dev
```

Replace `dev` with `asan` or `tsan` to use another build mode. ASan/UBSan and
TSan are mutually exclusive. TSan is intended for Linux GCC/Clang builds. On
Windows, use a shell where the selected compiler (for example, MSVC) is
available to Ninja.

Tests are not registered with CTest yet.
