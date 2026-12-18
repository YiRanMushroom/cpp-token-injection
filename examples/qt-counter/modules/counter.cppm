// The counter of decorators/counter.h as a module that imports qt_meta.
module;
// Qt is not exported by qt_meta (see qt_meta.cppm): the class needs QObject,
// and the meta-object code @qt::object generates names QtMocHelpers. What a
// forwarding macro (qt::debug!, qt::declare_metatype!, ...) gives is parsed
// here too, so the headers whose names it uses are included here: qdebug.h
// for QDebug, qmetatype.h for QMetaTypeId.
#include <QtCore/qdebug.h>
#include <QtCore/qmetatype.h>
#include <QtCore/qobject.h>
#include <QtCore/qtmochelpers.h>

export module counter;
import qt_meta;

// A value type registered with Qt's meta-type system: Q_DECLARE_METATYPE,
// through qt_meta, with the argument written here.
export struct Step {
    int from = 0, to = 0;
};
qt::declare_metatype!(Step)

    // Q_DISABLE_COPY through qt_meta, in a class of this module.
    export class Tally {
qt::disable_copy!(Tally) public : Tally() = default;
    int count = 0;
};

@qt::object
export class Counter : public QObject {
public:
    explicit Counter(QObject *parent = nullptr) : QObject(parent) {}

    @qt::property int m_value =
        0; // value() / setValue(int) / valueChanged(int)
    @qt::property(limit) int m_max =
        10; // limit() / setLimit(int) / limitChanged(int)

    @qt::slot void increment() {
        qt::check!(value() <= limit()); // Q_ASSERT: this file and line on
                                        // failure
        setValue(value() + 1);
        stepped(value() - 1, value());
        if (value() == limit())
            overflowed();
    }

    // qDebug() << ...: the message context has this file and line (49, checked
    // by main.cpp).
    @qt::slot void report() { qt::debug!("value" << value()); }

    @qt::signal void overflowed(); // the decorator gives it its body
    @qt::signal void
    stepped(int, int); // unnamed parameters: passed on by reflection
};
