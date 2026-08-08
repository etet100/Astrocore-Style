#ifndef STATUSBARWIDGET_H
#define STATUSBARWIDGET_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class StatusBarWidget;
}
QT_END_NAMESPACE

class StatusBarWidget : public QWidget {
  Q_OBJECT

public:
  explicit StatusBarWidget(QWidget* parent = nullptr);
  ~StatusBarWidget() override;

private:
  Ui::StatusBarWidget* ui;
};

#endif // STATUSBARWIDGET_H
