# Plain C++ test harness: no MFC, no third-party framework.
unset(CMAKE_MFC_FLAG)

add_executable(simcity2000_tests test_main.cpp)

add_test(NAME simcity2000_tests COMMAND simcity2000_tests)
