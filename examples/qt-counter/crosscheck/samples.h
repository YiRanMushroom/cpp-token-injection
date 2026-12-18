// Classes for the cross-check that use more of qt_meta.hpp than the counter:
// non-built-in and reference parameter types, return values, const and
// non-public slots, unnamed parameters, a property of a class type, a class
// derived from another @qt::object class.
#pragma once

#include <QObject>
#include <QString>
#include <qt_meta.hpp>

@qt::object
class Sample : public QObject {
public:
    explicit Sample(QObject *parent = nullptr) : QObject(parent) {}

    @qt::property QString m_title;
    @qt::property(ratio) double m_r = 0;

    @qt::signal void renamed(const QString &from, const QString &to);
    @qt::signal void cleared();
    @qt::signal void moved(int, qint64 distance);

    @qt::slot void rename(const QString &to) {
        QString from = title();
        setTitle(to);
        renamed(from, to);
    }
    @qt::slot int twice(int x) const { return 2 * x; }
    @qt::slot QString describe() const { return title(); }

protected:
    @qt::slot void reset() { setTitle(QString()); }

private:
    @qt::slot void hidden(bool on, unsigned char) { (void)on; }
};

@qt::object
class Derived : public Sample {
public:
    explicit Derived(QObject *parent = nullptr) : Sample(parent) {}
    @qt::property bool m_enabled = false;
    @qt::signal void activated(Derived *by);
    @qt::slot void activate() { activated(this); }
};

// A third level of the chain.
@qt::object
class Leaf : public Derived {
public:
    explicit Leaf(QObject *parent = nullptr) : Derived(parent) {}
    @qt::property int m_depth = 3;
    @qt::signal void reached(int depth);
    @qt::slot void reach() { reached(depth()); }
};

// Enums: a scoped enum (Q_ENUM) and an unscoped flag enum (Q_FLAG), both as
// property types, with values that are not 0, 1, 2...
@qt::object
class Panel : public QObject {
public:
    @qt::enumeration enum class Mode { Idle = 0, Busy = 3, Broken = -1 };
    @qt::flags enum Edge { Top = 1, Bottom = 2, Left = 4, Right = 8 };

    explicit Panel(QObject *parent = nullptr) : QObject(parent) {}

    @qt::property Mode m_mode = Mode::Idle;
    @qt::property Edge m_edge = Top;
    @qt::signal void hit(Edge where, Mode then);
    @qt::slot void reset() { setMode(Mode::Idle); }
};

// A class template: one meta-object per specialization, with an enum of its
// own. Its accessors are members of each specialization, so the template's
// code calls them through this->. Box<QString> is first named in main.cpp's
// static_assert.
@qt::object
template <class T>
class Box : public QObject {
public:
    @qt::enumeration enum class Kind { Empty, Full };

    explicit Box(QObject *parent = nullptr) : QObject(parent) {}

    @qt::property T m_value{};
    @qt::property Kind m_kind = Kind::Empty;
    @qt::signal void stored(T value);
    @qt::slot void store(T value) {
        this->setValue(value);
        this->setKind(Kind::Full);
        stored(value);
    }
};

// A class derived from a specialization.
@qt::object
class IntBox : public Box<int> {
public:
    explicit IntBox(QObject *parent = nullptr) : Box<int>(parent) {}
    @qt::property int m_limit = 10;
    @qt::slot void clamp() {
        if (value() > limit())
            setValue(limit());
    }
};
