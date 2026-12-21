// A Mixin-style patch of std::vector<T>: log_vec<T> is std::vector<T> with
// the changes described by vector_mixin<T> and counter_mixin.
#include "mixin.hpp"

#include <cstddef>
#include <format>
#include <print>
#include <stdexcept>
#include <string>
#include <vector>

// The functions vector_mixin logs. A macro call in a class template makes the
// rest of the class wait until the class is instantiated, and the bodies
// below are then read with T known (where _M_impl is not dependent any more),
// so the predicate is made here, outside the template.
inline constexpr auto logged =
    mixin::named!{"push_back", "emplace_back", "pop_back", "clear"};

template <class T>
@mixin::mixin_class
class vector_mixin {
  // Every member has one role marker. The markers are written as
  // decorators, @marker; on a member of a class template a decorator runs
  // for each instantiation, on the instantiated member. Annotations,
  // [[=marker]], work too: the decorator only adds the same annotation.

public:
  // @Accessor: a getter for a member std::vector does not expose.
  @mixin::accessor{ .target = "_M_impl._M_end_of_storage" }
  T *storage_end() const;

  // @Invoker: a private static member function of std::vector.
  @mixin::accessor{ .target = "_S_use_relocate" }
  static bool uses_relocate();

private:
  // @Shadow: the target's member of the same name. The bodies below use
  // `_M_impl` as it is; copied into log_vec<T>, which derives from
  // std::vector<T>, the name finds the base's member through the
  // using-declaration the generator adds for it. The type only keeps
  // the bodies dependent here (std::vector<T>::_M_impl cannot be named from
  // outside a derived class).
  @mixin::shadow mixin::unknown<T> _M_impl;

  // @Inject(at = RETURN) into the named functions, with a handler template:
  // `target` (the parameter must have this name) is the reflection of the
  // target function being called. The decorator before the template-head runs
  // once per specialization of vector_mixin, on that specialization's member
  // template, and records the handler on the specialization.
  @mixin::inject{ .predicate = logged, .at = mixin::at::tail }
  template <std::meta::info target>
  void log_call() const {
    // target is the reflection of the vector member function being wrapped.
    std::println("  [log] {} -> size {}", std::meta::identifier_of(target),
                 _M_impl._M_finish - _M_impl._M_start);
  }

  // @Inject(at = HEAD) with a plain handler and a predicate written as a
  // lambda.
  @mixin::inject{ .predicate = [](std::meta::info f) consteval {
                    return mixin::name_of(f) == "operator[]" && !is_const(f);
                  },
                  .at = mixin::at::front }
  void count_subscript() {
    ++subscripts;
  }

  // @Unique: a new field.
  @mixin::unique std::size_t subscripts = 0;

  // @Redirect: vector::at calls _M_range_check(__n); call this instead.
  @mixin::redirect{ .method = "at", .call = "_M_range_check" }
  void check_index(std::size_t n) const {
    std::size_t size = _M_impl._M_finish - _M_impl._M_start;
    if (n >= size)
      throw std::out_of_range(
          std::format("log_vec::at({}) but size is {}", n, size));
  }

  // Token replacement in vector::resize: shrinking does nothing.
  @mixin::replace_token{
    .function = "resize",
    .match = "_M_erase_at_end(this->_M_impl._M_start + __new_size)",
    .with = "std::println(\"  [resize] refusing to shrink to {}\", __new_size)" }
  static constexpr bool never_shrink = true;

  // @Overwrite.
  @mixin::overwrite
  void shrink_to_fit() {
    // T: the body is copied as tokens, so T means log_vec's parameter T.
    std::size_t capacity = storage_end() - _M_impl._M_start;
    std::println("  [shrink_to_fit] ignored, capacity stays {} ({} bytes)",
                 capacity, capacity * sizeof(T));
  }

public:
  // @Unique: a new public member function.
  @mixin::unique std::size_t subscript_count() const { return subscripts; }
};

// A plain class as a second mixin.
@mixin::mixin_class
class counter_mixin {
  @mixin::unique std::size_t modifications = 0;

  // @Inject(at = HEAD) with a handler template: `target` is the reflection
  // of the target function being called. The decorator before the
  // template-head applies to the template.
  @mixin::inject{ .predicate = mixin::named!{"push_back", "emplace_back", "pop_back",
                                             "clear", "insert", "resize"} }
  template <std::meta::info target>
  void count() {
    std::println("  [count] {} is modification #{}", identifier_of(target),
                 ++modifications);
  }

public:
  @mixin::unique std::size_t modification_count() const {
    return modifications;
  }
};

// log_vec<T> is std::vector<T> with the members the mixins describe: the
// decorator runs on each specialization (it is written after the
// template-head) and generates them; the mixin template gets the same T.
template <class T>
@mixin::with(^^vector_mixin, ^^counter_mixin)
class log_vec : public std::vector<T> {};

#ifdef MIXIN_SHOW_FAILURE
// Copying a body into another class only works when every name in it means
// the same there. These two bodies name private members of std::vector
// (push_back: _Alloc_traits; reserve, defined outside the class in
// vector.tcc: _Alloc_result, _S_use_relocate). In the derived class they are
// inaccessible, so the patched copies do not compile.
template <class T>
@mixin::mixin_class
class broken_mixin {
  @mixin::replace_token{ .function = "push_back",
                         .match = "_M_realloc_append", .with = "this->_M_realloc_append" }
  static constexpr bool patch_push_back = true;
  @mixin::replace_token{ .function = "reserve", .match = "__n", .with = "(__n * 2)" }
  static constexpr bool patch_reserve = true;
};

template <class T>
@mixin::with(^^broken_mixin)
class broken_vec : public std::vector<T> {};

template class broken_vec<int>;
#endif

int main() {
  log_vec<int> v{1, 2};

  std::println("inject (count: front, template handler; log: tail):");
  v.push_back(3);
  v.emplace_back(4);
  v.pop_back();

  std::println("inject (front) + unique field:");
  v[0] = 10;
  v[1] += 1;
  std::println("  subscripts: {}", v.subscript_count());

  std::println("accessor:");
  std::println("  capacity via storage_end(): {}", v.storage_end() - v.data());
  std::println("  uses_relocate(): {}", log_vec<int>::uses_relocate());

  std::println("redirect:");
  try {
    (void)v.at(7);
  } catch (const std::out_of_range &e) {
    std::println("  caught: {}", e.what());
  }

  std::println("replace_token:");
  v.resize(1);
  std::println("  size after resize(1): {}", v.size());

  std::println("overwrite:");
  v.shrink_to_fit();

  std::println("second mixin:");
  std::println("  modifications: {}", v.modification_count());

  std::println("another T (members generated per instantiation):");
  log_vec<std::string> words{"a"};
  words.emplace_back("b");

  std::println(
      "not a real Mixin: through std::vector<int>& the patch is bypassed:");
  std::vector<int> &plain = v;
  plain.push_back(99);
  plain.resize(1);
  std::println("  size {}, modifications still {}", v.size(),
               v.modification_count());
}
