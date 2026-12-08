# The native project: ordinary CMake. Its libraries are shared libraries whose
# modules are given with target_sources; they may use one another and other
# libraries with target_link_libraries. native_library() marks the ones the
# compiler calls. How it is compiled (compiler, target) is in its presets,
# native/CMakePresets.json.
cmake_minimum_required(VERSION 3.28)
project(starter_native_code LANGUAGES CXX)

find_package(gcpp REQUIRED)             # native_library()

add_library(cfg SHARED)
target_sources(cfg PUBLIC FILE_SET CXX_MODULES FILES cfg.cppm)
native_library(cfg)                      # cfg is native code for the compiler
