// gtl::hash_map and gtl::map (constexpr_containers.hpp) in consteval code and at run time.

#include "constexpr_containers.hpp"

#include <cstdio>
#include <string>
#include <string_view>

struct point {
    int x, y;
    constexpr bool operator==(point const &) const = default;
    constexpr std::size_t hash_code() const { return std::size_t(x) * 31 + std::size_t(y); }
};

namespace geo {
    struct cell { // no member: hash_code(cell) by ADL
        int row;
        constexpr bool operator==(cell const &) const = default;
    };
    constexpr std::size_t hash_code(cell const &c) { return std::size_t(c.row) + 1000; }
}

enum class color { red, green, blue };

// hash_map: insertion order, growth, erase, hash_code() as the default hash
consteval bool hash_map_test() {
    gtl::hash_map<int, int> m;
    for (int i = 0; i < 100; ++i) m[i * 7] = i;           // grows several times
    if (m.size() != 100 || m.at(693) != 99 || m.contains(1)) return false;
    if (m.erase(0) != 1 || m.erase(0) != 0 || m.size() != 99) return false;
    int expect = 1;
    for (auto const &[k, v]: m)                           // insertion order survives erase and rehash
        if (k != expect * 7 || v != expect++) return false;
    m.erase(m.begin(), m.begin() + 49);
    if (m.size() != 50 || m.begin()->first != 50 * 7 || m.find(49 * 7) != m.end()) return false;

    gtl::hash_map<std::string, int> s{{"one", 1}, {"two", 2}};
    auto [it, fresh] = s.try_emplace("two", 20);
    if (fresh || it->second != 2) return false;
    s.insert_or_assign("two", 22);
    s.emplace("three", 3);
    if (s.at("two") != 22 || s.count("three") != 1 || s.begin()->first != "one") return false;
    auto [lo, hi] = s.equal_range("three");
    if (hi - lo != 1 || s.equal_range("four").first != s.end()) return false;
    gtl::hash_map<std::string, int> t{{"three", 3}, {"one", 1}, {"two", 22}};
    if (!(s == t)) return false;                          // order does not matter for ==

    gtl::hash_map<point, std::string_view> p;              // gtl::hash<point> calls hash_code()
    p[{1, 2}] = "a";
    p[{2, 1}] = "b";
    if (p.size() != 2 || p.at({2, 1}) != "b") return false;

    gtl::hash_map<geo::cell, int> g;                       // gtl::hash<geo::cell> calls geo::hash_code by ADL
    for (int i = 0; i < 40; ++i) g[{i}] = i * i;
    if (g.size() != 40 || g.at({39}) != 39 * 39) return false;

    gtl::hash_map<color, int> c{{color::blue, 2}};
    gtl::hash_map<std::string_view, int> sv{{"x", 1}};
    return c[color::blue] == 2 && c.size() == 1 && sv.contains("x");
}
static_assert(hash_map_test());

static_assert(gtl::hash<point>{}(point{1, 2}) == 33);
static_assert(gtl::hash<geo::cell>{}(geo::cell{5}) == 1005);
struct person { // a hash_code() built from the built-in hashes
    std::string name;
    int id;
    constexpr bool operator==(person const &) const = default;
    constexpr std::size_t hash_code() const { return gtl::hash_combine(gtl::hash_code(name), gtl::hash_code(id)); }
};
consteval bool combine_test() {
    gtl::hash_map<person, int> m{{{"ann", 1}, 10}, {{"bob", 2}, 20}};
    return m.at({"bob", 2}) == 20 && !m.contains({"bob", 1}) &&
           gtl::hash_combine(gtl::hash_code(1), gtl::hash_code(2)) != gtl::hash_combine(gtl::hash_code(2), gtl::hash_code(1));
}
static_assert(combine_test());
static_assert(gtl::hash_code("abc") == gtl::hash_code(std::string("abc")));
static_assert(gtl::hash<color>{}(color::green) == gtl::hash_code(color::green));
static_assert(gtl::hash<int>{}(5) == gtl::hash<int>{}(5) && gtl::hash<int>{}(5) != gtl::hash<int>{}(6));

#if defined(__cpp_impl_reflection)
namespace refl {
    struct named { int a, b; };
    using unnamed = decltype([] {});                      // closure type: no stable name
    inline constexpr struct { int z; } anon{};            // unnamed class
    namespace { [[maybe_unused]] int hidden; }
}
consteval bool info_test() {
    gtl::hash_map<std::meta::info, int> m;
    std::meta::info keys[] = {
        ^^int, ^^point, ^^color::red, ^^refl, ^^::, ^^refl::named, ^^refl::named::a, ^^refl::named::b,
        ^^refl::unnamed, ^^decltype(refl::anon), ^^refl::anon, ^^refl::hidden, ^^hash_map_test,
        std::meta::reflect_constant(42), std::meta::reflect_constant(43), std::meta::reflect_constant('*'),
        std::meta::info{},
    };
    int n = 0;
    for (auto r: keys) m[r] = n++;
    m[^^int] += 100;
    n = 0;
    for (auto r: keys)
        if (m.at(r) != (r == ^^int ? 100 : n) || m.find(r)->first != r) return false;
        else ++n;
    return m.size() == std::size(keys) && !m.contains(^^long) && !m.contains(std::meta::reflect_constant(44));
}
static_assert(info_test());
#endif

// map: key order, bounds
consteval bool map_test() {
    gtl::map<int, std::string> m{{5, "five"}, {1, "one"}, {3, "three"}};
    m[4] = "four";
    m.emplace(2, "two");
    m.insert({9, "nine"});
    m.insert_or_assign(3, "THREE");
    if (m.try_emplace(1, "uno").second || m.at(3) != "THREE") return false;
    int prev = 0;
    for (auto const &[k, v]: m)
        if (k <= prev) return false;
        else prev = k;
    if (m.lower_bound(6)->first != 9 || m.upper_bound(4)->first != 5 || m.lower_bound(4)->first != 4) return false;
    if (m.upper_bound(9) != m.end() || m.find(6) != m.end() || !m.contains(2)) return false;
    auto [lo, hi] = m.equal_range(5);
    if (hi - lo != 1 || lo->second != "five") return false;
    if (m.erase(4) != 1 || m.erase(4) != 0) return false;
    m.erase(m.find(1));
    m.erase(m.lower_bound(2), m.lower_bound(5));
    gtl::map<int, std::string> rest{{9, "nine"}, {5, "five"}};
    if (!(m == rest)) return false;

    gtl::map<std::string, int, std::greater<>> g{{"a", 1}, {"c", 3}, {"b", 2}};
    return g.begin()->first == "c" && g.size() == 3;
}
static_assert(map_test());

int main() {
    gtl::hash_map<std::string, int> words;
    for (std::string_view w: {"b", "a", "b", "c", "a", "b"}) ++words[std::string(w)];
    gtl::map<int, std::string> by_count;
    for (auto const &[w, n]: words) by_count[n] += w;
    std::string order;
    for (auto const &[w, n]: words) order += w;
    bool missing_throws = false;
    try {
        (void)words.at("z");
    } catch (std::out_of_range const &) {
        missing_throws = true;
    }
    bool ok = order == "bac" && by_count.size() == 3 && by_count.begin()->second == "c" && by_count.at(3) == "b" &&
              missing_throws;
    std::printf("constexpr containers: order %s, counts %zu, %s\n", order.c_str(), by_count.size(), ok ? "ok" : "FAIL");
    return !ok;
}
