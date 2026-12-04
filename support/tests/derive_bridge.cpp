// The std::hash / std::formatter bridges of token_injection.hpp with the annotation and the hidden friends
// written by hand (what @gtl::hashable / @gtl::formattable generate). Works without std::meta::annotate.

#include <token_injection.hpp>

#include <cstdio>
#include <format>
#include <string>
#include <unordered_set>

struct [[=gtl::hash_tag{}, =gtl::format_tag{}]] P {
    int x;
    std::string name;
    bool operator==(const P &) const = default;
    friend std::size_t hash(const P &p) {
        return gtl::detail::hash_combine(gtl::detail::hash_value(p.x), gtl::detail::hash_value(p.name));
    }
    friend std::string to_string(const P &p) { return std::format("P{{x: {}, name: {}}}", p.x, p.name); }
};

struct Plain {
    int x;
};

static_assert(gtl::has_annotation<P, gtl::hash_tag> && gtl::has_annotation<P, gtl::format_tag>);
static_assert(!gtl::has_annotation<Plain, gtl::hash_tag> && !gtl::has_annotation<int, gtl::hash_tag>
              && !gtl::has_annotation<int *, gtl::hash_tag>);

int main() {
    std::unordered_set<P> set{{1, "a"}, {2, "b"}, {1, "a"}};
    std::string text = std::format("{} [{:>12}]", P{1, "a"}, P{2, "b"});
    std::printf("%zu %s\n", set.size(), text.c_str());
    return !(set.size() == 2 && std::hash<P>{}({1, "a"}) == std::hash<P>{}({1, "a"})
             && text == "P{x: 1, name: a} [P{x: 2, name: b}]"
             && std::hash<std::string>{}("s") == std::hash<std::string>{}("s"));
}
