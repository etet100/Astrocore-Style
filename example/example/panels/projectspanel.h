#ifndef PROJECTSPANEL_H
#define PROJECTSPANEL_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class ProjectsPanel;
}
QT_END_NAMESPACE

class ProjectsPanel : public QWidget {
  Q_OBJECT

public:
  explicit ProjectsPanel(QWidget* parent = nullptr);
  ~ProjectsPanel() override;

private:
  Ui::ProjectsPanel* ui;
};

#endif // PROJECTSPANEL_H
