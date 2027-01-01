# safe-area: what a phone's cut-out and system bars cover (README.md). What it does is on Android, in Java; everywhere else this builds a stub that answers "no".
cmake_minimum_required(VERSION 3.25)
project(safe-area LANGUAGES CXX)
set(N2_PLUGIN_INCLUDE_DIR "" CACHE PATH "The folder holding n2plugin.h (given by the game's build)")

if(NOT DEFINED N2_PLUGIN_LIBRARY_TYPE)
    set(N2_PLUGIN_LIBRARY_TYPE MODULE)
endif()
add_library(safe-area ${N2_PLUGIN_LIBRARY_TYPE} src/safe_area.cpp)
target_include_directories(safe-area PRIVATE "${N2_PLUGIN_INCLUDE_DIR}")
target_compile_features(safe-area PRIVATE cxx_std_17)
set_target_properties(safe-area PROPERTIES CXX_VISIBILITY_PRESET hidden)
