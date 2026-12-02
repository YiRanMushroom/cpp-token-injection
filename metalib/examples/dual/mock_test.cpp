// The generators of generators.hpp under the mock backend: ordinary run-time C++, no compiler involved in
// the reflections. Build with -DMETALIB_BACKEND=mock.

#include <metalib/dual/mock.hpp>

#include "generators.hpp"

#include <catch2/catch_test_macros.hpp>

namespace mb = metalib;

TEST_CASE("accessors of a class in a namespace") {
    mb::mock::model m;
    mb::meta::info geo = m.add_namespace(m.global(), "geo");
    mb::meta::info inner = m.add_class(geo, "Inner");
    m.add_data_member(inner, "a", m.type("int"));
    mb::meta::info shape = m.add_class(m.global(), "Shape");
    m.add_data_member(shape, "in", inner);
    m.add_data_member(shape, "w", m.type("float"), mb::mock::access::private_);

    CHECK(mb::generate(example::accessors, shape).str() ==
          "\\(geo::Inner) const& get_in() const { return this->\\(Shape::in); }\n"
          "void set_in(\\(geo::Inner) const& v) { this->\\(Shape::in) = v; }\n"
          "\\(float) const& get_w() const { return this->\\(Shape::w); }\n"
          "void set_w(\\(float) const& v) { this->\\(Shape::w) = v; }\n");
}

TEST_CASE("the pieces of the generated code: text and entities") {
    mb::mock::model m;
    mb::meta::info s = m.add_class(m.global(), "S");
    mb::meta::info x = m.add_data_member(s, "x", m.type("int"));

    mb::code out = mb::generate(example::accessors, s);
    auto const &pieces = out.pieces();
    REQUIRE(pieces.size() == 8);
    CHECK(pieces[0].entity == m.type("int"));
    CHECK(pieces[1].text == " const& get_x() const { return this->");
    CHECK(pieces[2].entity == x);
}

TEST_CASE("to_string of an enumeration") {
    mb::mock::model m;
    mb::meta::info color = m.add_enum(m.global(), "color", /*scoped=*/true);
    m.add_enumerator(color, "red", 0);
    m.add_enumerator(color, "green", 1);

    CHECK(mb::generate(example::enum_to_string, color).str() ==
          "constexpr const char *to_string(\\(color) v) { switch (v) { case \\(color::red): return \"red\"; "
          "case \\(color::green): return \"green\"; } return nullptr; }\n"
          "constexpr int enumerator_count(\\(color)) { return 2; }\n");
}

TEST_CASE("a wrong argument fails with metalib's message") {
    mb::mock::model m;
    try {
        (void) mb::generate(example::accessors, m.type("int"));
        FAIL("no exception");
    } catch (mb::meta_exception const &e) {
        CHECK(std::string(e.what()) == "reflection 'int' is not a class type");
    }
}

TEST_CASE("kinds and queries of metalib work on the model") {
    mb::mock::model m;
    mb::meta::info ns = m.add_namespace(m.global(), "app");
    mb::meta::info point = m.add_class(ns, "point");
    m.add_data_member(point, "x", m.type("int"));
    m.add_data_member(point, "y", m.type("int"));
    m.add_data_member(point, "weight", m.type("double"), mb::mock::access::private_);
    m.add_member_function(point, "norm", m.type("double"), mb::mock::access::public_, /*is_const=*/true);

    mb::class_type cls = mb::make_reflection<mb::class_type>(point);
    CHECK(cls.get_identifier() == "point");
    CHECK(cls.get_display_string() == "app::point");
    CHECK(cls.get_parent().into<mb::namespace_>().get_identifier() == "app");
    CHECK(cls.get_size() == 16);

    auto all = cls.get_members<mb::data_member>(mb::meta::access_context::unchecked());
    REQUIRE(all.size() == 3);
    CHECK(all[1].get_identifier() == "y");
    CHECK(all[1].get_offset().bytes == 4);
    CHECK(all[2].get_offset().bytes == 8);
    CHECK(all[0].get_type() == mb::make_reflection<mb::type>(m.type("int")));
    CHECK(all[2].is_private());

    auto visible = cls.get_members<mb::data_member>(mb::meta::access_context::unprivileged());
    CHECK(visible.size() == 2);

    auto ints = cls.get_members<mb::data_member>(mb::meta::access_context::unchecked(),
                                                 mb::predicate::of_type(mb::make_reflection<mb::type>(m.type("int"))));
    CHECK(ints.size() == 2);

    auto functions = cls.get_members<mb::member_function>(mb::meta::access_context::unchecked());
    REQUIRE(functions.size() == 1);
    CHECK(functions[0].is_const());

    CHECK_FALSE(mb::try_make_reflection<mb::enum_type>(point).has_value());
    CHECK(mb::try_make_reflection<mb::enum_type>(point).error().message() ==
          "reflection 'app::point' is not an enumeration type");
    CHECK(mb::message("member ", all[0], " has type ", all[0].get_type()) == "member app::point::x has type int");
}
