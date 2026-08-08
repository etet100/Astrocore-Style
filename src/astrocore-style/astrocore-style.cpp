// AstroCoreStyle â€” rewrite, step 1: minimal working skeleton.
//
// Every QStyle entry point is overridden and dispatches through a switch, so
// adding a styled element means adding one case and one function -- never
// editing a 1000-line switch body. Until a case exists, the element falls
// through to Base (QCommonStyle), which keeps the application usable while the
// style is being built up.
//
// See ANALYSIS.md for the element inventory, the dependency graph and the
// rules this rewrite follows.

#include "astrocore-style.h"

#include "astrocore-config.h"
#include "astrocore-draw.h"
#include "astrocore-palette.h"
#include "astrocore-tokens.h"

#include <QtCore/qmath.h>
#include <QtCore/qtimer.h>
#include <QtGui/qguiapplication.h>
#include <QtGui/qicon.h>
#include <QtGui/qpainter.h>
#include <QtGui/qregion.h>
#include <QtGui/qstylehints.h>
#include <QtWidgets/qabstractbutton.h>
#include <QtWidgets/qabstractscrollarea.h>
#include <QtWidgets/qabstractslider.h>
#include <QtWidgets/qabstractspinbox.h>
#include <QtWidgets/qapplication.h>
#include <QtWidgets/qcombobox.h>
#include <QtWidgets/qheaderview.h>
#include <QtWidgets/qprogressbar.h>
#include <QtWidgets/qslider.h>
#include <QtWidgets/qsplitter.h>
#include <QtWidgets/qstyleoption.h>
#include <QtWidgets/qtabbar.h>

using namespace AstroCore;

// ---------------------------------------------------------------------------
// Private state
// ---------------------------------------------------------------------------

class AstroCoreStylePrivate {
public:
  // One theme for the whole application, keyed on the application palette.
  //
  // Deliberately not keyed on the palette that arrives with each QStyleOption.
  // Qt installs class-specific palettes from the platform theme (QMenu,
  // QMenuBar and friends), so on Windows a menu is handed the light system menu
  // palette inside an otherwise dark application. Resolving whatever arrived
  // made the style paint a light popup over a dark window, and made the memo
  // thrash between two palettes on every repaint.
  //
  // The old style kept a hand-rolled multi-entry cache with hand-built keys
  // (ANALYSIS.md 5.2); one slot is enough once the key is application-wide.
  const Theme& theme() const {
    const QPalette palette = QApplication::palette();
    // The colour scheme is now the primary input, so the memo has to watch it:
    // an application that sets every palette role by hand can switch scheme
    // without the palette's cacheKey() moving.
    const Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
    const quint64 paletteVersion = AstroCore::activePaletteVersion();

    if (palette.cacheKey() != m_key || scheme != m_scheme ||
        paletteVersion != m_paletteVersion) {
      m_theme = Theme::resolve(palette, AstroCore::activePalette());
      m_key = palette.cacheKey();
      m_scheme = scheme;
      m_paletteVersion = paletteVersion;
    }

    return m_theme;
  }

  // Keeps the native window frame in step with the colour scheme. Qt hands the
  // Windows title bar its light or dark variant and leaves it at that, so the
  // frame has to be forced to redraw -- see AstroCore::refreshWindowFrames().
  //
  // Deferred by one event loop turn on purpose: colorSchemeChanged fires
  // before the new application palette is posted, and Qt decides light or dark
  // frame from that palette, when the posted event reaches the window. A
  // refresh from inside the signal would run ahead of the decision it is meant
  // to make visible, and the frame would stay stale in the light -> dark
  // direction.
  void watchColorScheme(QObject* owner) {
    if (m_schemeWatch || !qGuiApp) {
      return;
    }

    m_schemeWatch = QObject::connect(
        QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, owner,
        [] {
          QTimer::singleShot(0, qApp, [] { AstroCore::refreshWindowFrames(); });
        });
  }

  void unwatchColorScheme() {
    QObject::disconnect(m_schemeWatch);
    m_schemeWatch = {};
  }

private:
  mutable Theme m_theme;
  mutable qint64 m_key = -1;
  mutable Qt::ColorScheme m_scheme = Qt::ColorScheme::Unknown;
  mutable quint64 m_paletteVersion = 0;
  QMetaObject::Connection m_schemeWatch;
};

namespace {

int fontHeight(const QStyleOption* option, const QWidget* widget) {
  if (option) {
    return option->fontMetrics.height();
  }
  if (widget) {
    return widget->fontMetrics().height();
  }

  return QFontMetrics(QGuiApplication::font()).height();
}

// Even numbers only â€” an odd box cannot centre a check mark crisply.
int indicatorSize(int fh) {
  const IndicatorConfig& cfg = config().indicator;
  const int size = qMax(cfg.minSize, static_cast<int>(fh * cfg.fontScale));

  return size - (size % 2);
}

// One line width for every border, divider and base line in the style.
int hairline() { return static_cast<int>(config().shape.borderWidth); }

qreal controlRadius() { return config().shape.radiusControl; }

qreal frameRadius() {
  return resolveRadius(config().frame.radius, config().shape.radiusControl);
}

// What a QFrame::StyledPanel reserves for its border. A scroll area lays its
// viewport and its scroll bars out inside this, and the viewport paints an
// opaque square: give it less than the radius and it cuts the corner arcs off
// the frame. Insetting by exactly the radius puts the corner of the square on
// the centre of the arc, which is the tightest fit that still clears it.
int frameWidth(const QWidget* widget) {
  if (!qobject_cast<const QAbstractScrollArea*>(widget)) {
    return hairline();
  }

  return qMax(hairline(), qCeil(frameRadius()));
}

QRect squared(const QRect& rect) {
  QRect box(0, 0, qMin(rect.width(), rect.height()),
            qMin(rect.width(), rect.height()));
  box.moveCenter(rect.center());

  return box;
}

// An empty box sits on a surface of nearly its own color, so it needs more
// than a hairline to stay findable. Hover and focus supply their own emphasis.
void emphasizeEmptyBox(Surface& surface, const Theme& theme,
                       QStyle::State state) {
  if (state.testFlag(QStyle::State_Enabled) &&
      !state.testFlag(QStyle::State_MouseOver)) {
    surface.border = theme.borderStrong;
  }
}

void drawCheckBoxIndicator(const Theme& theme, const QStyleOption* option,
                           QPainter* painter) {
  const QStyle::State state = option->state;
  const bool partial = state.testFlag(QStyle::State_NoChange);
  const bool checked = partial || state.testFlag(QStyle::State_On);
  const bool enabled = state.testFlag(QStyle::State_Enabled);

  Surface s = surfaceOf(theme, checked ? Fill::Accent : Fill::Input, state);
  if (!checked) {
    emphasizeEmptyBox(s, theme, state);
  }
  if (state.testFlag(QStyle::State_HasFocus)) {
    applyFocus(s, theme);
  }

  fillRounded(painter, option->rect, controlRadius(), s);

  if (!checked) {
    return;
  }

  const QColor mark = enabled ? theme.textOnAccent : theme.textDisabled;
  if (partial) {
    drawPartialMark(painter, option->rect, mark);
  } else {
    drawCheckMark(painter, option->rect, mark);
  }
}

void drawRadioIndicator(const Theme& theme, const QStyleOption* option,
                        QPainter* painter) {
  const QStyle::State state = option->state;
  const bool checked = state.testFlag(QStyle::State_On);
  const bool enabled = state.testFlag(QStyle::State_Enabled);
  const QRect box = squared(option->rect);

  Surface s = surfaceOf(theme, checked ? Fill::Accent : Fill::Input, state);
  if (!checked) {
    emphasizeEmptyBox(s, theme, state);
  }
  if (state.testFlag(QStyle::State_HasFocus)) {
    applyFocus(s, theme);
  }

  fillRounded(painter, box, box.width() / 2.0, s);

  if (!checked) {
    return;
  }

  // A centre dot, not a check mark: the round-versus-square difference has to
  // survive at 14 px, and a shared glyph would erase it.
  const int side = qMax(4, (box.width() * 2) / 5);
  QRect dot(0, 0, side, side);
  dot.moveCenter(box.center());

  Surface fill;
  fill.fill = enabled ? theme.textOnAccent : theme.textDisabled;
  fill.border = QColor();
  fillRounded(painter, dot, side / 2.0, fill);
}

void drawArrowPrimitive(const Theme& theme, Qt::ArrowType direction,
                        const QStyleOption* option, QPainter* painter) {
  const bool enabled = option->state.testFlag(QStyle::State_Enabled);
  drawChevron(painter, option->rect, direction,
              enabled ? theme.textMuted : theme.textDisabled);
}

// The palette a widget has when nobody asked for anything. Class palettes are
// part of that baseline, not an override: Qt installs one for QMenu and
// QMenuBar from the platform theme, and reading it as a request is what would
// paint a light popup over a dark window -- the same trap the comment on
// AstroCoreStylePrivate::theme() describes. QApplication::palette(widget) walks
// the class hash and falls back to the application palette, which is what the
// theme itself was resolved from.
QPalette baselinePalette(const QWidget* widget) {
  return widget ? QApplication::palette(widget) : QApplication::palette();
}

// A colour asked for on one widget beats the theme. A role that differs from the
// baseline was set on this widget -- setPalette(), a palette inherited from a
// parent, or a per-widget QSS declaration: QStyleSheetStyle turns
// `background-color` into Base/Button/Window and `color` into
// ButtonText/WindowText/Text before handing the paint back to us. Painting the
// theme regardless is what made background-color on a QLineEdit silently dead,
// and what still swallows every `color` we overwrite on the way out.
//
// Compared inside option->palette's current colour group, so the Disabled
// variants -- ours in Theme::writeTo(), theirs from a `:disabled` rule -- line
// up instead of reading as an override of each other.
//
// A fill taken from here goes through Theme::rampFor() rather than straight onto
// the widget: a colour that never moves under the pointer reads as a broken
// button, not as a themed one.
QColor requestedColor(const QStyleOption* option, const QWidget* widget,
                      QPalette::ColorRole role) {
  // Same cache key means the same shared QPalettePrivate, so every role matches
  // and nobody asked for anything. Worth the one comparison: this runs per menu
  // row, per item view row and per header section, and the miss path below walks
  // the class palette hash with inherits().
  if (option->palette.cacheKey() == QApplication::palette().cacheKey()) {
    return QColor();
  }

  const QPalette::ColorGroup group = option->palette.currentColorGroup();
  const QColor color = option->palette.color(group, role);
  if (!color.isValid() || color == baselinePalette(widget).color(group, role)) {
    return QColor();
  }

  return color;
}

QColor requestedColor(const QStyleOption* option, const QWidget* widget,
                      QPalette::ColorRole role, const QColor& fallback) {
  const QColor color = requestedColor(option, widget, role);

  return color.isValid() ? color : fallback;
}

// requestedColor() for a role that must not arrive by inheritance.
//
// QStyleSheetStyle writes a `background-color` into Base, Button *and* Window at
// once, and the palette it sets propagates to children. So a panel or tool bar
// with a background would hand every button inside it a Button role it never
// asked for, and a quiet tool button would come out as a solid block of the
// panel's colour. What sits *behind* content may be inherited -- that is how a
// tinted container is supposed to work -- but what a control is made of has to be
// named on the control.
//
// WA_SetPalette is exactly that test: QWidget::setPalette() only raises it when
// the palette carries a resolve mask of its own, and propagation to a child never
// does. Reliable even under a global stylesheet, which calls setPalette() on
// every widget it polishes.
QColor namedColor(const QStyleOption* option, const QWidget* widget,
                  QPalette::ColorRole role) {
  if (!widget || !widget->testAttribute(Qt::WA_SetPalette)) {
    return QColor();
  }

  return requestedColor(option, widget, role);
}

// The state a solid fill is in, for picking off a Ramp. Only reached when a
// colour was actually requested, so the ramp is never built for nothing.
QColor rampState(const Theme::Ramp& ramp, QStyle::State state) {
  if (!state.testFlag(QStyle::State_Enabled)) {
    return ramp.disabled;
  }
  if (state.testFlag(QStyle::State_Sunken)) {
    return ramp.pressed;
  }
  if (state.testFlag(QStyle::State_MouseOver)) {
    return ramp.hover;
  }

  return ramp.fill;
}

// The design system allows exactly one accented action per view, and Qt
// already marks it: the default button.
bool isPrimary(const QStyleOption* option) {
  const auto* button = qstyleoption_cast<const QStyleOptionButton*>(option);

  return button &&
         button->features.testFlag(QStyleOptionButton::DefaultButton);
}

// Push and tool buttons share one surface rule, so a toggled tool button and a
// toggled push button cannot drift apart.
void drawButtonSurface(const Theme& theme, const QStyleOption* option,
                       const QWidget* widget, QPainter* painter, Fill base,
                       bool primary) {
  const QStyle::State state = option->state;
  const bool enabled = state.testFlag(QStyle::State_Enabled);
  const bool checked = enabled && state.testFlag(QStyle::State_On);

  Surface s = surfaceOf(theme, primary ? Fill::Accent : base, state);

  // A colour named for this button replaces the whole ramp, not just the resting
  // fill: hover, pressed, disabled and the checked variant come off rampFor(),
  // so a red button still answers the pointer by the design system's own rules.
  // It also outranks primary -- naming a colour is more specific than being the
  // default button. namedColor(), not requestedColor(): an inherited Button role
  // is the container's background leaking down, not a request about this button.
  const QColor asked = namedColor(option, widget, QPalette::Button);
  const bool custom = asked.isValid();
  if (custom) {
    const Theme::Ramp ramp = theme.rampFor(asked);
    if (checked) {
      s.fill = ramp.subtle;
      s.border = asked;
    } else {
      s.fill = rampState(ramp, state);
      // A solid fill needs no competing outline, same rule as Fill::Accent.
      s.border = s.fill;
    }
  }

  // Optional background for the two states that come out of surfaceOf() with
  // no shape of their own. An accented button is never one of them, so it is
  // left alone. Both branches run before the toggle and focus rules below,
  // which still get the last word.
  const ButtonConfig& button = config().button;
  if (!primary && !custom) {
    if (!s.fill.isValid()) {
      // Fill::Flat at rest â€” the only surface that paints nothing.
      if (button.quietBackground) {
        s.fill = theme.controlQuiet;
      }
    } else if (!enabled && button.disabledBackground) {
      s.fill = theme.controlQuiet;
      s.border = theme.border;
    }
  }

  // A toggle that is on must not look like the primary action, so it gets the
  // quiet fill with a full-strength accent outline instead.
  if (checked && !primary && !custom) {
    s.fill = theme.accentSubtle;
    s.border = theme.accent;
  }
  // The focus ring stays the accent even on a custom fill: it marks keyboard
  // position, which belongs to the application's chrome and not to one button.
  if (state.testFlag(QStyle::State_HasFocus)) {
    applyFocus(s, theme);
  }

  fillRounded(painter, option->rect,
              resolveRadius(config().button.radius, controlRadius()), s);
}

// Width of the column holding a drop-down chevron or the spin steppers. Shared
// so a combo box and a spin box of the same height line up in a form.
int stepperWidth(int fh) {
  return indicatorSize(fh) + config().field.stepperPadding;
}

// The one height every field-shaped control lands on. It has to come from the
// font rather than from contentsSize, because Qt does not report contentsSize
// consistently: QAbstractSpinBox and an editable QComboBox pass the size hint
// of their embedded QLineEdit â€” our padding already baked in â€” while a bare
// line edit and a read-only combo pass actual content. Padding whatever
// arrives makes spin boxes 16 px taller than the line edit beside them.
int fieldHeight(int fh) { return fh + config().field.paddingV * 2; }

// How much of the groove is filled, in logical coordinates (growing from the
// left, or from the bottom when vertical). RTL mirroring happens at the call
// site so the caller can reuse this rect for text clipping too.
QRect progressFillRect(const QStyleOptionProgressBar* bar, bool horizontal) {
  const qint64 span = qint64(bar->maximum) - qint64(bar->minimum);
  if (span <= 0) {
    return QRect();
  }

  const qreal fraction = qBound(
      0.0, double(qint64(bar->progress) - qint64(bar->minimum)) / double(span),
      1.0);

  QRect r = bar->rect;
  if (horizontal) {
    r.setWidth(qRound(r.width() * fraction));
    if (bar->invertedAppearance) {
      r.moveRight(bar->rect.right());
    }
  } else {
    r.setHeight(qRound(r.height() * fraction));
    if (!bar->invertedAppearance) {
      r.moveBottom(bar->rect.bottom());
    }
  }

  return r;
}

// The strip along the edge of `rect` that faces the tab page. Shared by the
// tab bar base line and the selected tab's marker so the two always agree on
// which side the page is.
QRect tabEdge(const QRect& rect, QTabBar::Shape shape, int thickness) {
  QRect r = rect;

  switch (shape) {
  case QTabBar::RoundedNorth:
  case QTabBar::TriangularNorth:
    r.setTop(r.bottom() - thickness + 1);
    break;
  case QTabBar::RoundedSouth:
  case QTabBar::TriangularSouth:
    r.setBottom(r.top() + thickness - 1);
    break;
  case QTabBar::RoundedWest:
  case QTabBar::TriangularWest:
    r.setLeft(r.right() - thickness + 1);
    break;
  case QTabBar::RoundedEast:
  case QTabBar::TriangularEast:
    r.setRight(r.left() + thickness - 1);
    break;
  }

  return r;
}

// Height of the group box header â€” the title row that sits above the frame.
int groupBoxHeaderHeight(const QStyleOptionGroupBox* box, int fh,
                         int indicator) {
  if (box->text.isEmpty() && !(box->subControls & QStyle::SC_GroupBoxCheckBox)) {
    return 0;
  }

  const GroupBoxConfig& gb = config().groupBox;

  return qMax(fh, indicator) + gb.titlePaddingV * 2 + gb.titleGap;
}

// Column widths of a menu item. One function feeds both CT_MenuItem and
// CE_MenuItem so the size hint and the painter cannot disagree about where the
// text starts (ANALYSIS.md 7.3).
struct MenuColumns {
  int leftPadding;
  int iconWidth;
  int gap;
  int arrowWidth;
  int rightPadding;

  int textLeft() const { return leftPadding + iconWidth + gap; }
  int chrome() const { return textLeft() + gap + arrowWidth + rightPadding; }
};

MenuColumns menuColumns(int fh) {
  const MenuConfig& cfg = config().menu;

  MenuColumns c;
  c.leftPadding = cfg.itemPaddingH;
  c.iconWidth = indicatorSize(fh);
  c.gap = cfg.columnGap;
  c.arrowWidth = indicatorSize(fh);
  c.rightPadding = cfg.itemPaddingH;

  return c;
}

// Menu text carries its shortcut after a tab, and both halves are painted
// separately so the shortcut can sit quieter than the label.
void splitMenuText(const QString& source, QString& label, QString& shortcut) {
  const int tab = source.indexOf(QLatin1Char('\t'));
  if (tab < 0) {
    label = source;
    shortcut.clear();

    return;
  }

  label = source.left(tab);
  shortcut = source.mid(tab + 1);
}

// A hairline down the middle of a drag handle. The splitter, the tool bar handle
// and the tool bar separator all read the same way â€” `verticalLine` is the
// orientation of the line, not of the widget it belongs to.
void drawHandleLine(QPainter* painter, const QRect& rect, bool verticalLine,
                    const QColor& color) {
  const int w = hairline();
  const int inset = config().splitter.lineInset;
  QRect line = rect;

  if (verticalLine) {
    line.setLeft(rect.center().x());
    line.setWidth(w);
    line.adjust(0, inset, 0, -inset);
  } else {
    line.setTop(rect.center().y());
    line.setHeight(w);
    line.adjust(inset, 0, -inset, 0);
  }

  painter->fillRect(line, color);
}

// The grip in the middle of a splitter handle. A hairline is too quiet here â€”
// unlike a tool bar handle the splitter sits between two panels of the same
// colour, so it needs a bar thick enough to be found. `verticalBar` is the
// orientation of the grip, not of the splitter.
void drawSplitterGrip(QPainter* painter, const QRect& rect, bool verticalBar,
                      const QColor& color) {
  const SplitterConfig& cfg = config().splitter;
  const int thickness = qMax(1, cfg.gripThickness);
  const int along = verticalBar ? rect.height() : rect.width();
  const int length = cfg.gripLength > 0 ? qMin(cfg.gripLength, along)
                                        : along - 2 * cfg.lineInset;

  if (length <= 0) {
    return;
  }

  QRect grip(0, 0, verticalBar ? thickness : length,
             verticalBar ? length : thickness);
  grip.moveCenter(rect.center());

  Surface surface;
  surface.fill = color;
  surface.border = QColor();
  fillRounded(painter, grip, thickness / 2.0, surface);
}

QColor buttonForeground(const Theme& theme, const QStyleOption* option,
                        const QWidget* widget) {
  if (!option->state.testFlag(QStyle::State_Enabled)) {
    return theme.textDisabled;
  }

  const QColor asked = requestedColor(option, widget, QPalette::ButtonText);
  if (asked.isValid()) {
    return asked;
  }

  // A colour was named for the surface but not for the label. The label has to
  // follow the surface or it goes unreadable on it. Same namedColor() test as
  // drawButtonSurface(), or the label would chase a fill that was never painted.
  const QColor fill = namedColor(option, widget, QPalette::Button);
  if (fill.isValid()) {
    return theme.rampFor(fill).text;
  }

  return isPrimary(option) ? theme.textOnAccent : theme.textMuted;
}

// One row height for item views and for header sections. PM_HeaderMargin is Xs
// on all four sides of the label, so a section comes out exactly this tall and
// the header row of a table does not read as a different widget.
int rowHeight(int fh) { return fh + config().itemView.rowPaddingV * 2; }

// Selection and hover for anything inside an item view. A view may name its own
// QPalette::Highlight -- that is the documented way to colour a selection, and
// the selected *text* already comes from the palette because QCommonStyle draws
// CE_ItemViewItem. Ignoring it here is what left a view with a new text colour
// on the old background.
QColor itemHighlight(const Theme& theme, const QStyleOption* option,
                     const QWidget* widget) {
  const QStyle::State state = option->state;
  const QColor asked = requestedColor(option, widget, QPalette::Highlight);

  if (state.testFlag(QStyle::State_Selected)) {
    if (!state.testFlag(QStyle::State_Enabled)) {
      return asked.isValid() ? theme.rampFor(asked).disabled
                             : theme.accentDisabled;
    }

    return asked.isValid() ? asked : theme.accent;
  }

  return asked.isValid() ? theme.rampFor(asked).subtle : theme.accentSubtle;
}

void drawItemViewBackground(const Theme& theme,
                            const QStyleOptionViewItem* item,
                            const QWidget* widget, QPainter* painter) {
  const QStyle::State state = item->state;
  const bool active = state.testFlag(QStyle::State_Selected) ||
                      (state.testFlag(QStyle::State_Enabled) &&
                       state.testFlag(QStyle::State_MouseOver));

  // A brush from the model loses to selection and hover: those belong to the
  // user, the brush only belongs to the data.
  if (active) {
    painter->fillRect(item->rect, itemHighlight(theme, item, widget));
  } else if (item->backgroundBrush.style() != Qt::NoBrush) {
    painter->fillRect(item->rect, item->backgroundBrush);
  } else if (item->features.testFlag(QStyleOptionViewItem::Alternate)) {
    // setAlternatingRowColors() means "use AlternateBase" -- reading the theme
    // instead ignored the role the feature is named after.
    painter->fillRect(
        item->rect,
        requestedColor(item, widget, QPalette::AlternateBase, theme.surfaceAlt));
  }
}

// Header sections and the leftover strip beside them share one fill and one base
// line, so a half-empty header row stays a single surface.
void drawHeaderBackground(const Theme& theme, QPainter* painter,
                          const QRect& rect, bool horizontal,
                          Qt::LayoutDirection direction, const QColor& fill) {
  painter->fillRect(rect, fill);

  if (!config().header.showBaseLine) {
    return;
  }

  const int w = hairline();
  // The base line sits on the edge the rows start at.
  const QRect line =
      horizontal
          ? QRect(rect.left(), rect.bottom() - w + 1, rect.width(), w)
          : QStyle::visualRect(
                direction, rect,
                QRect(rect.right() - w + 1, rect.top(), w, rect.height()));
  painter->fillRect(line, theme.border);
}

// A round handle the size of a check box indicator, so every small control in
// the style measures the same.
int sliderHandleSize(int fh) { return indicatorSize(fh); }

// The band of `body` a groove or a handle runs along, centred on the axis the
// control does not travel on.
QRect centeredBand(const QRect& body, int thickness, bool horizontal) {
  if (horizontal) {
    return QRect(body.left(), body.top() + (body.height() - thickness) / 2,
                 body.width(), thickness);
  }

  return QRect(body.left() + (body.width() - thickness) / 2, body.top(),
               thickness, body.height());
}

// What is left of a slider once the tick bands are reserved. Ticks and handle
// come out of one split, so they cannot overlap.
QRect sliderBody(const QStyleOptionSlider* slider, bool horizontal) {
  const int tick = config().slider.tickLength;
  QRect body = slider->rect;

  if (slider->tickPosition & QSlider::TicksAbove) {
    if (horizontal) {
      body.setTop(body.top() + tick);
    } else {
      body.setLeft(body.left() + tick);
    }
  }
  if (slider->tickPosition & QSlider::TicksBelow) {
    if (horizontal) {
      body.setBottom(body.bottom() - tick);
    } else {
      body.setRight(body.right() - tick);
    }
  }

  return body;
}

// The colour the parts around a viewport â€” the frame, the scroll bars, the
// corner â€” have to paint themselves over. The only place in the style that asks
// a widget for a colour instead of the theme: which surface they sit on is
// something only the widget knows, and getting it wrong is what makes a scroll
// bar look like a hole. Scroll bars live in a container widget inside the
// scroll area, hence the walk up rather than a single cast.
QColor viewportBackground(const Theme& theme, const QWidget* widget) {
  for (const QWidget* w = widget; w; w = w->parentWidget()) {
    const auto* area = qobject_cast<const QAbstractScrollArea*>(w);
    const QWidget* viewport = area ? area->viewport() : nullptr;
    if (!viewport) {
      continue;
    }

    const QColor color = viewport->palette().color(viewport->backgroundRole());

    return color.isValid() ? color : theme.surface;
  }

  // A bar placed in a layout by hand, with no view behind it.
  return theme.window;
}

} // namespace

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

AstroCoreStyle::AstroCoreStyle() : d(new AstroCoreStylePrivate) {
  setObjectName(QLatin1String("Phantom"));
  // Styles are usually constructed after the application, but not always;
  // polish(QApplication*) covers the other order.
  d->watchColorScheme(this);
}

AstroCoreStyle::~AstroCoreStyle() { delete d; }

// ---------------------------------------------------------------------------
// Palette
// ---------------------------------------------------------------------------

QPalette AstroCoreStyle::standardPalette() const {
  const bool dark = QGuiApplication::styleHints()->colorScheme() ==
                    Qt::ColorScheme::Dark;

  return Theme::builtin(dark, AstroCore::activePalette()).toPalette();
}

void AstroCoreStyle::polish(QPalette& palette) {
  // resolve() keeps the incoming Highlight as the accent and replaces every
  // other role with ours. That makes the desktop accent colour work out of the
  // box and gives an application one documented override point. For a fixed
  // Phantom blue regardless of the platform, swap resolve() for builtin().
  Theme::resolve(palette, AstroCore::activePalette()).writeTo(palette);
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------

void AstroCoreStyle::drawPrimitive(PrimitiveElement element,
                                 const QStyleOption* option, QPainter* painter,
                                 const QWidget* widget) const {
  Q_ASSERT(option);
  if (!option) {
    return;
  }

  const Theme& theme = d->theme();

  switch (element) {
  case PE_IndicatorCheckBox:
    drawCheckBoxIndicator(theme, option, painter);
    return;
  case PE_IndicatorRadioButton:
    drawRadioIndicator(theme, option, painter);
    return;

  case PE_IndicatorItemViewItemCheck: {
    // Item views paint the whole row hovered; a check box that lit up with the
    // row would read as its own hover target.
    QStyleOption sub(*option);
    sub.state &= ~State_MouseOver;
    proxy()->drawPrimitive(PE_IndicatorCheckBox, &sub, painter, widget);

    return;
  }

  case PE_PanelItemViewRow:
  case PE_PanelItemViewItem: {
    const auto* item = qstyleoption_cast<const QStyleOptionViewItem*>(option);
    if (!item) {
      break;
    }

    // Rows and cells share one background rule. QTreeView paints the row,
    // QTableView only the cells, so both have to arrive at the same colour or a
    // selected row comes out striped.
    drawItemViewBackground(theme, item, widget, painter);

    return;
  }

  case PE_IndicatorBranch: {
    // QCommonStyle draws a "+" in a box joined by dotted tracks â€” the last piece
    // of 90s chrome in the item views. A chevron, and nothing else.
    if (!option->state.testFlag(State_Children)) {
      return;
    }

    const int side = qBound(
        Spacing::Sm,
        qMin(option->rect.width(), option->rect.height()) - Spacing::Xs,
        config().itemView.indentation);
    QRect box(0, 0, side, side);
    box.moveCenter(option->rect.center());

    const Qt::ArrowType direction =
        option->state.testFlag(State_Open)
            ? Qt::DownArrow
            : (option->direction == Qt::RightToLeft ? Qt::LeftArrow
                                                    : Qt::RightArrow);

    // Plain text colour rather than muted: the row selection covers the branch
    // gutter as well, and QTreeView does not pass State_Selected down here.
    drawChevron(painter, box, direction,
                option->state.testFlag(State_Enabled) ? theme.text
                                                      : theme.textDisabled);

    return;
  }

  case PE_IndicatorArrowUp:
    drawArrowPrimitive(theme, Qt::UpArrow, option, painter);
    return;
  case PE_IndicatorArrowDown:
    drawArrowPrimitive(theme, Qt::DownArrow, option, painter);
    return;
  case PE_IndicatorArrowLeft:
    drawArrowPrimitive(theme, Qt::LeftArrow, option, painter);
    return;
  case PE_IndicatorArrowRight:
    drawArrowPrimitive(theme, Qt::RightArrow, option, painter);
    return;

  // Spin boxes and header sections ask for their own elements rather than
  // PE_IndicatorArrow*, so they need wiring or they keep QCommonStyle's
  // filled triangles next to our chevrons.
  case PE_IndicatorSpinUp:
    drawArrowPrimitive(theme, Qt::UpArrow, option, painter);
    return;
  case PE_IndicatorSpinDown:
    drawArrowPrimitive(theme, Qt::DownArrow, option, painter);
    return;

  case PE_IndicatorHeaderArrow: {
    const auto* header = qstyleoption_cast<const QStyleOptionHeader*>(option);
    if (!header ||
        header->sortIndicator == QStyleOptionHeader::None) {
      return;
    }
    const bool up = header->sortIndicator == QStyleOptionHeader::SortUp;
    drawArrowPrimitive(theme, up ? Qt::UpArrow : Qt::DownArrow, option,
                       painter);

    return;
  }

  case PE_PanelButtonCommand:
  case PE_PanelButtonBevel:
    drawButtonSurface(theme, option, widget, painter, Fill::Control,
                      isPrimary(option));
    return;

  case PE_PanelButtonTool:
    // Tool buttons stay quiet until the pointer arrives â€” a toolbar full of
    // outlined boxes is all border and no content.
    drawButtonSurface(
        theme, option, widget, painter,
        config().button.toolButtonQuiet ? Fill::Flat : Fill::Control, false);
    return;

  case PE_PanelLineEdit: {
    const auto* panel = qstyleoption_cast<const QStyleOptionFrame*>(option);

    // QLineEdit calls this from every paintEvent, framed or not â€” setFrame()
    // only zeroes lineWidth. Zero is Qt's contract for "you are inside a
    // control that already drew the frame", which QAbstractSpinBox and an
    // editable QComboBox both set on their embedded editor. Outlining here is
    // what put a second rounded rect inside every spin box.
    if (panel && panel->lineWidth == 0) {
      const Surface s = surfaceOf(theme, Fill::Input, option->state);
      painter->fillRect(
          option->rect,
          requestedColor(option, widget, QPalette::Base, s.fill));

      return;
    }

    proxy()->drawPrimitive(PE_FrameLineEdit, option, painter, widget);

    return;
  }

  case PE_FrameLineEdit: {
    // The one line edit frame. Reached from PE_PanelLineEdit above, or
    // directly when QStyleSheetStyle asks for it.
    Surface s = surfaceOf(theme, Fill::Input, option->state);
    s.fill = requestedColor(option, widget, QPalette::Base, s.fill);
    if (option->state.testFlag(State_HasFocus)) {
      applyFocus(s, theme);
    }
    fillRounded(painter, option->rect,
                resolveRadius(config().field.radius, controlRadius()), s);

    return;
  }

  case PE_FrameGroupBox: {
    // THE group box frame. CC_GroupBox routes here through proxy() instead of
    // carrying its own copy â€” the old style kept two and they drifted apart
    // (ANALYSIS.md 3.2). Do not inline this anywhere.
    Surface s;
    s.fill = QColor();
    s.border = theme.border;
    fillRounded(painter, option->rect,
                resolveRadius(config().groupBox.radius,
                              config().shape.radiusContainer),
                s);

    return;
  }

  case PE_Frame: {
    // Every QFrame::StyledPanel, which in practice is every scroll area: item
    // views, text edits, QScrollArea. QCommonStyle draws a shaded 3D panel
    // here, the last bevel that was left in the style.
    //
    // No focus emphasis, unlike a line edit: QAbstractScrollArea does not
    // repaint its frame when focus moves, so the ring would be left behind on
    // the widget that lost it.
    Surface s;
    s.fill = QColor();
    s.border = theme.border;

    // The frame of a scroll area carries the viewport colour. The viewport is
    // held off the corners by the radius (see frameWidth), and that ring has to
    // read as part of the view instead of a gap around it.
    if (qobject_cast<const QAbstractScrollArea*>(widget)) {
      s.fill = viewportBackground(theme, widget);
    }

    // A popup â€” the combo box list is one â€” is its own window without
    // translucency, so it stays square for the same reason PE_PanelMenu does.
    const bool ownWindow = widget && widget->isWindow();
    fillRounded(painter, option->rect, ownWindow ? 0.0 : frameRadius(), s);

    return;
  }

  case PE_FrameTabBarBase: {
    const auto* bar = qstyleoption_cast<const QStyleOptionTabBarBase*>(option);
    if (!bar) {
      break;
    }
    painter->fillRect(tabEdge(option->rect, bar->shape, hairline()),
                      theme.border);

    return;
  }

  case PE_PanelMenu:
    // Square, not rounded: a popup is its own top-level window without
    // translucency, so rounded corners would expose whatever sits behind it.
    painter->fillRect(option->rect, theme.surface);
    return;

  case PE_FrameMenu: {
    Surface s;
    s.fill = QColor();
    s.border = theme.border;
    fillRounded(painter, option->rect, 0.0, s);

    return;
  }

  case PE_FrameTabWidget:
    // Nothing. The tab bar base already draws the line between the tabs and
    // the page; boxing the page as well would be the second border the design
    // system rejects.
    return;

  case PE_PanelScrollAreaCorner:
    // The square where two scroll bars meet. Base fills it with the window
    // colour, which cuts a notch out of a view whose bars carry the viewport
    // colour instead.
    painter->fillRect(option->rect, viewportBackground(theme, widget));
    return;

  case PE_PanelToolBar:
    // Same surface as CE_ToolBar. Base reaches this from CE_ToolBar, and
    // QStyleSheetStyle can call it on its own, so both paths have to agree.
    painter->fillRect(
        option->rect,
        requestedColor(option, widget, QPalette::Window, theme.window));
    return;

  case PE_IndicatorToolBarHandle:
    drawHandleLine(painter, option->rect,
                   option->state.testFlag(State_Horizontal), theme.border);
    return;

  case PE_IndicatorToolBarSeparator:
    // Quieter than the handle: it groups buttons, it does not move anything.
    drawHandleLine(painter, option->rect,
                   option->state.testFlag(State_Horizontal), theme.divider);
    return;

  case PE_IndicatorDockWidgetResizeHandle: {
    // A dock separator drags exactly like a splitter handle, so it has to look
    // like one. QCommonStyle has no case for this at all and paints nothing.
    //
    // The two disagree on the flag: QSplitterHandle sets State_Horizontal for a
    // horizontal splitter, QDockAreaLayout sets it for a vertical layout
    // (qdockarealayout.cpp, paintSep). Flip it or every separator comes out
    // rotated.
    QStyleOption separator(*option);
    separator.state.setFlag(State_Horizontal,
                            !option->state.testFlag(State_Horizontal));
    proxy()->drawControl(CE_Splitter, &separator, painter, widget);

    return;
  }

  case PE_FrameDefaultButton:
    // The accent fill already says "primary"; Qt's extra ring would be a
    // second border saying the same thing.
    return;

  case PE_FrameFocusRect: {
    // Replaces QCommonStyle's dotted marching-ants rectangle.
    Surface s;
    s.border = theme.focus;
    fillRounded(painter, option->rect, controlRadius(), s);

    return;
  }

  default:
    break;
  }

  Base::drawPrimitive(element, option, painter, widget);
}

void AstroCoreStyle::drawControl(ControlElement element,
                               const QStyleOption* option, QPainter* painter,
                               const QWidget* widget) const {
  Q_ASSERT(option);
  if (!option) {
    return;
  }

  const Theme& theme = d->theme();

  switch (element) {
  case CE_PushButtonBevel: {
    const auto* button = qstyleoption_cast<const QStyleOptionButton*>(option);
    if (!button) {
      break;
    }

    const bool flat = button->features.testFlag(QStyleOptionButton::Flat);
    drawButtonSurface(theme, option, widget, painter,
                      flat ? Fill::Flat : Fill::Control, isPrimary(option));

    if (button->features.testFlag(QStyleOptionButton::HasMenu)) {
      const int size =
          proxy()->pixelMetric(PM_MenuButtonIndicator, option, widget);
      QRect arrow(0, 0, size, size);
      arrow.moveCenter(
          QPoint(option->rect.right() - size / 2 -
                     config().button.menuIndicatorPadding,
                 option->rect.center().y()));
      drawChevron(painter, visualRect(option->direction, option->rect, arrow),
                  Qt::DownArrow, buttonForeground(theme, option, widget));
    }

    return;
  }

  case CE_MenuEmptyArea:
    painter->fillRect(option->rect, theme.surface);
    return;

  case CE_MenuBarEmptyArea:
    painter->fillRect(option->rect, theme.window);
    return;

  case CE_MenuBarItem: {
    const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option);
    if (!item) {
      break;
    }

    const bool enabled = option->state.testFlag(State_Enabled);
    const bool open = option->state.testFlag(State_Selected) ||
                      option->state.testFlag(State_Sunken);

    if (enabled && open) {
      // Same Highlight ramp as a menu row, so a menu bar and the popup it opens
      // cannot end up with two different selection colours.
      const QColor highlight =
          requestedColor(option, widget, QPalette::Highlight, theme.accent);
      Surface s;
      s.fill = theme.rampFor(highlight).subtle;
      s.border = QColor();
      fillRounded(painter, option->rect, controlRadius(), s);
    }

    int flags = Qt::AlignCenter | Qt::TextSingleLine;
    flags |= proxy()->styleHint(SH_UnderlineShortcut, option, widget)
                 ? Qt::TextShowMnemonic
                 : Qt::TextHideMnemonic;

    QPalette pal = item->palette;
    pal.setColor(QPalette::ButtonText,
                 requestedColor(option, widget, QPalette::ButtonText,
                                enabled ? theme.text : theme.textDisabled));
    proxy()->drawItemText(painter, option->rect, flags, pal, enabled, item->text,
                          QPalette::ButtonText);

    return;
  }

  case CE_MenuItem: {
    const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option);
    if (!item) {
      break;
    }

    const QRect rect = option->rect;
    const MenuColumns c = menuColumns(fontHeight(option, widget));
    const bool enabled = option->state.testFlag(State_Enabled);

    if (item->menuItemType == QStyleOptionMenuItem::Separator) {
      // Aligned with the text column, not the panel edge, so it separates the
      // labels rather than underlining the whole popup.
      painter->fillRect(QRect(rect.left() + c.textLeft(), rect.center().y(),
                              rect.width() - c.textLeft() - c.rightPadding,
                              hairline()),
                        theme.divider);

      return;
    }

    if (enabled && option->state.testFlag(State_Selected)) {
      // Subtle, per the design system: a menu row is scanned, not clicked at.
      // Off the Highlight ramp, so a named selection colour reaches the row the
      // same way the row's text now reaches ButtonText. rampFor(accent).subtle is
      // accentSubtle by construction, hence no branch.
      const int inset = config().menu.selectionInset;
      const QColor highlight =
          requestedColor(option, widget, QPalette::Highlight, theme.accent);
      Surface s;
      s.fill = theme.rampFor(highlight).subtle;
      s.border = QColor();
      fillRounded(painter, rect.adjusted(inset, 0, -inset, 0), controlRadius(),
                  s);
    }

    const QRect iconColumn = visualRect(
        option->direction, rect,
        QRect(rect.left() + c.leftPadding,
              rect.top() + (rect.height() - c.iconWidth) / 2, c.iconWidth,
              c.iconWidth));

    if (item->checkType != QStyleOptionMenuItem::NotCheckable && item->checked) {
      drawCheckMark(painter, iconColumn,
                    enabled ? theme.accent : theme.textDisabled);
    } else if (!item->icon.isNull()) {
      const int size = proxy()->pixelMetric(PM_SmallIconSize, option, widget);
      QRect box(0, 0, size, size);
      box.moveCenter(iconColumn.center());
      item->icon.paint(painter, box, Qt::AlignCenter,
                       enabled ? QIcon::Normal : QIcon::Disabled);
    }

    QString label;
    QString shortcut;
    splitMenuText(item->text, label, shortcut);

    int flags = Qt::AlignVCenter | Qt::TextSingleLine;
    flags |= proxy()->styleHint(SH_UnderlineShortcut, option, widget)
                 ? Qt::TextShowMnemonic
                 : Qt::TextHideMnemonic;

    const QRect textArea =
        rect.adjusted(c.textLeft(), 0, -(c.arrowWidth + c.rightPadding), 0);
    QPalette pal = item->palette;

    // Probed on ButtonText, painted through WindowText: that is the role
    // QStyleSheetStyle puts `color` in for a menu row, ours is just the slot we
    // hand QStyle::drawItemText. A request colours the shortcut too, the way
    // QCommonStyle does it -- the muted shortcut is our default, not a rule we
    // get to keep once somebody names a colour.
    const QColor asked = requestedColor(option, widget, QPalette::ButtonText);

    if (!label.isEmpty()) {
      pal.setColor(QPalette::WindowText,
                   asked.isValid() ? asked
                                   : (enabled ? theme.text : theme.textDisabled));
      proxy()->drawItemText(
          painter, visualRect(option->direction, rect, textArea),
          flags | visualAlignment(option->direction, Qt::AlignLeft), pal,
          enabled, label, QPalette::WindowText);
    }

    if (!shortcut.isEmpty()) {
      pal.setColor(QPalette::WindowText,
                   asked.isValid()
                       ? asked
                       : (enabled ? theme.textMuted : theme.textDisabled));
      proxy()->drawItemText(
          painter, visualRect(option->direction, rect, textArea),
          flags | visualAlignment(option->direction, Qt::AlignRight), pal,
          enabled, shortcut, QPalette::WindowText);
    }

    if (item->menuItemType == QStyleOptionMenuItem::SubMenu) {
      const QRect arrow = visualRect(
          option->direction, rect,
          QRect(rect.right() - c.rightPadding - c.arrowWidth + 1,
                rect.top() + (rect.height() - c.arrowWidth) / 2, c.arrowWidth,
                c.arrowWidth));
      drawChevron(painter, arrow,
                  option->direction == Qt::RightToLeft ? Qt::LeftArrow
                                                       : Qt::RightArrow,
                  enabled ? theme.textMuted : theme.textDisabled);
    }

    return;
  }

  case CE_TabBarTabShape: {
    const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option);
    if (!tab) {
      break;
    }

    const bool selected = option->state.testFlag(State_Selected);
    const bool active = option->state.testFlag(State_Enabled);

    if (!selected && active && option->state.testFlag(State_MouseOver)) {
      Surface s;
      s.fill = theme.controlHover;
      s.border = QColor();
      fillRounded(painter, option->rect,
                  resolveRadius(config().tab.radius, controlRadius()), s);
    }

    // A selected tab is marked by a bar on the edge facing the page, not by a
    // raised shape. One rule covers all four tab directions, and nothing has
    // to overlap or notch into anything else.
    if (selected) {
      painter->fillRect(
          tabEdge(option->rect, tab->shape,
                  static_cast<int>(config().tab.markerThickness)),
          active ? theme.accent : theme.accentDisabled);
    }

    return;
  }

  case CE_TabBarTab: {
    const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option);
    if (!tab) {
      break;
    }

    proxy()->drawControl(CE_TabBarTabShape, option, painter, widget);

    QStyleOptionTab label(*tab);
    // QTabBar::foregroundRole() is WindowText, so this is the role both routes
    // agree on -- the one QStyleSheetStyle fills in and the one the label reads.
    label.palette.setColor(
        QPalette::WindowText,
        requestedColor(option, widget, QPalette::WindowText,
                       option->state.testFlag(State_Selected) ? theme.text
                                                              : theme.textMuted));
    proxy()->drawControl(CE_TabBarTabLabel, &label, painter, widget);

    return;
  }

  case CE_TabBarTabLabel: {
    const auto* tab = qstyleoption_cast<const QStyleOptionTab*>(option);
    if (!tab) {
      break;
    }

    // QCommonStyle ends the label with a focus rect around the whole tab.
    // Arrow keys move the current tab along with the focus, so the marker on
    // the page edge already says which tab is focused.
    QStyleOptionTab plain(*tab);
    plain.state &= ~State_HasFocus;
    Base::drawControl(CE_TabBarTabLabel, &plain, painter, widget);

    return;
  }

  case CE_ProgressBarGroove:
    fillRounded(painter, option->rect, controlRadius(),
                surfaceOf(theme, Fill::Sunken, option->state));
    return;

  case CE_ProgressBarContents: {
    const auto* bar =
        qstyleoption_cast<const QStyleOptionProgressBar*>(option);
    if (!bar) {
      break;
    }

    Surface s;
    s.border = QColor();

    // Unconditional ramp, no branch on whether a colour was named: rampFor()
    // applied to the accent reproduces accentSubtle and accentDisabled exactly,
    // by construction. One bar, one ramp -- cheap enough not to special-case.
    // The label already reads HighlightedText (CE_ProgressBarLabel), so the fill
    // has to read Highlight or the two halves disagree.
    const Theme::Ramp ramp = theme.rampFor(
        requestedColor(option, widget, QPalette::Highlight, theme.accent));

    // minimum == maximum means "busy, length unknown". Without an animation
    // driver there is nothing honest to show as a position, so the whole
    // groove goes quiet-accent rather than reading as 0% or 100%.
    if (bar->minimum == bar->maximum) {
      s.fill = ramp.subtle;
      fillRounded(painter, option->rect, controlRadius(), s);

      return;
    }

    const bool horizontal = option->state.testFlag(State_Horizontal);
    QRect fill = progressFillRect(bar, horizontal);
    if (horizontal) {
      fill = visualRect(option->direction, option->rect, fill);
    }

    s.fill = option->state.testFlag(State_Enabled) ? ramp.fill : ramp.disabled;
    fillRounded(painter, fill, controlRadius(), s);

    return;
  }

  case CE_ProgressBarLabel: {
    const auto* bar =
        qstyleoption_cast<const QStyleOptionProgressBar*>(option);
    if (!bar || !bar->textVisible || bar->text.isEmpty()) {
      return;
    }

    const bool horizontal = option->state.testFlag(State_Horizontal);
    QRect fill = progressFillRect(bar, horizontal);
    if (horizontal) {
      fill = visualRect(option->direction, option->rect, fill);
    }

    const int flags = bar->textAlignment | Qt::AlignVCenter | Qt::TextSingleLine;
    const bool disabled = !option->state.testFlag(State_Enabled);

    // Two colours, two roles: the pass over the accent fill is the selected one
    // (`selection-color`, HighlightedText), the pass over the groove is ordinary
    // text. Fusion splits them the same way, so a stylesheet that names one gets
    // the pass it meant.
    const QColor onFill =
        requestedColor(option, widget, QPalette::HighlightedText,
                       disabled ? theme.textDisabled : theme.textOnAccent);
    const QColor onGroove = requestedColor(
        option, widget, QPalette::Text, disabled ? theme.textDisabled : theme.text);

    // The label can straddle the edge of the fill, so paint it twice under
    // complementary clips. One pass in a single colour is unreadable on
    // whichever side it does not match.
    painter->save();
    painter->setClipRect(fill);
    painter->setPen(onFill);
    painter->drawText(bar->rect, flags, bar->text);

    QRegion outside(bar->rect);
    outside -= fill;
    painter->setClipRegion(outside);
    painter->setPen(onGroove);
    painter->drawText(bar->rect, flags, bar->text);
    painter->restore();

    return;
  }

  case CE_HeaderSection: {
    const auto* header = qstyleoption_cast<const QStyleOptionHeader*>(option);
    if (!header) {
      break;
    }

    const bool horizontal = header->orientation == Qt::Horizontal;
    const bool enabled = option->state.testFlag(State_Enabled);

    QColor fill = theme.surfaceAlt;
    if (!enabled) {
      fill = theme.controlDisabled;
    } else if (option->state.testFlag(State_Sunken)) {
      fill = theme.controlPressed;
    } else if (option->state.testFlag(State_MouseOver)) {
      fill = theme.controlHover;
    }
    // The palette is the only route in for a header: QStyleSheetStyle sends
    // `QHeaderView::section { background-color }` to QWindowsStyle instead of us,
    // and a `::section` rule never reaches the widget palette either.
    const QColor asked = namedColor(option, widget, QPalette::Button);
    if (asked.isValid()) {
      fill = rampState(theme.rampFor(asked), option->state);
    }
    drawHeaderBackground(theme, painter, option->rect, horizontal,
                         option->direction, fill);

    // Divider on the trailing edge, inset so it reads as a column separator and
    // not as a continuation of the grid.
    const bool last = header->position == QStyleOptionHeader::End ||
                      header->position == QStyleOptionHeader::OnlyOneSection;
    if (!last && config().header.showDivider) {
      const int w = hairline();
      const int inset = config().header.dividerInset;
      const QRect divider =
          horizontal ? QRect(option->rect.right() - w + 1,
                             option->rect.top() + inset, w,
                             option->rect.height() - inset * 2)
                     : QRect(option->rect.left() + inset,
                             option->rect.bottom() - w + 1,
                             option->rect.width() - inset * 2, w);
      painter->fillRect(visualRect(option->direction, option->rect, divider),
                        theme.divider);
    }

    return;
  }

  case CE_HeaderLabel: {
    const auto* header = qstyleoption_cast<const QStyleOptionHeader*>(option);
    if (!header) {
      break;
    }

    const bool enabled = option->state.testFlag(State_Enabled);
    QRect r = option->rect;

    if (!header->icon.isNull()) {
      const int size = proxy()->pixelMetric(PM_SmallIconSize, option, widget);
      QRect icon(0, 0, size, size);
      icon.moveTo(r.left(), r.center().y() - size / 2);
      header->icon.paint(painter, visualRect(option->direction, r, icon),
                         Qt::AlignCenter,
                         enabled ? QIcon::Normal : QIcon::Disabled);
      r.setLeft(r.left() + size + config().header.margin);
    }

    // The sorted column â€” and one whose rows are selected â€” keeps the full text
    // colour. That makes the sort state readable without hunting for the arrow,
    // and replaces the bold font Base switches to.
    QColor color = theme.textMuted;
    if (!enabled) {
      color = theme.textDisabled;
    } else if (header->sortIndicator != QStyleOptionHeader::None ||
               option->state.testFlag(State_On)) {
      color = theme.text;
    }
    // QStyleSheetStyle always routes CE_HeaderLabel back to us with `color`
    // already in ButtonText, so this is the only chance the declaration gets.
    color = requestedColor(option, widget, QPalette::ButtonText, color);

    QPalette palette = option->palette;
    palette.setColor(QPalette::ButtonText, color);
    proxy()->drawItemText(
        painter, r, visualAlignment(option->direction, header->textAlignment),
        palette, enabled, header->text, QPalette::ButtonText);

    return;
  }

  case CE_HeaderEmptyArea: {
    // The strip past the last section. Left alone, QHeaderView shows its own
    // viewport background here, which is not the colour of the sections.
    const auto* view = qobject_cast<const QHeaderView*>(widget);
    const bool horizontal = view ? view->orientation() == Qt::Horizontal
                                 : option->state.testFlag(State_Horizontal);
    // Same fill as the sections, including a named one: the strip past the last
    // section has to stay the same surface, and it has no states of its own.
    const QColor asked = namedColor(option, widget, QPalette::Button);
    drawHeaderBackground(theme, painter, option->rect, horizontal,
                         option->direction,
                         asked.isValid() ? asked : theme.surfaceAlt);

    return;
  }

  case CE_Splitter: {
    // State_Horizontal means the splitter splits horizontally, so the handle
    // itself is a vertical bar.
    const bool active = option->state.testFlag(State_Enabled) &&
                        (option->state.testFlag(State_MouseOver) ||
                         option->state.testFlag(State_Sunken));

    // Window, same as a tool bar: both are gutters in the window colour, and a
    // splitter that ignored a repainted window would sit as a stripe in it.
    painter->fillRect(
        option->rect,
        requestedColor(option, widget, QPalette::Window, theme.window));

    // The grip only changes colour on hover, never size, so the layout never
    // shifts under the pointer.
    drawSplitterGrip(painter, option->rect,
                     option->state.testFlag(State_Horizontal),
                     active ? theme.accent : theme.borderStrong);

    return;
  }

  case CE_ToolBar:
    // Flat, in the window colour, with no line towards the content: a tool bar
    // is separated from what it acts on by space, not by a border.
    //
    // Base fills it with QPalette::Button and raises it with a qDrawShadePanel
    // bevel. That is what put a light 3D frame around AstroCore's window â€” its
    // form has three empty QToolBars (_spacerTop, _spacerLeft, _spacerRight)
    // used purely as gutters, and a bevelled Button-coloured panel is the last
    // thing an invisible spacer should look like.
    //
    // The Window override is not optional here: with a `background-color` and no
    // `border`, QStyleSheetStyle paints the requested colour and *then* delegates
    // to us, so a plain theme fill would cover what it just drew.
    painter->fillRect(
        option->rect,
        requestedColor(option, widget, QPalette::Window, theme.window));
    return;

  case CE_PushButton: {
    const auto* button = qstyleoption_cast<const QStyleOptionButton*>(option);
    if (!button) {
      break;
    }

    proxy()->drawControl(CE_PushButtonBevel, option, painter, widget);

    QStyleOptionButton label(*button);
    label.rect = proxy()->subElementRect(SE_PushButtonContents, option, widget);
    // A named ButtonText is already in label.palette and QCommonStyle reads it
    // from there, so the only cases left are a label that has to follow a named
    // surface, and the accent text on a primary button. Deliberately not
    // buttonForeground(): that one is the chevron's, and it is muted at rest.
    if (option->state.testFlag(State_Enabled)) {
      const QColor fill = namedColor(option, widget, QPalette::Button);
      // An inherited label colour counts: text colour is meant to cascade.
      const bool namedLabel =
          requestedColor(option, widget, QPalette::ButtonText).isValid();
      if (fill.isValid() && !namedLabel) {
        label.palette.setColor(QPalette::ButtonText, theme.rampFor(fill).text);
      } else if (isPrimary(option)) {
        label.palette.setColor(QPalette::ButtonText, theme.textOnAccent);
      }
    }
    proxy()->drawControl(CE_PushButtonLabel, &label, painter, widget);

    // Deliberately no focus rect: focus is the 2 px accent outline the bevel
    // already drew. Base would stack a second marker on top.
    return;
  }

  default:
    break;
  }

  Base::drawControl(element, option, painter, widget);
}

void AstroCoreStyle::drawComplexControl(ComplexControl control,
                                      const QStyleOptionComplex* option,
                                      QPainter* painter,
                                      const QWidget* widget) const {
  Q_ASSERT(option);
  if (!option) {
    return;
  }

  const Theme& theme = d->theme();
  const bool enabled = option->state.testFlag(State_Enabled);

  switch (control) {
  case CC_ComboBox: {
    const auto* combo = qstyleoption_cast<const QStyleOptionComboBox*>(option);
    if (!combo) {
      break;
    }

    if (combo->subControls & SC_ComboBoxFrame) {
      // An editable combo is a text field that happens to have a list; a
      // read-only one is a button that happens to show a value.
      Surface s = surfaceOf(theme, combo->editable ? Fill::Input : Fill::Control,
                            option->state);
      if (combo->editable) {
        s.fill = requestedColor(option, widget, QPalette::Base, s.fill);
      }
      if (option->state.testFlag(State_HasFocus)) {
        applyFocus(s, theme);
      }
      fillRounded(painter, option->rect,
                  resolveRadius(config().field.radius, controlRadius()), s);
    }

    if (combo->subControls & SC_ComboBoxArrow) {
      const QRect r =
          proxy()->subControlRect(CC_ComboBox, option, SC_ComboBoxArrow, widget);
      drawChevron(painter, r, Qt::DownArrow,
                  enabled ? theme.textMuted : theme.textDisabled);
    }

    return;
  }

  case CC_ScrollBar: {
    const auto* bar = qstyleoption_cast<const QStyleOptionSlider*>(option);
    if (!bar) {
      break;
    }

    const ScrollBarConfig& cfg = config().scrollBar;
    const bool horizontal = bar->orientation == Qt::Horizontal;

    // QScrollBar sets WA_OpaquePaintEvent, so nothing paints under the bar and
    // the style has to cover the whole rect itself. It gets the colour of the
    // surface it sits on, not a sunken one: a trough the full extent of the bar
    // reads as a black slot cut next to the content.
    painter->fillRect(option->rect, viewportBackground(theme, widget));

    // Track and handle are one stripe, inset off both long edges. At the
    // default 16 px extent the stripe is 8 px thick, so a pill radius lands
    // exactly on Radius::Control.
    const auto stripe = [&](const QRect& r) {
      return horizontal ? r.adjusted(0, cfg.handleInset, 0, -cfg.handleInset)
                        : r.adjusted(cfg.handleInset, 0, -cfg.handleInset, 0);
    };

    const QRect track = stripe(option->rect);
    if (track.isEmpty()) {
      return;
    }

    const qreal radius = resolveRadius(
        cfg.radius, (horizontal ? track.height() : track.width()) / 2.0);

    if (cfg.showTrack) {
      // The same groove colour as the slider and the progress bar, and it never
      // reacts to state: the track is not a target, and a groove that lights up
      // under the pointer competes with the handle that does.
      Surface t;
      t.border = QColor();
      t.fill = theme.surfaceSunken;
      fillRounded(painter, track, radius, t);
    }

    const QRect handle = stripe(proxy()->subControlRect(
        CC_ScrollBar, option, SC_ScrollBarSlider, widget));
    if (handle.isEmpty()) {
      return;
    }

    const bool active = bar->activeSubControls & SC_ScrollBarSlider;

    // The handle is ink, not a surface: it carries no border, so it takes the
    // text ramp rather than the control one â€” a disabled control colour on the
    // track would leave nothing to see.
    Surface s;
    s.border = QColor();
    s.fill = !enabled ? theme.textDisabled
             : active && option->state.testFlag(State_Sunken) ? theme.text
             : active && option->state.testFlag(State_MouseOver)
                 ? theme.textMuted
                 : theme.borderStrong;
    fillRounded(painter, handle, radius, s);

    return;
  }

  case CC_GroupBox: {
    const auto* box = qstyleoption_cast<const QStyleOptionGroupBox*>(option);
    if (!box) {
      break;
    }

    if (box->subControls & SC_GroupBoxFrame) {
      QStyleOptionFrame frame;
      frame.QStyleOption::operator=(*box);
      frame.rect =
          proxy()->subControlRect(CC_GroupBox, option, SC_GroupBoxFrame, widget);
      frame.features = box->features;
      frame.lineWidth = box->lineWidth;
      proxy()->drawPrimitive(PE_FrameGroupBox, &frame, painter, widget);
    }

    if (box->subControls & SC_GroupBoxCheckBox) {
      QStyleOptionButton check;
      check.QStyleOption::operator=(*box);
      check.rect = proxy()->subControlRect(CC_GroupBox, option,
                                           SC_GroupBoxCheckBox, widget);
      proxy()->drawPrimitive(PE_IndicatorCheckBox, &check, painter, widget);
    }

    if ((box->subControls & SC_GroupBoxLabel) && !box->text.isEmpty()) {
      int flags = box->textAlignment | Qt::AlignVCenter | Qt::TextSingleLine;
      flags |= proxy()->styleHint(SH_UnderlineShortcut, option, widget)
                   ? Qt::TextShowMnemonic
                   : Qt::TextHideMnemonic;

      proxy()->drawItemText(
          painter,
          proxy()->subControlRect(CC_GroupBox, option, SC_GroupBoxLabel, widget),
          flags, box->palette, enabled, box->text, QPalette::WindowText);
    }

    return;
  }

  case CC_SpinBox: {
    const auto* spin = qstyleoption_cast<const QStyleOptionSpinBox*>(option);
    if (!spin) {
      break;
    }

    if (spin->subControls & SC_SpinBoxFrame) {
      Surface s = surfaceOf(theme, Fill::Input, option->state);
      s.fill = requestedColor(option, widget, QPalette::Base, s.fill);
      if (option->state.testFlag(State_HasFocus)) {
        applyFocus(s, theme);
      }
      fillRounded(painter, option->rect,
                  resolveRadius(config().field.radius, controlRadius()), s);
    }

    // The steppers carry no fill of their own â€” the field already has an
    // outline, and boxing each arrow would put three borders in one control.
    const auto step = [&](SubControl sc, Qt::ArrowType direction,
                          QAbstractSpinBox::StepEnabledFlag flag) {
      if (!(spin->subControls & sc)) {
        return;
      }

      const bool usable = enabled && (spin->stepEnabled & flag);
      const bool active = spin->activeSubControls == sc;
      const QColor color =
          !usable ? theme.textDisabled
                  : (active && option->state.testFlag(State_Sunken)) ||
                            (active && option->state.testFlag(State_MouseOver))
                        ? theme.text
                        : theme.textMuted;

      drawChevron(painter,
                  proxy()->subControlRect(CC_SpinBox, option, sc, widget),
                  direction, color);
    };

    step(SC_SpinBoxUp, Qt::UpArrow, QAbstractSpinBox::StepUpEnabled);
    step(SC_SpinBoxDown, Qt::DownArrow, QAbstractSpinBox::StepDownEnabled);

    return;
  }

  case CC_Slider: {
    const auto* slider = qstyleoption_cast<const QStyleOptionSlider*>(option);
    if (!slider) {
      break;
    }

    // QSlider folds both RTL and inverted appearance into upsideDown and forces
    // the option to LeftToRight, so nothing here mirrors.
    const bool horizontal = slider->orientation == Qt::Horizontal;
    const QRect groove =
        proxy()->subControlRect(CC_Slider, slider, SC_SliderGroove, widget);
    const QRect handle =
        proxy()->subControlRect(CC_Slider, slider, SC_SliderHandle, widget);
    const int span = horizontal ? groove.width() - handle.width()
                                : groove.height() - handle.height();

    if (slider->subControls.testFlag(SC_SliderTickmarks) &&
        slider->tickPosition != QSlider::NoTicks) {
      const int interval = slider->tickInterval > 0 ? slider->tickInterval
                                                    : qMax(1, slider->pageStep);
      const qint64 count =
          (qint64(slider->maximum) - qint64(slider->minimum)) / interval;

      // More ticks than pixels is not a scale, it is a filled bar.
      if (span > 0 && count > 0 && count <= span) {
        const QColor color = enabled ? theme.border : theme.divider;
        const int length = config().slider.tickLength - hairline();
        const int origin = (horizontal ? groove.left() + handle.width() / 2
                                       : groove.top() + handle.height() / 2);

        for (int i = 0; i <= count; ++i) {
          const int at = origin + sliderPositionFromValue(
                                      slider->minimum, slider->maximum,
                                      slider->minimum + i * interval, span,
                                      slider->upsideDown);
          if (slider->tickPosition & QSlider::TicksAbove) {
            painter->fillRect(horizontal
                                  ? QRect(at, option->rect.top(), 1, length)
                                  : QRect(option->rect.left(), at, length, 1),
                              color);
          }
          if (slider->tickPosition & QSlider::TicksBelow) {
            painter->fillRect(
                horizontal
                    ? QRect(at, option->rect.bottom() - length + 1, 1, length)
                    : QRect(option->rect.right() - length + 1, at, length, 1),
                color);
          }
        }
      }
    }

    if (slider->subControls.testFlag(SC_SliderGroove)) {
      const qreal radius = config().slider.grooveThickness / 2.0;
      fillRounded(painter, groove, radius,
                  surfaceOf(theme, Fill::Sunken, option->state));

      // The travelled part of the track carries the accent, so the value can be
      // read off the groove instead of off the handle position.
      if (config().slider.showFill) {
        QRect filled = groove;
        if (horizontal) {
          if (slider->upsideDown) {
            filled.setLeft(handle.center().x());
          } else {
            filled.setRight(handle.center().x());
          }
        } else {
          if (slider->upsideDown) {
            filled.setTop(handle.center().y());
          } else {
            filled.setBottom(handle.center().y());
          }
        }

        Surface progress;
        progress.fill = enabled ? theme.accent : theme.accentDisabled;
        progress.border = QColor();
        fillRounded(painter, filled, radius, progress);
      }
    }

    if (slider->subControls.testFlag(SC_SliderHandle)) {
      // Hover has to follow the handle: initFrom() sets State_MouseOver for any
      // point inside the widget, which would light the handle up from the far
      // end of the groove.
      State handleState = option->state;
      handleState.setFlag(State_MouseOver,
                          slider->activeSubControls.testFlag(SC_SliderHandle));

      Surface s = surfaceOf(theme, Fill::Control, handleState);
      // The handle sits on top of the track, so it always needs the stronger
      // edge to separate the two.
      s.border = enabled ? theme.borderStrong : theme.divider;
      if (option->state.testFlag(State_HasFocus)) {
        applyFocus(s, theme);
      }
      fillRounded(painter, handle, handle.width() / 2.0, s);
    }

    return;
  }

  default:
    break;
  }

  Base::drawComplexControl(control, option, painter, widget);
}

void AstroCoreStyle::drawItemText(QPainter* painter, const QRect& rect, int flags,
                                const QPalette& pal, bool enabled,
                                const QString& text,
                                QPalette::ColorRole textRole) const {
  Base::drawItemText(painter, rect, flags, pal, enabled, text, textRole);
}

void AstroCoreStyle::drawItemPixmap(QPainter* painter, const QRect& rect,
                                  int alignment, const QPixmap& pixmap) const {
  Base::drawItemPixmap(painter, rect, alignment, pixmap);
}

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------

QRect AstroCoreStyle::subElementRect(SubElement element,
                                   const QStyleOption* option,
                                   const QWidget* widget) const {
  switch (element) {
  case SE_LineEditContents: {
    // Symmetric, so it needs no RTL mirroring. Base derives this from the
    // frame width alone, which leaves text against the rounded corner.
    const FieldConfig& cfg = config().field;

    return option->rect.adjusted(cfg.paddingH, cfg.textInsetV, -cfg.paddingH,
                                 -cfg.textInsetV);
  }

  case SE_HeaderArrow: {
    // Base pins the arrow with a hardcoded y + 5 and sizes it from the section
    // height, which lands off centre in a compact header.
    const auto* header = qstyleoption_cast<const QStyleOptionHeader*>(option);
    const int size = proxy()->pixelMetric(PM_HeaderMarkSize, option, widget);
    const int margin = proxy()->pixelMetric(PM_HeaderMargin, option, widget);
    QRect r(0, 0, size, size);

    if (!header || header->orientation == Qt::Horizontal) {
      r.moveTo(option->rect.right() - margin - size + 1,
               option->rect.center().y() - size / 2);

      return visualRect(option->direction, option->rect, r);
    }
    r.moveTo(option->rect.center().x() - size / 2,
             option->rect.bottom() - margin - size + 1);

    return r;
  }

  case SE_ItemViewItemFocusRect:
    // Base boxes the text alone, which reads as a line edit dropped into the
    // row. The current item is the whole item.
    return option->rect;

  default:
    break;
  }

  return Base::subElementRect(element, option, widget);
}

QRect AstroCoreStyle::subControlRect(ComplexControl control,
                                   const QStyleOptionComplex* option,
                                   SubControl subControl,
                                   const QWidget* widget) const {
  const int fh = fontHeight(option, widget);
  const QRect rect = option->rect;

  switch (control) {
  case CC_ComboBox: {
    const int column = stepperWidth(fh);
    const FieldConfig& cfg = config().field;

    switch (subControl) {
    case SC_ComboBoxFrame:
    case SC_ComboBoxListBoxPopup:
      return rect;
    case SC_ComboBoxArrow:
      return visualRect(option->direction, rect,
                        QRect(rect.right() - column + 1, rect.top(), column,
                              rect.height()));
    case SC_ComboBoxEditField:
      return visualRect(option->direction, rect,
                        rect.adjusted(cfg.paddingH, cfg.textInsetV, -column,
                                      -cfg.textInsetV));
    default:
      break;
    }

    break;
  }

  case CC_GroupBox: {
    const auto* box = qstyleoption_cast<const QStyleOptionGroupBox*>(option);
    if (!box) {
      break;
    }

    const bool checkable = box->subControls & SC_GroupBoxCheckBox;
    const int indicator =
        checkable ? proxy()->pixelMetric(PM_IndicatorWidth, option, widget) : 0;
    const int gap =
        checkable ? proxy()->pixelMetric(PM_CheckBoxLabelSpacing, option, widget)
                  : 0;
    const GroupBoxConfig& gb = config().groupBox;
    const int header = groupBoxHeaderHeight(box, fh, indicator);
    const int titleRow = header ? header - gb.titleGap : 0;

    switch (subControl) {
    case SC_GroupBoxFrame:
      // The title sits above the frame rather than in a notch cut out of it.
      // A rounded frame cannot carry a notch without clipping tricks, and a
      // section heading over a quiet container is the clearer reading anyway.
      return rect.adjusted(0, header, 0, 0);

    case SC_GroupBoxContents:
      return rect.adjusted(gb.paddingH, header + gb.paddingV, -gb.paddingH,
                           -gb.paddingV);

    case SC_GroupBoxCheckBox:
      return visualRect(option->direction, rect,
                        QRect(rect.left(), rect.top() + (titleRow - indicator) / 2,
                              indicator, indicator));

    case SC_GroupBoxLabel: {
      const int x = rect.left() + indicator + gap;
      const int available = rect.right() - x + 1;
      const int wanted =
          box->fontMetrics.size(Qt::TextSingleLine | Qt::TextShowMnemonic,
                                box->text)
              .width();

      return visualRect(option->direction, rect,
                        QRect(x, rect.top(), qMin(wanted, available), titleRow));
    }

    default:
      break;
    }

    break;
  }

  case CC_ScrollBar: {
    const auto* bar = qstyleoption_cast<const QStyleOptionSlider*>(option);
    if (!bar) {
      break;
    }

    switch (subControl) {
    case SC_ScrollBarAddLine:
    case SC_ScrollBarSubLine:
    case SC_ScrollBarFirst:
    case SC_ScrollBarLast:
      // No stepper buttons. Two tiny arrows at the ends of a scroll bar are
      // the least-used target in any interface, and an empty rect also stops
      // hitTestComplexControl from ever reporting them.
      return QRect();
    case SC_ScrollBarGroove:
      return rect;
    default:
      break;
    }

    const bool horizontal = bar->orientation == Qt::Horizontal;
    const int length = horizontal ? rect.width() : rect.height();
    const int span = bar->maximum - bar->minimum;
    const int denominator = span + bar->pageStep;

    int sliderLength = length;
    int sliderStart = 0;
    if (span > 0 && denominator > 0) {
      sliderLength =
          qBound(proxy()->pixelMetric(PM_ScrollBarSliderMin, option, widget),
                 int(qint64(bar->pageStep) * length / denominator), length);
      sliderStart = sliderPositionFromValue(bar->minimum, bar->maximum,
                                            bar->sliderPosition,
                                            length - sliderLength,
                                            bar->upsideDown);
    }

    int start = 0;
    int extent = length;
    switch (subControl) {
    case SC_ScrollBarSlider:
      start = sliderStart;
      extent = sliderLength;
      break;
    case SC_ScrollBarSubPage:
      extent = sliderStart;
      break;
    case SC_ScrollBarAddPage:
      start = sliderStart + sliderLength;
      extent = length - start;
      break;
    default:
      return Base::subControlRect(control, option, subControl, widget);
    }

    // Built in logical coordinates, mirrored once at the end.
    const QRect r = horizontal
                        ? QRect(rect.left() + start, rect.top(), extent,
                                rect.height())
                        : QRect(rect.left(), rect.top() + start, rect.width(),
                                extent);

    return horizontal ? visualRect(option->direction, rect, r) : r;
  }

  case CC_SpinBox: {
    const int column = stepperWidth(fh);
    const FieldConfig& cfg = config().field;
    // Split the stepper column down the middle. Base derives this from frame
    // widths it assumes are symmetric, which our padding is not.
    const int top = rect.height() / 2;

    switch (subControl) {
    case SC_SpinBoxFrame:
      return rect;
    case SC_SpinBoxUp:
      return visualRect(
          option->direction, rect,
          QRect(rect.right() - column + 1, rect.top(), column, top));
    case SC_SpinBoxDown:
      return visualRect(option->direction, rect,
                        QRect(rect.right() - column + 1, rect.top() + top,
                              column, rect.height() - top));
    case SC_SpinBoxEditField:
      return visualRect(option->direction, rect,
                        rect.adjusted(cfg.paddingH, cfg.textInsetV, -column,
                                      -cfg.textInsetV));
    default:
      break;
    }

    break;
  }

  case CC_Slider: {
    const auto* slider = qstyleoption_cast<const QStyleOptionSlider*>(option);
    if (!slider) {
      break;
    }

    const bool horizontal = slider->orientation == Qt::Horizontal;
    const QRect body = sliderBody(slider, horizontal);
    const int handleSize = sliderHandleSize(fh);

    switch (subControl) {
    case SC_SliderGroove:
      // The groove is the track *and* the travel range: QSlider turns a click
      // into a value from this rect's extent minus the handle, so it has to span
      // the whole body even though it is painted thin.
      return centeredBand(body, config().slider.grooveThickness, horizontal);

    case SC_SliderHandle: {
      const int span = (horizontal ? body.width() : body.height()) - handleSize;
      const int at = sliderPositionFromValue(slider->minimum, slider->maximum,
                                             slider->sliderPosition,
                                             qMax(0, span), slider->upsideDown);
      QRect handle = centeredBand(body, handleSize, horizontal);
      if (horizontal) {
        handle.setWidth(handleSize);
        handle.moveLeft(body.left() + at);
      } else {
        handle.setHeight(handleSize);
        handle.moveTop(body.top() + at);
      }

      return handle;
    }

    case SC_SliderTickmarks:
      // The bands sit on either side of the body, so the whole control is the
      // only rect that covers them.
      return slider->tickPosition == QSlider::NoTicks ? QRect() : rect;

    default:
      break;
    }

    break;
  }

  default:
    break;
  }

  return Base::subControlRect(control, option, subControl, widget);
}

QSize AstroCoreStyle::sizeFromContents(ContentsType type,
                                     const QStyleOption* option,
                                     const QSize& contentsSize,
                                     const QWidget* widget) const {
  switch (type) {
  case CT_PushButton: {
    const auto* button = qstyleoption_cast<const QStyleOptionButton*>(option);
    const int fh = fontHeight(option, widget);
    const ButtonConfig& cfg = config().button;

    // Same height as the fields â€” QPushButton reports real content here, so a
    // tall icon can still raise it.
    const int minHeight = cfg.matchFieldHeight ? fieldHeight(fh) : 0;
    QSize size(contentsSize.width() + cfg.paddingH * 2,
               qMax(minHeight, contentsSize.height() + cfg.paddingV * 2));

    if (button) {
      if (button->features.testFlag(QStyleOptionButton::HasMenu)) {
        size.rwidth() +=
            proxy()->pixelMetric(PM_MenuButtonIndicator, option, widget);
      }
      // Keep short labels from collapsing into a stub, but leave icon-only
      // buttons alone â€” a toolbar of 80 px squares is not what anyone wants.
      if (!button->text.isEmpty() && cfg.minWidthFactor > 0) {
        size.setWidth(qMax(size.width(), fh * cfg.minWidthFactor));
      }
    }

    return size;
  }

  // One height rule for every field-shaped control, so a form of mixed combo
  // boxes, spin boxes and line edits comes out on a single baseline.
  case CT_LineEdit:
    // Here contentsSize really is content, so a tall action icon may raise it.
    return QSize(contentsSize.width() + config().field.paddingH * 2,
                 qMax(fieldHeight(fontHeight(option, widget)),
                      contentsSize.height()));

  case CT_SpinBox:
    // Always pre-padded by QAbstractSpinBox â€” its height is ignored on purpose.
    return QSize(contentsSize.width() + config().field.paddingH +
                     stepperWidth(fontHeight(option, widget)),
                 fieldHeight(fontHeight(option, widget)));

  case CT_MenuItem: {
    const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option);
    if (!item) {
      break;
    }

    const int fh = fontHeight(option, widget);
    const MenuConfig& cfg = config().menu;

    // A separator is a line plus the air around it, never a text row.
    if (item->menuItemType == QStyleOptionMenuItem::Separator) {
      return QSize(contentsSize.width(), cfg.itemPaddingV * 2 + hairline());
    }

    // QMenu adds the shortcut column itself after this returns, so only the
    // chrome around the label belongs here.
    return QSize(contentsSize.width() + menuColumns(fh).chrome(),
                 qMax(fh, contentsSize.height()) + cfg.itemPaddingV * 2);
  }

  case CT_MenuBarItem:
    return QSize(contentsSize.width() + config().menuBar.itemPaddingH * 2,
                 contentsSize.height() + config().menuBar.itemPaddingV * 2);

  case CT_ItemViewItem: {
    // Rows land on the same height as a header section so a view reads as one
    // grid. Qt's own item height is the text height plus two pixels, which packs
    // a table tighter than anything else in the style.
    QSize size = Base::sizeFromContents(type, option, contentsSize, widget);
    size.setHeight(qMax(size.height(), rowHeight(fontHeight(option, widget))));

    return size;
  }

  case CT_ComboBox: {
    const auto* combo = qstyleoption_cast<const QStyleOptionComboBox*>(option);
    const int fh = fontHeight(option, widget);
    const FieldConfig& cfg = config().field;

    // Only a read-only combo reports bare content, so only it can be padded
    // again â€” and it is the one that may carry item icons taller than a line
    // of text.
    const int content = (combo && !combo->editable)
                            ? contentsSize.height() + cfg.paddingV * 2
                            : 0;

    return QSize(contentsSize.width() + cfg.paddingH + stepperWidth(fh),
                 qMax(fieldHeight(fh), content));
  }

  default:
    break;
  }

  return Base::sizeFromContents(type, option, contentsSize, widget);
}

QRect AstroCoreStyle::itemTextRect(const QFontMetrics& metrics, const QRect& rect,
                                 int flags, bool enabled,
                                 const QString& text) const {
  return Base::itemTextRect(metrics, rect, flags, enabled, text);
}

QRect AstroCoreStyle::itemPixmapRect(const QRect& rect, int flags,
                                   const QPixmap& pixmap) const {
  return Base::itemPixmapRect(rect, flags, pixmap);
}

QStyle::SubControl
AstroCoreStyle::hitTestComplexControl(ComplexControl control,
                                    const QStyleOptionComplex* option,
                                    const QPoint& position,
                                    const QWidget* widget) const {
  return Base::hitTestComplexControl(control, option, position, widget);
}

// ---------------------------------------------------------------------------
// Metrics and hints
// ---------------------------------------------------------------------------

// Everything here is in logical pixels and comes from Spacing/Stroke or from
// the font height. No dpiScaled() -- Qt 6 already hands us logical coordinates,
// and the old style scaled a second time on top of that.
int AstroCoreStyle::pixelMetric(PixelMetric metric, const QStyleOption* option,
                              const QWidget* widget) const {
  switch (metric) {
  // --- frames. One hairline everywhere, or nothing at all. ---
  case PM_DefaultFrameWidth:
    // Only a scroll area is wider than a hairline here, and only because a
    // rounded frame needs the room â€” QFrame turns this into the contents rect
    // its viewport and scroll bars are laid out in.
    return frameWidth(widget);
  case PM_SpinBoxFrameWidth:
  case PM_ComboBoxFrameWidth:
  case PM_MenuPanelWidth:
  case PM_DockWidgetFrameWidth:
  case PM_ToolTipLabelFrameWidth:
    return hairline();
  case PM_MenuBarPanelWidth:
  case PM_ToolBarFrameWidth:
  case PM_TabBarBaseOverlap:
    return 0;

  // --- buttons. No bevel, so nothing shifts when pressed. ---
  case PM_ButtonMargin:
    // Only QCommonStyle::CT_PushButton reads this, and we override that, so it
    // is here for a stylesheet's benefit rather than for our own geometry.
    return config().button.paddingV;
  case PM_ButtonDefaultIndicator:
  case PM_ButtonShiftHorizontal:
  case PM_ButtonShiftVertical:
    return 0;
  case PM_MenuButtonIndicator: {
    const ButtonConfig& cfg = config().button;

    return qMax(cfg.menuIndicatorMin,
                static_cast<int>(fontHeight(option, widget) *
                                 cfg.menuIndicatorScale)) +
           cfg.menuIndicatorPadding;
  }

  // --- indicators ---
  case PM_IndicatorWidth:
  case PM_IndicatorHeight:
  case PM_ExclusiveIndicatorWidth:
  case PM_ExclusiveIndicatorHeight:
    return indicatorSize(fontHeight(option, widget));
  case PM_CheckBoxLabelSpacing:
  case PM_RadioButtonLabelSpacing:
    return config().indicator.labelSpacing;

  // --- menus and menu bar. QCommonStyle leaves these at zero, which is why
  // the baseline menu bar reads as one run-on word. ---
  case PM_MenuBarHMargin:
  case PM_MenuBarVMargin:
    return config().menuBar.panelMargin;
  case PM_MenuBarItemSpacing:
    return config().menuBar.itemSpacing;
  case PM_MenuHMargin:
  case PM_MenuVMargin:
    return config().menu.panelMargin;
  case PM_SubMenuOverlap:
    return 0;

  // --- tabs. Flat shapes, so nothing overlaps and nothing shifts when
  // selected. QTabBar adds these to the label size before calling
  // sizeFromContents, which is why CT_TabBarTab needs no override. ---
  case PM_TabBarTabHSpace:
    return config().tab.paddingH * 2;
  case PM_TabBarTabVSpace:
    return config().tab.paddingV * 2;
  case PM_TabBarTabOverlap:
  case PM_TabBarTabShiftHorizontal:
  case PM_TabBarTabShiftVertical:
    return 0;

  // --- tool bar ---
  case PM_ToolBarItemSpacing:
    return config().toolBar.itemSpacing;
  case PM_ToolBarItemMargin:
  case PM_ToolBarExtensionExtent:
    return 0;
  case PM_ToolBarHandleExtent:
    return config().toolBar.handleExtent;
  case PM_ToolBarSeparatorExtent:
    return config().toolBar.separatorExtent;

  // --- scroll bar. Slim, and long enough to stay grabbable. The extent has
  // to leave room for the handle inset on both sides: 16 gives an 8 px handle,
  // 14 would give 6 and read as a hairline. ---
  case PM_ScrollBarExtent:
    return qMax(config().scrollBar.minExtent, fontHeight(option, widget));
  case PM_ScrollBarSliderMin:
    return config().scrollBar.handleMin;

  // --- headers. Base insets the label by this margin on all four sides, so it
  // is what makes a section exactly as tall as a row. ---
  case PM_HeaderMargin:
  case PM_HeaderGripMargin:
    return config().header.margin;
  case PM_HeaderMarkSize:
    return qMax(config().header.markSizeMin, fontHeight(option, widget) / 2);
  case PM_HeaderDefaultSectionSizeVertical:
    return rowHeight(fontHeight(option, widget));

  // --- item views ---
  case PM_TreeViewIndentation:
    return config().itemView.indentation;
  case PM_FocusFrameHMargin:
    // Base insets item text by this plus one, and a header label by
    // PM_HeaderMargin. Both landing on the same value is what lines a column
    // header up with the cells under it.
    return config().header.margin - hairline();

  // --- slider ---
  case PM_SliderThickness:
    // The control's own extent: handle plus room for the focus ring.
    return sliderHandleSize(fontHeight(option, widget)) +
           config().slider.handlePadding;
  case PM_SliderControlThickness:
  case PM_SliderLength:
    return sliderHandleSize(fontHeight(option, widget));
  case PM_SliderTickmarkOffset:
    return config().slider.tickLength;

  // --- splitters and docks ---
  case PM_SplitterWidth:
  case PM_DockWidgetSeparatorExtent:
    return config().splitter.width;
  case PM_DockWidgetTitleMargin:
    return config().dock.titleMargin;

  // --- layout. Defaults to 8 rather than Md: AstroCore packs dense machine
  // panels, and 16 px margins would reflow every one of them. ---
  case PM_LayoutLeftMargin:
  case PM_LayoutRightMargin:
  case PM_LayoutTopMargin:
  case PM_LayoutBottomMargin:
    return config().layout.margin;
  case PM_LayoutHorizontalSpacing:
  case PM_LayoutVerticalSpacing:
    return config().layout.spacing;

  default:
    break;
  }

  return Base::pixelMetric(metric, option, widget);
}

int AstroCoreStyle::layoutSpacing(QSizePolicy::ControlType control1,
                                QSizePolicy::ControlType control2,
                                Qt::Orientation orientation,
                                const QStyleOption* option,
                                const QWidget* widget) const {
  Q_UNUSED(control1);
  Q_UNUSED(control2);
  Q_UNUSED(orientation);
  Q_UNUSED(option);
  Q_UNUSED(widget);

  // One spacing for every control pairing. Qt's default table varies the gap
  // by control type, which breaks the single 4 px grid.
  return config().layout.spacing;
}

int AstroCoreStyle::styleHint(StyleHint hint, const QStyleOption* option,
                            const QWidget* widget,
                            QStyleHintReturn* returnData) const {
  switch (hint) {
  case SH_Widget_Animate:
    // Kept from the old style: layout animations stall on large windows.
    return config().behavior.animations ? 1 : 0;

  case SH_ItemView_ShowDecorationSelected:
    // Selection covers the icon column too. Without this the decoration sits in
    // an unpainted island inside a highlighted row.
    return config().itemView.decorationSelected ? 1 : 0;

  case SH_Table_GridLineColor:
    // Grid lines are dividers, not borders â€” Base picks QPalette::Mid, which is
    // part of the 3D ramp and far too strong for a dense table.
    return static_cast<int>(d->theme().divider.rgb());

  case SH_Header_ArrowAlignment:
    // Matches SE_HeaderArrow. Only a stylesheet reads this, and in AstroCore
    // there is one.
    return Qt::AlignRight | Qt::AlignVCenter;

  default:
    break;
  }

  return Base::styleHint(hint, option, widget, returnData);
}

// ---------------------------------------------------------------------------
// Icons
// ---------------------------------------------------------------------------

QIcon AstroCoreStyle::standardIcon(StandardPixmap standardPixmap,
                                 const QStyleOption* option,
                                 const QWidget* widget) const {
  // TODO step 9: own icon set; the old style had no override at all.
  return Base::standardIcon(standardPixmap, option, widget);
}

QPixmap AstroCoreStyle::generatedIconPixmap(QIcon::Mode iconMode,
                                          const QPixmap& pixmap,
                                          const QStyleOption* option) const {
  return Base::generatedIconPixmap(iconMode, pixmap, option);
}

// ---------------------------------------------------------------------------
// Widget setup
// ---------------------------------------------------------------------------

void AstroCoreStyle::polish(QApplication* app) {
  d->watchColorScheme(this);
  Base::polish(app);
}

void AstroCoreStyle::polish(QWidget* widget) {
  // Only widget attributes belong here â€” no geometry cached into widget
  // properties the way the old style did.
  //
  // Without WA_Hover, Qt never sends enter/leave events to these widgets and
  // every hover colour in the style is dead code. Buttons and the like get it
  // from Qt already; scroll bars, sliders and splitter handles do not.
  if (qobject_cast<QAbstractButton*>(widget) ||
      qobject_cast<QAbstractSlider*>(widget) ||
      qobject_cast<QAbstractSpinBox*>(widget) ||
      qobject_cast<QComboBox*>(widget) ||
      qobject_cast<QProgressBar*>(widget) ||
      qobject_cast<QSplitterHandle*>(widget)) {
    widget->setAttribute(Qt::WA_Hover, true);
  }

  Base::polish(widget);
}

void AstroCoreStyle::unpolish(QApplication* app) {
  d->unwatchColorScheme();
  Base::unpolish(app);
}

void AstroCoreStyle::unpolish(QWidget* widget) { Base::unpolish(widget); }

// Projects which don't use moc can define PHANTOM_NO_MOC to skip this include,
// but they still have to deal with the Q_OBJECT macro in the header.
#ifndef PHANTOM_NO_MOC
#include "moc_astrocore-style.cpp"
#endif


