#include "panels/inspectorpanel.h"
#include "ui_inspectorpanel.h"

#include <QMenu>

InspectorPanel::InspectorPanel(QWidget* parent)
    : QWidget(parent), ui(new Ui::InspectorPanel) {
  ui->setupUi(this);

  // A menu cannot be attached to a button in Designer.
  QMenu* menu = new QMenu(this);
  menu->addAction(tr("Reset to default"));
  menu->addAction(tr("Copy value"));
  menu->addSeparator();
  QAction* keepOpen = menu->addAction(tr("Keep the panel open"));
  keepOpen->setCheckable(true);
  keepOpen->setChecked(true);
  menu->addAction(tr("Unavailable"))->setEnabled(false);
  ui->menuButton->setMenu(menu);

  ui->propertyTree->setCurrentItem(ui->propertyTree->topLevelItem(0));
}

InspectorPanel::~InspectorPanel() { delete ui; }
