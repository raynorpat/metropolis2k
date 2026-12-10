# Plain C++ harness: no MFC and no third-party framework. The CRT is pinned
# locally (not inherited from app/) so the harness also avoids CRT DLLs.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(simcity2000_tests test_main.cpp)

# Harness smoke check only; real loader tests replace it in Task 5 onward.
add_test(NAME harness_smoke COMMAND simcity2000_tests)
