# Application target only: static MFC, static CRT and MBCS. Keeping these
# settings in this directory prevents simcity2000_tests and future MFC-free
# sim/, data/ and render/ targets from inheriting static MFC. CMAKE_MFC_FLAG is
# read by the Visual Studio generator at generate time, so it must stay set here
# rather than be set and unset in a parent directory.
set(CMAKE_MFC_FLAG 1)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_definitions(_MBCS)

add_executable(simcity2000 WIN32
    SimcityApp.cpp
    MainFrame.cpp
    SimcityDoc.cpp
    SimcityView.cpp
)
target_include_directories(simcity2000 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/../resources")
set_target_properties(simcity2000 PROPERTIES VS_GLOBAL_CharacterSet MultiByte)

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

if(_sc2k_demo_dir AND EXISTS "${_sc2k_demo_dir}/simdemo.exe")
    if(Python3_Interpreter_FOUND)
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
            message(STATUS "Generated Win32 resources from "
                           "${_sc2k_demo_dir}/simdemo.exe")
        else()
            set(_sc2k_generated_rc "")
            message(WARNING
                "Failed to extract Win32 resources (exit ${_sc2k_extract_result}): "
                "${_sc2k_extract_stderr}")
        endif()
    else()
        message(WARNING
            "Python 3 was not found; simcity2000.exe will build without the "
            "original Win32 resources. Install Python 3 and reconfigure.")
    endif()
elseif(SC2K_DEMO_DIR)
    message(WARNING
        "SC2K_DEMO_DIR does not contain simdemo.exe; simcity2000.exe will "
        "build without the original Win32 resources.")
else()
    message(WARNING
        "SC2K_DEMO_DIR is not set; simcity2000.exe will build without the "
        "original Win32 resources.")
endif()

if(_sc2k_generated_rc)
    target_sources(simcity2000 PRIVATE "${_sc2k_generated_rc}")
endif()

# Copy the runtime demo assets next to the executable so Debug and Release runs
# find them in data_files/. A missing directory or asset warns but never fails
# configure.
set(_sc2k_runtime_assets
    DEMOCITY.SC2
    LARGE.DAT
    SMALLMED.DAT
    SPECIAL.DAT
    TEXT_USA.DAT
    TEXT_USA.IDX
    PAL_MSTR.BMP
)

if(_sc2k_demo_dir)
    # Relative paths are resolved against the repository root (the parent of
    # simcity2000/), matching `-DSC2K_DEMO_DIR=work/win95` from there.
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
