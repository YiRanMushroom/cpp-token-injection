# The Qt counter, built with the token-injection Clang against Qt's MSVC
# binaries.
#
#   cmake --preset ti-msvc
#   cmake --build build
#
# The compiler and the two machine paths are not here: cmake/toolchain.cmake
# sets the compiler and reads the paths from .env (see .env.example).
cmake_minimum_required(VERSION 3.28)   # 3.28: C++ modules (counter_modules)
project(qt_counter LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # build/compile_commands.json, for clangd
find_package(Qt6 REQUIRED COMPONENTS Widgets)

# The language flags. (CMake has no CMAKE_CXX_STANDARD 26 for this compiler yet.)
add_library(token_injection INTERFACE)
target_compile_options(token_injection INTERFACE
  -std=c++26 -freflection -ftoken-injection -fdecorators)
# Every target sees include/ (qt_meta.hpp): clangd gives a header such as
# decorators/counter.h the flags of the most similarly named source, which may
# be another target's (modules/counter.cppm).
target_include_directories(token_injection INTERFACE include)

# Copies Qt's DLLs and plugins next to the program, so it runs from anywhere.
function(deploy_qt target)
  add_custom_command(TARGET ${target} POST_BUILD
    COMMAND Qt6::windeployqt --no-translations --no-compiler-runtime
            --no-system-d3d-compiler --no-opengl-sw --verbose 0 "$<TARGET_FILE:${target}>")
endfunction()

# The counter without moc: signals, slots and properties by decorators
# (include/qt_meta.hpp).
add_executable(counter decorators/main.cpp decorators/counter.h include/qt_meta.hpp)
target_include_directories(counter PRIVATE decorators include)
target_link_libraries(counter PRIVATE Qt6::Widgets token_injection)
deploy_qt(counter)

# The same program with Qt's moc, for comparison.
add_executable(counter_moc moc/main.cpp moc/counter.h)
set_target_properties(counter_moc PROPERTIES AUTOMOC ON)
target_include_directories(counter_moc PRIVATE moc)
target_link_libraries(counter_moc PRIVATE Qt6::Widgets token_injection)
deploy_qt(counter_moc)

# The counter without moc, with modules: the library is the named module
# qt_meta (modules/qt_meta.cppm), the counter the module counter, which
# imports it (modules/counter.cppm). CMake scans the sources with
# clang-scan-deps from the same package.
add_library(qt_meta_module STATIC)
target_sources(qt_meta_module PUBLIC FILE_SET CXX_MODULES FILES modules/qt_meta.cppm)
target_include_directories(qt_meta_module PRIVATE include)
target_compile_features(qt_meta_module PUBLIC cxx_std_23)
target_link_libraries(qt_meta_module PUBLIC Qt6::Core token_injection)

add_executable(counter_modules modules/main.cpp)
target_sources(counter_modules PRIVATE FILE_SET CXX_MODULES FILES modules/counter.cppm)
target_link_libraries(counter_modules PRIVATE qt_meta_module Qt6::Widgets token_injection)
deploy_qt(counter_modules)

enable_testing()
add_test(NAME counter_selftest COMMAND counter --selftest)
add_test(NAME counter_moc_selftest COMMAND counter_moc --selftest)
add_test(NAME counter_modules_selftest COMMAND counter_modules --selftest)
# The self-test uses the offscreen platform plugin, which windeployqt does not copy.
set_tests_properties(counter_selftest counter_moc_selftest counter_modules_selftest PROPERTIES
  ENVIRONMENT "QT_PLUGIN_PATH=${QT6_INSTALL_PREFIX}/plugins")

# VS Code: point the clangd extension at the package's clangd (same .env).
if(TI_CLANG_BIN)
  file(TO_NATIVE_PATH "${TI_CLANG_BIN}/clangd.exe" TI_CLANGD_NATIVE)
  string(REPLACE "\\" "\\\\" TI_CLANGD_NATIVE "${TI_CLANGD_NATIVE}")
  configure_file(cmake/vscode-settings.json.in "${CMAKE_SOURCE_DIR}/.vscode/settings.json" @ONLY)
endif()
