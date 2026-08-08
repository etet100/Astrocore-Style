#include "mainwindow.h"

#include "astrocore-style.h"

#include <QApplication>

int main(int argc, char* argv[]) {
  QApplication app(argc, argv);
  QApplication::setApplicationName(QStringLiteral("AstroCoreStyle Demo"));
  QApplication::setOrganizationName(QStringLiteral("AstroCore"));

  // Every top-level window, including dialogs, starts from this icon.
  QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/astrocore.ico")));

  // The style resolves the palette itself, in polish(QPalette&).
  QApplication::setStyle(new AstroCoreStyle);

  MainWindow window;
  window.show();

  return QApplication::exec();
}
