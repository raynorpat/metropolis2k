cmake_minimum_required(VERSION 3.25)

# SimCity 2000 Win32 M0 reconstruction. The executable targets Win32 x86 with
# static MFC and a static CRT in MBCS mode to match the Windows 95 demo binary.
# See docs/superpowers/specs/2026-12-09-win32-mfc-reconstruction-design.md.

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

# Static CRT: /MT in Release, /MTd in Debug (CMP0091 is NEW for 3.25+).
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# MBCS (Win95 ANSI string model): _UNICODE/UNICODE stay undefined and _MBCS is
# defined for both the MFC application and the plain-C++ test target. The
# application target also pins the Visual Studio project's CharacterSet.
add_compile_definitions(_MBCS)

# Multi-config generators append the configuration name (bin/Debug, bin/Release).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# Static MFC for the application target. The tests subdirectory unsets this so
# the test harness stays free of MFC.
set(CMAKE_MFC_FLAG 1)

add_executable(simcity2000 WIN32
    app/SimcityApp.cpp
    app/MainFrame.cpp
    app/SimcityDoc.cpp
    app/SimcityView.cpp
)
target_include_directories(simcity2000 PRIVATE app)
set_target_properties(simcity2000 PROPERTIES VS_GLOBAL_CharacterSet MultiByte)

enable_testing()
add_subdirectory(tests)

# Copy the runtime demo assets next to the executable so Debug and Release runs
# find them in data_files/. The source directory is caller-supplied because no
# game data is committed. A missing directory or asset warns but never fails
# configure.
set(SC2K_DEMO_DIR "" CACHE STRING
    "Directory containing extracted Win95 demo files (simdemo.exe, DEMOCITY.SC2, *.DAT, PAL_MSTR.BMP)")

set(_sc2k_runtime_assets
    DEMOCITY.SC2
    LARGE.DAT
    SMALLMED.DAT
    SPECIAL.DAT
    TEXT_USA.DAT
    TEXT_USA.IDX
    PAL_MSTR.BMP
)

if(SC2K_DEMO_DIR)
    if(IS_ABSOLUTE "${SC2K_DEMO_DIR}")
        set(_sc2k_demo_dir "${SC2K_DEMO_DIR}")
    else()
        # Relative paths are resolved against the repository root (the parent
        # of simcity2000/), matching `-DSC2K_DEMO_DIR=work/win95` from there.
        set(_sc2k_demo_dir "${CMAKE_CURRENT_SOURCE_DIR}/../${SC2K_DEMO_DIR}")
    endif()
    get_filename_component(_sc2k_demo_dir "${_sc2k_demo_dir}" ABSOLUTE)

    if(IS_DIRECTORY "${_sc2k_demo_dir}")
        set(_sc2k_found_assets)
        foreach(_sc2k_asset IN LISTS _sc2k_runtime_assets)
            if(EXISTS "${_sc2k_demo_dir}/${_sc2k_asset}")
                list(APPEND _sc2k_found_assets "${_sc2k_demo_dir}/${_sc2k_asset}")
            else()
                message(WARNING
                    "SC2K_DEMO_DIR is missing runtime asset ${_sc2k_asset}; "
                    "it will not be copied to data_files/.")
            endif()
        endforeach()

        if(_sc2k_found_assets)
            add_custom_command(TARGET simcity2000 POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory
                    "$<TARGET_FILE_DIR:simcity2000>/data_files"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    ${_sc2k_found_assets}
                    "$<TARGET_FILE_DIR:simcity2000>/data_files"
                COMMENT "Copying SimCity 2000 demo data files"
                VERBATIM)
        endif()
    else()
        message(WARNING
            "SC2K_DEMO_DIR '${SC2K_DEMO_DIR}' (resolved to "
            "'${_sc2k_demo_dir}') is not a directory; runtime assets will not "
            "be copied.")
    endif()
else()
    message(WARNING
        "SC2K_DEMO_DIR is not set; runtime assets will not be copied. "
        "Configure with -DSC2K_DEMO_DIR=work/win95.")
endif()
