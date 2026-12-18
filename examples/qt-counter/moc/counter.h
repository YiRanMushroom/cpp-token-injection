// Stage A: the counter with Qt's own moc.
#pragma once

#include <QObject>

class Counter : public QObject {
    Q_OBJECT
    Q_PROPERTY(int value READ value NOTIFY valueChanged)

public:
    using QObject::QObject;
    int value() const { return value_; }

public slots:
    void increment() { emit valueChanged(++value_); }

signals:
    void valueChanged(int value);

private:
    int value_ = 0;
};
