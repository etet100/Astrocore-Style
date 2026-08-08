#include "panels/datapanel.h"
#include "ui_datapanel.h"

DataPanel::DataPanel(QWidget* parent) : QWidget(parent), ui(new Ui::DataPanel) {
  ui->setupUi(this);

  ui->fileTable->resizeColumnsToContents();
  ui->fileTable->selectRow(1);

  ui->settingsTree->expandAll();
  ui->settingsTree->setCurrentItem(ui->settingsTree->topLevelItem(0)->child(0));

  ui->taskList->setCurrentRow(1);
}

DataPanel::~DataPanel() { delete ui; }
