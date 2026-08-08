#include "astrocore-palette.h"

#include <QtCore/qhash.h>
#include <QtGui/qguiapplication.h>
#include <QtGui/qstylehints.h>
#include <QtGui/qwindow.h>
#include <QtWidgets/qapplication.h>
#include <QtWidgets/qstyle.h>
#include <QtWidgets/qwidget.h>

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace AstroCore {
namespace {

struct Registry {
  QHash<QString, PaletteSpec> palettes;
  QString activeName = QStringLiteral("Default");
  // The active spec is held here, not looked up by name: it can also be one
  // that was never registered. A null activeName means exactly that.
  PaletteSpec activeSpec = PaletteSpec::builtin();
  quint64 version = 1;

  Registry() { palettes.insert(activeName, activeSpec); }
};

Registry& registry() {
  static Registry instance;

  return instance;
}

// Theme::resolve() adopts QPalette::Highlight as the accent override -- the
// one color an application is expected to set, so it survives every future
// resolve (see the comment on Theme::resolve() in astrocore-tokens.h). That
// round-trip means whatever Highlight this style last wrote keeps winning
// forever unless the newly active spec's accent is pushed in here too.
void pushAccentToHighlight(const PaletteSpec& spec) {
  if (!qApp) {
    return;
  }

  const bool dark =
      QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
  QPalette palette = QApplication::palette();
  palette.setColor(QPalette::Highlight, Theme::builtin(dark, spec).accent);
  QApplication::setPalette(palette);
}

void activate(Registry& r, const QString& name, const PaletteSpec& spec) {
  r.activeName = name;
  r.activeSpec = spec;
  ++r.version;
  pushAccentToHighlight(r.activeSpec);
}

#ifdef Q_OS_WIN

// Makes DWM compose the caption of one window again. SWP_FRAMECHANGED is
// enough on Windows 11; on Windows 10 only a change of activation state gets
// the caption redrawn, so fake one and immediately put the window back into
// the state it was really in. Both messages are handled inside this call, well
// before the next composition, so nothing of the fake state is ever on screen.
void refreshWindowFrame(HWND hwnd) {
  // Popups, tool tips and every other frameless window have no caption to
  // redraw, and WM_NCACTIVATE would make some of them draw one.
  if ((GetWindowLongPtr(hwnd, GWL_STYLE) & WS_CAPTION) != WS_CAPTION) {
    return;
  }

  SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
               SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER |
                   SWP_NOACTIVATE | SWP_FRAMECHANGED);

  // Qt consumes WM_NCACTIVATE for frameless windows only, and a window with a
  // caption is not one, so this reaches DefWindowProc and thus DWM.
  const bool active = GetActiveWindow() == hwnd;
  SendMessageW(hwnd, WM_NCACTIVATE, active ? FALSE : TRUE, 0);
  SendMessageW(hwnd, WM_NCACTIVATE, active ? TRUE : FALSE, 0);
}

#endif // Q_OS_WIN

} // namespace

void registerPalette(const QString& name, const PaletteSpec& spec,
                     bool setDefault) {
  Registry& r = registry();
  const PaletteSpec& stored = *r.palettes.insert(name, spec);

  // Re-registering the active name has to refresh the active spec too, or the
  // style would keep painting the one it replaced.
  if (setDefault || name == r.activeName) {
    activate(r, name, stored);
  }
}

bool setActivePalette(const QString& name) {
  Registry& r = registry();
  auto it = r.palettes.constFind(name);
  if (it == r.palettes.constEnd()) {
    return false;
  }

  if (r.activeName != name) {
    activate(r, name, it.value());
  }

  return true;
}

void setActivePalette(const PaletteSpec& spec) {
  activate(registry(), QString(), spec);
}

QString activePaletteName() { return registry().activeName; }

const PaletteSpec& activePalette() { return registry().activeSpec; }

QStringList paletteNames() { return registry().palettes.keys(); }

quint64 activePaletteVersion() { return registry().version; }

void repolish() {
  const QWidgetList widgets = QApplication::allWidgets();

  for (QWidget* widget : widgets) {
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
  }
}

void refreshWindowFrames() {
#ifdef Q_OS_WIN
  const QWidgetList windows = QApplication::topLevelWidgets();

  for (QWidget* widget : windows) {
    // Only windows that already have a native handle -- asking for winId() on
    // the widget would create one for every top level widget in the process.
    QWindow* window = widget->windowHandle();
    if (window) {
      refreshWindowFrame(reinterpret_cast<HWND>(window->winId()));
    }
  }
#endif
}

} // namespace AstroCore
