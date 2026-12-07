// The types that cross between the program and the native code: the
// description of a class (what moc would read from its declaration) and the
// tables of a meta-object (what moc, qt_meta.hpp or QMetaObjectBuilder write).
#pragma once

#include <meta>
#include <string>
#include <vector>

consteval std::meta::decorator_result qtx_wire(std::meta::info c) {
  return std::meta::wire_as(c, "");
}

namespace qtx {
@qtx_wire struct method {
  int kind = 0;                          // 0 signal, 1 slot, 2 invokable method
  std::string name;
  std::string return_type;               // as declared, e.g. "void", "QString"
  std::vector<std::string> param_types;  // as declared, e.g. "const QString &"
  std::vector<std::string> param_names;  // "" for an unnamed parameter
  int access = 2;                        // 0 private, 1 protected, 2 public
  bool is_const = false;
};

@qtx_wire struct property {
  std::string name;
  std::string type;          // as declared
  std::string notify;        // the notify signal's name, or ""
  bool readable = true, writable = false, resettable = false;
  bool std_cpp_set = false;  // the setter is set<Name>
  bool designable = true, scriptable = true, stored = true, user = false;
  bool constant = false, final_ = false, required = false, bindable = false;
  bool enum_or_flag = false; // the type is a registered enum or flags
};

@qtx_wire struct enumerator {
  std::string name;
  std::string alias;         // the enum's name when name is the flags' name
  bool is_flag = false, is_scoped = false;
  std::vector<std::string> keys;
  std::vector<int> values;
};

@qtx_wire struct description {
  std::string class_name;
  std::string super_class;   // informational: the tables do not hold it
  std::vector<method> methods;          // in the meta-object's order
  std::vector<property> properties;
  std::vector<enumerator> enumerators;
};

@qtx_wire struct tables {
  std::vector<unsigned> data;            // QMetaObject::d.data
  std::vector<std::string> strings;      // the string table, in order
};
} // namespace qtx
