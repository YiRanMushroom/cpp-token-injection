#include "window.h"
#include "helpers.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

Window::Window(QWidget *parent) : QWidget(parent) {
  setWindowTitle("Shapes");
  circle = new Circle;
  circle->setTitle("circle");
  ring = new Ring;
  ring->setTitle("ring");
  styles = new QComboBox;
  styles->addItems(
      helpers::keys<Shape::Style>()); // the enum's keys, from its meta-object
  status = new QLabel("click a shape");

  auto *shapes = new QHBoxLayout;
  shapes->addWidget(circle);
  shapes->addWidget(ring);
  auto *layout = new QVBoxLayout(this);
  layout->addLayout(shapes);
  layout->addWidget(styles);
  layout->addWidget(status);

  // Queued: the slot runs from the event loop, after the click handler.
  for (Shape *s : {static_cast<Shape *>(circle), static_cast<Shape *>(ring)})
    connect(s, &Shape::activated, this, &Window::onActivated,
            Qt::QueuedConnection);
  connect(styles, &QComboBox::currentIndexChanged, this, &Window::applyStyle);
  // A lambda on a template's signal, queued as well.
  connect(
      &log, &History<QString>::recorded, this,
      [this](const QString &title) {
        status->setText(
            QString("%1 (%2 clicks)").arg(title).arg(m_activations));
      },
      Qt::QueuedConnection);
}

void Window::onActivated(Shape *by) {
  setActivations(m_activations + 1);
  clicks.record(m_activations);
  log.record(by->title());
}

void Window::applyStyle(int index) {
  auto style = Shape::Style(index);
  circle->setStyle(style);
  ring->setStyle(style);
}
