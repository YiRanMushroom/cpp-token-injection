// project extension (plan §3.3) — X1 exit: take a function's body with function_body_of, wrap it in logging, and inject the result as another function
// P4380R1 has no way to do this: its §2.7 logging example clones the
// declaration (declaration_of, m10/exit-logging-vector.C) and FORWARDS to the
// original; the original body is never available as tokens.
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -ftoken-reflections" }

#include <meta>
#include <string_view>

int calls = 0;
std::string_view last;

int compute(int x, int y) {
  int t = x * 2;
  if (y < 0) return -1;
  return t + y;
}

// Emits:  <ret> logged_<name>(<params>) { ++calls; last = "<name>"; <original body> }
consteval std::meta::token_sequence logged(std::meta::info fn) {
  auto params = std::meta::list_builder(^^{ , });
  for (auto p : parameters_of(fn))
    params += ^^{ \(type_of(p)) \(std::meta::id(identifier_of(p))) };   // keep the names the body uses

  std::meta::token_sequence body = function_body_of(fn);   // includes the outer braces
  return ^^{
    \(return_type_of(fn)) \(std::meta::id("logged_", identifier_of(fn)))(\(params)) {
      ++calls;
      last = \(std::meta::str_lit(identifier_of(fn)));
      \(body)
    }
  };
}

consteval { queue_injection(logged(^^compute)); }

int main() {
  if (logged_compute(3, 4) != compute(3, 4)) __builtin_abort();
  if (calls != 1 || last != "compute") __builtin_abort();
  if (logged_compute(3, -1) != -1 || calls != 2) __builtin_abort();
}
