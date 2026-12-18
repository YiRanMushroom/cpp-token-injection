// Stage B: the counter without moc. The meta-object comes from qt_meta.hpp:
// decorators and reflection.
#pragma once

#include <QObject>
#include <qt_meta.hpp>

@qt::object
class Counter : public QObject {
public:
    explicit Counter(QObject *parent = nullptr);

    @qt::property int m_value =
        0; // value() / setValue(int) / valueChanged(int)
    @qt::property(limit) int m_max =
        10; // limit() / setLimit(int) / limitChanged(int)

    @qt::slot void increment() {
        setValue(value() + 1);
        stepped(value() - 1, value());
        if (value() == limit())
            overflowed();
    }

    @qt::signal void overflowed(); // the decorator gives it its body
    @qt::signal void
    stepped(int, int); // unnamed parameters: passed on by reflection
};
