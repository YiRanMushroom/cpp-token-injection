#pragma once

// Using a dual generator where the code goes: in the program being compiled (always compile time). Only <meta>
// and the backend macro; it does not include metalib.
//
//   #include <metalib/dual/inject.hpp>
//   #if METALIB_CONSTEVAL
//   #include "accessors.hpp"            // the generator itself, run by the compiler
//   #endif
//   METALIB_DECLARE_GENERATOR(accessors) // native: extern "C" tin_result accessors_native(...);
//
//   struct S {
//       int x;
//       consteval { METALIB_INJECT(accessors, ^^S); }
//   };
//
//   METALIB_GENERATED(gen, reflections...)  the token sequence (to look at it, or compare it)
//   METALIB_INJECT(gen, reflections...)     queue_injection of it
//
// consteval: metalib::generate(gen, reflections...). native: std::meta::native_call(^^gen_native, the reflections
// as entity tokens); the program is compiled with -fnative-macro-lib= of the library that holds
// METALIB_NATIVE_GENERATOR(gen).

#include <meta>
#include <metalib/dual/config.hpp>

#if METALIB_NATIVE
#include <token_injection_native.h>

namespace metalib::inline core::details {
    template<std::same_as<std::meta::info>... A>
    consteval std::meta::token_sequence native_arguments(A... reflections) {
        std::meta::token_sequence out;
        ((out += ^^{ \(reflections) }), ...);
        return out;
    }
}

#define METALIB_DECLARE_GENERATOR(gen) extern "C" tin_result gen##_native(tin_api const *, tin_seq, tin_seq *)
#define METALIB_GENERATED(gen, ...)                                                                                   \
    (std::meta::native_call(^^gen##_native, ::metalib::details::native_arguments(__VA_ARGS__)))
#elif METALIB_CONSTEVAL
#define METALIB_DECLARE_GENERATOR(gen) static_assert(true)
#define METALIB_GENERATED(gen, ...) (::metalib::generate(gen, __VA_ARGS__))
#else
#error "metalib/dual/inject.hpp is for the program the code goes into: METALIB_BACKEND consteval or native"
#endif

#define METALIB_INJECT(gen, ...) std::meta::queue_injection(METALIB_GENERATED(gen, __VA_ARGS__))
