cmake_minimum_required(VERSION 3.25)

# SimCity 2000 Win32 M0 reconstruction. The executable targets Win32 x86 with
# static MFC and a static CRT in MBCS mode to match the Windows 95 demo binary.
# See docs/superpowers/specs/2026-12-09-win32-mfc-reconstruction-design.md.
#
# This file deliberately does not enable MFC: static MFC is scoped to
# simcity2000/app/ so tests and future MFC-free targets cannot inherit it.

project(SimCity2000 LANGUAGES CXX)

if(NOT MSVC OR NOT CMAKE_GENERATOR MATCHES "Visual Studio")
    message(FATAL_ERROR
        "The Win32 build requires a Visual Studio generator with MSVC. "
        "Configure with -G \"Visual Studio 18 2026\" -A Win32.")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "The Win32 build targets x86. Configure with -A Win32 "
        "(CMAKE_SIZEOF_VOID_P is ${CMAKE_SIZEOF_VOID_P}).")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Multi-config generators append the configuration name (bin/Debug, bin/Release).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# Runtime demo data is caller-supplied because no game data is committed. The
# app target copies its runtime assets in app/CMakeLists.txt; the cache variable
# is declared here so future loader/golden tests can also locate them.
set(SC2K_DEMO_DIR "" CACHE STRING
    "Directory containing extracted Win95 demo files (simdemo.exe, DEMOCITY.SC2, *.DAT, PAL_MSTR.BMP)")

# The resource extractor lives beside the simcity2000/ project directory.  It
# is only invoked when SC2K_DEMO_DIR contains simdemo.exe; a missing demo does
# not fail configure (the app then builds without embedded resources).
find_package(Python3 COMPONENTS Interpreter QUIET)
set(SC2K_RSC_EXTRACTOR "${CMAKE_CURRENT_SOURCE_DIR}/../tools/extract_win32_rsrc.py")

enable_testing()

# MFC-free core shared by the app and the headless tests. The static runtime
# property keeps it link-compatible with both targets, which pin the same CRT.
add_library(sc2k_core STATIC
    data/CityFile.cpp
    data/CityFile.h
    data/Palette.cpp
    data/Palette.h
    data/SpriteBank.cpp
    data/SpriteBank.h
    data/TextBank.cpp
    data/TextBank.h
    sim/CityModel.h
    sim/SimulationClock.cpp
    sim/SimulationState.cpp
    sim/Funding.cpp
    sim/Random.cpp
    render/Dib.cpp
    render/TileBlitter.cpp
    render/MapRenderer.cpp
    ui/MapNavigation.cpp
)
target_link_libraries(sc2k_core PUBLIC gdi32)
target_include_directories(sc2k_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
set_target_properties(sc2k_core PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_subdirectory(app)
add_subdirectory(tests)
