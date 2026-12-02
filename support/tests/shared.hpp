#pragma once

// Written once against token_injection.hpp; used at compile time (compile_time.cpp), at run time on the mock and
// lexed text (runtime_test.cpp), and in a native library (native_lib.cpp, used by native_app.cpp).

#include <token_injection.hpp>

namespace shared {
    namespace mb = metalib;
    namespace syn = cppsyn;

    /// A generator (metalib): for each non-static data member m:  <type> const& get_m() const { return this->m; }
    METALIB_EVAL void getters(mb::code &out, mb::class_type cls) {
        for (mb::data_member m: cls.get_members<mb::data_member>(mb::meta::access_context::unchecked())) {
            out << m.get_type() << " const& get_" << m.get_identifier() << "() const { return this->" << m
                << "; }\n";
        }
    }

    /// A macro over tokens (cppsyn):  constant!(name, expr)  ->  constexpr auto name = expr;
    /// constant!(1, 2) fails with "constant!: expected identifier, found `1`" at the token 1.
    METALIB_EVAL mb::code constant(mb::token_source args) {
        syn::parse_stream in(args, "constant");
        syn::ident name = in.parse<syn::ident>();
        in.parse<syn::tok<syn::punctuator::comma>>();
        syn::expr value = in.parse<syn::expr>();
        if (!in.empty()) in.expected("end of input");
        mb::code out;
        out << "constexpr auto " << name << " = " << value << ";";
        return out;
    }
}
