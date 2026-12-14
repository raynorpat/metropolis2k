cmake_minimum_required(VERSION 3.25)

# The headless simulator supports Windows and POSIX. The desktop targets x86 with
# static MFC and a static CRT in MBCS mode to match the Windows 95 demo binary.
# See docs/superpowers/specs/2026-12-09-win32-mfc-reconstruction-design.md.
#
# This file deliberately does not enable MFC: static MFC is scoped to
# simcity2000/app/ so tests and future MFC-free targets cannot inherit it.

project(SimCity2000 LANGUAGES CXX)

if(WIN32 AND (NOT MSVC OR NOT CMAKE_GENERATOR MATCHES "Visual Studio"))
    message(FATAL_ERROR
        "The Win32 build requires a Visual Studio generator with MSVC. "
        "Configure with -G \"Visual Studio 18 2026\" -A Win32.")
endif()
if(WIN32 AND NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "The Win32 build targets x86. Configure with -A Win32 "
        "(CMAKE_SIZEOF_VOID_P is ${CMAKE_SIZEOF_VOID_P}).")
endif()

# WIN32 selects Windows backends independently of the MFC desktop option.
if(WIN32)
    add_compile_definitions(WIN32)
    set(_runner_sdk "${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
    set(_runner_arch "${CMAKE_GENERATOR_PLATFORM}")
elseif(UNIX)
    find_package(OpenSSL 1.1 REQUIRED COMPONENTS Crypto)
    find_package(Threads REQUIRED)
    set(_runner_sdk "${CMAKE_SYSTEM_NAME}")
    set(_runner_arch "${CMAKE_SYSTEM_PROCESSOR}")
else()
    message(FATAL_ERROR "A Windows or POSIX file backend is required")
endif()

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build configuration" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Multi-config generators append the configuration name (bin/Debug, bin/Release).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# Runtime demo data is caller-supplied because no game data is committed. The
# app target copies its runtime assets in app/CMakeLists.txt; the cache variable
# is declared here so future loader/golden tests can also locate them.
option(SIMCITY2K_WIN32_MFC "Build the Windows MFC desktop application and its UI tests" ${WIN32})
option(SIMCITY2K_DEMO "Enable the timed demo, disaster showcase and file restriction notices" ON)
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
    data/CitySave.cpp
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
    sim/MapLayers.cpp
    sim/TerrainSupport.cpp
    sim/Power.cpp
    sim/Water.cpp
    sim/UtilityInitialization.cpp
    sim/SimulationSession.cpp
    sim/Zoning.cpp
    sim/TransportEdits.cpp
    sim/FacilityEdits.cpp
    sim/SimulationSchedule.cpp
    sim/SimulationCallbacks.cpp
    sim/MonthlyCallback.cpp
    sim/Phase21.cpp
    sim/SpecialArea.cpp
    sim/Milestones.cpp
    sim/Terminal.cpp
    sim/Phase22.cpp
    sim/Phase22Tail.cpp
    sim/MarkerSprite.cpp
    sim/SpriteMetrics.cpp
    sim/ViewportTraversal.cpp
    sim/SurfaceSprites.cpp
    sim/Phase23.cpp
    sim/CityAdvice.cpp
    sim/EventSelection.cpp
    sim/Disaster.cpp
    sim/DisasterEffects.cpp
    sim/Phase24.cpp
    sim/MonthlyLedger.cpp
    sim/Budget.cpp
    ui/Newspaper.cpp
    sim/MonthlyFinance.cpp
    sim/Phase0.cpp
    sim/Phase0CallbackDriver.cpp
    sim/AnnualMicro.cpp
    sim/ViewSelection.cpp
    sim/DirtyRedraw.cpp
    sim/RemovalExplosion.cpp
    sim/DirtyRegion.cpp
    sim/UndergroundEdits.cpp
    sim/TerrainReconstruction.cpp
    sim/TerrainEdits.cpp
    sim/NewCity.cpp
    sim/MapLabel.cpp
    sim/EntitySprite.cpp
    sim/Statistics.cpp
    sim/Coverage.cpp
    sim/Population.cpp
    sim/Demand.cpp
    sim/Regional.cpp
    sim/Industry.cpp
    sim/Cohorts.cpp
    sim/Demographics.cpp
    sim/Weather.cpp
    sim/Notices.cpp
    sim/Advisories.cpp
    sim/Availability.cpp
    sim/BuildingEdits.cpp
    sim/BuildingMutation.cpp
    sim/Growth.cpp
    sim/GrowthMaintenance.cpp
    sim/GrowthScan.cpp
    sim/SpecialZonePlacement.cpp
    sim/MilitaryGrowth.cpp
    sim/PortGrowth.cpp
    sim/EntityCreation.cpp
    sim/EntityTransport.cpp
    sim/GrowthVehicles.cpp
    sim/GrowthMetadata.cpp
    sim/BridgeSegment.cpp
    sim/BridgeRemovalSpan.cpp
    sim/BridgeRemoval.cpp
    sim/TunnelRemoval.cpp
    sim/PortClusterRemoval.cpp
    sim/OrdinaryRemovalPrefix.cpp
    sim/OrdinaryRemoval.cpp
    sim/RemovalOperation.cpp
    sim/RemovalCalls.cpp
    sim/BuildingRemoval.cpp
    sim/RemovalRedraw.cpp
    sim/PlantRemoval.cpp
    sim/Heartbeat.cpp
    sim/HeartbeatPacing.cpp
    sim/TerrainEvolution.cpp
    sim/Traffic.cpp
    sim/History.cpp
    sim/BuildingCatalog.cpp
    sim/OriginalTables.cpp
    sim/Funding.cpp
    sim/Random.cpp
    render/Dib.cpp
    render/PaletteCycle.cpp
    platform/TimerWait.cpp
    render/TileBlitter.cpp
    render/MapRenderer.cpp
    render/DataMap.cpp
    ui/MapNavigation.cpp
    ui/StatusSnapshot.cpp
    ui/QueryTile.cpp
    ui/ToolLayout.cpp
    ui/PaletteRouting.cpp
)
if(WIN32)
    target_link_libraries(sc2k_core PUBLIC gdi32 user32)
else()
    target_sources(sc2k_core PRIVATE platform/PosixFiles.cpp)
    target_link_libraries(sc2k_core PUBLIC Threads::Threads)
endif()
if(MSVC)
    # Preserve the recovered operation order and disable FP contraction.
    set_source_files_properties(sim/Demand.cpp sim/Regional.cpp sim/Industry.cpp sim/Cohorts.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(sc2k_core PRIVATE -ffp-contract=off)
endif()
target_include_directories(sc2k_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
set_target_properties(sc2k_core PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Original non-resource tables follow the same caller-supplied asset policy as
# .rsrc. Availability depends on this configure's successful generation, never
# on a stale header left behind when SC2K_DEMO_DIR becomes empty.
if(SC2K_DEMO_DIR)
    if(NOT Python3_Interpreter_FOUND)
        message(FATAL_ERROR "Original simulation tables require Python 3.")
    endif()
    if(IS_ABSOLUTE "${SC2K_DEMO_DIR}")
        set(_sc2k_tables_demo "${SC2K_DEMO_DIR}")
    else()
        set(_sc2k_tables_demo "${CMAKE_CURRENT_SOURCE_DIR}/../${SC2K_DEMO_DIR}")
    endif()
    get_filename_component(_sc2k_tables_demo "${_sc2k_tables_demo}" ABSOLUTE)
    set(_sc2k_tables_tool "${CMAKE_CURRENT_SOURCE_DIR}/../tools/extract_win32_simulation_tables.py")
    set(_sc2k_tables_out "${CMAKE_BINARY_DIR}/generated_simulation")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${_sc2k_tables_tool}" "${SC2K_RSC_EXTRACTOR}" "${_sc2k_tables_demo}/simdemo.exe"
        "${_sc2k_tables_demo}/DATA_USA.IDX" "${_sc2k_tables_demo}/DATA_USA.DAT")
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${_sc2k_tables_tool}"
        --exe "${_sc2k_tables_demo}/simdemo.exe" --out-dir "${_sc2k_tables_out}"
        RESULT_VARIABLE _sc2k_tables_result ERROR_VARIABLE _sc2k_tables_error
        OUTPUT_QUIET)
    if(NOT _sc2k_tables_result EQUAL 0 OR
       NOT EXISTS "${_sc2k_tables_out}/SimulationTables.generated.h" OR
       NOT EXISTS "${_sc2k_tables_out}/manifest.json")
        message(FATAL_ERROR "Failed to generate original simulation tables:\n${_sc2k_tables_error}")
    endif()
    target_include_directories(sc2k_core PRIVATE "${_sc2k_tables_out}")
    target_compile_definitions(sc2k_core PRIVATE SC2K_HAS_ORIGINAL_TABLES=1)
endif()

add_library(sc2k_runner STATIC tools/RunnerOptions.cpp tools/ReportHash.cpp tools/GameplayEncoding.cpp tools/SimulationReport.cpp tools/ReportFiles.cpp tools/HeadlessSpriteAssets.cpp tools/HeadlessSimulationHost.cpp tools/HeadlessRemovalConsumer.cpp tools/HeadlessNumericProfile.cpp tools/DecisionScript.cpp tools/SimulationRunner.cpp tools/SimulationRunnerFiles.cpp)
target_link_libraries(sc2k_runner PUBLIC sc2k_core)
if(WIN32)
    target_link_libraries(sc2k_runner PRIVATE bcrypt)
else()
    target_link_libraries(sc2k_runner PRIVATE OpenSSL::Crypto)
endif()
if(SC2K_DEMO_DIR)
    file(SHA256 "${_sc2k_tables_out}/manifest.json" _sc2k_table_manifest_sha256)
    target_compile_definitions(sc2k_runner PRIVATE SC2K_TABLE_MANIFEST_SHA256="${_sc2k_table_manifest_sha256}")
endif()
set_property(TARGET sc2k_runner PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(sc2k_simulate_frontend OBJECT tools/Simulate.cpp)
target_link_libraries(sc2k_simulate_frontend PRIVATE sc2k_runner)
set_property(TARGET sc2k_simulate_frontend PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(_runner_identity_dir "${CMAKE_CURRENT_BINARY_DIR}/generated_runner/$<CONFIG>")
set(_runner_compile_flags "")
set(_runner_link_flags "")
foreach(_runner_config IN LISTS CMAKE_CONFIGURATION_TYPES CMAKE_BUILD_TYPE)
    string(TOUPPER "${_runner_config}" _runner_config_upper)
    string(SHA256 _runner_compile_sha "${CMAKE_CXX_FLAGS}|${CMAKE_CXX_FLAGS_${_runner_config_upper}}")
    string(SHA256 _runner_link_sha "${CMAKE_EXE_LINKER_FLAGS}|${CMAKE_EXE_LINKER_FLAGS_${_runner_config_upper}}")
    string(APPEND _runner_compile_flags "$<$<CONFIG:${_runner_config}>:${_runner_compile_sha}>")
    string(APPEND _runner_link_flags "$<$<CONFIG:${_runner_config}>:${_runner_link_sha}>")
endforeach()
add_custom_command(OUTPUT "${_runner_identity_dir}/RunnerBuildIdentity.generated.h" "${_runner_identity_dir}/RunnerBuildIdentity.manifest"
    COMMAND "${CMAKE_COMMAND}"
        "-DCORE=$<TARGET_FILE:sc2k_core>" "-DRUNNER=$<TARGET_FILE:sc2k_runner>"
        "-DFRONTEND=$<TARGET_OBJECTS:sc2k_simulate_frontend>"
        "-DIDENTITY_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tools/RunnerBuildIdentity.cpp"
        "-DIDENTITY_API=${CMAKE_CURRENT_SOURCE_DIR}/tools/RunnerBuildIdentity.h"
        "-DBUILD_RULES=${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
        "-DOUTPUT_DIR=${_runner_identity_dir}"
        "-DCOMPILER=${CMAKE_CXX_COMPILER_ID}-${CMAKE_CXX_COMPILER_VERSION}"
        "-DCONFIG=$<CONFIG>" "-DSDK=${_runner_sdk}" "-DARCH=${_runner_arch}"
        "-DCOMPILE_FLAGS_SHA=${_runner_compile_flags}" "-DLINK_FLAGS_SHA=${_runner_link_flags}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_runner_build_identity.cmake"
    DEPENDS sc2k_core sc2k_runner sc2k_simulate_frontend $<TARGET_OBJECTS:sc2k_simulate_frontend>
        tools/RunnerBuildIdentity.cpp tools/RunnerBuildIdentity.h CMakeLists.txt tools/generate_runner_build_identity.cmake
    VERBATIM)
add_executable(simcity2000_simulate tools/RunnerBuildIdentity.cpp $<TARGET_OBJECTS:sc2k_simulate_frontend>
    "${_runner_identity_dir}/RunnerBuildIdentity.generated.h")
target_link_libraries(simcity2000_simulate PRIVATE sc2k_runner)
target_include_directories(simcity2000_simulate PRIVATE "${_runner_identity_dir}")
set_property(TARGET simcity2000_simulate PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(SIMCITY2K_DBOPL "Enable the bundled GPL-2.0-or-later OPL3 music fallback" ON)
if(SIMCITY2K_DBOPL)
    add_subdirectory(thirdparty/dbopl)
endif()
add_subdirectory(audio)
if(WIN32 AND SIMCITY2K_WIN32_MFC)
    add_subdirectory(app)
endif()
option(SIMCITY2K_SDL3 "Build the SDL3 and Dear ImGui desktop frontend" OFF)
if(SIMCITY2K_SDL3)
    if(NOT UNIX)
        message(FATAL_ERROR "The SDL3 frontend currently targets Linux")
    endif()
    if(NOT SC2K_DEMO_DIR)
        message(FATAL_ERROR "Set SC2K_DEMO_DIR to the extracted demo directory for the SDL3 frontend")
    endif()
    add_subdirectory(sdl)
endif()
add_subdirectory(tests)
