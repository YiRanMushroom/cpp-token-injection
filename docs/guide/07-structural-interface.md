# 7. Class types with private members as template arguments

[spec]: ../../recon/spec/behavior.md

Only structural types can be template arguments, which roughly means all members are public. To let a
class with private members be one, specialize `std::meta::structural_interface`. It maps the class to
a structural value and back. This needs only `-freflection`.

```cpp
class Celsius {
  int tenths_;
public:
  constexpr explicit Celsius(int t) : tenths_(t) {}
  constexpr int tenths() const { return tenths_; }
};

template <> struct std::meta::structural_interface<Celsius> {
  static constexpr int to_structural(const Celsius& c) { return c.tenths(); }
  static constexpr Celsius from_structural(int r) { return Celsius(r); }
};

template <Celsius C> struct Thermostat { static constexpr int t = C.tenths(); };
static_assert(Thermostat<Celsius(215)>::t == 215);
```

- Two arguments are the same when their `to_structural` results are. Normalize there, for example by
  reducing a fraction to lowest terms.
- `to_structural(from_structural(r)) == r` is checked.
- The parameter object exists at run time, so it cannot hold compile-time allocations. A
  `std::string` or `std::vector` interface does not work.
- Provided: `std::string_view` and `std::span<const T>` (by contents), `std::tuple`, and
  `std::meta::access_context`. So a string literal can be an argument:

```cpp
template <std::string_view S> struct Name { static constexpr std::size_t len = S.size(); };
static_assert(Name<"abc">::len == 3);
```

- An argument prints as `Celsius-int{215}` in diagnostics and `__PRETTY_FUNCTION__`. Add a static
  `consteval std::string display(const Celsius&)` to the specialization to choose the text
  (`Thermostat<21.5C>`). `std::to_string` and `std::format` are not constexpr in the current standard
  libraries, so build the text by hand.

Full rules: spec chapter 16.
