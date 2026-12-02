#pragma once

// Dual mode: where the reflection queries of metalib are answered.
//
//   compile time (default)        std::meta; every dual function is consteval
//   run time                      -DMETALIB_RUNTIME (or METALIB_BACKEND=runtime|native|mock, or
//                                 TOKEN_INJECTION_RUNTIME for the support header): every dual function is
//                                 constexpr and the queries go to a backend chosen at run time: the compiler
//                                 inside a structured native function (metalib/dual/native.hpp, tin_api), or an
//                                 in-memory model built by hand (metalib/dual/mock.hpp)
//
// METALIB_EVAL is the keyword of every dual function. METALIB_CONSTEVAL is 1 at compile time; parts of metalib
// that need it (reflect<^^x>, registries, cache, codegen, extract, ...) are only compiled then.

#if defined(TOKEN_INJECTION_RUNTIME) && !defined(METALIB_RUNTIME)
#define METALIB_RUNTIME 1
#endif

#define METALIB_BACKEND_ID_consteval 0
#define METALIB_BACKEND_ID_runtime 1
#define METALIB_BACKEND_ID_native 1
#define METALIB_BACKEND_ID_mock 1
#define METALIB_DETAILS_CAT2(a, b) a##b
#define METALIB_DETAILS_CAT(a, b) METALIB_DETAILS_CAT2(a, b)

#if defined(METALIB_RUNTIME)
#define METALIB_BACKEND_KIND 1
#elif defined(METALIB_BACKEND)
#define METALIB_BACKEND_KIND METALIB_DETAILS_CAT(METALIB_BACKEND_ID_, METALIB_BACKEND)
#else
#define METALIB_BACKEND_KIND 0
#endif

#if METALIB_BACKEND_KIND == 0
#define METALIB_CONSTEVAL 1
#define METALIB_EVAL consteval
#define METALIB_EVAL_CONSTEXPR consteval
#elif METALIB_BACKEND_KIND == 1
#define METALIB_CONSTEVAL 0
#define METALIB_EVAL constexpr
#define METALIB_EVAL_CONSTEXPR constexpr
#else
#error "METALIB_BACKEND must be consteval, runtime, native or mock"
#endif
#define METALIB_RUNTIME_MODE (!METALIB_CONSTEVAL)
