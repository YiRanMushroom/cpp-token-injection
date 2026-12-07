// The main window: two shapes, a style chooser, a log of clicks (History<QString>)
// and a click counter (History<int>). Its own meta-object comes from qt_meta.hpp
// too.
#pragma once

#include "history.h"
#include "shapes.h"

#include <QWidget>

class QComboBox;
class QLabel;

@qt::object
class Window : public QWidget {
public:
  explicit Window(QWidget *parent = nullptr);

  Circle *circle;
  Ring *ring;
  QComboBox *styles;
  QLabel *status;
  History<QString> log;        // titles of the clicked shapes
  History<int> clicks;         // running click count

  @qt::property int m_activations = 0;   // activations() / setActivations(int) / activationsChanged(int)

  @qt::slot void onActivated(Shape *by); // connected queued from both shapes
  @qt::slot void applyStyle(int index);  // from the combo box: the style of both shapes
};
