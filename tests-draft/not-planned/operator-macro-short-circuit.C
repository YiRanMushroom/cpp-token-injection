// P4380R1 §3.7 — operator macros in the paper's form: operator or / operator and with `this Bool self` and a typed `bool rhs`
// { dg-skip-if "not planned: paper form of operator macros (__macro, explicit object parameter); project form is m8/operator-binary.C" { *-*-* } }
// Operator macros in the paper's form are not implemented: no `__macro`
// declaration, no explicit object parameter, no typed parameters
// (milestones-r1.md, 不做).  The project's form (M8) is the macro_expr
// annotation on an ordinary `operator` declaration,
//   [[=std::meta::macro_expr(^^impl)]] decltype(auto) operator[](std::size_t) const;
// selected by normal operator overload resolution; then
// impl(receiver, args) runs on tokens (receiver empty, args = the operands'
// tokens joined by commas) and its result is parsed as one expression.
// Project tests: m8/exit-tuple-index.C (§3.7 `[]`), m8/operator-binary.C
// (§3.7 `or` / `and`), m8/operator-unary.C, m8/operator-overloads.C,
// m8/operator-in-template.C.
// The paper's example as written; the printing is replaced by a counter.
// Supersedes the P3294R2 §5.9 draft (`macro operator&&(this std::meta::info
// self, std::meta::info rhs)`).
// { dg-do run { target c++26 } }
// { dg-additional-options "-freflection -ftoken-injection -fproc-macro" }

#include <meta>

struct Bool {
    bool b;

    __macro operator or(this Bool self, bool rhs) {
        return ^^{ \(self).b or \(rhs) };
    }

    __macro operator and(this Bool self, bool rhs) {
        return ^^{ \(self).b and \(rhs) };
    }
};

int calls = 0;

auto call() -> bool {
    ++calls;            // paper: std::println("call()");
    return true;
}

auto main() -> int {
    bool const a = Bool{true} or call();   // no call
    if (!a || calls != 0) __builtin_abort();

    bool const b = Bool{false} or call();  // calls call()
    if (!b || calls != 1) __builtin_abort();

    bool const c = Bool{true} and call();  // calls call()
    if (!c || calls != 2) __builtin_abort();

    bool const d = Bool{false} and call(); // no call
    if (d || calls != 2) __builtin_abort();
}
