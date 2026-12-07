# Toolchain: the token-injection Clang building for the MSVC ABI, and where
# Qt is. The machine's paths come from ../.env (see .env.example); nothing
# else in the project names a path outside it.

# KEY=VALUE lines of .env become variables, unless already given by -D or by
# an environment variable of the same name.
function(ti_load_env file)
  if(NOT EXISTS "${file}")
    return()
  endif()
  file(STRINGS "${file}" lines REGEX "^[ \t]*[A-Za-z_][A-Za-z0-9_]*[ \t]*=")
  foreach(line IN LISTS lines)
    string(REGEX MATCH "^[ \t]*([A-Za-z_][A-Za-z0-9_]*)[ \t]*=[ \t]*(.*)$" _ "${line}")
    set(key "${CMAKE_MATCH_1}")
    string(STRIP "${CMAKE_MATCH_2}" value)
    if(DEFINED ENV{${key}})
      set(value "$ENV{${key}}")
    endif()
    if(NOT DEFINED ${key})
      set(${key} "${value}" PARENT_SCOPE)
    endif()
  endforeach()
endfunction()

ti_load_env("${CMAKE_CURRENT_LIST_DIR}/../.env")
foreach(var TI_CLANG_BIN QT_ROOT)
  if(NOT ${var} AND DEFINED ENV{${var}})
    set(${var} "$ENV{${var}}")
  endif()
  if(NOT ${var})
    message(FATAL_ERROR "${var} is not set: copy .env.example to .env and edit it")
  endif()
  file(TO_CMAKE_PATH "${${var}}" ${var})
  set(${var} "${${var}}" CACHE PATH "from .env" FORCE)
endforeach()
# try_compile projects run this file again and need the same values.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES TI_CLANG_BIN QT_ROOT)

set(CMAKE_CXX_COMPILER "${TI_CLANG_BIN}/clang++.exe")
set(CMAKE_CXX_COMPILER_TARGET x86_64-pc-windows-msvc)
set(CMAKE_RC_COMPILER "${TI_CLANG_BIN}/llvm-rc.exe")
# Named, not searched for: a cache made before the package had it would keep NOTFOUND.
set(CMAKE_CXX_COMPILER_CLANG_SCAN_DEPS "${TI_CLANG_BIN}/clang-scan-deps.exe" CACHE FILEPATH "" FORCE)
list(PREPEND CMAKE_PREFIX_PATH "${QT_ROOT}")
