# The Qt counter with CMake: the token-injection Clang for the MSVC target
# against Qt's MSVC binaries. See README.md, "Building with CMake".
#
#   cmake --preset ti-msvc        (the preset comes from CMakeUserPresets.json)
#   cmake --build --preset ti-msvc
#
# Writes build/cmake/compile_commands.json, which clangd reads.
cmake_minimum_required(VERSION 3.25)
project(qt_counter LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# CMake does not know -std=c++26 for this compiler version; the flag is given
# directly, after the -std=c++17 Qt's targets ask for (the last one wins).
set(TI_STD -std=c++26)
set(TI_FLAGS -freflection -ftoken-injection -fdecorators)

# The counter without moc: signals, slots and properties by decorators
# (include/qt_meta.hpp).
add_executable(counter decorators/main.cpp decorators/counter.h include/qt_meta.hpp)
target_include_directories(counter PRIVATE decorators include)
target_compile_options(counter PRIVATE ${TI_STD} ${TI_FLAGS})
target_link_libraries(counter PRIVATE Qt6::Widgets)

# The same program with Qt's moc, for comparison.
add_executable(counter_moc moc/main.cpp moc/counter.h)
set_target_properties(counter_moc PROPERTIES AUTOMOC ON)
target_include_directories(counter_moc PRIVATE moc)
target_compile_options(counter_moc PRIVATE ${TI_STD})
target_link_libraries(counter_moc PRIVATE Qt6::Widgets)

# Run from the build directory: Qt's DLLs and plugins are found through the
# environment (see README.md), or copy them next to the program with windeployqt.
enable_testing()
foreach(t counter counter_moc)
  add_test(NAME ${t}_selftest COMMAND ${t} --selftest)
  set_tests_properties(${t}_selftest PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:${QT6_INSTALL_PREFIX}/bin;QT_PLUGIN_PATH=set:${QT6_INSTALL_PREFIX}/plugins")
endforeach()
