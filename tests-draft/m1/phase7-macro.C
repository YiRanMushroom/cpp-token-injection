// P4380R1 §2 — token sequences operate after preprocessing: macros are expanded before tokens are captured, and never afterwards
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

// Wrapper so that two sequences can be joined with an infix operator without
// a comma (a comma would split the macro argument below) and without the M2
// `+` on sequences.  Not a template: templates are M6.
struct TS {
  decltype(^^{ }) v;   // the sequence type, in M1 and from M2 on
  consteval TS operator+(TS o) const { return TS{^^{ \(v) \(o.v) }}; }
};

#define PLUS_ONE(x) ((x) + 1)
static_assert(^^{ PLUS_ONE(x) } == ^^{ ((x) + 1) });

// The macro invocation below spans both literals: its argument is
//   x }} + TS{^^{
// so the line becomes  TS{^^{ ((x }} + TS{^^{ ) + 1) }}
static_assert((TS{^^{ PLUS_ONE(x }} + TS{^^{ ) }}).v == ^^{ PLUS_ONE(x) });

// Here the macro name is not followed by `(` in the source, so it is not
// invoked, and joining it to an argument list later does not invoke it either.
constexpr auto name_only = ^^{ PLUS_ONE };
constexpr auto arg_list = ^^{ (x) };
static_assert(^^{ \(name_only) \(arg_list) } != ^^{ PLUS_ONE(x) });
static_assert(^^{ \(name_only) \(arg_list) } != ^^{ ((x) + 1) });

// Object-like macros are replaced too.
#define FORTY_TWO 42
static_assert(^^{ FORTY_TWO } == ^^{ 42 });

// A macro is expanded inside an interpolation's expression as anywhere else.
static_assert(^^{ \(std::meta::id("v", FORTY_TWO)) } == ^^{ v42 });

// No token pasting after capture ("token pasting a la ## is not possible"):
// `##` only works where the preprocessor sees it, in a macro definition.
#define PASTE(a, b) a##b
static_assert(^^{ PASTE(ab, cd) } == ^^{ abcd });
constexpr auto ab = ^^{ ab };
constexpr auto cd = ^^{ cd };
static_assert(^^{ \(ab)\(cd) } != ^^{ abcd });
