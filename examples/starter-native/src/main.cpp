// The program: cfg::load (src/cfg.cppm) runs natively at compile time and
// reads config.txt; each line becomes a constant.
#include <gtl/native>
#include <meta>
#include <print>
#include <format>
import cfg;

import fmt;

using namespace std::meta;

// One constant per line of config.txt (CONFIG_FILE comes from CMakeLists.txt).
consteval {
    for (const auto &[name, value] : cfg::load(CONFIG_FILE))
        queue_injection(
            ^^{ constexpr int \(id(name)) = \(reflect_constant(value)); });
}

static_assert(port == 8080);

template <typename T> struct std::meta::translate_wire<const T &> {
    using type = T;
};

int main() {
    constexpr auto msg = std::define_static_string(std::string_view(
        fmt!("max_users={} port={} retries={}", max_users, port, retries)));
    std::println("{}", msg);
}
