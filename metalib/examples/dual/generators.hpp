#pragma once

// Two generators written once, run three ways (see README.md of this directory):
// injected at compile time (consteval backend), injected through std::meta::native_call (native backend, from
// a shared library), and unit-tested with a hand-built model (mock backend).
//
// The dual subset: no ^^, no splices, no template for, no std::meta::info as a template argument; reflections
// come in as parameters, queries are metalib member functions or metalib::meta, code goes out through
// metalib::code (a handle written to it is an entity token).

#include <metalib/core.hpp>
#include <metalib/dual/generate.hpp>

namespace example {
    namespace mb = metalib;

    /// For each non-static data member m of the class:
    ///   <type> const& get_m() const { return this->m; }
    ///   void set_m(<type> const& v) { this->m = v; }
    /// <type> and m are entity tokens: they name the type and the member whatever is visible where the code goes.
    METALIB_EVAL void accessors(mb::code &out, mb::class_type cls) {
        for (mb::data_member m: cls.get_members<mb::data_member>(mb::meta::access_context::unchecked())) {
            mb::string_literal name = m.get_identifier();
            mb::type t = m.get_type();
            out << t << " const& get_" << name << "() const { return this->" << m << "; }\n";
            out << "void set_" << name << "(" << t << " const& v) { this->" << m << " = v; }\n";
        }
    }

    /// constexpr const char *to_string(E v) { switch (v) { case <e>: return "<e>"; ... } return nullptr; }
    /// and  constexpr int enumerator_count(E) { return <n>; }
    METALIB_EVAL void enum_to_string(mb::code &out, mb::enum_type e) {
        std::vector<mb::enumerator> const enumerators = e.get_enumerators();
        out << "constexpr const char *to_string(" << e << " v) { switch (v) {";
        for (mb::enumerator const &x: enumerators) {
            out << " case " << x << ": return \"" << x.get_identifier() << "\";";
        }
        out << " } return nullptr; }\n";
        out << "constexpr int enumerator_count(" << e << ") { return " << enumerators.size() << "; }\n";
    }
}
