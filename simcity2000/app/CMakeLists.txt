# Application target only: static MFC, static CRT and MBCS. Keeping these
# settings in this directory prevents simcity2000_tests and future MFC-free
# sim/, data/ and render/ targets from inheriting static MFC. CMAKE_MFC_FLAG is
# read by the Visual Studio generator at generate time, so it must stay set here
# rather than be set and unset in a parent directory.
set(CMAKE_MFC_FLAG 1)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(simcity2000 WIN32
    SimcityApp.cpp
    MainFrame.cpp
    ChildFrame.cpp
    SimcityDoc.cpp
    SimcityView.cpp
    MapEditor.cpp
    MapEditor.rc
    ClockSmoke.cpp
    DemoLifecycle.cpp
    Scenario.cpp
    CityDialogs.cpp
    HelpRoutes.cpp
    Reachability.cpp
    CommandRouting.cpp
    InformationWindow.cpp
    ToolPalette.cpp
    TileQuery.cpp
    TileQuery.rc
    NewspaperDialog.cpp
    NewspaperDialog.rc
    BudgetDialog.cpp
)
target_compile_definitions(simcity2000 PRIVATE SIMCITY2K_WIN32_MFC _MBCS)
if(SIMCITY2K_DEMO)
    target_compile_definitions(simcity2000 PRIVATE SIMCITY2K_DEMO)
else()
    target_sources(simcity2000 PRIVATE DocumentSave.cpp SaveSmoke.cpp)
endif()
target_include_directories(simcity2000 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/../resources")
set_target_properties(simcity2000 PROPERTIES VS_GLOBAL_CharacterSet MultiByte)
target_link_libraries(simcity2000 PRIVATE sc2k_runner sc2k_music)
add_dependencies(simcity2000 simcity2000_simulate)

# Resource generation is separate from the runtime data copy: it needs the
# caller-supplied simdemo.exe, not just the .DAT/.SC2 files.  Running at
# configure time keeps the generated .rc available to the Visual Studio
# generator as a normal source file.  A missing demo or Python only warns.
set(_sc2k_demo_dir "")
set(_sc2k_generated_rc "")
if(SC2K_DEMO_DIR)
    if(IS_ABSOLUTE "${SC2K_DEMO_DIR}")
        set(_sc2k_demo_dir "${SC2K_DEMO_DIR}")
    else()
        set(_sc2k_demo_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../${SC2K_DEMO_DIR}")
    endif()
    get_filename_component(_sc2k_demo_dir "${_sc2k_demo_dir}" ABSOLUTE)
endif()

if(_sc2k_demo_dir)
    if(NOT EXISTS "${_sc2k_demo_dir}/simdemo.exe")
        message(FATAL_ERROR
            "SC2K_DEMO_DIR '${SC2K_DEMO_DIR}' resolves to "
            "'${_sc2k_demo_dir}', which does not contain simdemo.exe. "
            "Point SC2K_DEMO_DIR at the extracted Win95 demo directory, or "
            "leave it unset to build without embedded resources.")
    endif()
    if(NOT Python3_Interpreter_FOUND)
        message(FATAL_ERROR
            "SC2K_DEMO_DIR is set but Python 3 was not found. Install Python 3 "
            "or leave SC2K_DEMO_DIR unset to build without embedded resources.")
    endif()

    # Reconfigure when the extractor or the source executable changes so the
    # generated .rc and payloads are not stale.
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${SC2K_RSC_EXTRACTOR}" "${_sc2k_demo_dir}/simdemo.exe")

    set(_sc2k_generated_dir "${CMAKE_BINARY_DIR}/generated_rsrc")
    set(_sc2k_generated_rc "${_sc2k_generated_dir}/simcity2000.rc")
    execute_process(
        COMMAND "${Python3_EXECUTABLE}" "${SC2K_RSC_EXTRACTOR}"
                --exe "${_sc2k_demo_dir}/simdemo.exe"
                --out-dir "${_sc2k_generated_dir}"
        RESULT_VARIABLE _sc2k_extract_result
        OUTPUT_VARIABLE _sc2k_extract_stdout
        ERROR_VARIABLE _sc2k_extract_stderr)
    if(_sc2k_extract_result EQUAL 0 AND EXISTS "${_sc2k_generated_rc}")
        if(_sc2k_extract_stdout)
            string(STRIP "${_sc2k_extract_stdout}" _sc2k_extract_stdout)
            message(STATUS "${_sc2k_extract_stdout}")
        endif()
        if(_sc2k_extract_stderr)
            message(STATUS
                "Resource extractor warnings:\n${_sc2k_extract_stderr}")
        endif()
    else()
        message(FATAL_ERROR
            "Failed to extract Win32 resources from "
            "'${_sc2k_demo_dir}/simdemo.exe' "
            "(exit ${_sc2k_extract_result}):\n${_sc2k_extract_stderr}")
    endif()
else()
    message(WARNING
        "SC2K_DEMO_DIR is not set; simcity2000.exe will build without the "
        "original Win32 resources. Configure with -DSC2K_DEMO_DIR=work/win95 "
        "to embed them.")
endif()

if(_sc2k_generated_rc)
    target_sources(simcity2000 PRIVATE "${_sc2k_generated_rc}")
endif()

# Copy the runtime demo assets next to the executable so Debug and Release runs
# find them in data_files/. A missing directory or asset warns but never fails
# configure.
set(_sc2k_runtime_assets
    DEMOCITY.SC2
    10001.MID 10004.MID 10008.MID 10012.MID 10018.MID
    LARGE.DAT
    SMALLMED.DAT
    SPECIAL.DAT
    DATA_USA.DAT
    DATA_USA.IDX
    TEXT_USA.DAT
    TEXT_USA.IDX
    PAL_MSTR.BMP
    TITLESCR.BMP
    NEIGHBOR.BMP
    ABOUT.BMP 128.BMP
    400.BMP 401.BMP 402.BMP 403.BMP 404.BMP 405.BMP
    406.BMP 407.BMP 408.BMP 409.BMP 410.BMP 411.BMP
    VERSION.INF
    SC2USA.HLP
)

if(_sc2k_demo_dir)
    # Relative paths are resolved against the repository root (the parent of
    # simcity2000/), matching `-DSC2K_DEMO_DIR=work/win95` from there.
    if(IS_DIRECTORY "${_sc2k_demo_dir}")
        # Optional IDs requested by the budget and recreation paths.
        foreach(_id IN ITEMS 10016 10005 10002 10010)
            if(EXISTS "${_sc2k_demo_dir}/${_id}.MID")
                list(APPEND _sc2k_runtime_assets "${_id}.MID")
            endif()
        endforeach()
        foreach(_id RANGE 500 529)
            if(EXISTS "${_sc2k_demo_dir}/${_id}.WAV")
                list(APPEND _sc2k_runtime_assets "${_id}.WAV")
            endif()
        endforeach()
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
