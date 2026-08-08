#ifndef ICONTHEME_H
#define ICONTHEME_H

#include <QIcon>

class QWidget;

// The icon set in icons.qrc is monochrome black. These helpers wrap it in an
// icon engine that recolours it from the palette while painting, so the icons
// stay readable in both the light and the dark colour scheme -- and follow a
// scheme change without being re-applied.
namespace IconTheme {

// Wraps `source` so it is painted in QPalette::WindowText (or the disabled /
// selected variant). Idempotent -- an already wrapped icon is returned as is.
QIcon tinted(const QIcon& source);

// Walks actions, buttons, tabs and item views under `root`. Call once, after
// the widgets exist; no need to call it again when the colour scheme changes.
void apply(QWidget* root);

} // namespace IconTheme

#endif // ICONTHEME_H
