// AstroCoreStyle â€” runtime configuration.
//
// Tokens (astrocore-tokens.h) are the design system: the 4 px grid and the color
// ramps. This file holds the values an application is allowed to retune â€” the
// geometry and the handful of behaviour switches that are a matter of density
// and taste rather than of design rules. Every default reproduces the built-in
// look exactly, so an untouched Config paints what the style always painted.
//
// Set them once, before the first widget is shown:
//
//   AstroCore::config().layout.margin = 4;
//   AstroCore::config().button.paddingV = 4;
//
// Values are logical pixels â€” Qt 6 applies the device pixel ratio itself, so
// nothing here is scaled a second time. Changing a value after widgets exist
// needs a relayout and a repaint to take effect.
//
// Not configurable on purpose: the Spacing grid (knobs are expressed in terms
// of it, they do not replace it), the color ramps, and the structural choices â€”
// group box title above the frame, no scroll bar steppers, tab marker instead
// of a raised shape, chevron instead of a "+" in trees. Those are code.

#ifndef ASTROCORECONFIG_H
#define ASTROCORECONFIG_H

#include "astrocore-tokens.h"

namespace AstroCore {

// Radii and line weights shared by every widget. A per-widget `radius` field
// may override the two radii; a negative value there means "follow this".
struct ShapeConfig {
  qreal radiusControl = Radius::Control;     // buttons, inputs, tabs, handles
  qreal radiusContainer = Radius::Container; // group boxes and other containers
  qreal borderWidth = Stroke::Hairline;      // every border and divider line
  qreal focusWidth = Stroke::Focus;          // focus ring, tab selection marker
};

// Margins and spacing Qt hands to every QLayout. The strongest density knob in
// the style â€” it moves every form in the application at once.
struct LayoutConfig {
  int margin = Spacing::Sm;
  int spacing = Spacing::Sm;
};

// Check box, radio button, menu icon column, slider handle and the stepper
// columns are all this size, so every small square in the style matches.
// size = max(minSize, font height * fontScale), rounded down to even.
struct IndicatorConfig {
  int minSize = 14;
  qreal fontScale = 5.0 / 6.0;
  int labelSpacing = Spacing::Sm; // gap between an indicator and its label
};

// Pen weight of the stroked glyphs â€” check mark, partial mark, chevrons.
// weight = clamp(penMin, box side / penDivisor, penMax).
struct GlyphConfig {
  qreal penMin = 1.5;
  qreal penMax = 3.0;
  qreal penDivisor = 8.0;
};

struct ButtonConfig {
  // Padding around the label. paddingV sets the height, paddingH the width.
  int paddingH = Spacing::Md;
  int paddingV = Spacing::Sm;

  // A button lands on the same height as the fields next to it. Turn this off
  // to let paddingV alone decide â€” otherwise the field height acts as a floor
  // and lowering paddingV below FieldConfig::paddingV has no visible effect.
  bool matchFieldHeight = true;

  // Minimum width of a labelled button, as a multiple of the font height, so
  // short labels do not collapse into a stub. 0 removes the floor. Icon-only
  // buttons are never widened by it.
  int minWidthFactor = 5;

  // Drop-down column of a menu button:
  // width = max(menuIndicatorMin, font height * menuIndicatorScale) + padding.
  int menuIndicatorMin = 14;
  qreal menuIndicatorScale = 2.0 / 3.0;
  int menuIndicatorPadding = Spacing::Sm;

  // Tool buttons stay flat until the pointer arrives â€” a tool bar full of
  // outlined boxes is all border and no content. Off gives them the same
  // surface as a push button.
  bool toolButtonQuiet = true;

  // A flat button paints nothing at all at rest. That is what keeps a tool bar
  // quiet, and what makes a screen full of them read as loose icons rather
  // than as buttons. On, they get `controlQuiet` and still no outline, so the
  // shape comes back without the tool bar turning into a grid of boxes.
  bool quietBackground = true;

  // A disabled button's fill lands on the window colour on a light theme,
  // leaving only its pale text. On, it gets `controlQuiet` and the full border
  // weight, so the shape survives while the text still says disabled. Flat
  // buttons follow quietBackground instead: a box that shows up only once the
  // button stops working would read backwards.
  bool disabledBackground = true;

  qreal radius = -1.0; // override ShapeConfig::radiusControl
};

// Line edit, combo box and spin box share one height so a form of mixed
// controls comes out on a single baseline: height = font height + paddingV * 2.
struct FieldConfig {
  int paddingH = Spacing::Sm;
  int paddingV = Spacing::Sm;

  // Vertical inset of the editable area inside the frame. Not the height â€”
  // it only keeps the text and the cursor off the rounded corners.
  int textInsetV = Spacing::Xs;

  // Stepper column of a combo box or spin box: indicator size + this.
  int stepperPadding = Spacing::Sm;

  qreal radius = -1.0; // override ShapeConfig::radiusControl
};

struct GroupBoxConfig {
  // Inner padding between the frame and its contents.
  int paddingH = Spacing::Sm;
  int paddingV = Spacing::Sm;

  // Space between the title row and the top of the frame.
  int titleGap = Spacing::Xs;

  // Per side padding inside the title row: height = max(font height,
  // indicator) + titlePaddingV * 2. Zero keeps the row as tight as the text.
  int titlePaddingV = 2;

  qreal radius = -1.0; // override ShapeConfig::radiusContainer
};

// The frame of a QFrame::StyledPanel, which in practice means every scroll
// area: item views, text edits, QScrollArea.
//
// A scroll area lays its viewport and its scroll bars out inside the frame
// width, and the viewport paints an opaque square. Anything narrower than the
// radius would let that square cut the corner arcs off, so
// PM_DefaultFrameWidth returns the radius for a scroll area. The ring it costs
// is painted in the viewport colour and reads as padding inside the view; a
// radius of 0 gives a square frame and takes the padding away with it.
struct FrameConfig {
  qreal radius = -1.0; // override ShapeConfig::radiusControl
};

struct MenuConfig {
  // Padding at both ends of a row. The left one also positions the icon column.
  int itemPaddingH = Spacing::Sm;
  // Per side: row height = max(font height, content) + itemPaddingV * 2.
  int itemPaddingV = Spacing::Xs;
  // Between the icon column, the label and the submenu arrow.
  int columnGap = Spacing::Sm;
  // PM_MenuHMargin / PM_MenuVMargin â€” the popup's own border.
  int panelMargin = Spacing::Xs;
  // How far the highlight of a row stays clear of the popup edge.
  int selectionInset = Spacing::Xs;
};

struct MenuBarConfig {
  int itemPaddingH = Spacing::Sm; // per side
  int itemPaddingV = Spacing::Xs; // per side
  int panelMargin = Spacing::Xs;
  int itemSpacing = Spacing::Xs;
};

struct TabConfig {
  // Per side. QTabBar adds both to the label size before asking for a size
  // hint, which is why the tab needs no CT_ override.
  int paddingH = Spacing::Md;
  int paddingV = Spacing::Sm;

  // Bar on the edge facing the page that marks the selected tab.
  qreal markerThickness = Stroke::Focus;

  qreal radius = -1.0; // override ShapeConfig::radiusControl (hover fill)
};

struct ItemViewConfig {
  // Per side: row height = font height + rowPaddingV * 2. Header sections use
  // the same rule, so a column header is exactly as tall as a row.
  int rowPaddingV = Spacing::Xs;
  int indentation = Spacing::Md;

  // Selection covers the icon column too. Off leaves the decoration in an
  // unpainted island inside a highlighted row.
  bool decorationSelected = true;
};

struct HeaderConfig {
  int margin = Spacing::Xs;      // inset of the label on all four sides
  int markSizeMin = Spacing::Sm; // sort arrow: max(this, font height / 2)

  // Divider on the trailing edge of a section, and the line the rows start at.
  int dividerInset = Spacing::Xs; // per end, so it reads as a separator
  bool showDivider = true;
  bool showBaseLine = true;
};

struct SliderConfig {
  int grooveThickness = Spacing::Xs;
  int tickLength = Spacing::Xs;
  // Air around the handle: control extent = handle size + handlePadding.
  int handlePadding = Spacing::Sm;
  // Accent on the travelled part of the groove, so the value can be read off
  // the track and not only off the handle position.
  bool showFill = true;
};

struct ScrollBarConfig {
  // Thickness of the whole bar: max(minExtent, font height). The handle inset
  // comes out of it twice, so minExtent below ~14 leaves a hairline handle.
  int minExtent = 16;
  int handleMin = Spacing::Xl;   // shortest the handle may get
  // Air between the bar edge and the stripe the track and the handle share, so
  // the bar is mostly background and only the stripe carries colour.
  int handleInset = Spacing::Xs;

  // Quiet track under the handle. It shows how much of the content is off
  // screen; off leaves the handle alone on the background.
  bool showTrack = true;

  // Negative follows the stripe thickness â€” a pill, which is what a bar this
  // narrow wants. Any other value is used as the corner radius.
  qreal radius = -1.0;
};

struct ToolBarConfig {
  int itemSpacing = Spacing::Xs;
  int handleExtent = Spacing::Md;
  int separatorExtent = Spacing::Sm;
};

struct SplitterConfig {
  int width = Spacing::Md; // also the dock widget separator
  // How much shorter the handle hairline is than the handle itself. The tool
  // bar handle and the tool bar separator draw through the same helper.
  int lineInset = Spacing::Xs;
  // The grip in the middle of a splitter handle. A hairline in `divider` is
  // invisible against the window, so the handle gets a short rounded bar
  // instead. 0 runs it the whole handle, minus `lineInset` at each end.
  int gripLength = 40;
  int gripThickness = 5;
};

struct DockConfig {
  int titleMargin = Spacing::Sm;
};

struct BehaviorConfig {
  // SH_Widget_Animate. Off since the rewrite: layout animations stall on large
  // windows.
  bool animations = false;
};

struct Config {
  ShapeConfig shape;
  LayoutConfig layout;
  IndicatorConfig indicator;
  GlyphConfig glyph;
  ButtonConfig button;
  FieldConfig field;
  GroupBoxConfig groupBox;
  FrameConfig frame;
  MenuConfig menu;
  MenuBarConfig menuBar;
  TabConfig tab;
  ItemViewConfig itemView;
  HeaderConfig header;
  SliderConfig slider;
  ScrollBarConfig scrollBar;
  ToolBarConfig toolBar;
  SplitterConfig splitter;
  DockConfig dock;
  BehaviorConfig behavior;
};

// The one instance the style reads from. Mutable by design.
Config& config();

// Resolves a per-widget radius override against the shared shape radius.
inline qreal resolveRadius(qreal widgetRadius, qreal shapeRadius) {
  return widgetRadius < 0.0 ? shapeRadius : widgetRadius;
}

} // namespace AstroCore

#endif // ASTROCORECONFIG_H



