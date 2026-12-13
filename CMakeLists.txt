cmake_minimum_required(VERSION 4.3.5)
project(CMakeSFMLProject LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)

if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /std:c++latest /Zc:__cplusplus")
    add_compile_definitions(NOMINMAX)
else(MSVC)
    set (CMAKE_CXX_STANDARD 20)
endif(MSVC)

cmake_policy(SET CMP0135 NEW)

# Sanitizer options (mutually exclusive: ASan+UBSan vs TSan)
option(BUILD_ASAN "Enable AddressSanitizer + UndefinedBehaviorSanitizer" ON)
option(BUILD_TSAN "Enable ThreadSanitizer (mutually exclusive with ASan)" OFF)

if(BUILD_ASAN AND BUILD_TSAN)
  message(FATAL_ERROR "Cannot enable both ASan and TSan simultaneously")
endif()

if(BUILD_ASAN)
  if(MSVC)
    # MSVC: /fsanitize=address /fsanitize=undefined (VS 2019 16.9+)
    add_compile_options(/fsanitize=address /fsanitize=undefined)
    add_link_options(/fsanitize=address /fsanitize=undefined)
  else()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
  endif()
  message(STATUS "ASan+UBSan enabled")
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
include_directories(${cli11_SOURCE_DIR}/include)

FetchContent_Declare(raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/6.0.tar.gz
)
FetchContent_MakeAvailable(raylib)

FetchContent_Declare(raylib-cpp
    URL https://github.com/RobLoach/raylib-cpp/archive/refs/tags/v6.0.3.tar.gz
)
FetchContent_MakeAvailable(raylib-cpp)
include_directories(${raylib-cpp_SOURCE_DIR}/include)

FetchContent_Declare(raygui
    URL https://github.com/raysan5/raygui/archive/refs/tags/5.0.tar.gz
    SOURCE_SUBDIR projects/CMake
)
FetchContent_MakeAvailable(raygui)

include(CMake/internal_utils.cmake)
include_directories(${CMAKE_SOURCE_DIR}/include)

add_subdirectory(play)
add_subdirectory(nature-of-code)
add_subdirectory(menu)
