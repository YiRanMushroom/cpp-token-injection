// The generators of generators.hpp as native functions: compiled with -DMETALIB_BACKEND=native into a shared
// library that the compiler loads (-fnative-macro-lib=). Ordinary run-time code: metalib's queries go to the
// compiler through tin_api.

#include <metalib/dual/native.hpp>

#include "generators.hpp"

using example::accessors;
using example::enum_to_string;

METALIB_NATIVE_GENERATOR(accessors)       // extern "C" tin_result accessors_native(api, args, result)
METALIB_NATIVE_GENERATOR(enum_to_string)  // extern "C" tin_result enum_to_string_native(api, args, result)
