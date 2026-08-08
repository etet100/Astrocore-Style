#include "panels/projectspanel.h"
#include "ui_projectspanel.h"

#include <QTreeWidgetItem>

ProjectsPanel::ProjectsPanel(QWidget* parent)
    : QWidget(parent), ui(new Ui::ProjectsPanel) {
  ui->setupUi(this);

  // Expansion state cannot be stored in a .ui file.
  ui->projectTree->expandAll();
  ui->projectTree->setCurrentItem(
      ui->projectTree->topLevelItem(0)->child(1)->child(1));
}

ProjectsPanel::~ProjectsPanel() { delete ui; }
