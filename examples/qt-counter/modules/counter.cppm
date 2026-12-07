// The counter of decorators/counter.h as a module that imports qt_meta.
module;
// Qt is not exported by qt_meta (see qt_meta.cppm): the class needs QObject,
// and the meta-object code @qt::object generates names QtMocHelpers.
#include <QtCore/qobject.h>
#include <QtCore/qtmochelpers.h>

export module counter;
import qt_meta;

@qt::object
export class Counter : public QObject {
public:
  explicit Counter(QObject *parent = nullptr) : QObject(parent) {}

  @qt::property int m_value = 0;        // value() / setValue(int) / valueChanged(int)
  @qt::property(limit) int m_max = 10;  // limit() / setLimit(int) / limitChanged(int)

  @qt::slot void increment() {
    setValue(value() + 1);
    stepped(value() - 1, value());
    if (value() == limit())
      overflowed();
  }

  @qt::signal void overflowed();        // the decorator gives it its body
  @qt::signal void stepped(int, int);   // unnamed parameters: passed on by reflection
};
