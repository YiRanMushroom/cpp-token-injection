// The module qtmeta in two versions (spec 4.5). The native version is code for
// the MSVC ABI that links Qt6Core: Qt's QMetaObjectBuilder builds a meta-object
// (superclass QObject) from a description, at compile time; its tables come
// back as wire data. The target version, which the program imports, declares
// build.
native target module;
#include "types.hpp"
#ifdef __GCPP_NATIVE__
#include <QtCore/QMetaMethod>
#include <QtCore/QMetaProperty>
#include <QtCore/QObject>
#include <QtCore/private/qmetaobject_p.h>
#include <QtCore/private/qmetaobjectbuilder_p.h>
#include <algorithm>
#include <cstdlib>
#endif
export native target module qtmeta;

// The types of the signature are exported, so that both sides find them.
export namespace qtmeta {
using qtmeta::description;
using qtmeta::property;
using qtmeta::tables;
} // namespace qtmeta

#ifdef __GCPP_NATIVE__
static QByteArray bytes(const std::string &s) {
  return QByteArray(s.data(), qsizetype(s.size()));
}

namespace qtmeta {
@std::meta::native_consteval_implementation
export tables build(description d) {
  QMetaObjectBuilder b;
  b.setClassName(bytes(d.class_name));
  b.setSuperClass(&QObject::staticMetaObject);
  for (const std::string &s : d.signal_list)
    b.addSignal(bytes(s));
  for (const std::string &s : d.slot_list)
    b.addSlot(bytes(s));
  for (const property &p : d.properties) {
    int notifier = -1;
    if (!p.notify.empty())
      notifier = b.indexOfSignal(bytes(p.notify));
    QMetaPropertyBuilder pb =
        b.addProperty(bytes(p.name), bytes(p.type), notifier);
    pb.setReadable(true);
    pb.setWritable(true);
  }
  QMetaObject *mo = b.toMetaObject();

  tables t;
  const auto *h = QMetaObjectPrivate::get(mo);
  int end = int(sizeof(QMetaObjectPrivate) / sizeof(int));
  end =
      std::max(end, h->methodData + h->methodCount *
                                        int(QMetaObjectPrivate::IntsPerMethod));
  end = std::max(end, h->propertyData +
                          h->propertyCount *
                              int(QMetaObjectPrivate::IntsPerProperty));
  end = std::max(end,
                 h->enumeratorData +
                     h->enumeratorCount * int(QMetaObjectPrivate::IntsPerEnum));
  end = std::max(end, h->constructorData +
                          h->constructorCount *
                              int(QMetaObjectPrivate::IntsPerMethod));
  t.data.assign(mo->d.data, mo->d.data + end);
  // The string table: pairs (offset, length), then the characters; the first
  // offset is where the characters start.
  const uint *sd = mo->d.stringdata;
  unsigned count = sd[0] / (2 * sizeof(uint));
  for (unsigned i = 0; i != count; ++i)
    t.strings.emplace_back(reinterpret_cast<const char *>(sd) + sd[2 * i],
                           sd[2 * i + 1]);
  for (int i = mo->methodOffset(); i != mo->methodCount(); ++i)
    t.methods.push_back(mo->method(i).methodSignature().toStdString());
  for (int i = mo->propertyOffset(); i != mo->propertyCount(); ++i)
    t.properties.push_back(std::string(mo->property(i).typeName()) + " " +
                           mo->property(i).name());
  t.method_offset = mo->methodOffset();
  std::free(mo);
  return t;
}
} // namespace qtmeta
#else
namespace qtmeta {
@std::meta::native_consteval export consteval tables build(description);
}
#endif
