// AstroCoreStyle â€” named palette registry.
//
// A PaletteSpec (astrocore-tokens.h) is the handful of hues that give a
// palette its identity. This file lets an application register more than one
// and switch the active one at runtime, instead of being stuck with the one
// Theme::builtin() has always used.
//
// "Default" is pre-registered with PaletteSpec::builtin() and is always a
// valid name to switch back to.
//
//   AstroCore::registerPalette("Sakura", sakuraSpec);
//   AstroCore::setActivePalette("Sakura");
//
// Registering and switching in one call, and switching to a spec that is not
// in the registry at all:
//
//   AstroCore::registerPalette("Sakura", sakuraSpec, /*setDefault=*/true);
//   AstroCore::setActivePalette(sakuraSpec);
//
// Switching the active palette does not repaint anything on its own -- same
// contract as Config (astrocore-config.h). Call repolish() afterwards to make
// it visible:
//
//   AstroCore::setActivePalette("Sakura");
//   AstroCore::repolish();

#ifndef ASTROCOREPALETTE_H
#define ASTROCOREPALETTE_H

#include "astrocore-tokens.h"

#include <QtCore/qstring.h>
#include <QtCore/qstringlist.h>

namespace AstroCore {

// Registers `spec` under `name`, overwriting any palette already registered
// under that name -- including "Default". With `setDefault`, `name` also
// becomes the active palette, exactly as a following setActivePalette(name)
// would make it.
void registerPalette(const QString& name, const PaletteSpec& spec,
                     bool setDefault = false);

// Switches the active palette. Returns false and leaves the active palette
// unchanged if `name` was never registered.
//
// Also pushes the new spec's accent into QApplication's QPalette::Highlight.
// Theme::resolve() (astrocore-tokens.h) adopts Highlight as the accent
// whenever it's valid, so an app can override it once and have that choice
// survive every future resolve -- but that also means whatever accent this
// style last wrote there would otherwise keep winning forever, regardless of
// which PaletteSpec is active. registerPalette() does the same push when it
// overwrites the currently active name with a new spec.
bool setActivePalette(const QString& name);

// Makes `spec` active without putting it in the registry -- for a palette an
// application computes instead of picking from a list. Same accent push as
// the overload above; paletteNames() is untouched and activePaletteName()
// becomes null. Register it under a name first if it has to be switchable
// back to.
void setActivePalette(const PaletteSpec& spec);

// Name of the active palette, or a null QString when it was set from a
// PaletteSpec directly.
QString activePaletteName();
const PaletteSpec& activePalette();
QStringList paletteNames();

// Bumps every time the active spec changes -- by name, by a spec, or by
// re-registering the active name -- so a memoized Theme can tell it apart
// from a stale one without comparing PaletteSpec by value on every paint.
quint64 activePaletteVersion();

// Forces every existing widget to unpolish, repolish and repaint, so a call
// to setActivePalette() (or setColorScheme, or any Config change) becomes
// visible immediately. AstroCoreStylePrivate::theme() is re-derived on the
// very next paint regardless -- it is memoized on activePaletteVersion(), not
// on the widget's own QPalette -- but nothing schedules that paint on its
// own, which is what this forces application-wide.
void repolish();

// Forces the native title bar of every top-level window to be drawn again.
// No-op outside Windows, where nothing else draws the window frame.
//
// Qt switches the Windows title bar between its light and dark variant with a
// single DwmSetWindowAttribute() call and nothing else. DWM keeps the caption
// it has already composed, so the frame stays in the old scheme until an
// unrelated event happens to invalidate it -- an activation change, a move, a
// resize. Switching scheme therefore leaves a light window under a dark title
// bar, which then repaints in pieces as those events trickle in.
//
// The style calls this on every QStyleHints::colorScheme() change, one event
// loop turn later: Qt decides light or dark frame from the new application
// palette, and that palette is only posted after colorSchemeChanged fires.
// An application needs this call itself only if it changes the frame colour
// by some other means.
void refreshWindowFrames();

} // namespace AstroCore

#endif // ASTROCOREPALETTE_H
