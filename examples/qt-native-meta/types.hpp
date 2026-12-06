// The description of a class and the meta-object tables Qt builds from it:
// the types that cross between the program and the native code.
#include <meta>
#include <string>
#include <vector>

consteval std::meta::decorator_result w(std::meta::info c) {
  return std::meta::wire_as(c, "");
}

namespace qtmeta {
@w struct property {
  std::string name;
  std::string type;
  std::string notify; // the signal's signature, or empty
};
@w struct description {
  std::string class_name;
  std::vector<std::string> signal_list; // signatures, e.g. "valueChanged(int)"
  std::vector<std::string> slot_list;
  std::vector<property> properties;
};
@w struct tables {
  std::vector<unsigned> data;        // QMetaObject::d.data: header and sections
  std::vector<std::string> strings;  // the string table (QMetaObject::d.stringdata)
  std::vector<std::string> methods;  // read back: QMetaMethod::methodSignature
  std::vector<std::string> properties; // read back: "type name"
  int method_offset;                 // the methods of QObject come first
};
} // namespace qtmeta
