// token_injection.hpp at run time, without a compiler: the generator on a mock model, the macro on text lexed by
// metalib, diagnostics recorded.

#define TOKEN_INJECTION_RUNTIME
#include "shared.hpp"

#include <cstdio>
#include <string>

static int checks = 0, failures = 0;
#define CHECK(...)                                                                                                    \
    do {                                                                                                              \
        ++checks;                                                                                                     \
        if (!(__VA_ARGS__)) {                                                                                         \
            ++failures;                                                                                               \
            std::printf("FAILED line %d: %s\n", __LINE__, #__VA_ARGS__);                                            \
        }                                                                                                             \
    } while (0)

int main() {
    namespace mb = metalib;

    // the generator on a mock model
    {
        mb::mock::model m;
        mb::meta::info geo = m.add_namespace(m.global(), "geo");
        mb::meta::info inner = m.add_class(geo, "Inner");
        m.add_data_member(inner, "a", m.type("int"));
        mb::meta::info shape = m.add_class(m.global(), "Shape");
        m.add_data_member(shape, "in", inner);
        m.add_data_member(shape, "w", m.type("float"));
        std::string text = mb::generate(shared::getters, shape).str();
        std::printf("%s", text.c_str());
        CHECK(text == "\\(geo::Inner) const& get_in() const { return this->\\(Shape::in); }\n"
                      "\\(float) const& get_w() const { return this->\\(Shape::w); }\n");
        CHECK(mb::from<mb::class_type>(shape).get_identifier() == "Shape");
        CHECK(mb::try_from<mb::enum_type>(shape).error().message() ==
              "reflection 'Shape' is not an enumeration type");
    }

    // the macro on lexed text
    {
        std::string text = shared::constant(mb::token_source::from_text("answer, f(1, 2) * 7")).str();
        std::printf("%s\n", text.c_str());
        CHECK(text == "constexpr auto answer  = f ( 1 , 2 ) * 7 ;");
    }

    // a parse error: reported at the token, then thrown
    {
        mb::recorded_diagnostics().clear();
        std::string what;
        try {
            (void) shared::constant(mb::token_source::from_text("1, 2"));
        } catch (cppsyn::parse_error const &e) {
            what = e.what();
        }
        std::printf("error: %s\n", what.c_str());
        CHECK(what == "constant!: expected identifier, found `1`");
        CHECK(mb::recorded_diagnostics().size() == 1);
        CHECK(mb::recorded_diagnostics().at(0).spelling == "1");
        CHECK(mb::recorded_diagnostics().at(0).level == mb::severity::error);
    }

    // tokens from the lexer
    {
        mb::token_source s = mb::token_source::from_text("u8\"x\" R\"(a)b)\" 0x1'0p+3 a->*b <=> ::c // no");
        CHECK(s.size() == 9);
        CHECK(s[0].spelling == "u8\"x\"" && s[0].kind == mb::token_kind::literal);
        CHECK(s[1].spelling == "R\"(a)b)\"");
        CHECK(s[2].spelling == "0x1'0p+3");
        CHECK(s[4].is_punct(mb::punctuator::arrow_star));
        CHECK(s[6].is_punct(mb::punctuator::spaceship));
        CHECK(s[7].is_punct(mb::punctuator::colon_colon));
        CHECK(cppsyn::lit_str::from_spelling(R"("a\n" "b")").value() == "a\nb");
        CHECK(cppsyn::parse<cppsyn::group>(mb::token_source::from_text("[x, (y)]")).delim
              == cppsyn::delimiter::bracket);
    }

    std::printf("run time: %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
