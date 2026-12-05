# Intended behavior, by example (everything except decorators)

Each block is code plus the result it must give. `// OK` = accepted (with the value where it matters),
`// error` = rejected. `seq` is `std::meta::token_sequence`; `using namespace std::meta;` is assumed.
Points that still need a decision are collected at the end; nothing else here is a question.

## 1. Token sequences

### 1.1 The literal

```cpp
constexpr seq a = ^^{ int x = 1; };        // OK: tokens only, nothing is parsed or looked up
constexpr seq b = ^^{ ) ] not C++ at all };// OK: any tokens; ( ) and [ ] need not balance
constexpr seq c = ^^{ { } };               // OK: braces must balance; the literal ends at the unmatched }
constexpr seq d = ^^{ } };                 // error: the literal ended at the first }, a stray } follows
constexpr seq e = ^^ { a };                // OK: whitespace between ^^ and {
#define TWO 2
constexpr seq f = ^^{ TWO };               // OK: == ^^{ 2 }; the preprocessor has already run
constexpr seq g = ^^{ # };                 // error: # and ## cannot be tokens of a sequence
constexpr seq h = ^^{ ^^{ x } };           // OK: the inner literal is just tokens of the outer one
static_assert(^^{ a + b }.size() == 3);    // OK: a literal is a primary-expression
```

### 1.2 The type

```cpp
consteval seq g1() { return ^^{ a }; }             // OK
consteval seq g2(seq p) { return p + ^^{ z }; }    // OK: + concatenates; values, every copy independent
struct H { static constexpr seq m = ^^{ q }; };    // OK
int main() { auto t = ^^{ a }; }                   // error: consteval-only type, like std::meta::info
constexpr seq f() { return ^^{ a }; }              // error: same reason (not an immediate function)

static_assert(^^{ a  +  b } == ^^{ a + /*c*/ b }); // OK: equality ignores whitespace, comments, locations
static_assert(^^{ a + b } != ^^{ a + c });         // OK
static_assert(seq{}.empty() && ^^{ }.size() == 0); // OK
static_assert(^^{ a b c }.subseq(1, 1) == ^^{ b });// OK
constexpr auto t = ^^{ a }[5];                     // error: out of range throws std::meta::exception
```

### 1.3 Interpolation

`\(e)` inserts `e` into the literal. `e` must be a token sequence, a single token, or a reflection.

```cpp
consteval seq wrap(seq body) { return ^^{ { \(body) } }; }
static_assert(wrap(^^{ f(); }) == ^^{ { f(); } });           // OK: a sequence is inserted token by token

constexpr int n = 42;
constexpr seq v1 = ^^{ \(n) };                               // error: a value is not tokens
constexpr seq v2 = ^^{ \(reflect_constant(n)) };             // OK: one token standing for the constant 42
constexpr seq v3 = ^^{ \("text") };                          // error: a string is a value; use str_lit
constexpr seq v4 = ^^{ \(str_lit("text")) };                 // OK: == ^^{ "text" }
constexpr seq v5 = ^^{ \(str_lit(L"wide")) };                // OK: == ^^{ L"wide" } (also u"", U"")
constexpr seq v6 = ^^{ \(id("get_", "x", 1)) };              // OK: == ^^{ get_x1 }, one identifier
constexpr seq v7 = ^^{ \(id("1x")) };                        // error: not a valid identifier
constexpr seq v8 = ^^{ \(tokenize("a + ", 3, "ull")) };      // OK: == ^^{ a + 3ull }; text is lexed once
constexpr seq v9 = ^^{ \(a, b) };                            // error: one expression; parenthesize a comma

constexpr seq s1 = ^^{ ${n2} $name \$keep };   // ${e} == \(e); $name == \(name); \$keep is the identifier $keep
```

A reflection becomes one token that means what `[: r :]` means at that place (no name lookup, no access check):

```cpp
namespace ns { int v = 3; int fn(int x) { return x; } template <class T> struct Box { T t; }; }
struct S { int m; };
consteval { queue_injection(^^{
  \(^^int) a1 = 1;              // OK: typename [: ^^int :] a1 = 1;
  int a2 = \(^^ns::v);          // OK: 3
  int a3 = \(^^ns::fn)(2);      // OK: 2
  \(^^ns::Box)<int> a4{4};      // OK
  int a5 = \(^^ns)::v;          // OK
  int a6 = S{6}.\(^^S::m);      // OK
  int \(^^ns::v) = 0;           // error: a reflection is never the name being declared; use id(...)
}); }
```

Packs:

```cpp
template <class... T> consteval seq list() { return ^^{ f(\(^^T...)) }; }
static_assert(list<int, long>() == ^^{ f(\(^^int), \(^^long)) });      // OK: comma-separated
template <class... T> consteval seq plus() { return ^^{ \(^^T...; ^^{ + }) }; }
static_assert(plus<int, long>() == ^^{ \(^^int) + \(^^long) });        // OK: explicit separator
static_assert(list<>() == ^^{ f() });                                  // OK: empty pack inserts nothing
```

When and where:

```cpp
consteval seq mk(int i) { return ^^{ x\(id("_", i)) }; }   // the operand is looked up HERE, evaluated per call
template <class T> consteval seq tt() { return ^^{ T \(^^T) }; }
static_assert(tt<int>() == ^^{ T \(^^int) });   // OK: only operands are substituted; plain token T stays T

// nesting: \( ) belongs to the nearest literal; each ^ after the backslash goes one literal further out
consteval seq outer(seq v) { return ^^{ ^^{ \(w) \^(v) } }; }
static_assert(outer(^^{ V }) == ^^{ ^^{ \(w) V } });        // OK: \(w) stays for the inner literal
```

### 1.4 Names inside a sequence

```cpp
int x = 1;
consteval seq use_x() { return ^^{ x }; }          // x is NOT looked up here
namespace other { int x = 2; int y = use_x!; }     // OK: 2: plain names are looked up where the tokens are parsed
consteval seq use_gx() { return ^^{ \(^^::x) }; }
namespace other { int z = use_gx!; }               // OK: 1: a reflection keeps its entity (no hygiene otherwise)
```

### 1.5 Helpers

```cpp
static_assert(split_commas(^^{ a, f(b, c), {d, e} }).size() == 3);           // OK: ( ) [ ] { } protect commas
static_assert(split_commas(^^{ A<b, c> }).size() == 2);                       // OK: < > are not brackets
static_assert(split_commas(^^{ A<b, c> }, {.angle_brackets = true}).size() == 1);
static_assert(split_commas(^^{ }).size() == 0 && split_commas(^^{ a,,b }).size() == 3);
static_assert(source_text_of(^^{ a  +  b }) == "a  +  b");    // OK: as written, for one stretch of source
constexpr auto bad = source_text_of(^^{ a } + ^^{ b });       // error (exception): an assembled sequence
static_assert(display_string_of(^^{ a + b }).size() > 0);     // OK: for people; spacing not specified
// std::meta::stringize does not exist.
```

### 1.6 Token reflections (`-ftoken-reflections`)

```cpp
int compute(int x, int y = 10) { int r = x * y; return r + 1; }
static_assert(default_argument_of(parameters_of(^^compute)[1]) == ^^{ 10 });          // OK
constexpr auto e0 = default_argument_of(parameters_of(^^compute)[0]);                 // error (exception): none
static_assert(body_tokens_of(function_body_of(^^compute)) == ^^{ { int r = x * y; return r + 1; } }); // braces included
struct D { int a = 5; D() : a(1) { } void h(); void g() = delete; };
static_assert(default_initializer_of(^^D::a) == ^^{ 5 });                             // OK
constexpr auto e1 = function_body_of(^^D::h);        // error (exception): no definition visible
constexpr auto e2 = function_body_of(^^D::g);        // error (exception): deleted
// member_initializers_of(function_body_of(ctor)) -> vector<pair<info, seq>>: here { (^^D::a, ^^{ (1) }) }

struct E {
  int f() { return 1; }
  consteval { auto b = function_body_of(^^E::f); }   // error (exception): an in-class body is visible only
};                                                   //   from the end of the class
consteval { auto b = function_body_of(^^E::f); }     // OK

template <class T> T twice(T t) { return t + t; }
static_assert(body_tokens_of(function_body_of(^^twice<int>)) == ^^{ { return t + t; } });  // OK: the pattern as written
```

Not available: tokens of requires-clauses and noexcept-specifiers; reflecting template parameters; members of
uninstantiated templates.

## 2. Injection

### 2.1 `consteval { }` and `queue_injection(ts)`

A block runs when the parser reaches it. What it queues is parsed right after the block ends, at the block's
position, in call order, exactly as if written there.

```cpp
consteval {
  queue_injection(^^{ constexpr int first = 1; });
  queue_injection(^^{ constexpr int second = first + 1; });   // OK: parsed after first
  constexpr int r = first;                                    // error: nothing is injected until the block ends
}
static_assert(second == 2);                                   // OK

struct P { consteval { queue_injection(^^{ int a; void f() { } }); } int b; };   // members a, f, then b
int g() { int r = 1; consteval { queue_injection(^^{ r = 7; }); } return r; }    // OK: returns 7 (a statement)
int w() { for (;;) { consteval { queue_injection(^^{ break; }); } } return 0; }  // OK: valid where written

consteval void helper() { queue_injection(^^{ int from_helper; }); }
consteval { helper(); }                          // OK: through a function the block calls
constexpr int bad = (helper(), 0);               // error: not inside a consteval block's evaluation
consteval { queue_injection(^^{ }); }            // OK: nothing injected
consteval { queue_injection(^^{ consteval { queue_injection(^^{ int inner; }); } int after = inner; }); }
                                                 // OK: a block inside injected tokens runs when it is reached
consteval { queue_injection(^^{ int oops }); }   // error, at 'oops' inside the literal, with a note at the block
consteval { throw 1; }                           // error: not a constant expression; nothing is injected
```

### 2.2 `queue_injection(ns, ts)`

```cpp
namespace A { } namespace AL = A;
struct Host {
  static constexpr int hm = 1;
  consteval { queue_injection(^^A, ^^{ struct Made { int f() { return 1; } }; }); }
  A::Made made;                                    // OK: A::Made exists and is complete here
  consteval { queue_injection(^^A, ^^{ int k = hm; }); }   // error: parsed in A, where hm is not visible
};
int use() { consteval { queue_injection(^^A, ^^{ inline int helper() { return 4; } }); } return A::helper(); } // OK: 4
consteval { queue_injection(^^::, ^^{ int g1; }); queue_injection(^^std, ^^{ }); queue_injection(^^AL, ^^{ int g2; }); } // OK
consteval { queue_injection(^^int, ^^{ int x; }); }        // error: not a namespace or a class
```

One queue for both forms: everything a block queued is parsed in call order, whatever the target.

### 2.3 `immediate_injection(ts)`

Parsed during the call; the declarations exist when the call returns.

```cpp
struct I1 { consteval {
  immediate_injection(^^{ int a; });
  if (nonstatic_data_members_of(^^I1, access_context::unchecked()).size() != 1) throw 1;   // OK: a is there
  queue_injection(^^{ int c = sizeof(b); });       // OK: parsed at the end of the block, after b
  immediate_injection(^^{ int b; });
} };
```

Allowed wherever `queue_injection(ts)` is.

### 2.4 Injecting into a class

```cpp
struct C {
  T early;                           // error: T is injected later; a member declaration sees only what precedes it
  int body() { return f() + T{}; }   // OK: bodies, default arguments and default member initializers are
                                     //   parsed when the class is complete
  consteval { queue_injection(^^{ using T = int; int f() { return 1; } virtual void v(); int data; C(int); }); }
  T late;                            // OK      // any member kind may be injected while the class is open
};

struct Done { int a; int f(); };
consteval { queue_injection(^^Done, ^^{ void more(); }); }        // error: Done is complete
consteval { queue_injection(^^Done, ^^{ friend int peek(Done); }); }   // error: also friends, also static members
consteval { queue_injection(^^{ int Done::f() { return 1; } }); } // OK: defines a declared member; adds nothing
```

Access:

```cpp
class K1 { public: consteval { queue_injection(^^{ int m; }); } };                // m is public (position)
class K2 { consteval { queue_injection(^^{ int m; }); } };                        // m is private
struct K3 { consteval { queue_injection(^^{ private: int h; public: int p; }); } };// h private, p public
struct K4 { private: int s;
  consteval { queue_injection(^^{ int get() { return s; } }); } };  // OK: injected code is checked like written code
struct K5 { private: int s;
  consteval { queue_injection(^^::, ^^{ int leak(K5 k) { return k.s; } }); } };    // error: s is private there
```

(Members added by a decorator's `add_members` follow the class-key instead: `struct` public, `class` private.)

### 2.5 Templates

```cpp
template <class T> struct P {
  consteval { queue_injection(^^{ T value; static constexpr int tag = sizeof(T); }); }  // T by name: OK
  consteval { queue_injection(^^{ static constexpr int same = 1; }); }                  // still per instantiation
  consteval { queue_injection(^^{ void sort() { value.no_such(); } }); }   // OK until sort() is used
};
static_assert(P<char>::tag == 1 && P<double>::tag == sizeof(double));   // OK
template <class T> struct Never { consteval { queue_injection(^^{ syntax error here }); } };   // OK: never instantiated

template <class T> struct V { consteval { queue_injection(^^{ int f() { return later(); } }); } };
int later();
V<int> v; int r = v.f();   // error: tokens parsed at instantiation see names as of the template definition
                           //   (plus ADL at the point of instantiation)

template <class T> int fn(T t) { consteval { queue_injection(^^{ t += 1; }); } return t; }   // fn(1) == 2
template <class T> struct Q<T*> { consteval { /* runs for specializations using this partial specialization */ } };
template <> struct P<void> { consteval { /* an ordinary class: runs here, once */ } };

template <class T> struct Reg { consteval { queue_injection(^^::, ^^{ void reg(\(^^T)); }); } };
Reg<int> ri;   // OK: ::reg(int) appears when Reg<int> is instantiated. A program that depends on when that
               // happens is ill-formed, no diagnostic required; no warning.
```

An injection that fails at instantiation is a hard error, never a substitution failure.

### 2.6 What injected tokens may not do

```cpp
void h() { consteval { queue_injection(^^{ } void other() { }); } }   // error: closes the enclosing function
struct E { consteval { queue_injection(^^{ }; struct F { }); } };     // error: closes the enclosing class
consteval { queue_injection(^^{ import std; }); }                     // error: no module or import declarations
consteval { queue_injection(^^{ export int api(); }); }               // OK in a module interface: exported
consteval { queue_injection(^^{ int module = 1, import = 2; }); }     // OK: ordinary identifiers
```

Injected namespace- and block-scope declarations are ordinary declarations (ODR as written code). Nested injection
has the depth limit 256 (`-finjection-depth=`).

## 3. Macros

### 3.1 Raw-token macros

A consteval function at namespace scope taking `(seq receiver, seq args)` and returning `seq`.

```cpp
consteval seq twice(seq, seq a) { return ^^{ (\(a)) * 2 }; }
int a1 = twice!(3);  int a2 = twice![3];  int a3 = twice!{3};   // OK: 6; the bracket kind does not matter
int a4 = twice!(1 + 2);            // OK: 6; args are the tokens '1 + 2', unsplit, unparsed, unevaluated
int a5 = ns::twice!(1);            // OK if ns::twice is a macro: ordinary qualified lookup
int a6 = twice(3);                 // error: an ordinary call with (int); it is not a macro call without !
seq not_ce(seq, seq);              // not consteval
int a7 = not_ce!(1);               // error: not a macro
struct M { static consteval seq m(seq, seq); };   // a member function is never a macro

consteval seq len(seq r, seq) { return ^^{ (\(r)).size() }; }
std::string s;  auto n1 = s.len!();          // OK: receiver = 's'
auto n2 = make().name.len!();                // OK: receiver = 'make().name' (the postfix-expression on the left)
auto n3 = -s.len!();                         // OK: receiver = 's'; the minus is outside
auto n4 = p->len!();                         // OK: receiver = 'p'; -> is spelling, the macro decides what to do
auto n5 = len!();                            // OK: receiver is empty
auto n6 = (1).len!();                        // receiver '(1)'; `1.len!()` is not a call (1.len is one number token)

constexpr seq two = ^^{ 1 + 1 };
static_assert(two! * 3 == 4);                // OK: a constexpr seq variable + ! splices its tokens: 1 + 1 * 3

template <class T> consteval seq sz(seq, seq) { return ^^{ sizeof(\(^^T)) }; }
static_assert(sz<long>!() == sizeof(long));  // OK
int e1 = sz!();                              // error: no deduction for macro template arguments
constexpr info mr = ^^twice;
int e2 = [: mr :]!(4);                       // OK: 8
```

Lookup: by name only (no ADL, never by the receiver's type), except macros a class declares as friends:

```cpp
namespace N {
  consteval seq fm(seq r, seq) { return ^^{ 3 }; }
  struct S { friend consteval seq fm(seq, seq); int f() { return this->fm!(); } };   // OK: 3
}
N::S obj;  int f1 = obj.fm!();     // OK: found through the class of obj (and its bases), before ordinary lookup
int f2 = fm!();                    // error: fm is not visible here by ordinary lookup
int twice;                         // a non-macro of the same name does not hide the macro for a ! call
```

Expansion: the result replaces the whole call (receiver included) and parsing continues from its first token;
names are looked up at the call site; macro calls in the result expand again (depth limit 256); calls inside the
arguments are not expanded first.

```cpp
consteval seq decl(seq, seq a) { return ^^{ int \(a) = 5; }; }
void f() { decl!(k); k++; }                         // OK: statement position; k is visible afterwards
decl!(g);                                           // OK: declaration position (namespace scope)
struct T { decl!(m) };                              // OK: member-declaration position
[[= twice!(1)]] int ann;                            // OK: inside an annotation
consteval seq ob(seq, seq) { return ^^{ { }; }  consteval seq cb(seq, seq) { return ^^{ } }; }
void b1() { ob!() int z = 0; cb!() }                // OK: unbalanced braces may pair up inside one body
void b2() { cb!() void other() { }                  // error: an expansion cannot close the function
struct B3 { cb!() ;                                 // error: ...or the class, or the namespace
consteval seq imp(seq, seq) { return ^^{ import std; }; }
imp!();                                             // error: no module or import declarations
```

### 3.2 Expression macros

`consteval name!(parameters) = impl;`: the parameter list only selects; `impl` is a raw `(seq, seq)` function.

```cpp
struct Ann { int v; };
consteval seq dbg_int(seq, seq a) { return ^^{ (\(a)) }; }
consteval seq dbg_dbl(seq, seq a) { return ^^{ (int)(\(a)) }; }
consteval seq dbg_ann(seq r, seq) { return ^^{ (\(r)).v }; }
consteval dbg!(int) = dbg_int;
consteval dbg!(double) = dbg_dbl;
consteval dbg!(this const Ann& self) = dbg_ann;     // `this` first parameter: called only as obj.dbg!()

Ann an{3};
int x1 = dbg!(1);        // OK: dbg_int; args = '1'
int x2 = dbg!(1.5);      // OK: dbg_dbl; overload resolution on the parsed arguments, ADL and templates included
int x3 = an.dbg!();      // OK: dbg_ann; receiver = 'an'
int x4 = dbg!(an);       // error: no plain-form dbg taking Ann
int x5 = an.dbg!(1);     // error: no receiver-form dbg taking (Ann, int)
consteval wide!(long) = dbg_int;
int x6 = wide!(1);       // OK: int -> long counts for selection only; the tokens '1' are pasted unconverted

// a raw macro and expression macros with the same name:
consteval seq dual(seq, seq) { return ^^{ 10 }; }
consteval seq dual_impl(seq, seq) { return ^^{ 20 }; }
consteval dual!(int) = dual_impl;
int d1 = dual!(1);       // OK: 20: the arguments parse as expressions and an expression macro matches
int d2 = dual!(int);     // OK: 10: not an expression, so the raw macro
struct Both { friend consteval seq dual(seq, seq); friend consteval dual!(int); };   // OK: both as friends
```

The result need not be an expression. Arguments are parsed once only to select; nothing is evaluated.

### 3.3 Operator macros

`consteval operator@(parameters) = impl;`, triggered by the plain operator expression, no `!`.

```cpp
struct W { int v; };
consteval seq add(seq r, seq a) { return ^^{ W{(\(r)).v + (\(a)).v} }; }
consteval operator+(W, W) = add;
constexpr W w1{1}, w2{2};
static_assert((w1 + w2).v == 3);          // OK: receiver = 'w1', args = 'w2'
static_assert((w1 + w2 + w1).v == 4);     // OK: (w1 + w2) expands first; the result selects again
int i = 1 + 2;                            // never a macro: needs a class or enumeration operand
consteval operator++(W, int) = inc;       // w1++ : receiver 'w1', args empty
struct F { }; consteval operator()(F, int) = call_impl;   // f(1, 2): receiver 'f', args '1, 2'
struct Bl { bool v; }; consteval operator||(Bl, Bl) = or_impl;   // operands are tokens: can short-circuit
template <class... T> auto sum(T... t) { return (t + ...); }      // each fold step selects separately
// Available for unary, binary, compound assignment, [], postfix ++/--, comma and (); not for -> and ->*.
```

### 3.4 Macros in templates

Every macro call in a template waits for the instantiation, dependent or not. In a function body, the statement
containing the call and everything after it up to the `}` of the innermost enclosing block waits with it.

```cpp
struct Pt { int v; };
consteval seq declv(seq r, seq a) { return ^^{ int \(a) = (\(r)).v; }; }
template <class T> int g(T t) {
  int before = undeclared;         // error at the definition: this part is ordinary template code
  t.declv!(k);                     // from here to the closing } waits
  return k + anything_here;        // checked only when instantiated
}
template <class T> int h(T t) { if (t.v) { t.declv!(k); return k; } return 0; }   // only the inner block waits
template <class T> int never(T t) { t.declv!(k); return oops oops; }   // OK while never instantiated

int gg(long) { return 1; }
consteval seq callg(seq, seq a) { return ^^{ gg(\(a)) }; }
template <class T> int u(T) { return callg!(1); }
int gg(int) { return 2; }
int r1 = u(0);                     // OK: 1. Waiting code sees namespace-scope names as of the template definition
namespace AD { struct X { }; }
consteval seq callh(seq, seq a) { return ^^{ h2(\(a)) }; }
template <class T> int v(T t) { return callh!(t); }
namespace AD { int h2(X) { return 3; } }
int r2 = v(AD::X{});               // OK: 3. ADL at the point of instantiation is not limited

template <class T> int w(T t) { return late_macro!(t); }
consteval seq late_macro(seq, seq) { return ^^{ 0 }; }
int r3 = w(1);                     // error: the macro was not declared at the template definition

template <class T> int m1(T x) { return sz<T>!() + [: pick<T>() :]!(x) + T::mac!(x); }   // OK: all wait
template <class T> void cl(T t) { { t.cb_r!(); int after; }   // OK: an expansion may close blocks of the
                                                              //   waiting part; not the function itself
auto lam = [](auto t) { return t.len!(); };                   // generic lambda: waits too
```

A waiting call in a signature (`auto f(T t) -> decltype(m!(t))`) mangles from the call as written, the same in
every translation unit and in both compilers.

### 3.5 Macros and modules, preprocessor

```cpp
export consteval seq pub(seq, seq);      // importers can call pub!() after the import
consteval seq priv(seq, seq);            // not exported: importers cannot
// In the importer, waiting code of an imported template sees names as of the template's definition in the module.
#define CALL twice!(2)
int pp = CALL;                           // OK: the preprocessor runs first, then twice!(2) expands
// Tokens a macro returns are never preprocessed again.
```

## 4. Native compile-time code

```cpp
// text interface; compiled with -fnative-macro-lib=./libmacros.so
extern "C" std::meta::native_result make_getters(const char* text);
struct P { int x, y;
  consteval { queue_injection(native_call(^^make_getters, ^^{ x y })); } };   // OK: the returned text is lexed and injected
constexpr auto e1 = native_call(^^make_getters, ^^{ a } + ^^{ b });   // error: the argument must be one stretch of source
// {true, text} -> tokens of text;  {false, msg} -> std::meta::exception(msg), catchable.
// No library loaded, or symbol missing: error at the call. Each evaluation calls once; results are not cached.

consteval { require_native_library("mymacros"); }         // OK: libmymacros.so / mymacros.dll in -fnative-macro-path dirs
consteval { require_native_library("/opt/x/libm.so"); }   // OK: absolute path, used as given
consteval { require_native_library("lib/libm.so"); }      // OK: like #include "...": the current file's directory,
                                                          //   then the -fnative-macro-path directories
consteval { require_native_library("nope"); }             // error at the call, listing the directories searched
// In a module interface the requirement is recorded; every importer loads the library, with no option needed.

// native_consteval: the function runs natively at compile time
namespace geo {
  @wire struct shape { std::string name; std::vector<point> pts; };   // crosses the boundary by value
  @native_consteval consteval double area(const shape&);              // OK: no body here
  @native_consteval consteval double bad(const shape&) { return 0; }  // error: has a body
  @native_consteval consteval void* p(int*);                          // error: only arithmetic and wire types
}
static_assert(geo::area(tri) == 6.0);                                 // OK: runs the native geo::area
// native side:  namespace geo { @native_consteval_implementation double area(const shape& s) { ... } }
// Matched by qualified name; overloads by signature; a missing signature is an error listing those provided.

@native_consteval template <class... Args> std::string const_fmt(std::string_view fmt, Args... args);
static_assert(const_fmt("{} {}", 1, 2.5) == "1 2.5");   // OK (Clang: instantiated natively on demand; packs work)
                                                        // GCC: templates not supported
```

`-fnative-source=file.cpp` makes the compiler build and cache the library itself; a native build error is an
error of the translation unit. Native code runs on the host; Linux and Windows hosts only.

## 5. `at_runtime`

```cpp
std::vector<std::string>& registry();
consteval { at_runtime(^^{ registry().push_back("block"); }); }   // OK: runs during this TU's dynamic initialization
int n1 = 0, n2 = 0;
consteval { at_runtime(^^{ ++n1; }, false); at_runtime(^^{ ++n1; }, false); }   // n1 == 1: equal sequence queued once
consteval { at_runtime(^^{ ++n2; }); at_runtime(^^{ ++n2; }); }                 // n2 == 2
constexpr int bad = (at_runtime(^^{ }), 0);       // error: only where side effects are allowed (consteval block,
                                                  //   decorator or hook, macro expansion)
consteval { at_runtime(^^{ later_fn(); }); }
void later_fn();                                  // OK: names are looked up at the end of the translation unit

void f() { int local = 0; static int counter = 0;
  consteval { at_runtime(^^{ ++local; }); }                // error: looked up at namespace scope
  consteval { at_runtime(^^{ ++\(^^counter); }); } }       // OK: a reflection
struct S { static int hits; consteval { at_runtime(^^{ ++S::hits; }); } };   // OK (plain `hits` would not be found)

template <class T> struct Box { consteval { at_runtime(^^{ ++n1; }); } };
Box<int> a; Box<long> b; Box<int> c;              // queued twice: once per specialization
template <class T> void g() { consteval { at_runtime(^^{ ++n1; }); } }
void h() { g<char>(); }                           // queued also when g<char> is instantiated at the end of the TU
```

Lookup namespace: for a consteval block, the namespace enclosing the block; for a decorator, the namespace of the
decorated declaration; for a macro, the namespace of the expansion site. No order is guaranteed between entries or
against other initializers. Each translation unit runs its own entries. An escaping exception calls
`std::terminate`.

## 6. Modules

```cpp
import a.b;
constexpr auto r = reflect_module!(a.b);     // OK
constexpr auto q = reflect_module!(x.y);     // error: not imported by this translation unit
// current_module(): the current module, or the null reflection outside a module unit.

// lib.cppm
export module lib;
int internal_fn();
consteval { add_module_export(^^internal_fn); }     // OK: as if declared `export`; calling it again does nothing
// plain.cpp
consteval { add_module_export(^^f); }               // error (exception): not a module interface unit
```

Importers see the completed class (added members, bases, annotations); exported macros, token-sequence constants
and decorators work in importers like any exported entity; a name from an import is visible only after the
import. `reflect_module!` of a header unit is later work.

## 7. Address of a consteval function in a constexpr variable

```cpp
consteval int plus1(int x) { return x + 1; }
struct O { consteval int f() const { return 7; } };
constexpr auto b = plus1;            // OK: b is consteval-only
constexpr auto pm = &O::f;           // OK
static_assert(b(1) == 2 && (O{}.*pm)() == 7);   // OK
int m = b(1);                        // OK: 2, as plus1(1) would be
int k(int i) { return b(i); }        // error: not a constant expression
auto r = b;                          // error: run-time copy
void take(int (*)(int)); void g() { take(b); auto p = &b; }   // error, error
auto bad = plus1;                    // error: only a constexpr variable may hold it
```

## 8. `on_substitution` (new, nothing implemented)

Runs when a specialization is first formed (named, or produced by substitution), before and without instantiating
it. Specializations formed only tentatively (overload resolution, SFINAE) count.

```cpp
template <class T> struct Box { T v; };     // with an on_substitution hook that injects
                                            //   template <> struct std::hash<Box<T>> { ... };
Box<long>* p;                               // the hook runs here for Box<long>; Box<long> is not instantiated
std::unordered_set<Box<int>> s;             // the hook runs when Box<int> is formed, i.e. before
                                            //   std::hash<Box<int>> is looked at: the injected hash is used
template <class T> auto h(T t) -> decltype(std::hash<Box<T>>{}(Box<T>{t}));
void h(...);
auto x = h(1L);                             // the first overload is chosen: the hook ran during the probe
```

In the hook: `^^Box<long>`, `template_of`, `template_arguments_of`, `substitute`, `display_string_of` do not
instantiate; `is_complete_type`, `annotations_of`, `members_of`, `bases_of`, `size_of` do.

## Still to decide

1. **Access-specifier left at the end of injected tokens.** `struct A { consteval { queue_injection(^^{ private:
   int h; }); } int after; };`: is `after` private (today: yes, the specifier carries over) or public (as for
   `replace`, where it does not leak)?
2. **`queue_injection` / `immediate_injection` called from inside a macro.** Allowed? If so, where do the tokens
   go: right after the expansion?
3. **A macro call where a type, base class, template argument or enumerator is expected** (`m!() x;` works as a
   declaration; `std::vector<m!()> v;`, `struct D : m!() { };` are not specified).
4. **`constexpr auto b = plus1; template <auto F> int call() { return F(1); }  call<b>();`** Clang accepts,
   GCC rejects.
5. **GCC's explicit-instantiation path for `@native_consteval` templates**: remove it (templates are Clang-only),
   or keep it?
6. **`on_substitution`**: how it is attached (a decorator result like `on_instantiation`?); that its injection
   takes effect at once, in the middle of the current declaration; what happens for `Box<T>` with `T` still a
   template parameter (proposal: nothing until `T` is known).
