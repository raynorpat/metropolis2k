# rofl0r/dbopl, DOSBox r4391. GPL-2.0-or-later, see COPYING.
add_library(dbopl STATIC dbopl.cpp dbopl.h)
target_include_directories(dbopl PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
set_property(TARGET dbopl PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
