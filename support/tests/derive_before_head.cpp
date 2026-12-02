// @ti::hashable / @ti::formattable before the template-head of a class template: the decorators run once on the
// template and attach the annotation and the hidden friend to each specialization (needs -fmetaclass).

#include <token_injection.hpp>

#include <cstdio>
#include <format>
#include <string>
#include <unordered_set>

@ti::hashable @ti::formattable template<class T>
struct Box {
    T v;
    bool operator==(const Box &) const = default;
};

static_assert(ti::has_annotation<Box<char>, ti::hash_tag> && ti::has_annotation<Box<char>, ti::format_tag>);

int main() {
    std::unordered_set<Box<int>> ints{{1}, {2}, {1}};
    std::unordered_set<Box<long>> longs{{5}, {5}};
    std::string text = std::format("{}", Box<int>{7});
    std::printf("%zu %zu %s\n", ints.size(), longs.size(), text.c_str());
    return !(ints.size() == 2 && longs.size() == 1 && text == "Box<int>{v: 7}");
}
