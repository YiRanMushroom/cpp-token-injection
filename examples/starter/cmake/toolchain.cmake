# ---------------------------------------------------------------------------
# Toolchain file. You do not need to edit this file.
#
# What a toolchain file is: CMake reads it once, before project(), to learn
# which compiler to use. CMakePresets.json names it ("toolchainFile"), so
# `cmake --preset debug` uses it; without presets you would pass
# `--toolchain cmake/toolchain.cmake` yourself. Your CMakeLists.txt stays an
# ordinary one: it never names the compiler.
#
# What this one does:
#   1. finds the compiler's bin directory, TI_CLANG_BIN (from .env);
#   2. tells CMake to use clang++.exe from there;
#   3. links programs statically, so they run without the compiler on PATH;
#   4. makes add_native_library / target_native_libraries available to
#      CMakeLists.txt (native compile-time code, see ../starter-native).
# ---------------------------------------------------------------------------

# 1. TI_CLANG_BIN, the first one found of:
#    -DTI_CLANG_BIN=... on the cmake command line,
#    an environment variable TI_CLANG_BIN,
#    the line TI_CLANG_BIN=... in .env next to CMakeLists.txt.
if(NOT TI_CLANG_BIN AND DEFINED ENV{TI_CLANG_BIN})
  set(TI_CLANG_BIN "$ENV{TI_CLANG_BIN}")
endif()
if(NOT TI_CLANG_BIN AND EXISTS "${CMAKE_CURRENT_LIST_DIR}/../.env")
  file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../.env" line REGEX "^[ \t]*TI_CLANG_BIN[ \t]*=")
  string(REGEX REPLACE "^[ \t]*TI_CLANG_BIN[ \t]*=[ \t]*" "" TI_CLANG_BIN "${line}")
  string(STRIP "${TI_CLANG_BIN}" TI_CLANG_BIN)
endif()
if(NOT TI_CLANG_BIN)
  message(FATAL_ERROR "TI_CLANG_BIN is not set: copy .env.example to .env and edit it")
endif()
file(TO_CMAKE_PATH "${TI_CLANG_BIN}" TI_CLANG_BIN)
set(TI_CLANG_BIN "${TI_CLANG_BIN}" CACHE PATH "bin directory of the token-injection Clang" FORCE)
# CMake runs this file again for its compiler checks (try_compile); they need
# the same value.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES TI_CLANG_BIN)

# 2. The compiler. The package builds MinGW programs by default
#    (x86_64-w64-windows-gnu), with its own standard library: no Visual Studio
#    needed. To link libraries built with MSVC (Qt's MSVC binaries, say),
#    uncomment the next line; that needs Visual Studio, which Clang finds
#    itself.
# set(CMAKE_CXX_COMPILER_TARGET x86_64-pc-windows-msvc)
set(CMAKE_CXX_COMPILER "${TI_CLANG_BIN}/clang++.exe")
set(CMAKE_RC_COMPILER "${TI_CLANG_BIN}/llvm-rc.exe")
# Needed for C++ modules (import). Named here, not searched for, because a
# CMake cache made without it would otherwise keep "NOTFOUND".
set(CMAKE_CXX_COMPILER_CLANG_SCAN_DEPS "${TI_CLANG_BIN}/clang-scan-deps.exe" CACHE FILEPATH "" FORCE)

# 3. Static runtime (libc++, libunwind). Delete this line to link their DLLs
#    instead; then the compiler's bin directory has to be on PATH to run.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")

# 4. add_native_library / target_native_libraries. Shipped with the package
#    from the release after ti-t162; TI_NATIVE_LIBRARY_CMAKE overrides the path.
if(NOT TI_NATIVE_LIBRARY_CMAKE)
  set(TI_NATIVE_LIBRARY_CMAKE "${TI_CLANG_BIN}/../lib/cmake/token-injection/NativeLibrary.cmake")
endif()
if(EXISTS "${TI_NATIVE_LIBRARY_CMAKE}")
  include("${TI_NATIVE_LIBRARY_CMAKE}")
endif()
