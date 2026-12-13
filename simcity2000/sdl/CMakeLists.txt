find_package(SDL3 3.2 CONFIG REQUIRED)
include(FetchContent)
FetchContent_Declare(imgui
    URL https://codeload.github.com/ocornut/imgui/tar.gz/refs/tags/v1.92.5
    URL_HASH SHA256=0eb50fe9aeba1a51f96b5843c7f630a32ed2e9362d693c61b87e4fa870cf826d)
FetchContent_MakeAvailable(imgui)
add_library(sc2k_imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp)
target_include_directories(sc2k_imgui PUBLIC "${imgui_SOURCE_DIR}" "${imgui_SOURCE_DIR}/backends")
target_link_libraries(sc2k_imgui PUBLIC SDL3::SDL3)

add_executable(simcity2000_sdl Main.cpp Audio.cpp)
target_link_libraries(simcity2000_sdl PRIVATE sc2k_imgui sc2k_runner sc2k_music)
target_compile_definitions(simcity2000_sdl PRIVATE
    SC2K_ASSETS="${_sc2k_tables_demo}"
    $<$<BOOL:${SIMCITY2K_DEMO}>:SIMCITY2K_DEMO>)

add_test(NAME SDLDesktop COMMAND simcity2000_sdl --smoke)
add_test(NAME SDLCountdown COMMAND simcity2000_sdl --demo-lifecycle)
add_test(NAME SDLDialogs COMMAND simcity2000_sdl --dialogs)
set_tests_properties(SDLDesktop SDLCountdown SDLDialogs PROPERTIES TIMEOUT 30
    ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy")

set(ui_dir "${CMAKE_CURRENT_BINARY_DIR}/resources")
set(ui_resources "${ui_dir}/CityStrings.h" "${ui_dir}/tools.bmp" "${ui_dir}/tabs.bmp" "${ui_dir}/HelpTopics.h" "${ui_dir}/HelpImages.bin")
foreach(id IN ITEMS 178 197 198 199 200 201 202 203 204 BOOKU BOOKD BOOKF ADVICEU ADVICED ADVICEF)
    list(APPEND ui_resources "${ui_dir}/${id}.bmp")
endforeach()
if(EXISTS "${_sc2k_tables_demo}/SC2USA.HLP")
    set(ui_manual "${_sc2k_tables_demo}/SC2USA.HLP")
endif()
add_custom_command(OUTPUT ${ui_resources}
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/../tools/extract_sdl_ui.py"
            "${_sc2k_tables_demo}/simdemo.exe" "${ui_dir}"
    DEPENDS "${PROJECT_SOURCE_DIR}/../tools/extract_sdl_help.py" ${ui_manual}
            "${PROJECT_SOURCE_DIR}/../tools/extract_sdl_ui.py" "${SC2K_RSC_EXTRACTOR}"
            "${_sc2k_tables_demo}/simdemo.exe" VERBATIM)
target_sources(simcity2000_sdl PRIVATE ${ui_resources})
target_include_directories(simcity2000_sdl PRIVATE "${ui_dir}")
target_compile_definitions(simcity2000_sdl PRIVATE SC2K_TOOL_BITMAP="${ui_dir}/tools.bmp" SC2K_TABS="${ui_dir}/tabs.bmp")
