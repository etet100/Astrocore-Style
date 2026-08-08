#include "WidgetGallery.h"
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QBoxLayout>
#include <QGuiApplication>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QStyle>
#include <QStyleHints>

struct MainWindowPrivate;
class MainWindow : public QMainWindow {
public:
  explicit MainWindow(QWidget* parent = nullptr);
  ~MainWindow();

private:
  MainWindowPrivate* d;
};

struct MainWindowPrivate {
  WidgetGallery* gallery;
};

namespace {

// The style takes dark or light from QStyleHints. Re-seeding the application
// palette afterwards is what makes running widgets pick the new colors up: it
// also drops the class-specific palettes Qt installs from the platform theme
// (a light QMenu palette inside a dark application, for example).
void applyColorScheme(Qt::ColorScheme scheme) {
  QGuiApplication::styleHints()->setColorScheme(scheme);
  QApplication::setPalette(QApplication::style()->standardPalette());
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), d(new MainWindowPrivate) {
  d->gallery = new WidgetGallery;
  setCentralWidget(d->gallery);

  auto mb = menuBar();
  auto fm = mb->addMenu("&File");
  fm->addAction("New");
  auto openAction = fm->addAction("Open");
  openAction->setIcon(style()->standardIcon(QStyle::SP_DirOpenIcon));
  fm->addSeparator();
  auto subMenu = fm->addMenu("Sub Menu");
  fm->addAction("Save");
  auto vm = mb->addMenu("&View");
  auto fooAction = vm->addAction("Foo");
  auto barAction = vm->addAction("Bar");
  auto bazAction = vm->addAction("Baz");
  auto quiteBitAction = vm->addAction("Some item with quite a bit of text");
  Q_UNUSED(quiteBitAction)
  fooAction->setCheckable(true);
  fooAction->setIcon(style()->standardIcon(QStyle::SP_DirIcon));
  barAction->setCheckable(true);
  vm->setDefaultAction(barAction);
  bazAction->setEnabled(false);

  subMenu->addAction("One");
  subMenu->addAction("Two");

  auto alphaMenu = mb->addMenu("Alpha");
  auto betaMenu = mb->addMenu("Beta");
  alphaMenu->addAction("One");
  auto alphaTwo = alphaMenu->addAction("Two");
  alphaTwo->setShortcut(tr("Ctrl+Alt+Shift+F"));
  betaMenu->addAction("One");
  auto betaTwo = betaMenu->addAction("Two");
  betaTwo->setShortcut(tr("Ctrl+F"));

  auto cMenu = mb->addMenu("Charlie");
  auto caGroup = new QActionGroup(this);
  auto c1 = cMenu->addAction("One");
  auto c2 = cMenu->addAction("Two");
  c1->setCheckable(true);
  c2->setCheckable(true);
  caGroup->addAction(c1);
  caGroup->addAction(c2);
  c1->setChecked(true);
  cMenu->addSeparator();
  auto c3 = cMenu->addAction("Three");
  auto c4 = cMenu->addAction("Four");
  c3->setCheckable(true);
  c4->setCheckable(true);
  c3->setChecked(true);
  auto sep2 = cMenu->addSeparator();
  sep2->setText("Hey there here's some really long text for this separator");
  auto c5 = cMenu->addAction("Five");
  c5->setIcon(style()->standardIcon(QStyle::SP_TrashIcon));

  cMenu->addSection("SomeSec");
  cMenu->addAction("Six");

  auto themeMenu = mb->addMenu("&Theme");
  auto themeGroup = new QActionGroup(this);
  auto lightAction = themeMenu->addAction("&Light");
  auto darkAction = themeMenu->addAction("&Dark");
  lightAction->setCheckable(true);
  darkAction->setCheckable(true);
  themeGroup->addAction(lightAction);
  themeGroup->addAction(darkAction);

  const bool dark = QGuiApplication::styleHints()->colorScheme() ==
                    Qt::ColorScheme::Dark;
  darkAction->setChecked(dark);
  lightAction->setChecked(!dark);

  connect(lightAction, &QAction::triggered, this,
          [] { applyColorScheme(Qt::ColorScheme::Light); });
  connect(darkAction, &QAction::triggered, this,
          [] { applyColorScheme(Qt::ColorScheme::Dark); });

  themeMenu->addSeparator();
  auto toggleAction = themeMenu->addAction("Toggle");
  toggleAction->setShortcut(tr("Ctrl+T"));
  connect(toggleAction, &QAction::triggered, this, [lightAction, darkAction] {
    // trigger() checks the action and unchecks the other one in the group
    (darkAction->isChecked() ? lightAction : darkAction)->trigger();
  });
}

MainWindow::~MainWindow() { delete d; }

QMainWindow* Gallery_create(QWidget* parent = nullptr) {
  return new MainWindow(parent);
}
