// P4380R1 §3.10, project form (receiver macro) — receiver-form errors: unknown name, not a macro, qualified name, a receiver that does not parse, a macro that needs a receiver invoked without one
// PROJECT DESIGN (milestones-r1.md M7).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>

using seq = std::meta::token_sequence;

consteval auto get_v(seq receiver, seq) -> seq { return ^^{ (\(receiver)).v }; }
namespace lib { consteval auto hidden(seq receiver, seq) -> seq { return receiver; } }

struct S {
  int v;
  int member_fn() const;
  static consteval auto own(seq receiver, seq) -> seq { return receiver; }
};
constexpr S s{1};
int plain(int);
int variable;

// The name is not found by ordinary lookup.
constexpr int a = s.undeclared!();              // { dg-error "" }
constexpr int b = s.hidden!();                  // { dg-error "" }  in namespace lib, not visible
constexpr int c = s.own!();                     // { dg-error "" }  a member of S: members are not searched
constexpr int d = s.member_fn!();               // { dg-error "" }
constexpr int e = s.v!();                       // { dg-error "" }

// The name is found but is not a macro.
constexpr int f = s.plain!();                   // { dg-error "" }
constexpr int g = s.variable!();                // { dg-error "" }
constexpr int h = s.S!();                       // { dg-error "" }

// Only a simple identifier may follow the dot or arrow.
constexpr int i = s.lib::hidden!();             // { dg-error "" }
constexpr int j = s.S::own!();                  // { dg-error "" }
constexpr int k = s.~S!();                      // { dg-error "" }
constexpr int l = s.operator+!();               // { dg-error "" }

// The receiver must parse as an expression (the compiler parses it to find
// its extent), even if the macro would not use it.
consteval auto ignore(seq, seq) -> seq { return ^^{ 0 }; }
constexpr int m = no_such_object.ignore!();     // { dg-error "" }
constexpr int n = int.ignore!();                // { dg-error "" }  a type is not a postfix-expression
constexpr int o = (1 +).ignore!();              // { dg-error "" }

// Without a receiver the same function is an M4 invocation with an empty
// `receiver`: here the expansion `().v` is the error.
constexpr int p = get_v!();                     // { dg-error "" }
// A macro can check and say so itself.
consteval auto needs_receiver(seq receiver, seq) -> seq {
  if (receiver.empty()) throw "needs_receiver! must be written obj.needs_receiver!()";
  return ^^{ (\(receiver)).v };
}
static_assert(s.needs_receiver!() == 1);
constexpr int q = needs_receiver!();            // { dg-error "" }

// Whitespace around `.`, the name and `!` is allowed as in M4
// (m4/macro-whitespace.C); `!=` is still one token.
static_assert(s . get_v ! () == 1);
constexpr bool r = s.get_v!=(1);                // { dg-error "" }  `s.get_v != (1)`: no member get_v
