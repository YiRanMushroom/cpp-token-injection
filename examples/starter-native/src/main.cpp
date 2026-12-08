// The program: cfg::load (src/cfg.cppm) runs natively at compile time and
// reads config.txt; each line becomes a constant.
#include <meta>
#include <print>
import cfg;

using namespace std::meta;

// One constant per line of config.txt (CONFIG_FILE comes from CMakeLists.txt).
consteval {
  for (const auto &[name, value] : cfg::load(CONFIG_FILE))
    queue_injection(^^{ constexpr int \(id(name)) = \(reflect_constant(value)); });
}

static_assert(port == 8080);

int main() {
  std::println("max_users={} port={} retries={}", max_users, port, retries);
}
