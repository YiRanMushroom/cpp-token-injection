#pragma once

// Using a dual generator where the code goes: in the program being compiled (compile time). Only <meta>.
//
//   METALIB_GENERATED(gen, ^^S, ...)          metalib::generate(gen, ...): the compiler runs gen itself
//   METALIB_INJECT(gen, ^^S, ...)             queue_injection of that
//
//   METALIB_DECLARE_NATIVE_GENERATOR(gen);    extern "C" tin_result gen_native(const tin_api *, tin_seq, tin_seq *);
//   METALIB_GENERATED_NATIVE(gen, ^^S, ...)   std::meta::native_call(^^gen_native, the reflections as entity
//                                             tokens): gen runs in the library given with -fnative-macro-lib=,
//                                             which holds METALIB_NATIVE_GENERATOR(gen) (metalib/dual/native.hpp)
//   METALIB_INJECT_NATIVE(gen, ^^S, ...)      queue_injection of that

#include <meta>
#include <metalib/dual/config.hpp>

#if METALIB_CONSTEVAL
#include <token_injection_native.h>

namespace metalib::inline core::details {
    template<std::same_as<std::meta::info>... A>
    consteval std::meta::token_sequence native_arguments(A... reflections) {
        std::meta::token_sequence out;
        ((out += ^^{\(reflections)}), ...);
        return out;
    }
}

#define METALIB_GENERATED(gen, ...) (::metalib::generate(gen, __VA_ARGS__))
#define METALIB_INJECT(gen, ...) std::meta::queue_injection(METALIB_GENERATED(gen, __VA_ARGS__))

#define METALIB_DECLARE_NATIVE_GENERATOR(gen)                                                                         \
    extern "C" tin_result gen##_native(tin_api const *, tin_seq, tin_seq *)
#define METALIB_GENERATED_NATIVE(gen, ...)                                                                            \
    (std::meta::native_call(^^gen##_native, ::metalib::details::native_arguments(__VA_ARGS__)))
#define METALIB_INJECT_NATIVE(gen, ...) std::meta::queue_injection(METALIB_GENERATED_NATIVE(gen, __VA_ARGS__))
#endif
