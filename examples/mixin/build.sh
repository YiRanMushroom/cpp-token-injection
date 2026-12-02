#!/bin/bash
# Builds and runs the Mixin example with the experimental GCC.
#
#   ./build.sh                          build and run
#   ./build.sh -DMIXIN_DUMP             also print the generated members at compile time
#   ./build.sh -DMIXIN_SHOW_FAILURE     add the body copies that cannot work (compile errors)
#
# GCC_BUILD is a GCC build tree of the project (xg++ and libstdc++ are used
# from it, not installed); OUT is where the executable goes.
set -e
B=${GCC_BUILD:-/opt/p3294/build}
OUT=${OUT:-${TMPDIR:-/tmp}/mixin_demo}
HERE=$(cd "$(dirname "$0")" && pwd)

INC=$("$B"/x86_64-pc-linux-gnu/libstdc++-v3/scripts/testsuite_flags --build-includes)
LIB=$B/x86_64-pc-linux-gnu/libstdc++-v3/src/.libs
EXP=$B/x86_64-pc-linux-gnu/libstdc++-v3/src/experimental/.libs

"$B"/gcc/xg++ -B"$B"/gcc $INC -L"$LIB" -L"$EXP" -Wl,-rpath,"$LIB" \
  -std=c++26 -freflection -ftoken-injection -fmetaclass -ftoken-reflections -fproc-macro \
  -Wall -Wextra "$@" "$HERE"/main.cpp -o "$OUT"
"$OUT"
