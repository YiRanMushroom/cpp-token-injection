# Mixin for C++: a showcase

A small imitation of [SpongePowered Mixin](https://github.com/SpongePowered/Mixin),
the bytecode patching system Minecraft mods use, built with the project's
experimental GCC: decorators, `std::meta::annotate`, token sequences, token
reflections (`function_body_of`, `body_tokens_of`) and declaration cloning
(`declaration_of`, `forwarding_call_for`).

- `mixin.hpp`: the library (markers, the `mixin::with` decorator, the generator)
- `main.cpp`: the demo, a mixin for `std::vector<T>`
- `build.sh`: build and run (`GCC_BUILD=/path/to/build ./build.sh`, default `/opt/p3294/build`)

## What it looks like

```cpp
template <class T>
@mixin::mixin_class
class vector_mixin {
public:
  [[=mixin::accessor{ .target = "_M_impl._M_end_of_storage" }]]
  T* storage_end() const;                       // @Accessor

  [[=mixin::accessor{ .target = "_S_use_relocate" }]]
  static bool uses_relocate();                  // @Invoker (a private function)

private:
  [[=mixin::shadow{ .target = "_M_impl._M_start" }]]  T* first;   // @Shadow
  [[=mixin::shadow{ .target = "_M_impl._M_finish" }]] T* last;

  [[=mixin::inject{ .predicate = mixin::named{"push_back", "emplace_back", "pop_back", "clear"},
                    .at = mixin::at::tail }]]
  void log_call(std::string_view fn) const {    // @Inject(at = RETURN)
    std::println("  [log] {} -> size {}", fn, last - first);
  }

  [[=mixin::redirect{ .method = "at", .call = "_M_range_check" }]]
  void check_index(std::size_t n) const { ... } // @Redirect

  [[=mixin::replace_token{ .function = "resize",
      .match = "_M_erase_at_end(this->_M_impl._M_start + __new_size)",
      .with  = "std::println(\"  [resize] refusing to shrink to {}\", __new_size)" }]]
  static constexpr bool never_shrink = true;

  [[=mixin::overwrite]]
  void shrink_to_fit() { ... }                  // @Overwrite
  ...
};

@mixin::with(^^vector_mixin, ^^counter_mixin)
template <class T>
using log_vec = std::vector<T>;
```

`counter_mixin` is a plain class, so its markers can be written as decorators:

```cpp
@mixin::mixin_class
class counter_mixin {
  std::size_t modifications = 0;               // a new field
  @mixin::inject{ .predicate = mixin::named{"push_back", "emplace_back", "pop_back",
                                            "clear", "insert", "resize"} }
  void count() { ++modifications; }
public:
  std::size_t modification_count() const { return modifications; }
};
```

Output of `./build.sh`:

```
inject (tail):
  [log] push_back -> size 3
  [log] emplace_back -> size 4
  [log] pop_back -> size 3
inject (front) + new field:
  subscripts: 2
accessor:
  capacity via storage_end(): 4
  uses_relocate(): true
redirect:
  caught: log_vec::at(7) but size is 3
replace_token:
  [resize] refusing to shrink to 1
  size after resize(1): 3
overwrite:
  [shrink_to_fit] ignored, capacity stays 4 (16 bytes)
second mixin (decorators):
  modifications: 4
another T (members generated per instantiation):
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
   `mixin::inject<Pred>`, ...). Written as `[[=mixin::accessor{...}]]` the
   struct is the annotation value; written as a decorator
   `@mixin::accessor{...}` its `consteval void operator()(std::meta::info)`
   calls `std::meta::annotate(member, reflect_constant(*this))`, which is
   the same thing. Names inside the target are strings (`mixin::name`, a
   structural fixed-capacity string): the target's names are not in scope in
   the mixin, and many are private. Predicates are callable annotation
   members: a captureless `consteval` lambda, or the struct `mixin::named`.

2. **`mixin::with` transforms the alias template once.** It is written before
   the template-head, so it runs once on the template (after the head it
   would run per instantiation, and an alias template has none). It reads
   the alias with `declaration_tokens_of` and returns

   ```cpp
   template <class T> class log_vec : public std::vector<T> {
     using __mixin_target = std::vector<T>;
   public:
     using __mixin_target::__mixin_target;     // the constructors
     consteval { ::mixin::detail::weave(^^__mixin_target, { ^^vector_mixin<T>, ^^counter_mixin }); }
   };
   ```

3. **`weave` runs per instantiation** (the consteval block of a class
   template is evaluated when `log_vec<int>` is instantiated) and injects the
   members into the class being instantiated with `queue_injection`. It reads
   the mixin's members and annotations with reflection and generates:

   | Marker | Generated member of `log_vec<T>` |
   |---|---|
   | `mixin_class` | nothing; `with` refuses a class without it |
   | `accessor{.target}` | the declared function, defined: `return (*this).[:_M_impl:].[:_M_end_of_storage:];` with each member found by name with unchecked access; a member function at the end of the path is called |
   | `shadow{.target}` | nothing; in the mixin's copied bodies the field's name becomes `((*this).[:_M_impl:].[:_M_finish:])` (token replacement on `body_tokens_of`) |
   | `inject{.predicate, .at}` | for each public member function (or template) of the target the predicate accepts: a clone of its declaration (`declaration_of`) that calls the handler first (`front`) or on the way out (`tail`) and forwards to the target (`forwarding_call_for`) |
   | `redirect{.method, .call}` | a copy of the target function's body (`body_tokens_of(function_body_of(f))`) with the identifier `.call` replaced by the handler's name |
   | `replace_token{.function, .match, .with}` | a copy of the target function's body with the tokens of `.match` replaced by those of `.with` (`tokenize`); overloads without a match are left alone |
   | `overwrite` | the mixin function, public, replacing the target's function of the same type |
   | (none) | data members become new fields; member functions are copied, with `@Shadow` names rewritten |

   For every name it regenerates, `weave` also emits
   `using __mixin_target::name;`, so overloads it does not touch stay visible.

What `-DMIXIN_DUMP` prints for `push_back(const T&)`, `at` and `resize`
(formatted; `^^X` in the real output is an entity token, written here as the
type it stands for):

```cpp
constexpr void push_back(const value_type& p0) {
  this->count();                                           // counter_mixin, front
  ::mixin::detail::finally __mixin_tail{[&] { this->log_call("push_back"); }};  // vector_mixin, tail
  { return (static_cast<__mixin_target&>(*this)).push_back(static_cast<decltype(p0)&&>(p0)); }
}
constexpr reference at(size_type p0) {
  [[maybe_unused]] auto&& __n = p0;                        // the copied body uses the original name
  { check_index(__n); return (*this)[__n]; }               // was _M_range_check(__n)
}
constexpr void resize(size_type p0) {
  [[maybe_unused]] auto&& __new_size = p0;
  this->count();
  { if (__new_size > size()) _M_default_append(__new_size - size());
    else if (__new_size < size()) std::println("  [resize] refusing to shrink to {}", __new_size); }
}
```

## What does not work, and why

**Moving a body into another class works only when every name in it means
the same thing there.** `-DMIXIN_SHOW_FAILURE` adds a mixin that patches
`push_back` and `reserve` (`reserve` is defined outside the class, in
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

The same holds for the other copies: `redirect` and `replace_token` work on
`at` and `resize` because their bodies name only public and protected
members and members of the class itself. Wrapping and forwarding
(`inject`) does not copy any body and works for every member, templates
included.

Other limits:

- **Decorators on members of class templates** are not implemented yet
  (`sorry, unimplemented: decorators in a templated entity`), so the template
  mixin uses annotations; the plain `counter_mixin` uses decorators.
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

## Compiler issue found

Splicing a private member *function* (`[: r :]()`, `obj.[: r :]()`) is
access-checked, while splicing a private data member is not; P2996 does not
check access in splice-expressions. `mixin.hpp` calls private functions
through `std::meta::extract` to a function pointer or pointer to member
instead. Repro: `/opt/p3294/scratch/mixin/bug-splice-access-fn.C` (plain
`-freflection`, no project extensions).
