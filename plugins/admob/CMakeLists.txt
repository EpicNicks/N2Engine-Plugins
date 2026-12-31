# admob: full-screen ads of Google AdMob for N2Engine games (README.md). What it does is on Android, in Java; everywhere else this builds a stub that answers "no".
cmake_minimum_required(VERSION 3.25)
project(admob LANGUAGES CXX)
set(N2_PLUGIN_INCLUDE_DIR "" CACHE PATH "The folder holding n2plugin.h (given by the game's build)")

if(NOT DEFINED N2_PLUGIN_LIBRARY_TYPE)
    set(N2_PLUGIN_LIBRARY_TYPE MODULE)
endif()
add_library(admob ${N2_PLUGIN_LIBRARY_TYPE} src/admob.cpp)
target_include_directories(admob PRIVATE "${N2_PLUGIN_INCLUDE_DIR}")
target_compile_features(admob PRIVATE cxx_std_17)
set_target_properties(admob PROPERTIES CXX_VISIBILITY_PRESET hidden)
