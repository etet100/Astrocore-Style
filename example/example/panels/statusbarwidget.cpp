#include "panels/statusbarwidget.h"
#include "ui_statusbarwidget.h"

StatusBarWidget::StatusBarWidget(QWidget* parent)
    : QWidget(parent), ui(new Ui::StatusBarWidget) {
  ui->setupUi(this);
}

StatusBarWidget::~StatusBarWidget() { delete ui; }
