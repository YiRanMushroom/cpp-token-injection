// P4380R1 §4.1 — queue_injection with no enclosing consteval block
// DECISION NEEDED: queue_injection outside a consteval block (and outside a hook)
// "Into the current context" is all the paper says.  The paper calls it from
// consteval blocks and from annotation hooks only.  The project ties the
// queue to a consteval block (or a hook call), so any other constant
// evaluation has nowhere to inject.  Assumed: error.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

consteval int queue_it() {
  queue_injection(^^{ int from_initializer; });
  return 0;
}

constexpr int a = queue_it();                 // { dg-error "" }
static_assert(queue_it() == 0);               // { dg-error "" }
int arr[queue_it() + 1];                      // { dg-error "" }
