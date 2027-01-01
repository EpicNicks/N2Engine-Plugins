# play-games: achievements of Google Play Games Services (README.md). What it does is on Android, in Java; everywhere else this builds a stub that answers "no".
cmake_minimum_required(VERSION 3.25)
project(play-games LANGUAGES CXX)
set(N2_PLUGIN_INCLUDE_DIR "" CACHE PATH "The folder holding n2plugin.h (given by the game's build)")

if(NOT DEFINED N2_PLUGIN_LIBRARY_TYPE)
    set(N2_PLUGIN_LIBRARY_TYPE MODULE)
endif()
add_library(play-games ${N2_PLUGIN_LIBRARY_TYPE} src/play_games.cpp)
target_include_directories(play-games PRIVATE "${N2_PLUGIN_INCLUDE_DIR}")
target_compile_features(play-games PRIVATE cxx_std_17)
set_target_properties(play-games PROPERTIES CXX_VISIBILITY_PRESET hidden)
