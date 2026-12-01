// P4380R1 §2.1 — std::meta::id must produce something that is a valid identifier
// DECISION NEEDED: invalid std::meta::id results — the paper says the result
// "is an identifier" and never says what happens when the concatenation is not
// one.  This project diagnoses it when id is evaluated.  Keywords
// (`id("int")`) and reserved names (`id("__x")`) are left untested.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

constexpr auto t1 = ^^{ \(std::meta::id("")) };        // { dg-error "" }
constexpr auto t2 = ^^{ \(std::meta::id("a b")) };     // { dg-error "" }
constexpr auto t3 = ^^{ \(std::meta::id("1x")) };      // { dg-error "" }
constexpr auto t4 = ^^{ \(std::meta::id("a+b")) };     // { dg-error "" }
constexpr auto t5 = ^^{ \(std::meta::id("x", -1)) };   // { dg-error "" }

// No arguments: the empty spelling.
constexpr auto t6 = ^^{ \(std::meta::id()) };          // { dg-error "" }

// R1 no longer requires the first argument to be a string, so these are
// rejected only because the result starts with a digit.
constexpr auto t7 = ^^{ \(std::meta::id(1, "x")) };    // { dg-error "" }
constexpr auto t8 = ^^{ \(std::meta::id(1)) };         // { dg-error "" }

// "Integers or strings": other argument types are not accepted.
constexpr auto t9 = ^^{ \(std::meta::id("x", 1.5)) };    // { dg-error "" }
constexpr auto t10 = ^^{ \(std::meta::id("x", ^^int)) }; // { dg-error "" }
