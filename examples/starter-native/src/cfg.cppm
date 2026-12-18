// The module cfg in two versions (spec 4.5). The program imports its target
// version; the compiler builds its native version for the machine that
// compiles and runs it when the program calls cfg::load at compile time.
// The native version is ordinary code, so it can do what the constant
// evaluator cannot, such as reading a file.
native target module;
#include <gtl/native>
#include <fstream>
#include <string>
#include <utility>
#include <vector>
export native target module cfg;

namespace cfg {

// The name = value lines of a file; # starts a comment.
// @gtl::native_eval writes both versions from this one function: in the
// native version the function as written, in the target version a consteval
// function of the same name whose calls run the native one.
@gtl::native_eval
export std::vector<std::pair<std::string, int>> load(std::string path) {
    std::vector<std::pair<std::string, int>> entries;
    std::ifstream in(path);
    for (std::string line; std::getline(in, line);) {
        line = line.substr(0, line.find('#'));
        auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        auto trim = [](std::string s) {
            s.erase(0, s.find_first_not_of(" \t\r"));
            s.erase(s.find_last_not_of(" \t\r") + 1);
            return s;
        };
        entries.emplace_back(trim(line.substr(0, eq)),
                             std::stoi(line.substr(eq + 1)));
    }
    return entries;
}

} // namespace cfg
