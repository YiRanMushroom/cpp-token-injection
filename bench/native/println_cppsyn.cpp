// println! as a native function: the cppsyn code of println_dual.hpp compiled in the run-time mode of
// support/token_injection.hpp. Needs a compiler with reflection (metalib computes its kinds with it):
//   g++ -std=c++26 -freflection -O2 -shared -fPIC -I<dir of token_injection.hpp> println_cppsyn.cpp -o println_cppsyn.so

#define TOKEN_INJECTION_RUNTIME
#include "println_dual.hpp"

METALIB_NATIVE_MACRO(println_native, bench::println_dual)  // extern "C" tin_result println_native(...)
