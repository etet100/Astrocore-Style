#ifndef DOCUMENTSPANEL_H
#define DOCUMENTSPANEL_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class DocumentsPanel;
}
QT_END_NAMESPACE

class DocumentsPanel : public QWidget {
  Q_OBJECT

public:
  explicit DocumentsPanel(QWidget* parent = nullptr);
  ~DocumentsPanel() override;

private:
  Ui::DocumentsPanel* ui;
};

#endif // DOCUMENTSPANEL_H
