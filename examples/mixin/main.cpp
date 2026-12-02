// A Mixin-style patch of std::vector<T>: log_vec<T> is std::vector<T> with
// the changes described by vector_mixin<T>.
#include "mixin.hpp"

#include <cstddef>
#include <format>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

template <class T>
@mixin::mixin_class
class vector_mixin {
  // The markers are written as decorators, @marker; on a member of a class
  // template a decorator runs for each instantiation, on the instantiated
  // member. Annotations, [[=marker]], work too: the decorator only adds the
  // same annotation (see broken_mixin below).

public:
  // @Accessor: a getter for a member std::vector does not expose.
  @mixin::accessor{ .target = "_M_impl._M_end_of_storage" }
  T* storage_end() const;

  // @Invoker: a private static member function of std::vector.
  @mixin::accessor{ .target = "_S_use_relocate" }
  static bool uses_relocate();

private:
  // @Shadow: `first` and `last` in the bodies below mean these members of
  // the target.
  @mixin::shadow{ .target = "_M_impl._M_start" }  T* first;
  @mixin::shadow{ .target = "_M_impl._M_finish" } T* last;

  // @Inject(at = RETURN) into the named functions.
  @mixin::inject{ .predicate = mixin::named{"push_back", "emplace_back", "pop_back", "clear"},
                    .at = mixin::at::tail }
  void log_call(std::string_view fn) const {
    std::println("  [log] {} -> size {}", fn, last - first);
  }

  // @Inject(at = HEAD) with a predicate written as a lambda.
  @mixin::inject{ .predicate = [](std::meta::info f) consteval {
                      return mixin::name_of(f) == "operator[]" && !is_const(f);
                    },
                    .at = mixin::at::front }
  void count_subscript() { ++subscripts; }

  // A data member without @Shadow is a new field.
  std::size_t subscripts = 0;

  // @Redirect: vector::at calls _M_range_check(__n); call this instead.
  @mixin::redirect{ .method = "at", .call = "_M_range_check" }
  void check_index(std::size_t n) const {
    if (n >= std::size_t(last - first))
      throw std::out_of_range(std::format("log_vec::at({}) but size is {}", n, last - first));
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
    // T: the body is copied as tokens, so T means the alias's parameter T.
    std::println("  [shrink_to_fit] ignored, capacity stays {} ({} bytes)",
                 storage_end() - first, (storage_end() - first) * sizeof(T));
  }

public:
  // A new public member function.
  std::size_t subscript_count() const { return subscripts; }
};

// The same markers as decorators, on a plain class.
@mixin::mixin_class
class counter_mixin {
  std::size_t modifications = 0;

  @mixin::inject{ .predicate = mixin::named{"push_back", "emplace_back", "pop_back",
                                            "clear", "insert", "resize"} }
  void count() { ++modifications; }

public:
  std::size_t modification_count() const { return modifications; }
};

// Transform the alias template once: log_vec becomes a class template
// derived from std::vector<T>, with the members the mixins describe.
@mixin::with(^^vector_mixin, ^^counter_mixin)
template <class T>
using log_vec = std::vector<T>;

#ifdef MIXIN_SHOW_FAILURE
// Copying a body into another class only works when every name in it means
// the same there. These two bodies name private members of std::vector
// (push_back: _Alloc_traits; reserve, defined outside the class in
// vector.tcc: _Alloc_result, _S_use_relocate). In the derived class they are
// inaccessible, so the patched copies do not compile.
template <class T>
@mixin::mixin_class
class broken_mixin {
  [[=mixin::replace_token{ .function = "push_back",
                           .match = "_M_realloc_append", .with = "this->_M_realloc_append" }]]
  static constexpr bool patch_push_back = true;
  [[=mixin::replace_token{ .function = "reserve", .match = "__n", .with = "(__n * 2)" }]]
  static constexpr bool patch_reserve = true;
};

@mixin::with(^^broken_mixin)
template <class T>
using broken_vec = std::vector<T>;

template class broken_vec<int>;
#endif

int main() {
  log_vec<int> v{1, 2};

  std::println("inject (tail):");
  v.push_back(3);
  v.emplace_back(4);
  v.pop_back();

  std::println("inject (front) + new field:");
  v[0] = 10;
  v[1] += 1;
  std::println("  subscripts: {}", v.subscript_count());

  std::println("accessor:");
  std::println("  capacity via storage_end(): {}", v.storage_end() - v.data());
  std::println("  uses_relocate(): {}", log_vec<int>::uses_relocate());

  std::println("redirect:");
  try {
    v.at(7);
  } catch (const std::out_of_range& e) {
    std::println("  caught: {}", e.what());
  }

  std::println("replace_token:");
  v.resize(1);
  std::println("  size after resize(1): {}", v.size());

  std::println("overwrite:");
  v.shrink_to_fit();

  std::println("second mixin (decorators):");
  std::println("  modifications: {}", v.modification_count());

  std::println("another T (members generated per instantiation):");
  log_vec<std::string> words{"a"};
  words.emplace_back("b");

  std::println("not a real Mixin: through std::vector<int>& the patch is bypassed:");
  std::vector<int>& plain = v;
  plain.push_back(99);
  plain.resize(1);
  std::println("  size {}, modifications still {}", v.size(), v.modification_count());
}
