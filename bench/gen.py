#!/usr/bin/env python3
"""Generate the compile-time benchmark sources.

    python3 gen.py OUTDIR [--n 100 1000 10000]

Writes OUTDIR/<workload>/<variant>_<N>.cpp and OUTDIR/manifest.json. Every
program prints a checksum; all variants of one workload print the same text
(checked by run.py --check). Variants:

    H  hand-written C++ (what the generated code would look like)
    F  a plain function instead of a macro (macro workloads only)
    P  P2996 only: consteval, define_static_array, template for, splices
    T* this fork: token injection, macros, decorators, token reflections
"""

import argparse
import json
import os
import shutil

STD = "-std=c++26"
REFL = STD + " -freflection"
TI = REFL + " -ftoken-injection"
MAC = TI + " -fproc-macro"
DEC = TI + " -fmetaclass"
DECR = DEC + " -ftoken-reflections"
TR = TI + " -ftoken-reflections"
ALL = TI + " -fproc-macro -fmetaclass -ftoken-reflections -fsplice-ctor-dtor"

SEQ = "#include <meta>\nusing seq = std::meta::token_sequence;\n"
UNCHECKED = "std::meta::access_context::unchecked()"


def main_sum(calls, ctype="long long", fmt="%lld", extra_decl="", extra_print=""):
    body = "".join(f"  s += {c};\n" for c in calls)
    return (f"int main() {{\n  {ctype} s = 0;\n{body}"
            f"  std::printf(\"{fmt}{extra_decl}\\n\", s{extra_print});\n}}\n")


def blocks(n, per, site):
    """n sites grouped in functions of `per` sites: (code, list of block calls)."""
    out, calls = [], []
    for j in range((n + per - 1) // per):
        lines = "".join(f"  s += {site(k)};\n" for k in range(j * per, min(n, (j + 1) * per)))
        out.append(f"long long blk_{j}(long long x) {{\n  long long s = 0;\n{lines}  return s;\n}}\n")
        calls.append(f"blk_{j}(1)")
    return "".join(out), calls


# ---------------------------------------------------------------- 1 accessors

FIELDS = [("int", "a"), ("long", "b"), ("short", "c"), ("unsigned", "d")]
FIELD_DECL = " ".join(f"{t} {m};" for t, m in FIELDS)


def acc_use(i, p2996=False):
    if p2996:
        return (f"long long use_{i}() {{ S{i} s{{}}; s.get<0>() = {i}; s.get<1>() = 2; s.get<2>() = 3; "
                f"s.get<3>() = 4; return s.get<0>() + s.get<1>() + s.get<2>() + s.get<3>(); }}\n")
    return (f"long long use_{i}() {{ S{i} s{{}}; s.set_a({i}); s.set_b(2); s.set_c(3); s.set_d(4); "
            f"return s.get_a() + s.get_b() + s.get_c() + s.get_d(); }}\n")


def w1_H(n):
    out = ["#include <cstdio>\n"]
    for i in range(n):
        acc = " ".join(f"{t} get_{m}() const {{ return {m}; }} void set_{m}({t} v) {{ {m} = v; }}" for t, m in FIELDS)
        out.append(f"struct S{i} {{ {FIELD_DECL} {acc} }};\n" + acc_use(i))
    out.append(main_sum([f"use_{i}()" for i in range(n)]))
    return "".join(out)


def w1_P(n):
    out = ["#include <meta>\n#include <cstdio>\n",
           f"template <class C> inline constexpr auto fields_of = std::define_static_array(\n"
           f"    std::meta::nonstatic_data_members_of(^^C, {UNCHECKED}));\n"]
    for i in range(n):
        out.append(f"struct S{i} {{ {FIELD_DECL} template <std::size_t I> auto& get() "
                   f"{{ return this->[: fields_of<S{i}>[I] :]; }} }};\n" + acc_use(i, True))
    out.append(main_sum([f"use_{i}()" for i in range(n)]))
    return "".join(out)


ACC_DECORATOR = r"""
// Replacing decorator: re-emits the data members and adds get_/set_ for each.
consteval seq accessors(std::meta::info proto) {
  seq body = ^^{ };
  for (auto m : nonstatic_data_members_of(proto, std::meta::access_context::unchecked())) {
    auto n = std::meta::id(identifier_of(m));
    body += ^^{ \(type_of(m)) \(n);
      \(type_of(m)) \(std::meta::id("get_", identifier_of(m)))() const { return \(n); }
      void \(std::meta::id("set_", identifier_of(m)))(\(type_of(m)) v) { \(n) = v; } };
  }
  return ^^{ struct \(std::meta::id(identifier_of(proto))) { \(body) }; };
}
"""

ACC_BLOCK = r"""
// Called from a consteval block in the class: queue get_/set_ for each member.
consteval void gen_accessors(std::meta::info cls) {
  for (auto m : nonstatic_data_members_of(cls, std::meta::access_context::unchecked()))
    std::meta::queue_injection(^^{
      \(type_of(m)) \(std::meta::id("get_", identifier_of(m)))() const { return this->\(m); }
      void \(std::meta::id("set_", identifier_of(m)))(\(type_of(m)) v) { this->\(m) = v; } });
}
"""


def w1_Tdec(n):
    out = [SEQ, "#include <cstdio>\n", ACC_DECORATOR]
    for i in range(n):
        out.append(f"@accessors struct S{i} {{ {FIELD_DECL} }};\n" + acc_use(i))
    out.append(main_sum([f"use_{i}()" for i in range(n)]))
    return "".join(out)


def w1_Tcb(n):
    out = [SEQ, "#include <cstdio>\n", ACC_BLOCK]
    for i in range(n):
        out.append(f"struct S{i} {{ {FIELD_DECL} consteval {{ gen_accessors(^^S{i}); }} }};\n" + acc_use(i))
    out.append(main_sum([f"use_{i}()" for i in range(n)]))
    return "".join(out)


# ---------------------------------------------------------------- 2 enum to string

ENUMS = [f"k{j}" for j in range(8)]


# Each enum lives in its own namespace and to_string is found by ADL: N overloads of to_string in one scope
# would make every call's overload resolution scan all N (quadratic, and not what real code looks like).
def enum_decl(i, extra=""):
    return f"namespace n{i} {{ enum class E{i} {{ {', '.join(ENUMS)} }}; {extra}}}\n"


def enum_use(i):
    return f"long long use_{i}() {{ return to_string(n{i}::E{i}({i % 8}))[1] - '0'; }}\n"


def w2_H(n):
    out = ["#include <cstdio>\n#include <string_view>\n"]
    for i in range(n):
        cases = " ".join(f"case E{i}::{e}: return \"{e}\";" for e in ENUMS)
        out.append(enum_decl(i, f"constexpr std::string_view to_string(E{i} v) {{ switch (v) {{ {cases} }} return \"?\"; }} ")
                   + enum_use(i))
    out.append(main_sum([f"use_{i}()" for i in range(n)]))
    return "".join(out)


def w2_P(n):
    out = ["#include <meta>\n#include <cstdio>\n#include <string_view>\n#include <type_traits>\n", r"""
template <class E> requires std::is_enum_v<E> constexpr std::string_view to_string(E v) {
  template for (constexpr auto m : std::define_static_array(enumerators_of(^^E)))
    if (v == [:m:]) return identifier_of(m);
  return "?";
}
"""]
    for i in range(n):
        out.append(enum_decl(i) + enum_use(i))
    out.append(main_sum([f"use_{i}()" for i in range(n)]))
    return "".join(out)


def w2_Tns(n):
    out = [SEQ, "#include <cstdio>\n#include <string_view>\n", r"""
// One non-template to_string per enum, injected by a namespace-scope consteval block.
consteval seq to_string_fn(std::meta::info e) {
  seq cases = ^^{ };
  for (auto m : enumerators_of(e))
    cases += ^^{ case \(m): return \(std::meta::str_lit(identifier_of(m))); };
  return ^^{ constexpr std::string_view to_string(\(e) v) { switch (v) { \(cases) } return "?"; } };
}
"""]
    for i in range(n):
        out.append(enum_decl(i, f"consteval {{ std::meta::queue_injection(to_string_fn(^^E{i})); }} ") + enum_use(i))
    out.append(main_sum([f"use_{i}()" for i in range(n)]))
    return "".join(out)


def w2_Ttmpl(n):
    out = [SEQ, "#include <cstdio>\n#include <string_view>\n#include <type_traits>\n", r"""
// One function template; each instantiation injects its switch.
template <class E> requires std::is_enum_v<E> constexpr std::string_view to_string(E v) {
  consteval {
    seq cases = ^^{ };
    for (auto m : enumerators_of(^^E))
      cases += ^^{ case \(m): return \(std::meta::str_lit(identifier_of(m))); };
    std::meta::queue_injection(^^{ switch (v) { \(cases) } });
  }
  return "?";
}
"""]
    for i in range(n):
        out.append(enum_decl(i) + enum_use(i))
    out.append(main_sum([f"use_{i}()" for i in range(n)]))
    return "".join(out)


# ---------------------------------------------------------------- 3 macro calls

SQ_MACROS = r"""
consteval seq sq(seq, seq a) { return ^^{ ((\(a)) * (\(a))) }; }
consteval seq sq_impl(seq, seq a) { return ^^{ ((\(a)) * (\(a))) }; }
[[=std::meta::macro_expr(^^sq_impl)]] decltype(auto) sqe(int) = default;
[[=std::meta::macro_expr(^^sq_impl)]] decltype(auto) sqe(long) = default;
[[=std::meta::macro_expr(^^sq_impl)]] decltype(auto) sqe(long long) = default;
consteval seq inc(seq r, seq) { return ^^{ ((\(r)) + 1) }; }
"""
SQ_FN = "constexpr long long sq_f(long long v) { return v * v; }\nconstexpr long long inc_f(long long v) { return v + 1; }\n"
PER = 100


def w3(n, site, prelude):
    code, calls = blocks(n, PER, site)
    return prelude + code + main_sum(calls)


def w3_H(n): return w3(n, lambda k: f"((x + {k}) * (x + {k}))", "#include <cstdio>\n")
def w3_F(n): return w3(n, lambda k: f"sq_f(x + {k})", "#include <cstdio>\n" + SQ_FN)
def w3_Traw(n): return w3(n, lambda k: f"sq!(x + {k})", SEQ + "#include <cstdio>\n" + SQ_MACROS)
def w3_Texpr(n): return w3(n, lambda k: f"sqe!(x + {k})", SEQ + "#include <cstdio>\n" + SQ_MACROS)

CHAIN = 8


def chain_sites(n): return max(1, n // 10)


def w3c_H(n):
    def site(k):
        e = f"(x + {k})"
        for _ in range(CHAIN): e = f"(({e}) + 1)"
        return e
    return w3(chain_sites(n), site, "#include <cstdio>\n")


def w3c_F(n):
    def site(k):
        e = f"x + {k}"
        for _ in range(CHAIN): e = f"inc_f({e})"
        return e
    return w3(chain_sites(n), site, "#include <cstdio>\n" + SQ_FN)


def w3c_T(n):
    return w3(chain_sites(n), lambda k: f"(x + {k})" + ".inc!()" * CHAIN, SEQ + "#include <cstdio>\n" + SQ_MACROS)


def _println_macro():
    src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "examples", "println.cpp")).read()
    start = src.index("consteval bool ident_char")
    end = src.index("#define GREETING")
    return src[start:end]


def w3p(n, site, prelude):
    out = [prelude]
    calls = []
    for j in range((n + PER - 1) // PER):
        lines = "".join(f"  {site(k)};\n" for k in range(j * PER, min(n, (j + 1) * PER)))
        out.append(f"long long blk_{j}(int a) {{\n{lines}  return 1;\n}}\n")
        calls.append(f"blk_{j}({j})")
    out.append(main_sum(calls))
    return "".join(out)


def w3p_H(n):
    return w3p(n, lambda k: f"std::println(\"[{{1}}] {{0}} {{2:>4}}\", {k}, a, (a + {k}))",
               "#include <cstdio>\n#include <print>\n")


PRINTLN_SITE = lambda k: f"println!(\"[{{a}}] {{}} {{b:>4}}\", {k}, b = a + {k})"
PRINTLN_PRELUDE = ("#include <meta>\n#include <cstdio>\n#include <print>\n#include <string>\n#include <string_view>\n"
                   "#include <vector>\nusing seq = std::meta::token_sequence;\n")
# println! as a native function (bench/native/println_plain.cpp or println_cppsyn.cpp, built by run.py into
# OUTDIR/native/*.so and passed with -fnative-macro-lib=): the program only declares it.
PRINTLN_NATIVE = PRINTLN_PRELUDE + """#include "token_injection_native.h"
extern "C" tin_result println_native(const tin_api *, tin_seq, tin_seq *);
consteval auto println(seq, seq args) -> seq { return std::meta::native_call(^^println_native, args); }
"""
# The same cppsyn code as println_cppsyn.so, run by the constant evaluator.
PRINTLN_DUAL = PRINTLN_PRELUDE + """#include "println_dual.hpp"
consteval auto println(seq, seq args) -> seq { return bench::println_dual(args).tokens(); }
"""
NATIVE_LIB = " -I include -fnative-macro-lib=native/println_{}.so"


def w3p_T(n): return w3p(n, PRINTLN_SITE, PRINTLN_PRELUDE + _println_macro())
def w3p_Tnative(n): return w3p(n, PRINTLN_SITE, PRINTLN_NATIVE)
def w3p_Tcppsyn(n): return w3p(n, PRINTLN_SITE, PRINTLN_DUAL)


# ---------------------------------------------------------------- 4 templates with a dependent macro call

def w4(n, body, prelude):
    code, calls = blocks(n, PER, lambda k: f"dr(V<{k}>{{}})")
    return (prelude + "template <int I> struct V { int v = I; };\n"
            f"template <class T> int dr(T t) {{ int a = 1; return {body} + a; }}\n" + code + main_sum(calls))


def w4_H(n): return w4(n, "t.v", "#include <cstdio>\n")
def w4_T(n): return w4(n, "t.getv!()", SEQ + "#include <cstdio>\nconsteval seq getv(seq r, seq) { return ^^{ (\\(r)).v }; }\n")


# ---------------------------------------------------------------- 5 token reflections: wrap function bodies

def fn_body(i): return f"{{ int r = x * y + {i}; return r + 1; }}"


def w5_main(n):
    return main_sum([f"f{i}(2, 3)" for i in range(n)], extra_decl=" %d", extra_print=", ncalls")


def w5_H(n):
    out = ["#include <cstdio>\nint ncalls = 0;\n"]
    for i in range(n):
        out.append(f"static int __logged_f{i}(int x, int y) {fn_body(i)}\n"
                   f"int f{i}(int x, int y) {{ ++ncalls; return __logged_f{i}(x, y); }}\n")
    out.append(w5_main(n))
    return "".join(out)


W5_DECORATOR = r"""
#include <gtl/tokens>
int ncalls = 0;
// Replacing decorator: the body under a reserved name, and a wrapper that counts and forwards.
consteval seq logged(std::meta::info f) {
  auto impl = std::meta::id("__logged_", identifier_of(f));
  auto params = gtl::list_builder(^^{ , });
  auto args = gtl::list_builder(^^{ , });
  for (auto p : parameters_of(f)) {
    auto pn = std::meta::id(identifier_of(p));
    params += ^^{ \(type_of(p)) \(pn) };
    args += ^^{ \(pn) };
  }
  return ^^{
    static \(return_type_of(f)) \(impl)(\(params)) \(body_tokens_of(function_body_of(f)))
    \(return_type_of(f)) \(std::meta::id(identifier_of(f)))(\(params)) { ++ncalls; return \(impl)(\(args)); }
  };
}
"""

W5_BLOCK = r"""
#include <gtl/tokens>
int ncalls = 0;
// Reads the body of an existing function and injects a counting copy under another name.
consteval seq wrap(std::meta::info f, std::string_view name) {
  auto params = gtl::list_builder(^^{ , });
  for (auto p : parameters_of(f))
    params += ^^{ \(type_of(p)) \(std::meta::id(identifier_of(p))) };
  return ^^{ \(return_type_of(f)) \(std::meta::id(name))(\(params)) {
    ++ncalls; \(body_tokens_of(function_body_of(f))) } };
}
"""


def w5_Tdec(n):
    out = [SEQ, "#include <cstdio>\n", W5_DECORATOR]
    for i in range(n):
        out.append(f"@logged int f{i}(int x, int y) {fn_body(i)}\n")
    out.append(w5_main(n))
    return "".join(out)


def w5_Tcb(n):
    out = [SEQ, "#include <cstdio>\n#include <string_view>\n", W5_BLOCK]
    for i in range(n):
        out.append(f"static int impl_f{i}(int x, int y) {fn_body(i)}\n"
                   f"consteval {{ std::meta::queue_injection(wrap(^^impl_f{i}, \"f{i}\")); }}\n")
    out.append(w5_main(n))
    return "".join(out)


# ---------------------------------------------------------------- 6 variant visit

V40_DEF = ("template <int N> struct Alt { int v = N; };\n"
           "using V40 = std::variant<" + ", ".join(f"Alt<{i}>" for i in range(40)) + ">;\n"
           "V40 vals[40] = {" + ", ".join(f"Alt<{i}>{{}}" for i in range(40)) + "};\n")
VISIT_P = r"""
template <class F, class V> constexpr decltype(auto) visit_p(F&& f, V&& v) {
  constexpr std::size_t n = std::variant_size_v<std::remove_cvref_t<V>>;
  template for (constexpr std::size_t i : std::define_static_array(std::views::iota(std::size_t(0), n)))
    if (v.index() == i) return std::forward<F>(f)(std::get<i>(std::forward<V>(v)));
  std::unreachable();
}
"""
VISIT_T = r"""
template <class F, class V> constexpr decltype(auto) visit1(F&& f, V&& v) {
  consteval {
    std::meta::token_sequence cases = ^^{ };
    for (std::size_t i = 0; i < std::variant_size_v<std::remove_cvref_t<V>>; ++i)
      cases += ^^{ case \(i): return std::forward<F>(f)(std::get<\(i)>(std::forward<V>(v))); };
    std::meta::queue_injection(^^{ switch (v.index()) { \(cases) default: std::unreachable(); } });
  }
}
"""


def w6(n, fn, prelude):
    code, calls = blocks(n, PER, lambda k: f"{fn}([](auto const& a) {{ return a.v + {k}; }}, vals[{k % 40}])")
    return ("#include <cstdio>\n#include <variant>\n#include <utility>\n" + prelude + V40_DEF + code + main_sum(calls))


def w6_H(n): return w6(n, "std::visit", "")
def w6_P(n): return w6(n, "visit_p", "#include <meta>\n#include <ranges>\n" + VISIT_P)
def w6_T(n): return w6(n, "visit1", "#include <meta>\n#include <type_traits>\n" + VISIT_T)


# ---------------------------------------------------------------- 7 derive-style hash

COMBINE = ("namespace detail { constexpr std::size_t combine(std::size_t s, std::size_t h) "
           "{ return s ^ (h + 0x9e3779b97f4a7c15ull + (s << 6) + (s >> 2)); } }\n")


def cls_decl(i, prefix="", attr=""):
    return f"{prefix}struct {attr}C{i} {{ int v; int w; bool operator==(const C{i}&) const = default; }};\n"


def hash_use(i):
    return (f"long long use_{i}() {{ std::unordered_set<C{i}> s{{ {{{i}, 1}}, {{{i}, 1}}, {{{i}, 2}} }}; "
            f"return (long long)s.size() + (long long)(std::hash<C{i}>{{}}(C{i}{{1, 2}}) % 1000); }}\n")


HASH_HDR = "#include <cstdio>\n#include <cstddef>\n#include <functional>\n#include <unordered_set>\n"


def w7_H(n):
    out = [HASH_HDR, COMBINE]
    for i in range(n):
        out.append(cls_decl(i) +
                   f"template <> struct std::hash<C{i}> {{ std::size_t operator()(const C{i}& x) const {{ "
                   f"std::size_t h = 0; h = detail::combine(h, std::hash<int>{{}}(x.v)); "
                   f"h = detail::combine(h, std::hash<int>{{}}(x.w)); return h; }} }};\n" + hash_use(i))
    out.append(main_sum([f"use_{i}()" for i in range(n)]))
    return "".join(out)


def w7_P(n):
    out = ["#include <meta>\n", HASH_HDR, COMBINE, r"""
struct hash_tag {};
// Written once: std::hash of any class annotated [[=hash_tag{}]], over its members.
template <class T> requires (!std::meta::annotations_of_with_type(^^T, ^^hash_tag).empty())
struct std::hash<T> {
  std::size_t operator()(const T& x) const {
    std::size_t h = 0;
    template for (constexpr auto m : std::define_static_array(
                      nonstatic_data_members_of(^^T, std::meta::access_context::unchecked())))
      h = detail::combine(h, std::hash<typename [: type_of(m) :]>{}(x.[:m:]));
    return h;
  }
};
"""]
    for i in range(n):
        out.append(cls_decl(i, attr="[[=hash_tag{}]] ") + hash_use(i))
    out.append(main_sum([f"use_{i}()" for i in range(n)]))
    return "".join(out)


def w7_T(n):
    out = [SEQ, HASH_HDR, COMBINE, r"""
struct hash_tag {};
namespace detail { template <class T> std::size_t adl_hash(const T& x) { return hash(x); } }
// Written once: std::hash of any class annotated hash_tag calls its hidden friend hash.
template <class T> requires (!std::meta::annotations_of_with_type(^^T, ^^hash_tag).empty())
struct std::hash<T> { std::size_t operator()(const T& x) const { return detail::adl_hash(x); } };
// Void decorator: annotate the class and inject the friend.
consteval void hashable(std::meta::info cls) {
  std::meta::annotate(cls, std::meta::reflect_constant(hash_tag{}));
  seq body = ^^{ std::size_t h = 0; };
  for (auto m : nonstatic_data_members_of(cls, std::meta::access_context::unchecked()))
    body += ^^{ h = detail::combine(h, std::hash<\(type_of(m))>{}(x.\(m))); };
  std::meta::queue_injection(cls, ^^{ friend std::size_t hash(const \(cls)& x) { \(body) return h; } });
}
"""]
    for i in range(n):
        out.append(cls_decl(i, prefix="@hashable ") + hash_use(i))
    out.append(main_sum([f"use_{i}()" for i in range(n)]))
    return "".join(out)


def w7_Tlib(n):
    out = ["#include <token_injection.hpp>\n", HASH_HDR]
    for i in range(n):
        out.append(cls_decl(i, prefix="@gtl::hashable ") + hash_use(i))
    out.append(main_sum([f"use_{i}()" for i in range(n)]))
    return "".join(out)


# ---------------------------------------------------------------- 8 baselines

BASELINES = [
    ("empty", STD, "int main() {}\n", "empty TU, -std=c++26"),
    ("empty_flags", ALL, "int main() {}\n", "empty TU, all feature flags"),
    ("meta", REFL, "#include <meta>\nint main() {}\n", "#include <meta>, -freflection"),
    ("meta_flags", ALL, "#include <meta>\nint main() {}\n", "#include <meta>, all feature flags"),
    ("std_headers", STD, "#include <cstdio>\n#include <functional>\n#include <print>\n#include <string>\n"
     "#include <unordered_set>\n#include <variant>\n#include <vector>\nint main() {}\n",
     "<print> <string> <unordered_set> <variant> <vector>, no reflection"),
    ("support", ALL, "#include <token_injection.hpp>\nint main() {}\n", "#include <token_injection.hpp>, all flags"),
    # Fixed cost of a native println!: the library is loaded (dlopen) at the first native_call.
    ("println_native_0", MAC + NATIVE_LIB.format("plain"), PRINTLN_NATIVE + "int main() {}\n",
     "println! declared as a native macro, no call (3c T-native prelude)"),
    ("println_native_plain_1", MAC + NATIVE_LIB.format("plain"),
     PRINTLN_NATIVE + "int main() { int a = 1; println!(\"{a}\"); }\n", "the same, one call, println_plain.so"),
    ("println_native_cppsyn_1", MAC + NATIVE_LIB.format("cppsyn"),
     PRINTLN_NATIVE + "int main() { int a = 1; println!(\"{a}\"); }\n", "the same, one call, println_cppsyn.so"),
    ("println_consteval_1", MAC + " -I native", PRINTLN_PRELUDE + "#include \"println_consteval.inc\"\n"
     "int main() { int a = 1; println!(\"{a}\"); }\n", "consteval println! (3c T prelude), one call"),
]

# Shared libraries that run.py builds (with --cxx) before compiling anything: native/<out> from native/<src>.
NATIVE_LIBS = [
    dict(out="native/println_plain.so", src="native/println_plain.cpp", flags="-std=c++17 -O2 -shared -fPIC -I include"),
    dict(out="native/println_cppsyn.so", src="native/println_cppsyn.cpp",
         flags="-std=c++26 -freflection -O2 -shared -fPIC -I include"),
]
# run.py --check also compiles native/println_cases.cpp (the cases of examples/println.cpp) with each println!
# and requires the same output.
NATIVE_CASES = [
    ("consteval", "-DPRINTLN_IMPL=1"),
    ("native plain", "-DPRINTLN_IMPL=2" + NATIVE_LIB.format("plain")),
    ("native cppsyn", "-DPRINTLN_IMPL=2" + NATIVE_LIB.format("cppsyn")),
    ("consteval cppsyn", "-DPRINTLN_IMPL=3"),
]

WORKLOADS = [
    # (dir, variant, flags, generator, description)
    ("w1_accessors", "H", STD, w1_H, "hand-written getters/setters"),
    ("w1_accessors", "P", REFL, w1_P, "get<I>() via splice of define_static_array (named accessors impossible)"),
    ("w1_accessors", "T-dec", DEC, w1_Tdec, "replacing decorator @accessors"),
    ("w1_accessors", "T-cb", TI, w1_Tcb, "consteval block + queue_injection in the class"),
    ("w2_enum", "H", STD, w2_H, "switch per enum"),
    ("w2_enum", "P", REFL, w2_P, "template for over enumerators_of"),
    ("w2_enum", "T-ns", TI, w2_Tns, "consteval block per enum injects a non-template to_string"),
    ("w2_enum", "T-tmpl", TI, w2_Ttmpl, "function template whose instantiation injects a switch"),
    ("w3_macro", "H", STD, w3_H, "expansion written by hand"),
    ("w3_macro", "F", STD, w3_F, "constexpr function call"),
    ("w3_macro", "T-raw", MAC, w3_Traw, "raw-token macro sq!(x)"),
    ("w3_macro", "T-expr", MAC, w3_Texpr, "expression macro sqe!(x), 3 overloads"),
    ("w3c_chain", "H", STD, w3c_H, "expansion written by hand"),
    ("w3c_chain", "F", STD, w3c_F, "nested constexpr function calls"),
    ("w3c_chain", "T", MAC, w3c_T, "receiver chain (x+k).inc!() x8"),
    ("w3p_println", "H", STD, w3p_H, "std::println as the macro would write it"),
    ("w3p_println", "T", MAC, w3p_T, "println! (examples/println.cpp)"),
    ("w3p_println", "T-native-plain", MAC + NATIVE_LIB.format("plain"), w3p_Tnative,
     "println! calling a native function, plain C++ over the gtl::native C++ layer (bench/native/println_plain.cpp)"),
    ("w3p_println", "T-native-cppsyn", MAC + NATIVE_LIB.format("cppsyn"), w3p_Tnative,
     "println! calling a native function, cppsyn code in the support library's run-time mode "
     "(bench/native/println_dual.hpp)"),
    ("w3p_println", "T-cppsyn", MAC + " -I include -I native", w3p_Tcppsyn,
     "the same cppsyn code as a consteval macro"),
    ("w4_template", "H", STD, w4_H, "template <class T> int dr(T t) { ... t.v ... }"),
    ("w4_template", "T", MAC, w4_T, "same with t.getv!() (deferred region)"),
    ("w5_body", "H", STD, w5_H, "impl + counting wrapper by hand"),
    ("w5_body", "T-dec", DECR, w5_Tdec, "replacing decorator @logged (function_body_of)"),
    ("w5_body", "T-cb", TR, w5_Tcb, "consteval block reads the body, injects a counting copy"),
    ("w6_visit", "H", STD, w6_H, "std::visit"),
    ("w6_visit", "P", REFL, w6_P, "template for over the indices"),
    ("w6_visit", "T", TI, w6_T, "injected switch (visit1)"),
    ("w7_hash", "H", STD, w7_H, "explicit std::hash specialization per class"),
    ("w7_hash", "P", REFL, w7_P, "[[=hash_tag{}]] + generic specialization with template for"),
    ("w7_hash", "T", DEC, w7_T, "@hashable: annotate + hidden friend + generic specialization"),
    ("w7_hash", "T-lib", DEC + " -I include", w7_Tlib, "@gtl::hashable from support/token_injection.hpp"),
]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("outdir")
    ap.add_argument("--n", type=int, nargs="+", default=[100, 1000, 10000])
    ap.add_argument("--support-header", help="token_injection.hpp to use (default: ../support/token_injection.hpp; "
                    "it must match the compiler, e.g. `git show REV:support/token_injection.hpp > file`)")
    args = ap.parse_args()
    here = os.path.dirname(os.path.abspath(__file__))
    os.makedirs(os.path.join(args.outdir, "include"), exist_ok=True)
    header = args.support_header or os.path.join(here, "..", "support", "token_injection.hpp")
    shutil.copy(header, os.path.join(args.outdir, "include", "token_injection.hpp"))
    for h in ("token_injection_native.h", "token_injection_native.hpp"):
        shutil.copy(os.path.join(here, "..", "metalib", "src", "lib", "include", h), os.path.join(args.outdir, "include", h))
    native = os.path.join(args.outdir, "native")
    os.makedirs(native, exist_ok=True)
    for f in os.listdir(os.path.join(here, "native")):
        shutil.copy(os.path.join(here, "native", f), os.path.join(native, f))
    with open(os.path.join(native, "println_consteval.inc"), "w") as f:   # examples/println.cpp's macro
        f.write(_println_macro())
    with open(os.path.join(native, "native.json"), "w") as f:
        json.dump(dict(libs=NATIVE_LIBS, cases=[dict(name=n, file="native/println_cases.cpp", flags=MAC + " -I native -I include "
                                                     + fl) for n, fl in NATIVE_CASES]), f, indent=1)
    manifest = []
    for d, v, flags, fn, desc in WORKLOADS:
        os.makedirs(os.path.join(args.outdir, d), exist_ok=True)
        for n in args.n:
            rel = os.path.join(d, f"{v}_{n}.cpp")
            with open(os.path.join(args.outdir, rel), "w") as f:
                f.write(fn(n))
            manifest.append(dict(workload=d, variant=v, n=n, file=rel, flags=flags, desc=desc))
    os.makedirs(os.path.join(args.outdir, "w8_baseline"), exist_ok=True)
    for name, flags, src, desc in BASELINES:
        rel = os.path.join("w8_baseline", f"{name}.cpp")
        with open(os.path.join(args.outdir, rel), "w") as f:
            f.write(src)
        manifest.append(dict(workload="w8_baseline", variant=name, n=0, file=rel,
                             flags=flags + (" -I include" if name == "support" else ""), desc=desc))
    with open(os.path.join(args.outdir, "manifest.json"), "w") as f:
        json.dump(manifest, f, indent=1)
    print(f"{len(manifest)} files in {args.outdir}")


if __name__ == "__main__":
    main()
