#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(QWidget* parent = nullptr);
  ~MainWindow() override;

private:
  // Tool bars carry widgets and spacers, which a .ui file cannot describe.
  void setUpMainToolBar();
  void setUpModeBar();
  void setUpStatusBar();
  void setUpActionGroups();
  void setUpPaletteMenu();
  void setUpDockActions();
  void setUpProportions();

  Ui::MainWindow* ui;
};

#endif // MAINWINDOW_H
