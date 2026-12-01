// project extension (milestones-r1.md M4) — errors in tokens given to immediate_injection: reported at the literal with a note at the call; what the rest of the block does afterwards
// PROJECT DESIGN (milestones-r1.md M4).  Diagnostics follow §2.11 as for
// queued injection (m3/inject-ill-formed.C): the error points into the
// literal, a note names the injecting call.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

namespace syntax {
  consteval {
    std::meta::immediate_injection(^^{ int = ; });                      // { dg-error "" }
    // { dg-message "" "injected here" { target *-*-* } .-1 }
  }
}

namespace semantic {
  consteval {
    std::meta::immediate_injection(^^{ constexpr int v = undeclared; });        // { dg-error "" }
    std::meta::immediate_injection(^^{ constexpr int ok = 1; });
    std::meta::immediate_injection(^^{ constexpr int ok = 2; });                // { dg-error "" }  redefinition
  }
}

// Tokens built elsewhere: the error is where the tokens were written.
consteval auto bad_decl() -> std::meta::token_sequence {
  return ^^{ struct Half { int a; };  int Half::missing = 0; };         // { dg-error "" }
}
namespace built { consteval { std::meta::immediate_injection(bad_decl()); } }   // { dg-message "" }

// Each call must be complete on its own: an immediate injection cannot
// leave a construct open for the next call (with a queue one can at least
// ask the question, m3/inject-partial-pieces.C; here there is no "later").
namespace partial {
  consteval {
    std::meta::immediate_injection(^^{ constexpr int a = });            // { dg-error "" }
    std::meta::immediate_injection(^^{ 1; });                           // { dg-error "" }
  }
}

// Wrong kind of construct for the place.
struct Cls {
  consteval { std::meta::immediate_injection(^^{ namespace n { } }); }  // { dg-error "" }
  consteval { std::meta::immediate_injection(^^{ return; }); }          // { dg-error "" }
};
void fn() {
  consteval { std::meta::immediate_injection(^^{ public: }); }          // { dg-error "" }
}

// DECISION NEEDED: after an error in immediately injected tokens, does the consteval block go on?
// The call cannot return a status (it is void) and the error is an ordinary
// compile error, not an exception.  Assumed: the evaluation continues, so
// that later independent errors are reported too; nothing can catch it.
namespace goes_on {
  consteval {
    try {
      std::meta::immediate_injection(^^{ int = ; });                    // { dg-error "" }
    } catch (...) {
      throw "not reached: a parse error is not an exception";
    }
    std::meta::immediate_injection(^^{ constexpr int still_injected = 1; });
  }
  static_assert(still_injected == 1);
}

// Arguments.
consteval {
  std::meta::immediate_injection();                                     // { dg-error "" }
  std::meta::immediate_injection("int v;");                             // { dg-error "" }  no implicit tokenize
  std::meta::immediate_injection(^^int);                                // { dg-error "" }
}
// An empty sequence injects nothing.
consteval { std::meta::immediate_injection(^^{ }); }

// Without -ftoken-injection the function is not declared: m3's flag test
// covers the family.
// TODO(diag): "in tokens injected here" note wording and location.
