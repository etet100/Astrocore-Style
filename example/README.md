# AstroCoreStyle demo

A single-window mock-up of a desktop IDE, used to look at the style in a
realistic layout instead of a widget grid. There is no application logic: every
view holds static data and nothing is wired to a model.

```
example/example/
├── main.cpp                 sets AstroCoreStyle on the application
├── mainwindow.{h,cpp,ui}    shell: menus, tool bars, docks, splitters
├── icontheme.{h,cpp}        repaints the monochrome SVG icons in a palette colour
├── icons/ + icons.qrc       45 line-art icons, 24 px grid, stroke only
└── panels/                  one .ui + .cpp + .h per region of the window
    ├── projectspanel        project tree (left dock)
    ├── documentspanel       open documents (left dock)
    ├── editorpanel          document tabs: source, header, form, read-only, rich text
    ├── datapanel            table, tree, list, icon view, calendar, tool box
    ├── formpanel            group box with a form and two text editors
    ├── outputpanel          issues, search, logs, terminal
    ├── inspectorpanel       property tree plus a preview of every input widget
    └── statusbarwidget      the permanent widget in the status bar
```

## Building

qmake:

```
qmake example/example/example.pro
make
```

CMake, from the repository root:

```
cmake -B build -DASTROCORE_STYLE_EXAMPLE=ON
cmake --build build
```

## What the demo shows

Menu bar with sub-menus, checkable entries, action groups and shortcuts; two
tool bars (a horizontal one with widgets, a vertical mode bar with text under
the icons); three dock widgets in two areas; nested splitters; and in the panels
every widget the style paints — buttons, tool buttons, check boxes, radio
buttons, combo boxes, spin boxes, date and time editors, key sequence editor,
sliders, dials, progress bars, scroll bars, LCD number, command link button,
group boxes (plain and checkable), tabs, tool box, calendar, item views in four
modes, plain and rich text editors, and a status bar.

Widget states are covered as well: disabled, read-only, checked, partially
checked, default button, placeholder text.

## Notes

- The icons are drawn as monochrome SVG with a black stroke, and
  `IconTheme::apply()` wraps them in an icon engine that recolours them in
  `QPalette::WindowText` while they are painted. Any icon set with the same file
  names (Lucide, Feather) can be dropped into `icons/` instead.
- **View → Colour Scheme** switches between the light and dark scheme through
  `QStyleHints::setColorScheme()`; the style follows it and so do the icons.
  Note that `QStyleHints::colorSchemeChanged` fires *before* the palette is
  re-resolved, which is why the tint is applied per paint instead of being baked
  into pixmaps in that signal.
- The native title bar follows too, but only because the style forces it to.
  Qt tells Windows which variant to use and never asks for a redraw, so DWM
  keeps showing the caption it composed for the old scheme. The style calls
  `AstroCore::refreshWindowFrames()` on every scheme change; the demo itself
  does nothing about it.
- Data in the item views lives in the `.ui` files, so a panel can be opened in
  Qt Designer and edited without touching the C++ side.
