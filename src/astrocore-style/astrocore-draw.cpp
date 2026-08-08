#include "astrocore-draw.h"

#include <QtCore/qrect.h>
#include <QtGui/qpainter.h>
#include <QtGui/qpolygon.h>

namespace AstroCore {
namespace {

// Stroke weight for glyphs, tied to the box they sit in so they scale with the
// font instead of with the DPI.
qreal glyphPen(const QRect& rect) {
  const GlyphConfig& g = config().glyph;

  return qBound(g.penMin, qMin(rect.width(), rect.height()) / g.penDivisor,
                g.penMax);
}

void strokeGlyph(QPainter* painter, const QRect& rect, const QColor& color,
                 const QPolygonF& points) {
  QPen pen(color, glyphPen(rect));
  pen.setCapStyle(Qt::RoundCap);
  pen.setJoinStyle(Qt::RoundJoin);

  painter->save();
  painter->setRenderHint(QPainter::Antialiasing, true);
  painter->setPen(pen);
  painter->setBrush(Qt::NoBrush);
  painter->drawPolyline(points);
  painter->restore();
}

QPointF at(const QRect& rect, qreal fx, qreal fy) {
  return QPointF(rect.left() + rect.width() * fx,
                 rect.top() + rect.height() * fy);
}

} // namespace

Surface surfaceOf(const Theme& theme, Fill fill, QStyle::State state) {
  const bool enabled = state.testFlag(QStyle::State_Enabled);
  const bool hovered = enabled && state.testFlag(QStyle::State_MouseOver);
  const bool pressed = enabled && state.testFlag(QStyle::State_Sunken);

  Surface s;
  s.border = enabled ? theme.border : theme.divider;

  switch (fill) {
  case Fill::Control:
    if (!enabled) {
      s.fill = theme.controlDisabled;
    } else if (pressed) {
      s.fill = theme.controlPressed;
      s.border = theme.borderStrong;
    } else if (hovered) {
      s.fill = theme.controlHover;
      s.border = theme.borderStrong;
    } else {
      s.fill = theme.control;
    }
    break;

  case Fill::Input:
    s.fill = enabled ? theme.surface : theme.controlDisabled;
    if (hovered) {
      s.border = theme.borderStrong;
    }
    break;

  case Fill::Accent:
    if (!enabled) {
      s.fill = theme.accentDisabled;
    } else if (pressed) {
      s.fill = theme.accentPressed;
    } else if (hovered) {
      s.fill = theme.accentHover;
    } else {
      s.fill = theme.accent;
    }
    // A filled accent needs no separate outline; a competing border would read
    // as a second element.
    s.border = s.fill;
    break;

  case Fill::Sunken:
    s.fill = enabled ? theme.surfaceSunken : theme.controlDisabled;
    s.border = QColor();
    break;

  case Fill::Flat:
    // Quiet at rest, a full control once the pointer arrives. The fill alone
    // cannot carry the hover here: a flat button has no resting shape to
    // change, and on a light theme the fill has only a few steps to travel.
    if (pressed) {
      s.fill = theme.controlPressed;
      s.border = theme.borderStrong;
    } else if (hovered) {
      s.fill = theme.controlHover;
      s.border = theme.borderStrong;
    } else {
      s.border = QColor();
    }
    break;
  }

  return s;
}

void applyFocus(Surface& surface, const Theme& theme) {
  surface.border = theme.focus;
  surface.borderWidth = config().shape.focusWidth;
}

void fillRounded(QPainter* painter, const QRect& rect, qreal radius,
                 const Surface& surface) {
  if (rect.isEmpty() || (!surface.fill.isValid() && !surface.border.isValid())) {
    return;
  }

  const bool stroked = surface.border.isValid() && surface.borderWidth > 0.0;

  // Qt centres a stroke on the path, so inset by half the pen to keep the
  // outline inside `rect` instead of straddling its edge.
  QRectF r(rect);
  if (stroked) {
    const qreal inset = surface.borderWidth / 2.0;
    r.adjust(inset, inset, -inset, -inset);
    radius = qMax(0.0, radius - inset);
  }

  // A radius past half the shorter side makes drawRoundedRect fold in on
  // itself. Narrow shapes â€” a progress fill near zero, a thin groove â€” hit
  // this constantly, so clamp here instead of at every call site.
  radius = qMin(radius, qMin(r.width(), r.height()) / 2.0);

  painter->save();
  painter->setRenderHint(QPainter::Antialiasing, true);
  painter->setPen(stroked ? QPen(surface.border, surface.borderWidth)
                          : QPen(Qt::NoPen));
  painter->setBrush(surface.fill.isValid() ? QBrush(surface.fill)
                                           : QBrush(Qt::NoBrush));
  painter->drawRoundedRect(r, radius, radius);
  painter->restore();
}

void drawCheckMark(QPainter* painter, const QRect& rect, const QColor& color) {
  QPolygonF points;
  points << at(rect, 0.24, 0.52) << at(rect, 0.43, 0.70)
         << at(rect, 0.76, 0.31);

  strokeGlyph(painter, rect, color, points);
}

void drawPartialMark(QPainter* painter, const QRect& rect,
                     const QColor& color) {
  QPolygonF points;
  points << at(rect, 0.26, 0.5) << at(rect, 0.74, 0.5);

  strokeGlyph(painter, rect, color, points);
}

void drawChevron(QPainter* painter, const QRect& rect, Qt::ArrowType direction,
                 const QColor& color) {
  // Square the box first so a chevron in a wide drop-down area keeps the same
  // proportions as one in a narrow spin button.
  const int side = qMin(rect.width(), rect.height());
  const QRect box(rect.center().x() - side / 2 + 1,
                  rect.center().y() - side / 2 + 1, side, side);

  QPolygonF points;
  switch (direction) {
  case Qt::UpArrow:
    points << at(box, 0.24, 0.62) << at(box, 0.5, 0.36) << at(box, 0.76, 0.62);
    break;
  case Qt::DownArrow:
    points << at(box, 0.24, 0.38) << at(box, 0.5, 0.64) << at(box, 0.76, 0.38);
    break;
  case Qt::LeftArrow:
    points << at(box, 0.62, 0.24) << at(box, 0.36, 0.5) << at(box, 0.62, 0.76);
    break;
  case Qt::RightArrow:
    points << at(box, 0.38, 0.24) << at(box, 0.64, 0.5) << at(box, 0.38, 0.76);
    break;
  default:
    return;
  }

  strokeGlyph(painter, box, color, points);
}

} // namespace AstroCore


