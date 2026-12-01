// P4380R1 §3.10 — member macros declared with an explicit object parameter (this Logger& self), the paper's Logger exactly as written
// { dg-skip-if "not planned: the paper's __macro member declarations with explicit object parameter; project forms are m7/exit-logger.C and m8/exit-debug-overload.C" { *-*-* } }
// milestones-r1.md, 不做: the paper's `__macro` declaration, parameters that
// are expression reflections inside the body, and the explicit object
// parameter on member macros are not implemented; the declared types do not
// match what the macro body receives (`this Logger& self` looks like an
// object parameter but is a reflection of the object expression).
// The project has two forms for `obj.name!(args)`:
//  - receiver macro (M7): an ordinary consteval function
//      consteval auto debug(std::meta::token_sequence receiver,
//                           std::meta::token_sequence args)
//          -> std::meta::token_sequence;
//    found by ordinary name lookup, never through the receiver's type;
//    receiver = the tokens left of the dot (m7/exit-logger.C, the same
//    example; m7/receiver-basic.C, m7/receiver-in-template.C);
//  - macro_expr (M8): a member function DECLARATION annotated
//    `[[=std::meta::macro_expr(^^impl)]]` with return type `decltype(auto)`,
//    selected like a member call (overloads, cv- and ref-qualifiers,
//    templates); impl has the same two-token_sequence signature
//    (m8/exit-debug-overload.C, m8/overloads.C, m8/dependent.C).
// Also not planned here: the expansion is a P2806 do expression.
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <format>
#include <meta>
#include <print>
#include <string_view>

enum class LogLevel { debug, info, error };

struct Logger {
    LogLevel min_level;

    explicit Logger(LogLevel min_level) : min_level(min_level) { }

    auto do_log(LogLevel level, std::string_view fmt, auto&&... args) -> void {
        std::println("[{}] {}", level, std::vformat(fmt, std::make_format_args(args...)));
    }

    consteval {
        for (std::meta::info e : enumerators_of(^^LogLevel)) {
            auto name = std::meta::id(identifier_of(e));
            queue_injection(^^{
                template <class... Args>
                __macro \(name)(this Logger& self, std::string_view raw, Args&&... args) {
                    auto fs = substitute(^^::std::basic_format_string, {^^char, ^^Args...});
                    constexpr auto level = ::LogLevel::\(name);

                    auto call_args = std::meta::list_builder(^^{ , });
                    call_args += ^^{ fmt };
                    ((call_args += ^^{ \(args) }), ...);

                    return ^^{
                        do {
                            constexpr std::string_view fmt = \(fs)(\(raw)).get();
                            auto& self = \(self);

                            if (\(level) >= self.min_level) {
                                self.do_log(\(level), \(call_args));
                            }
                        }
                    };
                }
            });
        }
    }
};

// Nested literals: \(name) belongs to the outer literal and is interpolated
// when the consteval block runs; \(args), \(fs), \(raw), \(self), \(level),
// \(call_args) are inside the inner literal and are interpolated each time
// the injected macro is invoked ("an interpolation ... is associated with the
// innermost token sequence that it's found in").
// (\(args) sits in a literal of its own, nested in the macro body, which is
// itself inside the outer literal: innermost still decides.)

auto get() -> int {
    std::println("** called get **");
    return 6;
}

int main(int, char**) {
    auto log = Logger(LogLevel::info);
    int x = 5;
    log.debug!("x={} y={}", x, get());
    log.info!("{:>3}|{}", "ab", 2.5);
    log.error!("plain");
}

// Expected output per the paper: get() is not even invoked (debug is below
// min_level, and the argument is only evaluated where it is interpolated),
// the other two lines are logged, and the format strings are type checked.
// TODO(api): `[{}]` with a LogLevel argument needs a formatter for the enum,
// which the paper does not show.
// { dg-output "\\\[.*\\\]  ab\\|2.5(\n|\r\n)" }
// { dg-output "\\\[.*\\\] plain" }
