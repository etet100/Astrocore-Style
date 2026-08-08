#include "panels/documentspanel.h"
#include "ui_documentspanel.h"

DocumentsPanel::DocumentsPanel(QWidget* parent)
    : QWidget(parent), ui(new Ui::DocumentsPanel) {
  ui->setupUi(this);
  ui->documentList->setCurrentRow(0);
}

DocumentsPanel::~DocumentsPanel() { delete ui; }
