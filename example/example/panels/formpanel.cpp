#include "panels/formpanel.h"
#include "ui_formpanel.h"

#include <QLineEdit>
#include <QToolButton>

FormPanel::FormPanel(QWidget* parent) : QWidget(parent), ui(new Ui::FormPanel) {
  ui->setupUi(this);

  // The one piece of behaviour in the demo: the reveal button next to the
  // password field, so both echo modes can be seen.
  connect(ui->revealButton, &QToolButton::toggled, this, [this](bool on) {
    ui->passwordEdit->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
  });
}

FormPanel::~FormPanel() { delete ui; }
