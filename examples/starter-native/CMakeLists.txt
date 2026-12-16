# The project's CMakeLists.txt (see README.md). src/cfg.cppm is a module with
# a target version and a native version; src/main.cpp calls it at compile time.
# The build compiles the versions the dependency scanner reports: the native
# version for the machine that compiles, loaded by the compiler.
#
#   cmake --preset default     configure into build/ (MSVC ABI; see CMakePresets.json)
#   cmake --build build        build
#   build\app.exe
cmake_minimum_required(VERSION 3.28)
project(starter_native LANGUAGES CXX)

# gcpp::gcpp (the language flags) and the target_native_* commands. It also
# turns on compile_commands.json (build/), which clangd and the scanner read.
find_package(gcpp REQUIRED)

add_executable(app src/main.cpp)
target_sources(app PRIVATE FILE_SET CXX_MODULES FILES 
  src/cfg.cppm
  src/fmt.cppm
  src/cppsyn.cppm
  )
target_link_libraries(app PRIVATE gcpp::gcpp)

# The native build takes the program's options. Options for it alone go
# through the target_native_* commands, for example:
#   target_native_link_libraries(app PRIVATE SQLite::SQLite3)

target_compile_definitions(app PRIVATE CONFIG_FILE="${CMAKE_CURRENT_SOURCE_DIR}/config.txt")
# The compiler reads config.txt while compiling main.cpp: recompile when it changes.
set_source_files_properties(src/main.cpp PROPERTIES
  OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/config.txt")

# Editor support: writes .vscode/settings.json so the VS Code clangd extension
# uses the package's clangd. Keep this block as it is.
if(GCPP_ROOT)
  file(TO_NATIVE_PATH "${GCPP_ROOT}/bin/clangd.exe" GCPP_CLANGD)
  string(REPLACE "\\" "\\\\" GCPP_CLANGD "${GCPP_CLANGD}")
  configure_file(cmake/vscode-settings.json.in "${CMAKE_SOURCE_DIR}/.vscode/settings.json" @ONLY)
endif()
