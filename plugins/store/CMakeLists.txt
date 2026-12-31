# store: one product that is bought once, through Google Play (README.md). What it does is on Android, in Java; everywhere else this builds a stub that answers "no".
cmake_minimum_required(VERSION 3.25)
project(store LANGUAGES CXX)
set(N2_PLUGIN_INCLUDE_DIR "" CACHE PATH "The folder holding n2plugin.h (given by the game's build)")

if(NOT DEFINED N2_PLUGIN_LIBRARY_TYPE)
    set(N2_PLUGIN_LIBRARY_TYPE MODULE)
endif()
add_library(store ${N2_PLUGIN_LIBRARY_TYPE} src/store.cpp)
target_include_directories(store PRIVATE "${N2_PLUGIN_INCLUDE_DIR}")
target_compile_features(store PRIVATE cxx_std_17)
set_target_properties(store PROPERTIES CXX_VISIBILITY_PRESET hidden)
