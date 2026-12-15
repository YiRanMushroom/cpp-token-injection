// The cases of examples/println.cpp with println! taken from PRINTLN_IMPL:
//   1 consteval (examples/println.cpp's macro, pasted in by the build), 2 native (println_native.cppm).
// Both must print the same (bench/run.py --check).

#include <meta>
#include <print>
#include <string>
#include <string_view>
#include <vector>
#include <gtl/tokens>

using seq = std::meta::token_sequence;

#if PRINTLN_IMPL == 1
#include "println_consteval.inc"  // the macro of examples/println.cpp
#else
consteval std::meta::decorator_result nc(std::meta::info f) {
  return std::meta::native_consteval_as(f, "");
}
namespace bench { @nc consteval seq println_native(seq); }
consteval seq println(seq, seq args) { return bench::println_native(args); }
consteval println!(...) = println;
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
