cmake_minimum_required(VERSION 3.24)
project(NatureOfCode LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/Zc:__cplusplus)
    add_compile_definitions(NOMINMAX)
endif(MSVC)

cmake_policy(SET CMP0135 NEW)

# Sanitizer options (mutually exclusive: ASan+UBSan vs TSan)
option(BUILD_ASAN "Enable AddressSanitizer and UBSan where supported" ON)
option(BUILD_TSAN "Enable ThreadSanitizer (mutually exclusive with ASan)" OFF)
option(ENABLE_WARNINGS "Enable project compiler warnings" OFF)

if(BUILD_ASAN AND BUILD_TSAN)
  message(FATAL_ERROR "Cannot enable both ASan and TSan simultaneously")
endif()

if(BUILD_ASAN)
  if(MSVC)
    add_compile_options(/fsanitize=address)
    add_link_options(/fsanitize=address)
    message(STATUS "AddressSanitizer enabled (UBSan is unavailable with MSVC)")
  else()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
    message(STATUS "ASan+UBSan enabled")
  endif()
endif()

if(BUILD_TSAN)
  if(MSVC)
    message(FATAL_ERROR "ThreadSanitizer not supported on MSVC")
  else()
    add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
    add_link_options(-fsanitize=thread)
  endif()
  message(STATUS "TSan enabled")
endif()

include(FetchContent)

FetchContent_Declare(cli11
    URL https://github.com/CLIUtils/CLI11/archive/refs/tags/v2.4.2.tar.gz
)
FetchContent_MakeAvailable(cli11)

FetchContent_Declare(raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/6.0.tar.gz
)
FetchContent_MakeAvailable(raylib)

FetchContent_Declare(raylib-cpp
    URL https://github.com/RobLoach/raylib-cpp/archive/refs/tags/v6.0.3.tar.gz
)
FetchContent_MakeAvailable(raylib-cpp)

FetchContent_Declare(raygui
    URL https://github.com/raysan5/raygui/archive/refs/tags/5.0.tar.gz
    SOURCE_SUBDIR projects/CMake
)
FetchContent_MakeAvailable(raygui)

include(CMake/internal_utils.cmake)

if(ENABLE_WARNINGS)
    if(MSVC)
        add_compile_options(/W4 /permissive-)
    else()
        add_compile_options(-Wall -Wextra -Wshadow -Wconversion)
    endif()
endif()

add_subdirectory(play)
add_subdirectory(nature-of-code)
add_subdirectory(menu)

# Tests (and their doctest dependency) only build when testing is on.
# include(CTest) defines BUILD_TESTING, ON by default; configure with
# -DBUILD_TESTING=OFF for a plain app build without the extra fetch.
include(CTest)
if(BUILD_TESTING)
    FetchContent_Declare(doctest
        URL https://github.com/doctest/doctest/archive/refs/tags/v2.4.12.tar.gz
    )
    FetchContent_MakeAvailable(doctest)
    add_subdirectory(tests)
endif()

# Keep compile_commands.json at the source root so clangd (Neovim) finds it.
# Re-created on every configure, so the symlink follows the active preset
# (dev/asan/tsan). RESULT swallows failures (e.g. symlinks unavailable on Windows).
file(REMOVE "${CMAKE_SOURCE_DIR}/compile_commands.json")
file(CREATE_LINK
    "${CMAKE_BINARY_DIR}/compile_commands.json"
    "${CMAKE_SOURCE_DIR}/compile_commands.json"
    SYMBOLIC RESULT _cc_symlink_result)
