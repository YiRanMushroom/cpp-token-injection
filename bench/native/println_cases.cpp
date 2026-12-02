// The cases of examples/println.cpp with println! taken from PRINTLN_IMPL:
//   1 consteval (examples/println.cpp's macro, pasted in by the build), 2 native (-fnative-macro-lib=...),
//   3 consteval cppsyn (println_dual.hpp).
// All three must print the same (bench/run.py --check-native).

#include <meta>
#include <print>
#include <string>
#include <string_view>
#include <vector>

using seq = std::meta::token_sequence;

#if PRINTLN_IMPL == 1
#include "println_consteval.inc"  // the macro of examples/println.cpp
#elif PRINTLN_IMPL == 2
#include "token_injection_native.h"
extern "C" tin_result println_native(const tin_api *, tin_seq, tin_seq *);
consteval auto println(seq, seq args) -> seq { return std::meta::native_call(^^println_native, args); }
#else
#include "println_dual.hpp"
consteval auto println(seq, seq args) -> seq { return bench::println_dual(args).tokens(); }
#endif

#define GREETING "hello, {who}"
constexpr const char* plain_fmt = "{} and {}";

int f() { return 10; }

int main() {
  int a = 42;
  double b = 3.14159;
  std::string name = "token";
  println!("[{a:>8}] [{b:.2f}] [{name}] [{{literal}}] [{}] [{a}]", 7);
  println!("{0} + {0} = {1}", 2, 4);
  println!("{x} {y:>4} {a}", x = a + 1, y = f());      // named arguments
  println!("two " "literals: {a}");                    // adjacent literals
  println!(GREETING, who = name);                      // a preprocessor macro
  println!(plain_fmt, 1, 2);                           // not a literal: passed through
  println!("{s} \"q\" {}\t{n:<3}|", 5, s = std::string("x,y"), n = (1, 2));   // escapes, commas inside
}
