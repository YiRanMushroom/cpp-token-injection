// The native code: an ordinary module, compiled for the machine that compiles
// and loaded by the compiler. Its functions are ordinary code, so they can do
// what the constant evaluator cannot, such as reading a file.
module;
#include <meta>
#include <fstream>
#include <string>
#include <utility>
#include <vector>
export module cfg;

export namespace cfg {

// The name = value lines of a file; # starts a comment.
@std::meta::native_consteval_implementation
std::vector<std::pair<std::string, int>> load(std::string path) {
  std::vector<std::pair<std::string, int>> entries;
  std::ifstream in(path);
  for (std::string line; std::getline(in, line);) {
    line = line.substr(0, line.find('#'));
    auto eq = line.find('=');
    if (eq == std::string::npos) continue;
    auto trim = [](std::string s) {
      s.erase(0, s.find_first_not_of(" \t\r"));
      s.erase(s.find_last_not_of(" \t\r") + 1);
      return s;
    };
    entries.emplace_back(trim(line.substr(0, eq)), std::stoi(line.substr(eq + 1)));
  }
  return entries;
}

} // namespace cfg
