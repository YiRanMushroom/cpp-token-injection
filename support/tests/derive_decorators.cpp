// @gtl::hashable and @gtl::formattable on a class and after the template-head (-fmetaclass).

#include <token_injection.hpp>

#include <cstdio>
#include <format>
#include <string>
#include <unordered_set>

@gtl::hashable @gtl::formattable struct P {
    int x;
    std::string name;
    bool operator==(const P &) const = default;
};

template<class T>
@gtl::hashable @gtl::formattable struct Box {
    T v;
    bool operator==(const Box &) const = default;
};

static_assert(gtl::has_annotation<P, gtl::hash_tag> && gtl::has_annotation<P, gtl::format_tag>);
static_assert(gtl::has_annotation<Box<int>, gtl::hash_tag>);

int main() {
    std::unordered_set<P> set{{1, "a"}, {2, "b"}, {1, "a"}};
    std::unordered_set<Box<P>> boxes{{{1, "a"}}, {{1, "a"}}};
    std::string text = std::format("{} {}", P{1, "a"}, Box<int>{7});
    std::printf("%zu %zu %s\n", set.size(), boxes.size(), text.c_str());
    return !(set.size() == 2 && boxes.size() == 1 && text == "P{x: 1, name: a} Box<int>{v: 7}");
}
