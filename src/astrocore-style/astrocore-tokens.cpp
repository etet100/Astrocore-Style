#include "astrocore-tokens.h"

#include "astrocore-color.h"

#include <QtGui/qguiapplication.h>
#include <QtGui/qstylehints.h>

namespace AstroCore {

const PaletteSpec& PaletteSpec::builtin() {
  static const PaletteSpec instance;

  return instance;
}

namespace {

// Semantic and accent colors sit lighter on dark themes so they keep their
// contrast against the background instead of sinking into it.
constexpr qreal VividLight = 0.52;
constexpr qreal VividDark = 0.62;

// Subtle variants: same hue, desaturated, pushed to the far end of the ramp.
// The dark end has to clear `surface` (0.20) by enough to be seen â€” this is the
// hover colour of every menu item and item view row.
constexpr qreal SubtleSat = 0.28;
constexpr qreal SubtleLLight = 0.93;
constexpr qreal SubtleLDark = 0.28;

// Hover and pressed on a neutral control carry a trace of the accent. Well
// below SubtleSat, which marks a checked toggle and must stay distinct.
constexpr qreal HoverSat = 0.20;
constexpr qreal PressedSat = 0.26;

QColor neutral(const PaletteSpec& spec, qreal l) {
  return Hsl(spec.neutralHue, spec.neutralSat, l).toQColor();
}

QColor tint(qreal h, qreal s, qreal l) { return Hsl(h, s, l).toQColor(); }

QColor shiftL(const QColor& c, qreal delta) {
  Hsl hsl = Hsl::ofQColor(c);
  hsl.l = saturate(hsl.l + delta);

  return hsl.toQColor();
}

QColor subtleOf(const QColor& c, bool dark) {
  Hsl hsl = Hsl::ofQColor(c);

  return Hsl(hsl.h, SubtleSat, dark ? SubtleLDark : SubtleLLight).toQColor();
}

// Desaturate towards the neutral ramp â€” how every disabled color is built.
QColor quench(const QColor& c, qreal l) {
  Hsl hsl = Hsl::ofQColor(c);

  return Hsl(hsl.h, hsl.s * 0.25, l).toQColor();
}

qreal lightnessOf(const QColor& c) { return Hsl::ofQColor(c).l; }

// Dark or light, for the whole application.
//
// QStyleHints is what an application or the desktop declares on purpose, and it
// is the only signal that cannot be a leftover. A palette is evidence, not a
// declaration, and it can lie: Qt hands a few widget classes a palette from the
// platform theme rather than from the application, so on Windows a QMenu is
// given the light system menu palette inside a dark application. An application
// that colours itself with a stylesheet can also leave the palette untouched
// entirely. The palette only gets a vote when nobody has declared anything.
bool prefersDark(const QPalette& palette) {
  if (const QStyleHints* hints = QGuiApplication::styleHints()) {
    switch (hints->colorScheme()) {
    case Qt::ColorScheme::Dark:
      return true;
    case Qt::ColorScheme::Light:
      return false;
    case Qt::ColorScheme::Unknown:
      break;
    }
  }

  const QColor window = palette.color(QPalette::Active, QPalette::Window);

  return window.isValid() && lightnessOf(window) < 0.5;
}

} // namespace

Theme::Ramp Theme::rampFor(const QColor& base) const {
  // Hover and pressed both move away from the background â€” darker on a light
  // theme, lighter on a dark one â€” with pressed going twice as far. Same
  // direction as the neutral control ramp, so a default button and a plain one
  // react to the pointer the same way.
  const qreal step = dark ? 0.06 : -0.06;

  Ramp r;
  r.fill = base;
  r.hover = shiftL(base, step);
  r.pressed = shiftL(base, step * 2.0);
  r.subtle = subtleOf(base, dark);
  r.disabled = quench(base, dark ? 0.34 : 0.78);

  // Pick whichever of the two ramp ends actually contrasts with the fill,
  // instead of assuming white always works.
  auto neutral = [this](qreal l) { return Hsl(m_neutralHue, m_neutralSat, l).toQColor(); };
  r.text = lightnessOf(base) > 0.62 ? neutral(0.14) : neutral(0.98);

  return r;
}

void Theme::deriveAccent() {
  // One formula, one place. Keeping a second copy of the ramp here is how the
  // accent and a per-widget colour would drift apart.
  const Ramp r = rampFor(accent);
  accentHover = r.hover;
  accentPressed = r.pressed;
  accentSubtle = r.subtle;
  accentDisabled = r.disabled;
  textOnAccent = r.text;

  // A neutral control reacts to the pointer with hue, not with lightness
  // alone. On a light theme the ramp has barely 15 steps of headroom above
  // `window`, so a pure gray hover is nearly invisible however far it moves;
  // the same step carrying a little accent is not. Menus and item views
  // already hover this way, so buttons, tabs and headers now match them.
  const qreal accentHue = Hsl::ofQColor(accent).h;
  controlHover = tint(accentHue, HoverSat, dark ? 0.32 : 0.90);
  controlPressed = tint(accentHue, PressedSat, dark ? 0.38 : 0.84);

  focus = accent;
  info = accent;
  infoSubtle = accentSubtle;
}

Theme Theme::builtin(bool dark, const PaletteSpec& spec) {
  Theme t;
  t.dark = dark;
  t.m_neutralHue = spec.neutralHue;
  t.m_neutralSat = spec.neutralSat;

  if (dark) {
    t.window = neutral(spec, 0.16);
    t.surface = neutral(spec, 0.20);
    t.surfaceAlt = neutral(spec, 0.23);
    t.surfaceSunken = neutral(spec, 0.13);

    t.text = neutral(spec, 0.92);
    t.textMuted = neutral(spec, 0.64);
    t.textDisabled = neutral(spec, 0.42);

    t.border = neutral(spec, 0.30);
    t.borderStrong = neutral(spec, 0.44);
    t.divider = neutral(spec, 0.26);

    // controlHover and controlPressed come from deriveAccent().
    t.control = neutral(spec, 0.26);
    t.controlDisabled = neutral(spec, 0.22);

    // Above the window, below `control`: the shape reads without the button
    // claiming to be raised. Same value as controlDisabled here, which already
    // clears the window on dark â€” the two only part on light.
    t.controlQuiet = neutral(spec, 0.22);

    t.shadow = neutral(spec, 0.10);
  } else {
    t.window = neutral(spec, 0.96);
    t.surface = neutral(spec, 1.00);
    t.surfaceAlt = neutral(spec, 0.975);
    t.surfaceSunken = neutral(spec, 0.92);

    t.text = neutral(spec, 0.20);
    t.textMuted = neutral(spec, 0.46);
    t.textDisabled = neutral(spec, 0.68);

    // A light control has nowhere to hide: its fill sits between `window`
    // (0.96) and `surface` (1.00), so on either background the fill alone is
    // worth a handful of steps and the shape has to come from the outline.
    // Dark needs none of this â€” a hairline at 0.30 already stands out against
    // a 0.16 window.
    t.border = neutral(spec, 0.78);
    t.borderStrong = neutral(spec, 0.60);
    t.divider = neutral(spec, 0.91);

    // controlHover and controlPressed come from deriveAccent().
    t.control = neutral(spec, 0.985);
    t.controlDisabled = neutral(spec, 0.96);

    // The one fill that goes the other way. Between `window` (0.96) and
    // `control` (0.985) there is barely a step to be had, and a borderless
    // fill has nothing else to read by, so it drops below the window instead.
    // controlHover (0.90) is darker still, so hover keeps its direction.
    t.controlQuiet = neutral(spec, 0.92);

    t.shadow = neutral(spec, 0.80);
  }

  const qreal vivid = dark ? VividDark : VividLight;
  t.accent = tint(spec.accentHue, spec.accentSat, vivid);
  t.error = tint(spec.errorHue, spec.semanticSat, vivid);
  t.warning = tint(spec.warningHue, spec.semanticSat, vivid);
  t.success = tint(spec.successHue, spec.semanticSat, vivid);

  t.errorSubtle = subtleOf(t.error, dark);
  t.warningSubtle = subtleOf(t.warning, dark);
  t.successSubtle = subtleOf(t.success, dark);

  t.deriveAccent();

  return t;
}

Theme Theme::resolve(const QPalette& palette, const PaletteSpec& spec) {
  Theme t = builtin(prefersDark(palette), spec);

  const QColor highlight = palette.color(QPalette::Active, QPalette::Highlight);
  if (highlight.isValid()) {
    t.accent = highlight;
    t.deriveAccent();
  }

  return t;
}

void Theme::writeTo(QPalette& palette) const {
  palette.setColor(QPalette::Window, window);
  palette.setColor(QPalette::WindowText, text);
  palette.setColor(QPalette::Base, surface);
  palette.setColor(QPalette::AlternateBase, surfaceAlt);
  palette.setColor(QPalette::Text, text);
  palette.setColor(QPalette::PlaceholderText, textMuted);
  palette.setColor(QPalette::Button, control);
  palette.setColor(QPalette::ButtonText, text);
  palette.setColor(QPalette::BrightText, textOnAccent);

  auto neutral = [this](qreal l) { return Hsl(m_neutralHue, m_neutralSat, l).toQColor(); };

  palette.setColor(QPalette::ToolTipBase, dark ? surfaceAlt : neutral(0.18));
  palette.setColor(QPalette::ToolTipText, dark ? text : neutral(0.97));

  palette.setColor(QPalette::Highlight, accent);
  palette.setColor(QPalette::HighlightedText, textOnAccent);
  palette.setColor(QPalette::Link, accent);
  palette.setColor(QPalette::LinkVisited, shiftL(accent, dark ? -0.12 : 0.12));

  // Phantom draws no bevels, but QCommonStyle still reads these for whatever
  // it renders on our behalf. Qt assumes a monotonic Light > Midlight > Mid >
  // Dark > Shadow ramp, so these cannot be mapped onto our semantic slots:
  // borderStrong is *lighter* than border on a dark theme, which inverts every
  // shaded frame. Give Qt its own ordered ramp instead.
  palette.setColor(QPalette::Light, neutral(dark ? 0.40 : 1.00));
  palette.setColor(QPalette::Midlight, neutral(dark ? 0.33 : 0.97));
  palette.setColor(QPalette::Mid, neutral(dark ? 0.24 : 0.84));
  palette.setColor(QPalette::Dark, neutral(dark ? 0.18 : 0.62));
  palette.setColor(QPalette::Shadow, shadow);

  for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText,
                    QPalette::HighlightedText}) {
    palette.setColor(QPalette::Disabled, role, textDisabled);
  }
  palette.setColor(QPalette::Disabled, QPalette::Base, controlDisabled);
  palette.setColor(QPalette::Disabled, QPalette::Button, controlDisabled);
  palette.setColor(QPalette::Disabled, QPalette::Highlight, accentDisabled);
}

QPalette Theme::toPalette() const {
  QPalette palette;
  writeTo(palette);

  return palette;
}

} // namespace AstroCore


