// A window with a label and a button; the button increments a Counter, whose
// valueChanged signal updates the label. With --selftest the program clicks
// the button three times, checks that the label reads "3", prints OK and
// exits 0 (offscreen platform: no window is shown).
#include "counter.h"

#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdio>
#include <cstring>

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
        for (int I = 0; I < 3; ++I)
            Button->click();
        bool Ok = Label->text() == "3" && C.value() == 3 &&
                  C.property("value").toInt() == 3;
        std::printf("%s (label \"%s\")\n", Ok ? "OK" : "FAIL",
                    Label->text().toUtf8().constData());
        return Ok ? 0 : 1;
    }
    Window.resize(240, 100);
    Window.show();
    return App.exec();
}
