// A class template that is a QObject: each specialization (History<int>,
// History<QString>) has its own meta-object, named "History<int>" and so on.
#pragma once

#include <QObject>
#include <QList>
#include <qt_meta.hpp>

@qt::object
template <class T>
class History : public QObject {
public:
  explicit History(QObject *parent = nullptr) : QObject(parent) {}

  @qt::property int m_limit = 5;           // limit() / setLimit(int) / limitChanged(int)

  @qt::slot void record(T value) {
    items.append(value);
    while (items.size() > m_limit)
      items.removeFirst();
    recorded(value);
  }
  @qt::slot void clear() { items.clear(); }
  @qt::signal void recorded(T value);

  QList<T> items;
};
