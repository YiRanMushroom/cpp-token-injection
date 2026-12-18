// Stage B (no moc). A window with a label and a button; the button increments a
// Counter, whose valueChanged signal updates the label. With --selftest the
// program clicks the button three times, checks that the label reads "3",
// prints OK and exits 0 (offscreen platform: no window is shown).
#include "counter.h"

#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdio>
#include <cstring>

Counter::Counter(QObject *parent) : QObject(parent) {}

int main(int argc, char **argv) {
    bool SelfTest = false;
    for (int I = 1; I < argc; ++I)
        SelfTest |= std::strcmp(argv[I], "--selftest") == 0;
    if (SelfTest && !qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QApplication App(argc, argv);
    QWidget Window;
    Window.setWindowTitle("Counter");
    auto *Layout = new QVBoxLayout(&Window);
    auto *Label = new QLabel("0");
    auto *Button = new QPushButton("Increment");
    Layout->addWidget(Label);
    Layout->addWidget(Button);

    Counter C;
    QObject::connect(Button, &QPushButton::clicked, &C, &Counter::increment);
    QObject::connect(&C, &Counter::valueChanged, Label,
                     [Label](int V) { Label->setNum(V); });

    if (SelfTest) {
        int Steps = 0, LastTo = -1;
        QObject::connect(&C, &Counter::stepped, [&](int From, int To) {
            Steps += From + 1 == To;
            LastTo = To;
        });
        for (int I = 0; I < 3; ++I)
            Button->click();
        // The meta-object generated from the class.
        const QMetaObject *MO = C.metaObject();
        bool MetaOk = std::strcmp(MO->className(), "Counter") == 0 &&
                      MO->superClass() == &QObject::staticMetaObject &&
                      MO->indexOfSignal("valueChanged(int)") >= 0 &&
                      MO->indexOfSignal("overflowed()") >= 0 &&
                      MO->indexOfSignal("stepped(int,int)") >= 0 &&
                      MO->indexOfSlot("increment()") >= 0 &&
                      MO->indexOfProperty("value") >= 0 &&
                      MO->indexOfProperty("limit") >= 0 &&
                      C.inherits("QObject") &&
                      qobject_cast<Counter *>(&C) == &C;
        // Through the meta-object: a property write and a queued-by-name call.
        C.setProperty("limit", 5);
        bool PropOk = C.limit() == 5 && C.property("value").toInt() == 3;
        QMetaObject::invokeMethod(&C, "increment");
        bool InvokeOk =
            C.value() == 4 && Label->text() == "4" && Steps == 4 && LastTo == 4;
        if (MetaOk && PropOk && InvokeOk)
            C.setValue(3);
        bool Ok = MetaOk && PropOk && InvokeOk && Label->text() == "3" &&
                  C.value() == 3;
        if (!Ok)
            std::printf("meta %d prop %d invoke %d\n", MetaOk, PropOk,
                        InvokeOk);
        std::printf("%s (label \"%s\")\n", Ok ? "OK" : "FAIL",
                    Label->text().toUtf8().constData());
        return Ok ? 0 : 1;
    }
    Window.resize(240, 100);
    Window.show();
    return App.exec();
}
