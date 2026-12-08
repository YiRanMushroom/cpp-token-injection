# ---------------------------------------------------------------------------
# Toolchain file. You do not need to edit this file.
#
# What a toolchain file is: CMake reads it once, before project(), to learn
# which compiler to use. CMakePresets.json names it ("toolchainFile"), so
# `cmake --preset default` uses it. Your CMakeLists.txt stays an ordinary
# one: it never names the compiler.
#
# What this one does:
#   1. finds the Generative C++ (gcpp) package, GCPP_ROOT (from .env);
#   2. tells CMake to use its clang++;
#   3. makes the package's CMake support findable (find_package(gcpp));
#   4. for the MinGW target only: links programs statically.
# Which target the program is compiled for (MSVC or MinGW) is not decided
# here: the preset says it (CMAKE_CXX_COMPILER_TARGET in CMakePresets.json).
# ---------------------------------------------------------------------------

# 1. GCPP_ROOT, the package's top directory, the first one found of:
#    -DGCPP_ROOT=... on the cmake command line,
#    an environment variable GCPP_ROOT,
#    the line GCPP_ROOT=... in .env next to CMakeLists.txt.
if(NOT GCPP_ROOT AND DEFINED ENV{GCPP_ROOT})
  set(GCPP_ROOT "$ENV{GCPP_ROOT}")
endif()
if(NOT GCPP_ROOT AND EXISTS "${CMAKE_CURRENT_LIST_DIR}/../.env")
  file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../.env" line REGEX "^[ \t]*GCPP_ROOT[ \t]*=")
  string(REGEX REPLACE "^[ \t]*GCPP_ROOT[ \t]*=[ \t]*" "" GCPP_ROOT "${line}")
  string(STRIP "${GCPP_ROOT}" GCPP_ROOT)
endif()
if(NOT GCPP_ROOT)
  message(FATAL_ERROR "GCPP_ROOT is not set: copy .env.example to .env and edit it")
endif()
file(TO_CMAKE_PATH "${GCPP_ROOT}" GCPP_ROOT)
set(GCPP_ROOT "${GCPP_ROOT}" CACHE PATH "top directory of the Generative C++ (gcpp) package" FORCE)
# CMake runs this file again for its compiler checks (try_compile); they need
# the same values.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES GCPP_ROOT CMAKE_CXX_COMPILER_TARGET)

# 2. The compiler.
set(CMAKE_CXX_COMPILER "${GCPP_ROOT}/bin/clang++.exe")
set(CMAKE_RC_COMPILER "${GCPP_ROOT}/bin/llvm-rc.exe")
# Needed for C++ modules (import). Named here, not searched for, because a
# CMake cache made without it would otherwise keep "NOTFOUND".
set(CMAKE_CXX_COMPILER_CLANG_SCAN_DEPS "${GCPP_ROOT}/bin/clang-scan-deps.exe" CACHE FILEPATH "" FORCE)

# 3. find_package(gcpp) finds lib/cmake/gcpp in the package.
list(PREPEND CMAKE_PREFIX_PATH "${GCPP_ROOT}")

# 4. The MinGW target (the compiler's default when the preset names none):
#    link the runtime (libc++, libunwind) statically, so a program runs
#    without the package on PATH. The MSVC target uses Visual Studio's DLL
#    runtime, which every Windows machine with the Visual C++ redistributable
#    has.
if(NOT CMAKE_CXX_COMPILER_TARGET MATCHES "msvc")
  set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")
endif()
