# keep-awake: the screen stays on while the game wants it (README.md). What it does is on Android, in Java; everywhere else this builds a stub that answers "no".
cmake_minimum_required(VERSION 3.25)
project(keep-awake LANGUAGES CXX)
set(N2_PLUGIN_INCLUDE_DIR "" CACHE PATH "The folder holding n2plugin.h (given by the game's build)")

if(NOT DEFINED N2_PLUGIN_LIBRARY_TYPE)
    set(N2_PLUGIN_LIBRARY_TYPE MODULE)
endif()
add_library(keep-awake ${N2_PLUGIN_LIBRARY_TYPE} src/keep_awake.cpp)
target_include_directories(keep-awake PRIVATE "${N2_PLUGIN_INCLUDE_DIR}")
target_compile_features(keep-awake PRIVATE cxx_std_17)
set_target_properties(keep-awake PROPERTIES CXX_VISIBILITY_PRESET hidden)
