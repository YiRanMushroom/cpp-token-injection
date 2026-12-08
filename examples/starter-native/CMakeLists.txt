# The project's CMakeLists.txt: the only CMake file you edit (see README.md).
# The module in native/ is compiled for the machine that compiles and runs
# inside the compiler; src/main.cpp calls it at compile time.
#
#   copy .env.example .env      (then edit the path in it)
#   cmake --preset debug
#   cmake --build build
#   build\app.exe
cmake_minimum_required(VERSION 3.28)
project(starter_native LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # build/compile_commands.json, for clangd

# add_native_library / target_native_libraries come from cmake/toolchain.cmake
# (it includes the NativeLibrary.cmake shipped with the compiler).
if(NOT COMMAND add_native_library)
  message(FATAL_ERROR "add_native_library is not available: the compiler package has no "
    "lib/cmake/token-injection/NativeLibrary.cmake (ti-t162 and earlier); pass "
    "-DTI_NATIVE_LIBRARY_CMAKE=<path of NativeLibrary.cmake>")
endif()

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

# Editor support: writes .vscode/settings.json so the VS Code clangd extension
# uses the package's clangd. Keep this block as it is.
if(TI_CLANG_BIN)
  file(TO_NATIVE_PATH "${TI_CLANG_BIN}/clangd.exe" TI_CLANGD_NATIVE)
  string(REPLACE "\\" "\\\\" TI_CLANGD_NATIVE "${TI_CLANGD_NATIVE}")
  configure_file(cmake/vscode-settings.json.in "${CMAKE_SOURCE_DIR}/.vscode/settings.json" @ONLY)
endif()
