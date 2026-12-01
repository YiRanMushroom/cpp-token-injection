// P4380R1 §3.10, project form (macro_expr) — M8 exit: one name `debug`, several annotated declarations, the implementation chosen by argument type; Logger's `debug` declared in the class and outside it
// PROJECT DESIGN (milestones-r1.md M8).  A raw-token macro is found by name
// only (M4/M7) and cannot be overloaded.  To select by type, write ordinary
// function DECLARATIONS (no body, return type `decltype(auto)`) annotated
// `[[=std::meta::macro_expr(^^impl)]]`.  `debug!(log, 42)` and
// `log.debug!(42)` parse their arguments as expressions and do ordinary
// lookup and overload resolution, only to pick a declaration; no argument is
// converted and no call is generated.  The picked declaration's `impl` is then
// evaluated like an M4 macro, `impl(receiver, args)` with the tokens as
// written, and its result is parsed as ONE expression.
// The paper's form is a member `__macro` with typed parameters
// (not-planned/member-macro-explicit-object.C).
// TODO(api): `std::meta::macro_expr` — spelling and kind of the annotation.
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>
#include <string>
#include <string_view>
#include <vector>

using seq = std::meta::token_sequence;

struct Logger;
void log_text(Logger&, std::string_view);
void log_number(Logger&, long);
void log_ratio(Logger&, double);

// impls: the macro signature of M4.  `args` is everything between the
// brackets, unsplit; `receiver` is the tokens left of the dot, or empty.
consteval auto text_impl(seq receiver, seq args) -> seq {
  if (receiver.empty()) return ^^{ ::log_text(\(args)) };             // debug!(log, "x")
  return ^^{ ::log_text(\(receiver), \(args)) };                      // log.debug!("x")
}
consteval auto number_impl(seq receiver, seq args) -> seq {
  if (receiver.empty()) return ^^{ ::log_number(\(args)) };
  return ^^{ ::log_number(\(receiver), \(args)) };
}
consteval auto ratio_impl(seq receiver, seq args) -> seq {
  if (receiver.empty()) return ^^{ ::log_ratio(\(args)) };
  return ^^{ ::log_ratio(\(receiver), \(args)) };
}

struct Logger {
  std::vector<std::string> lines;

  // Declared in the class: selected by member lookup for `log.debug!(...)`.
  [[=std::meta::macro_expr(^^text_impl)]]   decltype(auto) debug(std::string_view);
  [[=std::meta::macro_expr(^^number_impl)]] decltype(auto) debug(long);
  [[=std::meta::macro_expr(^^ratio_impl)]]  decltype(auto) debug(double);
};

// Declared outside the class: selected for `debug!(log, ...)`, by ordinary
// lookup and ADL.
// DECISION NEEDED: what "Logger's member debug declared outside the class" (milestones-r1.md M8 exit) means.
// Read here as: the declarations need not be members; free declarations
// taking the Logger work and can be added without touching the class.  The
// call is then written `debug!(log, x)`, not `log.debug!(x)`: `obj.f!(...)`
// is an ordinary member call for selection purposes and finds members only.
[[=std::meta::macro_expr(^^text_impl)]]   decltype(auto) debug(Logger&, std::string_view);
[[=std::meta::macro_expr(^^number_impl)]] decltype(auto) debug(Logger&, long);
[[=std::meta::macro_expr(^^ratio_impl)]]  decltype(auto) debug(Logger&, double);

void log_text(Logger& l, std::string_view s) { l.lines.push_back("text:" + std::string(s)); }
void log_number(Logger& l, long n) { l.lines.push_back("number:" + std::to_string(n)); }
void log_ratio(Logger& l, double d) { l.lines.push_back(d > 1 ? "ratio:big" : "ratio:small"); }

// In a template the object is type-dependent: selection and expansion wait
// for instantiation (dependent.C).
template <class L, class T>
void report(L& l, const T& value) {
  l.debug!(value);
  debug!(l, value);
}

int evaluations = 0;
long counted() { ++evaluations; return 5; }

int main() {
  Logger log;

  // Member form.
  log.debug!("hi");
  log.debug!(42L);
  log.debug!(2.5);
  if (log.lines != std::vector<std::string>{"text:hi", "number:42", "ratio:big"}) __builtin_abort();

  // Free form, same selection.
  log.lines.clear();
  debug!(log, "hi");
  debug!(log, 42L);
  debug!(log, 1.0 + 1.5);
  if (log.lines != std::vector<std::string>{"text:hi", "number:42", "ratio:big"}) __builtin_abort();

  // Ordinary overload resolution: conversions rank as usual (`7` would be
  // ambiguous between long and double, so it is not used here).
  log.lines.clear();
  log.debug!(std::string_view("sv"));
  log.debug!(7L + 1);
  if (log.lines != std::vector<std::string>{"text:sv", "number:8"}) __builtin_abort();

  // The argument is parsed once to select and its TOKENS are then pasted by
  // the impl: evaluated as often as the impl pastes them (here once).
  log.lines.clear();
  log.debug!(counted());
  if (evaluations != 1 || log.lines[0] != "number:5") __builtin_abort();

  // The expansion is one expression (here of type void).
  static_assert(__is_same(decltype(log.debug!("t")), void));

  // Template: two argument types, one template.
  log.lines.clear();
  report(log, std::string_view("a"));
  report(log, 0.5);
  if (log.lines != std::vector<std::string>{"text:a", "text:a", "ratio:small", "ratio:small"}) __builtin_abort();
}
