// P4380R1 §2.2 — on_complete hook injects an explicit std::formatter specialization into namespace std
// The paper's derive_debug example as written; str_lit builds the format strings.
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection" }

#include <format>
#include <meta>
#include <string>

struct DeriveDebug {
    consteval auto on_complete(std::meta::info ty) const -> void {
        auto fmt_body = std::meta::list_builder();
        // \(display_string_of(ty)): a string_view interpolated as a value token.
        fmt_body += ^^{
            auto out = std::format_to(ctx.out(), "{}{{", \(display_string_of(ty)));
        };

        auto delim = [first=true, &fmt_body]() mutable {
            if (not first) {
                fmt_body += ^^{
                    *out++ = ',';
                    *out++ = ' ';
                };
            }
            first = false;
        };

        auto unchecked = std::meta::access_context::unchecked();
        for (auto nsdm : nonstatic_data_members_of(ty, unchecked)) {
            delim();

            fmt_body += ^^{
                out = std::format_to(out,
                    \(std::meta::str_lit(".", identifier_of(nsdm), "={}")),
                    object.\(nsdm)
                );
            };
        }

        fmt_body += ^^{
            *out++ = '}';
            return out;
        };

        // Lookup of `formatter` inside the tokens is from namespace std.
        queue_injection(^^std, ^^{
            template <>
            struct formatter<\(ty)> {
                constexpr auto parse(auto& ctx) { return ctx.begin(); }

                auto format(\(ty) const& object, auto& ctx) const {
                    \(fmt_body);
                }
            };
        });
    }
};

inline constexpr DeriveDebug derive_debug{};

struct [[=derive_debug]] Config {
    std::string name;
    int amount;
};

struct [[=derive_debug]] Nothing { };

// DECISION NEEDED: when tokens queued by on_complete are injected.
// Assumed: when the hook call finishes, i.e. right after the class is
// complete, so the specialization exists before the next declaration.
static_assert(std::formattable<Config, char>);

int main() {
    // TODO(api): display_string_of(^^Config) is implementation-defined; "Config" assumed.
    if (std::format("{}", Config{"n", 3}) != "Config{.name=n, .amount=3}")
        __builtin_abort();
    if (std::format("{}", Nothing{}) != "Nothing{}")
        __builtin_abort();
}
