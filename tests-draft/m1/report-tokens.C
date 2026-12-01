// P4380R1 §2.11 — __report_tokens(e) prints a token sequence during constant evaluation (implementation-internal debugging builtin, not in the paper)
// The paper prints with `std::constexpr_print_str(stringize(ts))`; that needs
// the M2 library and is tested in m2.  __report_tokens is what M1 has.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

constexpr auto t1 = ^^{ c = };
constexpr auto t2 = ^^{ a + b; };

// TODO(diag): output format and stream are this project's choice; the
// patterns assume a note at the call site containing the token spellings.
consteval {
  __report_tokens(^^{ \(t1) \(t2) });   // { dg-message "c = a \\+ b ;" }
}

consteval {
  __report_tokens(^^{ int \(std::meta::id("get_", 1)) = \(42); });   // { dg-message "get_1" }
}

// An entity token has no spelling of its own; something naming the entity is
// printed.
consteval {
  __report_tokens(^^{ \(^^int) x; });   // { dg-message "int" }
}

consteval {
  __report_tokens(^^{ });   // { dg-message "" }
}
