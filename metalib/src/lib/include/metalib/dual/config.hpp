#pragma once

// Dual mode: which backend answers the reflection queries of metalib.
//
//   -DMETALIB_BACKEND=consteval   (default) std::meta, every query is a consteval call
//   -DMETALIB_BACKEND=native      run time, inside a structured native function (std::meta::native_call):
//                                 queries go to the compiler through tin_api
//   -DMETALIB_BACKEND=mock        run time, an in-memory model built by hand (metalib/dual/mock.hpp)
//
// METALIB_EVAL is the keyword of every dual function: consteval, or inline at run time. METALIB_CONSTEVAL is 1
// in the consteval backend; parts of metalib that need it (reflect<^^x>, array_literal from define_static_array,
// registries, cache, codegen) are only compiled there.

#define METALIB_BACKEND_ID_consteval 0
#define METALIB_BACKEND_ID_native 1
#define METALIB_BACKEND_ID_mock 2
#define METALIB_DETAILS_CAT2(a, b) a##b
#define METALIB_DETAILS_CAT(a, b) METALIB_DETAILS_CAT2(a, b)

#ifndef METALIB_BACKEND
#define METALIB_BACKEND_KIND 0
#else
#define METALIB_BACKEND_KIND METALIB_DETAILS_CAT(METALIB_BACKEND_ID_, METALIB_BACKEND)
#endif

#if METALIB_BACKEND_KIND == 0
#define METALIB_CONSTEVAL 1
#define METALIB_EVAL consteval
#define METALIB_EVAL_CONSTEXPR consteval
#elif METALIB_BACKEND_KIND == 1 || METALIB_BACKEND_KIND == 2
#define METALIB_CONSTEVAL 0
#define METALIB_EVAL inline
// usable in constant expressions too (string_literal in annotations)
#define METALIB_EVAL_CONSTEXPR constexpr
#else
#error "METALIB_BACKEND must be consteval, native or mock"
#endif

#define METALIB_NATIVE (METALIB_BACKEND_KIND == 1)
#define METALIB_MOCK (METALIB_BACKEND_KIND == 2)
