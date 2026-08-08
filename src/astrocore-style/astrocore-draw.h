// AstroCoreStyle â€” shared painting primitives.
//
// Two things live here, and every styled widget goes through both:
//
//   surfaceOf()   the single place where QStyle::State turns into colors, so
//                 hover, pressed, focus and disabled mean the same thing on a
//                 button, a check box and a menu item.
//   fillRounded() the single rounded-rect painter, so radius and border width
//                 cannot drift between controls.
//
// Adding a widget means choosing a Fill and a Radius, never inventing colors.

#ifndef ASTROCOREDRAW_H
#define ASTROCOREDRAW_H

#include "astrocore-config.h"
#include "astrocore-tokens.h"

#include <QtWidgets/qstyle.h>

class QPainter;
class QRect;

namespace AstroCore {

// What a control's background means, before state is applied.
enum class Fill {
  Control, // buttons, combo, spin, tab â€” a raised, tinted surface
  Input,   // line edit and friends â€” the working surface
  Accent,  // primary action, checked indicator, selection
  Sunken,  // grooves: progress, scroll bar, slider
  Flat,    // nothing until hovered: tool buttons, flat push buttons
};

// A resolved fill/outline pair. An invalid color means "do not paint it",
// which is how Phantom expresses transparency without ever touching alpha.
struct Surface {
  QColor fill;
  QColor border;
  qreal borderWidth = config().shape.borderWidth;
};

Surface surfaceOf(const Theme& theme, Fill fill, QStyle::State state);

// Focus is shown by thickening the outline in the accent color, not by color
// alone â€” a 1 px to 2 px change stays visible without relying on hue.
void applyFocus(Surface& surface, const Theme& theme);

void fillRounded(QPainter* painter, const QRect& rect, qreal radius,
                 const Surface& surface);

// Stroked glyphs. All of them share one pen weight derived from the box, so
// check marks and arrows read as one icon set.
void drawCheckMark(QPainter* painter, const QRect& rect, const QColor& color);
void drawPartialMark(QPainter* painter, const QRect& rect, const QColor& color);
void drawChevron(QPainter* painter, const QRect& rect, Qt::ArrowType direction,
                 const QColor& color);

} // namespace AstroCore

#endif // ASTROCOREDRAW_H



