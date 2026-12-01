// P4380R1 §2.11 — __report_tokens requires a token sequence (implementation-internal debugging builtin, not in the paper)
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

consteval {
  __report_tokens(^^int);   // { dg-error "" }
}

consteval {
  __report_tokens(42);      // { dg-error "" }
}

consteval {
  __report_tokens();        // { dg-error "" }
}
