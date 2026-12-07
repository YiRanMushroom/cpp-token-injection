# The Qt counter, built with the token-injection Clang against Qt's MSVC
# binaries.
#
#   cmake --preset ti-msvc
#   cmake --build build
#
# The compiler and the two machine paths are not here: cmake/toolchain.cmake
# sets the compiler and reads the paths from .env (see .env.example).
cmake_minimum_required(VERSION 3.25)
project(qt_counter LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # build/compile_commands.json, for clangd
find_package(Qt6 REQUIRED COMPONENTS Widgets)

# The language flags. (CMake has no CMAKE_CXX_STANDARD 26 for this compiler yet.)
add_library(token_injection INTERFACE)
target_compile_options(token_injection INTERFACE
  -std=c++26 -freflection -ftoken-injection -fdecorators)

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

enable_testing()
add_test(NAME counter_selftest COMMAND counter --selftest)
add_test(NAME counter_moc_selftest COMMAND counter_moc --selftest)
# The self-test uses the offscreen platform plugin, which windeployqt does not copy.
set_tests_properties(counter_selftest counter_moc_selftest PROPERTIES
  ENVIRONMENT "QT_PLUGIN_PATH=${QT6_INSTALL_PREFIX}/plugins")

# VS Code: point the clangd extension at the package's clangd (same .env).
if(TI_CLANG_BIN)
  file(TO_NATIVE_PATH "${TI_CLANG_BIN}/clangd.exe" TI_CLANGD_NATIVE)
  string(REPLACE "\\" "\\\\" TI_CLANGD_NATIVE "${TI_CLANGD_NATIVE}")
  configure_file(cmake/vscode-settings.json.in "${CMAKE_SOURCE_DIR}/.vscode/settings.json" @ONLY)
endif()
