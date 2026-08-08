#include "panels/outputpanel.h"
#include "ui_outputpanel.h"

OutputPanel::OutputPanel(QWidget* parent)
    : QWidget(parent), ui(new Ui::OutputPanel) {
  ui->setupUi(this);

  // Splitter proportions are not part of a .ui file.
  ui->outputSplitter->setStretchFactor(0, 3);
  ui->outputSplitter->setStretchFactor(1, 2);

  ui->issueTree->setCurrentItem(ui->issueTree->topLevelItem(1));
  ui->searchTree->expandAll();
}

OutputPanel::~OutputPanel() { delete ui; }
