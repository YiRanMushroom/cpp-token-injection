# Toolchain: the token-injection Clang. Its bin directory comes from ../.env
# (see .env.example), an environment variable or -DTI_CLANG_BIN=..., so no
# path of this machine is in the project.
#
# The package builds MinGW programs by default (x86_64-w64-windows-gnu): its
# own standard library and runtime, no Visual Studio needed. To link against
# libraries built with MSVC (Qt's MSVC binaries, for example), target the MSVC
# ABI instead; that needs Visual Studio, which Clang finds itself:
#   set(CMAKE_CXX_COMPILER_TARGET x86_64-pc-windows-msvc)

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
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES TI_CLANG_BIN)   # try_compile runs this file again

set(CMAKE_CXX_COMPILER "${TI_CLANG_BIN}/clang++.exe")
set(CMAKE_RC_COMPILER "${TI_CLANG_BIN}/llvm-rc.exe")
# For C++ modules. Named, not searched for: a cache made without it keeps NOTFOUND.
set(CMAKE_CXX_COMPILER_CLANG_SCAN_DEPS "${TI_CLANG_BIN}/clang-scan-deps.exe" CACHE FILEPATH "" FORCE)
# Link the runtime (libc++, libunwind) statically, so a program runs without
# the package's bin directory on PATH. Remove to link the DLLs instead.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")
