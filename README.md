[![CI](https://github.com/murphytalk/nature-of-code/actions/workflows/ci.yml/badge.svg)](https://github.com/murphytalk/nature-of-code/actions/workflows/ci.yml)

## What is this?

Inspired by <https://natureofcode.com/>, Daniel Shiffman's book on coding
simulations of natural systems.

A collection of small sketches and playground apps, built with raylib and
raygui to visualize and explore nature. Instead of the book's JavaScript,
everything here is written in C++20. The side project serves two purposes:

1. Sharpen my C++ skills, especially modern C++20.
2. A stepping stone to my grand indie game, featuring:
   - no budget 🤣
   - no title (yet)
   - no pressure to ship (if ever)

## Run

The build produces three binaries in `build/<preset>/bin/`: `nc` (Nature of
Code sketches), `play` (playground apps such as the sort visualizer), and
`menu`, their launcher. The app binaries also run apps straight from the CLI
(`-l` lists them):

```sh
./play -a sort 1024 768 2 5
```

`menu` is a raygui, keyboard-first front end for the same apps:

- `1`/`2` pick a collection, `1`-`9`/`0` pick an app on the page,
  `PgUp`/`PgDn` page, `Space` goes back
- arguments are text boxes prefilled with defaults; `Tab` cycles focus,
  `Ctrl+Enter` runs, `Ctrl+Space` returns

Apps register as metadata only: each project declares its apps as
`AppNameArgs` (name plus argument names and defaults) in its `src/app_def.cxx`,
inside its own namespace (`play::`, `nc::`). The menu links just those
`app_def.cxx` files — not the apps' code — so a new project plugs in by adding
one `app_def.cxx` to `menu/CMakeLists.txt`.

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
available to Ninja (the VS "x64 Native Tools Command Prompt", or
`.build-win.sh` from WSL, which wraps vcvars64.bat).

Unit tests (doctest) run with:

```sh
cmake --build --preset dev --target noise_test
cd build/dev && ctest
```

Before building, check whether the session runs under WSL (`grep -qi microsoft /proc/version`). If so, do not use the Linux toolchain but run the following script to build:

```sh
powershell.exe -NoProfile -ExecutionPolicy Bypass -File ./build-win.ps1 dev
```
