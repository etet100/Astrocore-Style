#ifndef OUTPUTPANEL_H
#define OUTPUTPANEL_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class OutputPanel;
}
QT_END_NAMESPACE

class OutputPanel : public QWidget {
  Q_OBJECT

public:
  explicit OutputPanel(QWidget* parent = nullptr);
  ~OutputPanel() override;

private:
  Ui::OutputPanel* ui;
};

#endif // OUTPUTPANEL_H
