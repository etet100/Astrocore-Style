#ifndef FORMPANEL_H
#define FORMPANEL_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class FormPanel;
}
QT_END_NAMESPACE

class FormPanel : public QWidget {
  Q_OBJECT

public:
  explicit FormPanel(QWidget* parent = nullptr);
  ~FormPanel() override;

private:
  Ui::FormPanel* ui;
};

#endif // FORMPANEL_H
