// Small reusable helpers for programs built on qt_meta.hpp.
#pragma once

#include <QMetaEnum>
#include <QMetaObject>
#include <QObject>
#include <QString>
#include <QStringList>

#include <cstdio>

namespace helpers {

// The class names of an object's meta-object chain, most derived first:
// "Ring Circle Shape QWidget QObject".
inline QString chain(const QObject *o) {
  QStringList names;
  for (const QMetaObject *m = o->metaObject(); m; m = m->superClass())
    names << QString::fromLatin1(m->className());
  return names.join(' ');
}

// The keys of a Q_ENUM / Q_FLAG enum, through the meta-object it was declared
// in.
template <class E> QStringList keys() {
  QMetaEnum me = QMetaEnum::fromType<E>();
  QStringList r;
  for (int i = 0; i < me.keyCount(); ++i)
    r << QString::fromLatin1(me.key(i));
  return r;
}

// Self-test bookkeeping: each failed check prints one line.
struct Checks {
  int failed = 0;
  void operator()(bool ok, const char *what) {
    if (!ok) {
      ++failed;
      std::printf("FAIL: %s\n", what);
    }
  }
};

} // namespace helpers
