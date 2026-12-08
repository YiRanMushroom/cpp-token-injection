# A starting point for a project with native compile-time code: the module in
# native/ is compiled for the machine that compiles and runs inside the
# compiler; src/main.cpp calls it at compile time.
#
#   copy .env.example .env      (then edit the path in it)
#   cmake --preset debug
#   cmake --build build
#   build\app.exe
cmake_minimum_required(VERSION 3.28)
project(starter_native LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # build/compile_commands.json, for clangd

# add_native_library / target_native_libraries, shipped with the compiler.
set(TI_NATIVE_LIBRARY_CMAKE "${TI_CLANG_BIN}/../lib/cmake/token-injection/NativeLibrary.cmake"
    CACHE FILEPATH "NativeLibrary.cmake of the token-injection Clang")
include("${TI_NATIVE_LIBRARY_CMAKE}")

add_library(token_injection INTERFACE)
target_compile_options(token_injection INTERFACE
  -std=c++26 -freflection -ftoken-injection -fdecorators)

# The native code: built for the host into module files and a DLL. Its own
# compile options go through target_native_compile_options, not
# target_compile_options (it is not an ordinary CMake target).
add_native_library(cfg FILES native/cfg.cppm)

add_executable(app src/main.cpp)
target_link_libraries(app PRIVATE token_injection)
target_native_libraries(app PRIVATE cfg)   # builds cfg first, passes -fnative-module-file= / -fnative-macro-lib=
target_compile_definitions(app PRIVATE CONFIG_FILE="${CMAKE_CURRENT_SOURCE_DIR}/config.txt")
# The compiler reads config.txt while compiling main.cpp: recompile when it changes.
set_source_files_properties(src/main.cpp PROPERTIES
  OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/config.txt")

# VS Code: point the clangd extension at the package's clangd.
if(TI_CLANG_BIN)
  file(TO_NATIVE_PATH "${TI_CLANG_BIN}/clangd.exe" TI_CLANGD_NATIVE)
  string(REPLACE "\\" "\\\\" TI_CLANGD_NATIVE "${TI_CLANGD_NATIVE}")
  configure_file(cmake/vscode-settings.json.in "${CMAKE_SOURCE_DIR}/.vscode/settings.json" @ONLY)
endif()
