#include "shapes.h"

#include <QPainter>
#include <QPainterPath>
#include <numbers>

Shape::Shape(QWidget *parent) : QWidget(parent) {
  setMinimumSize(90, 90);
  // Any property change repaints.
  connect(this, &Shape::styleChanged, this, [this] { update(); });
}

void Shape::cycleStyle() {
  setStyle(m_style == Style::Outline  ? Style::Filled
           : m_style == Style::Filled ? Style::Hatched
                                      : Style::Outline);
}

void Shape::mousePressEvent(QMouseEvent *) { activated(this); }

void Shape::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(QPen(palette().windowText(), 2));
  if (m_style == Style::Filled)
    p.setBrush(palette().highlight());
  else if (m_style == Style::Hatched)
    p.setBrush(QBrush(palette().windowText().color(), Qt::BDiagPattern));
  drawOutline(p, QRectF(rect()).adjusted(4, 4, -4, -4));
  p.drawText(rect(), Qt::AlignBottom | Qt::AlignHCenter, m_title);
}

Circle::Circle(QWidget *parent) : Shape(parent) {
  connect(this, &Circle::radiusChanged, this, [this] { update(); });
}

double Circle::area() const { return std::numbers::pi * m_radius * m_radius; }

void Circle::drawOutline(QPainter &p, QRectF r) const {
  p.drawEllipse(r.center(), m_radius, m_radius);
}

Ring::Ring(QWidget *parent) : Circle(parent) {
  connect(this, &Ring::innerChanged, this, [this] { update(); });
}

double Ring::area() const {
  return Circle::area() - std::numbers::pi * m_inner * m_inner;
}

void Ring::drawOutline(QPainter &p, QRectF r) const {
  QPainterPath path;
  path.addEllipse(r.center(), m_radius, m_radius);
  path.addEllipse(r.center(), m_inner, m_inner);
  p.drawPath(path);
}
