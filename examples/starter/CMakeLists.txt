# A starting point for a project built with the token-injection Clang.
#
#   copy .env.example .env      (then edit the path in it)
#   cmake --preset debug
#   cmake --build build
#   build\app.exe
cmake_minimum_required(VERSION 3.28)   # 3.28: C++ modules, if you use them
project(starter LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # build/compile_commands.json, for clangd

# The language flags, as a target to link against. CMake has no
# CMAKE_CXX_STANDARD 26 for this compiler yet, so -std is given here.
# Drop what you do not use: -freflection alone is reflection; -ftoken-injection
# adds token sequences and name! macros; -fdecorators adds @decorators.
add_library(token_injection INTERFACE)
target_compile_options(token_injection INTERFACE
  -std=c++26 -freflection -ftoken-injection -fdecorators)

add_executable(app src/main.cpp)
target_link_libraries(app PRIVATE token_injection)

# VS Code: point the clangd extension at the package's clangd.
if(TI_CLANG_BIN)
  file(TO_NATIVE_PATH "${TI_CLANG_BIN}/clangd.exe" TI_CLANGD_NATIVE)
  string(REPLACE "\\" "\\\\" TI_CLANGD_NATIVE "${TI_CLANGD_NATIVE}")
  configure_file(cmake/vscode-settings.json.in "${CMAKE_SOURCE_DIR}/.vscode/settings.json" @ONLY)
endif()
