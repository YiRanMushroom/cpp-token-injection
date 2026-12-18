// Shapes: a Qt Widgets program whose meta-objects all come from qt_meta.hpp
// (decorators and reflection, no moc), over three translation units. With
// --selftest it drives the window and checks the meta-objects: the
// inheritance chain and qobject_cast, the enum property set by key name,
// queued connections (slot and lambda), and a class template whose
// specializations each have a meta-object. Prints OK and exits 0
// (offscreen platform: no window is shown).
#include "helpers.h"
#include "window.h"

#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QMetaProperty>
#include <QMouseEvent>

#include <cstring>

static int selfTest(Window &w) {
  helpers::Checks check;

  // The chain: Ring <- Circle <- Shape <- QWidget, each its own meta-object.
  Shape *asShape = w.ring;
  QObject *asObject = w.ring;
  check(helpers::chain(w.ring).startsWith("Ring Circle Shape QWidget QObject"),
        "meta-object chain");
  check(qobject_cast<Circle *>(asShape) == w.ring,
        "qobject_cast Shape* -> Circle*");
  check(qobject_cast<Ring *>(asObject) == w.ring,
        "qobject_cast QObject* -> Ring*");
  check(qobject_cast<Ring *>(static_cast<Shape *>(w.circle)) == nullptr,
        "qobject_cast to a sibling fails");
  check(w.ring->inherits("Shape") && w.ring->inherits("QWidget") &&
            !w.circle->inherits("Ring"),
        "inherits");
  check(Ring::staticMetaObject.superClass() == &Circle::staticMetaObject,
        "superclass link");

  // Properties of every level, through the most derived meta-object.
  const QMetaObject *mo = w.ring->metaObject();
  check(mo->indexOfProperty("inner") >= mo->propertyOffset(), "own property");
  check(mo->indexOfProperty("radius") >= 0 && mo->indexOfProperty("title") >= 0,
        "inherited properties");
  w.ring->setProperty("radius", 40.0);
  check(w.ring->radius() == 40.0, "inherited property written by name");

  // The enum: Q_ENUM by reflection.
  QMetaEnum styleEnum = QMetaEnum::fromType<Shape::Style>();
  check(styleEnum.isValid() && styleEnum.isScoped() && !styleEnum.isFlag(),
        "QMetaEnum::fromType");
  check(helpers::keys<Shape::Style>() ==
            QStringList{"Outline", "Filled", "Hatched"},
        "enum keys");
  check(std::strcmp(styleEnum.valueToKey(int(Shape::Style::Hatched)),
                    "Hatched") == 0,
        "valueToKey");
  QMetaProperty style = mo->property(mo->indexOfProperty("style"));
  check(style.isEnumType() && style.enumerator().name() == QByteArray("Style"),
        "enum property");
  w.ring->setProperty(
      "style", "Hatched"); // by key name: Qt converts through the enumerator
  check(w.ring->style() == Shape::Style::Hatched, "enum property set by key");
  QMetaEnum edge = Shape::staticMetaObject.enumerator(
      Shape::staticMetaObject.indexOfEnumerator("Edge"));
  check(edge.isFlag() &&
            edge.keysToValue("Top|Left") == (Shape::Top | Shape::Left),
        "flag enum");
  check(w.styles->count() == 3 && w.styles->itemText(2) == "Hatched",
        "combo box filled from the enum");
  w.styles->setCurrentIndex(1);
  check(w.circle->style() == Shape::Style::Filled &&
            w.ring->style() == Shape::Style::Filled,
        "applyStyle");
  QMetaObject::invokeMethod(w.circle, "cycleStyle");
  check(w.circle->style() == Shape::Style::Hatched, "slot by name");

  // Queued connections: a click is seen once the event loop runs.
  QMouseEvent press(QEvent::MouseButtonPress, QPointF(10, 10), QPointF(10, 10),
                    Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
  QApplication::sendEvent(w.ring, &press);
  check(w.activations() == 0, "queued slot not run yet");
  QApplication::processEvents();
  check(w.activations() == 1 && w.log.items == QList<QString>{"ring"},
        "queued slot ran");
  QApplication::processEvents();
  check(w.status->text() == "ring (1 clicks)",
        "queued lambda on a template's signal");
  QMetaObject::invokeMethod(w.ring, "grow", Qt::QueuedConnection,
                            Q_ARG(double, 2.0));
  check(w.ring->radius() == 40.0, "queued call not run yet");
  QApplication::processEvents();
  check(w.ring->radius() == 42.0 && w.ring->inner() == 17.0,
        "queued call with an argument");

  // The class template: each specialization has a meta-object.
  check(std::strcmp(w.clicks.metaObject()->className(), "History<int>") == 0,
        "History<int> name");
  check(std::strcmp(w.log.metaObject()->className(), "History<QString>") == 0,
        "History<QString> name");
  check(w.clicks.metaObject() != w.log.metaObject(),
        "one meta-object per specialization");
  QObject *clicksObject = &w.clicks;
  check(qobject_cast<History<int> *>(clicksObject) == &w.clicks,
        "qobject_cast to History<int>*");
  check(qobject_cast<History<QString> *>(clicksObject) == nullptr,
        "qobject_cast to the other specialization");
  check(w.clicks.metaObject()->indexOfSignal("recorded(int)") >= 0 &&
            w.log.metaObject()->indexOfSignal("recorded(QString)") >= 0,
        "template signal signatures");
  QMetaObject::invokeMethod(&w.clicks, "record", Q_ARG(int, 7));
  check(w.clicks.items.last() == 7, "template slot by name");
  w.clicks.setProperty("limit", 2);
  QMetaObject::invokeMethod(&w.clicks, "record", Q_ARG(int, 8));
  check(w.clicks.limit() == 2 && w.clicks.items == QList<int>{7, 8},
        "template property by name");

  std::printf("%s (%s)\n", check.failed ? "FAIL" : "OK",
              qPrintable(helpers::chain(w.ring)));
  return check.failed ? 1 : 0;
}

int main(int argc, char **argv) {
  bool test = false;
  for (int i = 1; i < argc; ++i)
    test |= std::strcmp(argv[i], "--selftest") == 0;
  if (test && !qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
    qputenv("QT_QPA_PLATFORM", "offscreen");

  QApplication app(argc, argv);
  Window w;
  if (test)
    return selfTest(w);
  w.resize(320, 220);
  w.show();
  return app.exec();
}
