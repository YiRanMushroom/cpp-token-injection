// At compile time, Qt (Qt6Core, built with MSVC) builds the meta-object of a
// counter: qtmeta::build runs in the compiler, as native code.
#include "types.hpp"
#include <cstdio>

consteval std::meta::decorator_result nc(std::meta::info f) {
  return std::meta::native_consteval_as(f, "");
}

namespace qtmeta {
@nc consteval tables build(description);
}

constexpr qtmeta::description counter() {
  return {"Counter",
          {"valueChanged(int)"},
          {"increment()"},
          {{"value", "int", "valueChanged(int)"}}};
}

consteval bool check() {
  qtmeta::tables t = qtmeta::build(counter());
  if (t.methods != std::vector<std::string>{"valueChanged(int)", "increment()"})
    return false;
  if (t.properties != std::vector<std::string>{"int value"})
    return false;
  if (t.strings.empty() || t.strings[0] != "Counter")
    return false;
  // The header: revision (moc's output revision), class name (string 0),
  // two methods, one property, one signal; QObject's four methods first.
  return t.data.size() > 14 && t.data[0] >= 12 && t.data[1] == 0 &&
         t.data[4] == 2 && t.data[6] == 1 && t.data[13] == 1 &&
         t.method_offset == 4;
}
static_assert(check());

constexpr std::size_t data_size = qtmeta::build(counter()).data.size();
constexpr unsigned revision = qtmeta::build(counter()).data[0];

int main() {
  std::printf("OK (meta-object built at compile time: revision %u, %zu ints of data)\n",
              revision, data_size);
}
