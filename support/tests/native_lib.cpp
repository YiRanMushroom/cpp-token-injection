// The generator and the macro of shared.hpp as native functions: run-time code that the compiler loads.

#define TOKEN_INJECTION_RUNTIME
#include "shared.hpp"

using shared::getters;

METALIB_NATIVE_GENERATOR(getters)                  // extern "C" tin_result getters_native(...)
METALIB_NATIVE_MACRO(constant_native, shared::constant)  // extern "C" tin_result constant_native(...)
