// The program: cfg::load is a consteval function whose body runs the native
// function of the same name (native/cfg.cppm) inside the compiler.
#include <meta>
#include <print>
#include <string>
#include <utility>
#include <vector>

using namespace std::meta;

namespace cfg {
@std::meta::native_consteval consteval std::vector<std::pair<std::string, int>> load(std::string path);
}

// One constant per line of config.txt (CONFIG_FILE comes from CMakeLists.txt).
consteval {
  for (const auto &[name, value] : cfg::load(CONFIG_FILE))
    queue_injection(^^{ constexpr int \(id(name)) = \(reflect_constant(value)); });
}

static_assert(port == 8080);

int main() {
  std::println("max_users={} port={} retries={}", max_users, port, retries);
}
