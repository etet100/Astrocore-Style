// AstroCoreStyle â€” design tokens.
//
// Single source of truth for every value the style paints with: colors,
// spacing, radii and stroke widths. Nothing in AstroCoreStyle.cpp may hardcode a
// number or a QColor that belongs here.
//
// Colors are generated from HSLuv ramps instead of being listed as hex, so the
// light and dark themes are the same ramp read from opposite ends and stay
// perceptually consistent. See astrocore-color.h.

#ifndef ASTROCORETOKENS_H
#define ASTROCORETOKENS_H

#include <QtGui/qcolor.h>
#include <QtGui/qpalette.h>

namespace AstroCore {

// The hues and saturations that give one palette its identity. Everything
// else Theme::builtin() computes (lightness ramps, hover/pressed shifts, the
// dark/light split) is a fixed formula applied to these inputs, so two
// palettes with different PaletteSpecs still feel like the same design
// system. See astrocore-palette.h to register more than one and switch the
// active one at runtime.
struct PaletteSpec {
  qreal neutralHue = 250.0; // trace of hue in every gray, keeps them from reading muddy
  qreal neutralSat = 0.06;

  qreal accentHue = 255.0;
  qreal accentSat = 0.85;

  qreal errorHue = 12.0;
  qreal warningHue = 45.0;
  qreal successHue = 128.0;
  qreal semanticSat = 0.80;

  // The palette Theme::builtin() has always painted with.
  static const PaletteSpec& builtin();
};

// 4 px grid. Logical pixels â€” Qt 6 applies the device pixel ratio itself, so
// the style must never scale these a second time.
namespace Spacing {
inline constexpr int Xs = 4;
inline constexpr int Sm = 8;
inline constexpr int Md = 16;
inline constexpr int Lg = 24;
inline constexpr int Xl = 32;
} // namespace Spacing

// Two radii, no more. Every rounded rect in the style picks one of them.
namespace Radius {
inline constexpr qreal Control = 4.0;   // buttons, inputs, tabs, indicators
inline constexpr qreal Container = 8.0; // group boxes, popups, dialogs
} // namespace Radius

namespace Stroke {
inline constexpr qreal Hairline = 1.0; // every border in the style
inline constexpr qreal Focus = 2.0;    // focus ring only
} // namespace Stroke

// Resolved colors for one theme. Slots are named by meaning, not by shade, so
// a widget asks for `border` and never for "gray 40".
struct Theme {
  bool dark = false;

  // Surfaces
  QColor window;        // application background
  QColor surface;       // working surfaces: views, inputs, popups
  QColor surfaceAlt;    // alternating rows, header sections
  QColor surfaceSunken; // grooves: progress, scroll bar, slider

  // Text
  QColor text;
  QColor textMuted; // secondary text, placeholders
  QColor textDisabled;
  QColor textOnAccent;

  // Lines
  QColor border;       // default 1 px outline, deliberately low contrast
  QColor borderStrong; // hover and emphasis
  QColor divider;      // separators inside a surface

  // Control fills: button, combo, spin, tab. The rest and disabled fills are
  // neutral; hover and pressed are tinted towards the accent, so they follow a
  // palette that overrides Highlight.
  QColor control;
  QColor controlHover;
  QColor controlPressed;
  QColor controlDisabled;

  // The least a fill can be and still give a control a shape of its own, for
  // the two places the fills above leave none: a flat button at rest, and a
  // disabled one whose fill lands on the window colour. Opt-in through
  // ButtonConfig::quietBackground / disabledBackground.
  QColor controlQuiet;

  // Accent
  QColor accent;
  QColor accentHover;
  QColor accentPressed;
  QColor accentSubtle; // selection background, quiet fills
  QColor accentDisabled;

  QColor focus; // focus ring

  // Semantic. Color communicates meaning here, never decoration.
  QColor error, warning, success, info;
  QColor errorSubtle, warningSubtle, successSubtle, infoSubtle;

  // Solid, already blended against `window`. Phantom paints no alpha, so an
  // elevation edge is a precomputed color rather than a blurred shadow.
  QColor shadow;

  // Every state a solid fill needs, derived from one colour.
  struct Ramp {
    QColor fill;     // at rest
    QColor hover;
    QColor pressed;
    QColor disabled;
    QColor subtle;   // quiet variant: checked toggles, selection hover
    QColor text;     // readable on `fill`
  };

  // The formula that turns a colour into a control. deriveAccent() runs it on
  // the accent, so rampFor(accent) reproduces the accent* slots exactly -- rely
  // on that instead of branching when a fill may or may not be the accent.
  //
  // The point of having it in reach: an application that names a colour for one
  // widget (QPalette::Button on a button, Highlight on a view) gets hover,
  // pressed and disabled built by the design system's own rules rather than a
  // flat fill that stops reacting to the pointer.
  Ramp rampFor(const QColor& base) const;

  static Theme builtin(bool dark, const PaletteSpec& spec = PaletteSpec::builtin());

  // The built-in palette with the accent adopted from QPalette::Highlight â€”
  // the one color an application is expected to override (AstroCore sets it
  // from its theme manager). Everything else stays ours. This round-trips:
  // writeTo() puts our accent back into Highlight, so resolving an untouched
  // palette reproduces builtin() exactly.
  //
  // Dark or light comes from QStyleHints::colorScheme(), not from the palette;
  // the palette is only consulted when the color scheme is Unknown. Pass the
  // *application* palette â€” a palette Qt handed to one widget is not a reliable
  // description of the application.
  static Theme resolve(const QPalette& palette,
                       const PaletteSpec& spec = PaletteSpec::builtin());

  void writeTo(QPalette& palette) const;
  QPalette toPalette() const;

private:
  // Kept from the PaletteSpec that built this Theme, so writeTo() can derive
  // the Qt bevel-compat ramp (Light/Midlight/Mid/Dark, tooltip colors) with the
  // same neutral hue as every other surface in the theme.
  qreal m_neutralHue = 250.0;
  qreal m_neutralSat = 0.06;

  // Fills every accent-derived slot from `accent` and `dark`. Reads
  // m_neutralHue/m_neutralSat, so those have to be set first.
  void deriveAccent();
};

} // namespace AstroCore

#endif // ASTROCORETOKENS_H


