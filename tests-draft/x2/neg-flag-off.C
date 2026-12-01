// project extension (milestones-r1.md X2) — class(metafn) is only recognised with -fmetaclass
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <meta>

consteval auto keep(std::meta::info) -> std::meta::token_sequence { return ^^{ int v; }; }

struct(keep) S { };              // { dg-error "" }
// { dg-excess-errors "follow-on errors from the unrecognised class head" }
