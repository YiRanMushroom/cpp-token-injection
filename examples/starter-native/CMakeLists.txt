# The project's CMakeLists.txt (see README.md). The native code is a project
# of its own in native/, with its own CMakeLists.txt and presets; it is built
# for the machine that compiles and runs inside the compiler. src/main.cpp
# calls it at compile time.
#
#   cmake --preset default     configure into build/ (MSVC ABI; see CMakePresets.json)
#   cmake --build build        build (the native project first)
#   build\app.exe
cmake_minimum_required(VERSION 3.28)
project(starter_native LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # writes build/compile_commands.json, which clangd reads

# gcpp::gcpp (the language flags), add_native_project, target_native_libraries.
find_package(gcpp REQUIRED)

# The native project native/, configured with one of its presets
# (native/CMakePresets.json) and built before the targets that use it.
set(NATIVE_PRESET default CACHE STRING "preset of native/CMakePresets.json")
add_native_project(native_code SOURCE_DIR native PRESET ${NATIVE_PRESET})

add_executable(app src/main.cpp)
target_link_libraries(app PRIVATE gcpp::gcpp)
target_native_libraries(app PRIVATE native_code::cfg)   # app is compiled with cfg as its native code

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
