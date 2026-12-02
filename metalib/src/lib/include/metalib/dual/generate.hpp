#pragma once

// Running a dual generator. A generator is a function
//
//   METALIB_EVAL void gen(metalib::code &out, K1 a1, K2 a2, ...);
//
// whose parameters after the first are reflections: kinds (metalib::class_type, metalib::enum_type, ...),
// metalib::handle or metalib::meta::info. The entry point of each backend turns the reflections it gets into
// these parameters (a kind is checked with make_reflection, so a wrong argument fails with metalib's message).
//
//   consteval: metalib::generate(gen, ^^S, ...)          -> std::meta::token_sequence
//   run time:  metalib::generate(gen, info, ...)         -> metalib::code (str(), pieces(), tokens())
//              METALIB_NATIVE_GENERATOR(gen)             -> extern "C" tin_result gen_native(api, args, result)
//              (metalib/dual/native.hpp), called by std::meta::native_call(^^gen_native, ^^{ \(^^S) ... })

#include <concepts>
#include <cstddef>
#include <metalib/core.hpp>
#include <metalib/dual/adapt.hpp>
#include <metalib/dual/code.hpp>
#include <utility>

namespace metalib::inline core::details {
    template<typename K>
    METALIB_EVAL K reflection_argument(meta::info r) {
        if constexpr (std::same_as<K, meta::info>) {
            return r;
        } else if constexpr (std::same_as<K, handle>) {
            return handle{r};
        } else {
            return make_reflection<K>(r);
        }
    }

    template<typename... P, typename... A>
    METALIB_EVAL code run_generator(void (*gen)(code &, P...), A const &...arguments) {
        static_assert(sizeof...(P) == sizeof...(A), "metalib::generate: wrong number of reflections");
        code out;
        gen(out, reflection_argument<std::remove_cvref_t<P>>(arguments)...);
        return out;
    }
}

namespace metalib::inline core {
#if METALIB_CONSTEVAL
    template<typename... P, std::same_as<std::meta::info>... A>
    consteval std::meta::token_sequence generate(void (*gen)(code &, P...), A... arguments) {
        return details::run_generator(gen, arguments...).tokens();
    }
#else
    template<typename... P, std::same_as<meta::info>... A>
    code generate(void (*gen)(code &, P...), A... arguments) {
        return details::run_generator(gen, arguments...);
    }
#endif
}
