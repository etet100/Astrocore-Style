#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "astrocore-palette.h"
#include "icontheme.h"
#include "panels/statusbarwidget.h"

#include <QActionGroup>
#include <QComboBox>
#include <QGuiApplication>
#include <QLineEdit>
#include <QStatusBar>
#include <QStyleHints>

namespace {

// A few alternative palettes to demonstrate the palette menu. An application
// would normally register its own palettes once at startup instead.
//
// Each shifts neutralHue along with accentHue -- an accent-only change is
// only visible on links, selection, focus rings and hover/checked states, so
// on its own it is too subtle to notice at a glance. The neutral shift tints
// every window/surface/border in the theme, which is what actually reads as
// "a different palette" rather than "the same UI with one button recolored".
void registerDemoAstroPalettes() {
  static bool done = false;
  if (done) {
    return;
  }
  done = true;

  AstroCore::PaletteSpec teal;
  teal.accentHue = 180.0;
  teal.neutralHue = 190.0;
  AstroCore::registerPalette(QStringLiteral("Teal"), teal, false);

  AstroCore::PaletteSpec rose;
  rose.accentHue = 350.0;
  rose.neutralHue = 350.0;
  AstroCore::registerPalette(QStringLiteral("Rose"), rose, false);

  AstroCore::PaletteSpec amber;
  amber.accentHue = 50.0;
  amber.neutralHue = 60.0;
  AstroCore::registerPalette(QStringLiteral("Amber"), amber, false);
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), ui(new Ui::MainWindow) {
  ui->setupUi(this);

  setUpMainToolBar();
  setUpModeBar();
  setUpStatusBar();
  setUpActionGroups();
  setUpPaletteMenu();
  setUpDockActions();
  setUpProportions();

  // Once is enough -- the icons take their colour from the palette while they
  // are painted, so a colour scheme change needs no re-application.
  IconTheme::apply(this);
}

MainWindow::~MainWindow() { delete ui; }

void MainWindow::setUpMainToolBar() {
  QComboBox* runConfig = new QComboBox(this);
  runConfig->addItems({tr("Debug"), tr("Release"), tr("Profile")});
  runConfig->setMinimumWidth(120);
  runConfig->setToolTip(tr("Build configuration"));
  ui->mainToolBar->addWidget(runConfig);

  ui->mainToolBar->addAction(ui->actionRun);
  ui->mainToolBar->addAction(ui->actionStopDebug);
  ui->mainToolBar->addAction(ui->actionRebuild);
  ui->mainToolBar->addAction(ui->actionStartDebug);
  ui->mainToolBar->addAction(ui->actionStepOver);
  ui->mainToolBar->addAction(ui->actionStepInto);

  QWidget* spacer = new QWidget(this);
  spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  ui->mainToolBar->addWidget(spacer);

  QLineEdit* search = new QLineEdit(this);
  search->setPlaceholderText(tr("Search (Ctrl+K)"));
  search->setClearButtonEnabled(true);
  search->setFixedWidth(240);
  search->addAction(QIcon(QStringLiteral(":/icons/search.svg")),
                    QLineEdit::LeadingPosition);
  ui->mainToolBar->addWidget(search);

  ui->mainToolBar->addAction(ui->actionPreferences);
}

void MainWindow::setUpModeBar() {
  QWidget* spacer = new QWidget(this);
  spacer->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
  ui->modeBar->addWidget(spacer);

  ui->modeBar->addAction(ui->actionAccount);
  ui->modeBar->addAction(ui->actionSettings);
}

void MainWindow::setUpStatusBar() {
  statusBar()->addPermanentWidget(new StatusBarWidget(this), 1);
  statusBar()->setSizeGripEnabled(true);
}

void MainWindow::setUpActionGroups() {
  QActionGroup* modes = new QActionGroup(this);
  modes->addAction(ui->actionModeWelcome);
  modes->addAction(ui->actionModeEdit);
  modes->addAction(ui->actionModeDesign);
  modes->addAction(ui->actionModeDebug);
  modes->addAction(ui->actionModeProjects);
  modes->addAction(ui->actionModeHelp);

  QActionGroup* themes = new QActionGroup(this);
  themes->addAction(ui->actionThemeSystem);
  themes->addAction(ui->actionThemeLight);
  themes->addAction(ui->actionThemeDark);

  QStyleHints* hints = QGuiApplication::styleHints();
  connect(ui->actionThemeSystem, &QAction::triggered, this,
          [hints] { hints->setColorScheme(Qt::ColorScheme::Unknown); });
  connect(ui->actionThemeLight, &QAction::triggered, this,
          [hints] { hints->setColorScheme(Qt::ColorScheme::Light); });
  connect(ui->actionThemeDark, &QAction::triggered, this,
          [hints] { hints->setColorScheme(Qt::ColorScheme::Dark); });

  QActionGroup* windows = new QActionGroup(this);
  windows->addAction(ui->actionWindowMain);
}

void MainWindow::setUpPaletteMenu() {
  // The palette registry can grow at runtime, so its menu is built here
  // instead of being frozen into the .ui -- same reasoning as the tool bars
  // in setUpMainToolBar().
  registerDemoAstroPalettes();

  QStringList names = AstroCore::paletteNames();
  names.removeAll(QStringLiteral("Default"));
  names.sort();
  names.prepend(QStringLiteral("Default"));

  QActionGroup* palettes = new QActionGroup(this);
  palettes->setExclusive(true);

  for (const QString& name : names) {
    QAction* action = ui->menuPalette->addAction(name);
    action->setCheckable(true);
    action->setChecked(name == AstroCore::activePaletteName());
    palettes->addAction(action);

    connect(action, &QAction::triggered, this, [name] {
      if (!AstroCore::setActivePalette(name)) {
        return;
      }

      // Unlike QStyleHints::setColorScheme() (used by actionTheme*), Qt has
      // no built-in signal for "the active palette changed", so the repaint
      // has to be forced explicitly.
      AstroCore::repolish();
    });
  }
}

void MainWindow::setUpDockActions() {
  const QList<QPair<QAction*, QDockWidget*>> pairs = {
      {ui->actionViewProjects, ui->projectsDock},
      {ui->actionViewDocuments, ui->documentsDock},
      {ui->actionViewInspector, ui->inspectorDock},
  };

  for (const auto& pair : pairs) {
    connect(pair.first, &QAction::toggled, pair.second,
            &QDockWidget::setVisible);
    connect(pair.second, &QDockWidget::visibilityChanged, pair.first,
            &QAction::setChecked);
  }
}

void MainWindow::setUpProportions() {
  resizeDocks({ui->projectsDock, ui->inspectorDock}, {280, 340}, Qt::Horizontal);
  resizeDocks({ui->projectsDock, ui->documentsDock}, {460, 220}, Qt::Vertical);

  ui->mainSplitter->setStretchFactor(0, 4);
  ui->mainSplitter->setStretchFactor(1, 3);
  ui->mainSplitter->setStretchFactor(2, 2);
  ui->mainSplitter->setSizes({400, 300, 220});

  ui->middleSplitter->setStretchFactor(0, 3);
  ui->middleSplitter->setStretchFactor(1, 2);
  ui->middleSplitter->setSizes({620, 380});
}
