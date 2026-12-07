#!/bin/bash
# Builds and runs the Mixin example with the project's Clang and libstdc++ (the
# demo patches libstdc++'s std::vector and names its internals).
#
#   ./build.sh                          build and run
#   ./build.sh -DMIXIN_SHOW_FAILURE     add the body copies that cannot work (compile errors)
#
# CXX is the Clang driver (default clang++); GCC_TOOLCHAIN, if set, is the GCC
# installation whose libstdc++ is used (and found at run time); OUT is where
# the executable goes.
set -e
CXX=${CXX:-clang++}
OUT=${OUT:-${TMPDIR:-/tmp}/mixin_demo}
HERE=$(cd "$(dirname "$0")" && pwd)
TC=()
if [ -n "$GCC_TOOLCHAIN" ]; then
  TC=(--gcc-toolchain="$GCC_TOOLCHAIN" -Wl,-rpath,"$GCC_TOOLCHAIN/lib64")
fi

"$CXX" "${TC[@]}" -std=c++26 -freflection -ftoken-injection -fdecorators -ftoken-reflections \
  -Wall -Wextra "$@" "$HERE"/main.cpp -o "$OUT"
"$OUT"
