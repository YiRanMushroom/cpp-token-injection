# Mixin for C++: a showcase

A small imitation of [SpongePowered Mixin](https://github.com/SpongePowered/Mixin),
the bytecode patching system Minecraft mods use, built with the project's
experimental GCC: decorators, `std::meta::annotate`, raw-token macros, token
sequences, token reflections (`function_body_of`, `body_tokens_of`,
`member_specification_tokens_of`) and declaration cloning (`declaration_of`,
`forwarding_call_for`).

- `mixin.hpp`: the library (markers, the `mixin::named!` macro, the `mixin::with` decorator, the generator)
- `main.cpp`: the demo, a mixin for `std::vector<T>`
- `build.sh`: build and run (`GCC_BUILD=/path/to/build ./build.sh`, default `/opt/p3294/build`)

## What it looks like

```cpp
template <class T>
@mixin::mixin_class
class vector_mixin {
public:
  @mixin::accessor{ .target = "_M_impl._M_end_of_storage" }
  T* storage_end() const;                       // @Accessor

  @mixin::accessor{ .target = "_S_use_relocate" }
  static bool uses_relocate();                  // @Invoker (a private function)

private:
  @mixin::shadow mixin::unknown<T> _M_impl;     // @Shadow

  @mixin::inject{ .predicate = mixin::named!{"push_back", "emplace_back", "pop_back", "clear"},
                  .at = mixin::at::tail }
  template <std::meta::info target>             // @Inject(at = RETURN), told the target
  void log_call() const {
    std::println("  [log] {} -> size {}", std::meta::identifier_of(target),
                 _M_impl._M_finish - _M_impl._M_start);
  }

  @mixin::unique std::size_t subscripts = 0;    // @Unique

  @mixin::redirect{ .method = "at", .call = "_M_range_check" }
  void check_index(std::size_t n) const { ... } // @Redirect

  @mixin::replace_token{ .function = "resize",
    .match = "_M_erase_at_end(this->_M_impl._M_start + __new_size)",
    .with  = "std::println(\"  [resize] refusing to shrink to {}\", __new_size)" }
  static constexpr bool never_shrink = true;

  @mixin::overwrite
  void shrink_to_fit() { ... }                  // @Overwrite
  ...
};

@mixin::mixin_class
class counter_mixin {                           // a plain class works too
  @mixin::unique std::size_t modifications = 0;

  @mixin::inject{ .predicate = mixin::named!{"push_back", "emplace_back", "pop_back",
                                             "clear", "insert", "resize"} }
  template <std::meta::info target>             // @Inject(at = HEAD), told the target
  void count() {
    std::println("  [count] {} is modification #{}", identifier_of(target), ++modifications);
  }
public:
  @mixin::unique std::size_t modification_count() const { return modifications; }
};

@mixin::with(^^vector_mixin, ^^counter_mixin)
template <class T>
using log_vec = std::vector<T>;
```

Every member of a mixin has exactly one role marker: `unique`, `shadow`,
`accessor`, `inject` (a handler), `redirect` (a handler), `overwrite`, or it
holds a `replace_token`. An unmarked member is an error ("'x' has no role;
mark it @mixin::unique if it is new"), and so is a member with two roles.

Output of `./build.sh`:

```
inject (count: front, template handler; log: tail):
  [count] push_back is modification #1
  [log] push_back -> size 3
  [count] emplace_back is modification #2
  [log] emplace_back -> size 4
  [count] pop_back is modification #3
  [log] pop_back -> size 3
inject (front) + unique field:
  subscripts: 2
accessor:
  capacity via storage_end(): 4
  uses_relocate(): true
redirect:
  caught: log_vec::at(7) but size is 3
replace_token:
  [count] resize is modification #4
  [resize] refusing to shrink to 1
  size after resize(1): 3
overwrite:
  [shrink_to_fit] ignored, capacity stays 4 (16 bytes)
second mixin:
  modifications: 4
another T (members generated per instantiation):
  [count] emplace_back is modification #1
  [log] emplace_back -> size 2
not a real Mixin: through std::vector<int>& the patch is bypassed:
  size 1, modifications still 4
```

## This is not what Mixin does

Mixin rewrites the bytecode of the target class itself, so **every** user of
the class gets the patched methods. C++ cannot change `std::vector` in place:
a class cannot be reopened, and two definitions of it would break the
one-definition rule.

So `mixin::with` makes a **new** class derived from the target, with members
that wrap and forward to the target's, the transformation the paper calls the
reliable one. The generated members *hide* the target's (they are not
virtual), so:

- calls on a `log_vec<int>` see the patch;
- calls through a `std::vector<int>&` or `std::vector<int>*` that refers to a
  `log_vec<int>`, and every call made inside `std::vector` itself (its
  `push_back(T&&)` calls its own `emplace_back`), bypass it. The last lines of
  the output show this.

## How it works

1. **Markers only annotate.** Each marker is a struct (`mixin::accessor`,
   `mixin::inject<Pred>`, ...) or a constant of one (`mixin::unique`,
   `mixin::shadow`, `mixin::overwrite`). As a decorator, `@mixin::unique`,
   its `consteval void operator()(std::meta::info)` calls
   `std::meta::annotate(member, reflect_constant(*this))`; written as an
   annotation, `[[=mixin::unique]]`, it is the same annotation. Names inside
   the target are strings (`mixin::name`, a structural fixed-capacity
   string): the target's names are not in scope in a marker, and many are
   private.

2. **Predicates** are callable annotation members: a captureless `consteval`
   lambda, or `mixin::named!{"push_back", ...}`, a raw-token macro that takes
   any number of names and expands to such a lambda:
   `[](std::meta::info f) consteval { return false || ::mixin::name_of(f) == "push_back" || ...; }`.

3. **Inject handlers** are a function without parameters, or a function
   template `template <std::meta::info target>` that is called as
   `this->count<^^f>()` for each target function `f` (a reflection cannot be a
   run-time argument, but it can be a template argument; `log_call` prints
   `identifier_of(target)`; `display_string_of(target)` would give the full
   signature, which tells overloads apart but is long). A template cannot be annotated, so `inject`'s decorator, written
   before the template-head, records the handler on the class instead: it
   annotates `parent_of(handler)` with an `inject` value whose `handler`
   member is the template. In a plain class (`counter_mixin`) the decorator
   runs once, at the definition; in a class template (`vector_mixin<T>`) it
   runs once per specialization, on that specialization's member template
   (`vector_mixin<int>::log_call`), so the record is on `vector_mixin<int>`,
   where `weave` looks. The template is copied into `log_vec` as written in
   the class (`member_specification_tokens_of`): P2996 has no query for the
   names of a template's parameters, and the body uses `target`.

4. **`mixin::with` transforms the alias template once.** It is written before
   the template-head, so it runs once on the template (after the head it
   would run per instantiation, and an alias template has none). It reads
   the alias with `declaration_tokens_of` and returns

   ```cpp
   template <class T> class log_vec : public std::vector<T> {
     using __mixin_target = std::vector<T>;
   public:
     using __mixin_target::__mixin_target;     // the constructors
     consteval {
       ::mixin::detail::weave(^^__mixin_target, { ^^vector_mixin<T>, ^^counter_mixin },
                              ::std::meta::access_context::current());
     }
   };
   ```

5. **`weave` runs per instantiation** (the consteval block of a class
   template is evaluated when `log_vec<int>` is instantiated) and injects the
   members into the class being instantiated with `queue_injection`. It reads
   the mixin's members and annotations with reflection and generates:

   | Role | Generated member of `log_vec<T>` |
   |---|---|
   | `mixin_class` (on the class) | nothing; `with` refuses a class without it |
   | `unique` | the field or function, copied; an error if the target already has a member of that name |
   | `shadow` | nothing. The mixin declares a member with the target member's own name (`_M_impl`); its bodies use the name as it is and are copied verbatim, and in a class derived from the target the name finds the target's member. Its type, `mixin::unknown<T>`, only keeps the mixin's bodies dependent (`decltype(std::vector<T>::_M_impl)` is an access error in the mixin, which is not derived from vector). An error if the target's member is not accessible from a derived class (suggests `accessor`) |
   | `accessor{.target}` | the declared function, defined: `return (*this).[:_M_impl:].[:_M_end_of_storage:];`, each member found by name with unchecked access; a member function at the end of the path is called (`[: f :]()`, whatever its access) |
   | `inject{.predicate, .at}` | for each public member function (or template) of the target the predicate accepts: a clone of its declaration (`declaration_of`) that calls the handler first (`front`) or on the way out (`tail`) and forwards to the target (`forwarding_call_for`); the handler is copied once |
   | `redirect{.method, .call}` | the handler, copied; and a copy of the target function's body (`body_tokens_of(function_body_of(f))`) with the identifier `.call` replaced by the handler's name |
   | `replace_token{.function, .match, .with}` | a copy of the target function's body with the tokens of `.match` replaced by those of `.with` (`tokenize`); overloads without a match are left alone |
   | `overwrite` | the mixin function, public, replacing the target's function of the same type |

   The mixin's own function bodies are copied verbatim, never edited. For
   every target name it regenerates, `weave` also emits
   `using __mixin_target::name;`, so overloads it does not touch stay visible.

What `-DMIXIN_DUMP` prints for the handlers, `push_back(const T&)` and `at`,
formatted. In the real output, `^^X` is an entity token; here it is written as
the entity it stands for:

```cpp
private:
template <std::meta::info target> void log_call() const {
  std::println("  [log] {} -> size {}", std::meta::identifier_of(target),
               _M_impl._M_finish - _M_impl._M_start);
}
void __mixin_log_call_0() { this->log_call<^^std::vector<int>::emplace_back>(); }   // see "Compiler issue"
...
template <std::meta::info target> void count() {
  std::println("  [count] {} is modification #{}", identifier_of(target), ++modifications);
}
void __mixin_count_1() { this->count<^^std::vector<int>::emplace_back>(); }
...
public:
constexpr void push_back(const value_type& p0) {
  this->count<^^std::vector<int>::push_back(const value_type&)>();   // counter_mixin, front
  ::mixin::detail::finally __mixin_tail{[&] {                        // vector_mixin, tail
    this->log_call<^^std::vector<int>::push_back(const value_type&)>(); }};
  { return (static_cast<__mixin_target&>(*this)).push_back(static_cast<decltype(p0)&&>(p0)); }
}
constexpr reference at(size_type p0) {
  [[maybe_unused]] auto&& __n = p0;                        // the copied body uses the original name
  { check_index(__n); return (*this)[__n]; }               // was _M_range_check(__n)
}
```

## What does not work, and why

**Moving a body into another class works only when every name in it means
the same thing there.** That is why `shadow` does not edit tokens: a copied
mixin body means what it meant in the mixin because the names it uses are
found the same way in the generated class (members of the target, through
the base class). `redirect` and `replace_token` do edit the target's bodies,
and have the problem in full. `-DMIXIN_SHOW_FAILURE` adds a mixin that
patches `push_back` and `reserve` (`reserve` is defined outside the class, in
`vector.tcc`). Neither copy compiles:

```
stl_vector.h:1463: error: 'std::vector<int>::_Alloc_traits' is private within this context
vector.tcc:74:     error: '__throw_length_error' was not declared in this scope; did you mean 'std::__throw_length_error'?
vector.tcc:78:     error: 'std::vector<int>::_Alloc_result' is private within this context
vector.tcc:80:     error: 'static constexpr bool std::vector<int>::_S_use_relocate()' is private within this context
```

- **Private names.** The body names private members of `std::vector`.
  The copy lives in a derived class, which cannot access them. (Real Mixin
  does not have this problem: the patched code stays in the target class.)
- **Lookup context.** `reserve`'s definition is in `namespace std`, where the
  unqualified `__throw_length_error` is found; the copy at global scope does
  not find it. Tokens carry their spelling, not their meaning.
- **Hygiene.** A token replacement matches spellings, so it also hits a
  local variable or a member of another object that happens to have the
  same name; `redirect` replaces every identifier `.call` in the body.

`redirect` and `replace_token` work on `at` and `resize` because their
bodies name only public and protected members and members of the class
itself. Wrapping and forwarding (`inject`) does not copy any body and works
for every member, templates included.

Other limits:

- **Token sequences are not structural** and cannot be annotation values,
  so `.match` / `.with` are strings, lexed with `std::meta::tokenize` when
  the class is woven.
- **The mixin's bodies are copied as tokens, not substituted.** A `T` in a
  body of `vector_mixin<T>` means the template parameter of the alias named
  `T`, so the mixin's template parameters must have the same names as the
  alias's.
- `redirect` and `replace_token` apply to non-template member functions
  whose definitions are in the translation unit.
- `tail` handlers run when the forwarded call returns, also when it exits
  by an exception (a scope guard); they do not see the return value.

## Compiler issue

`this->count<^^f>()` written in the wrapper of `emplace_back` (a function
template wrapping a member function template defined outside its class)
crashes the compiler (internal compiler error in `retrieve_specialization`).
The generator calls the handler through a non-template function
(`__mixin_log_call_0`, `__mixin_count_1`, ...) for such targets. Repro:
`/opt/p3294/scratch/mixin/bug-ice-member-template-nttp.C` (CASE 5; still
crashes on token-injection dc6917caf7d).
