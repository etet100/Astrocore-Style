#ifndef DATAPANEL_H
#define DATAPANEL_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class DataPanel;
}
QT_END_NAMESPACE

class DataPanel : public QWidget {
  Q_OBJECT

public:
  explicit DataPanel(QWidget* parent = nullptr);
  ~DataPanel() override;

private:
  Ui::DataPanel* ui;
};

#endif // DATAPANEL_H
