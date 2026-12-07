// Three widget classes in an inheritance chain, Shape <- Circle <- Ring, each
// with its own meta-object from qt_meta.hpp: no moc. Shape has an enum
// property (Q_ENUM by reflection) and a flag enum (Q_FLAG).
#pragma once

#include <QRectF>
#include <QString>
#include <QWidget>
#include <qt_meta.hpp>

class QPainter;

@qt::object
class Shape : public QWidget {
public:
  @qt::enumeration enum class Style { Outline, Filled, Hatched };
  @qt::flags enum Edge { Top = 1, Bottom = 2, Left = 4, Right = 8 };

  explicit Shape(QWidget *parent = nullptr);

  @qt::property Style m_style = Style::Outline;  // style() / setStyle(Style) / styleChanged(Style)
  @qt::property QString m_title;                 // title() / setTitle(QString) / titleChanged(QString)

  virtual double area() const = 0;

  @qt::slot void cycleStyle();                   // Outline -> Filled -> Hatched -> Outline
  @qt::signal void activated(Shape *by);         // a click on the shape

protected:
  void mousePressEvent(QMouseEvent *) override;
  void paintEvent(QPaintEvent *) override;
  virtual void drawOutline(QPainter &p, QRectF r) const = 0;
};

@qt::object
class Circle : public Shape {
public:
  explicit Circle(QWidget *parent = nullptr);
  @qt::property double m_radius = 30;            // radius() / setRadius(double) / radiusChanged(double)
  double area() const override;

protected:
  void drawOutline(QPainter &p, QRectF r) const override;
};

@qt::object
class Ring : public Circle {
public:
  explicit Ring(QWidget *parent = nullptr);
  @qt::property double m_inner = 15;             // inner() / setInner(double) / innerChanged(double)
  double area() const override;
  @qt::slot void grow(double by) { setRadius(radius() + by); setInner(inner() + by); }

protected:
  void drawOutline(QPainter &p, QRectF r) const override;
};
