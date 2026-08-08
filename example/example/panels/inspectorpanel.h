#ifndef INSPECTORPANEL_H
#define INSPECTORPANEL_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class InspectorPanel;
}
QT_END_NAMESPACE

class InspectorPanel : public QWidget {
  Q_OBJECT

public:
  explicit InspectorPanel(QWidget* parent = nullptr);
  ~InspectorPanel() override;

private:
  Ui::InspectorPanel* ui;
};

#endif // INSPECTORPANEL_H
