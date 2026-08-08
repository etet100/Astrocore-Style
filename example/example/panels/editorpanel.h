#ifndef EDITORPANEL_H
#define EDITORPANEL_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class EditorPanel;
}
QT_END_NAMESPACE

class EditorPanel : public QWidget {
  Q_OBJECT

public:
  explicit EditorPanel(QWidget* parent = nullptr);
  ~EditorPanel() override;

private:
  Ui::EditorPanel* ui;
};

#endif // EDITORPANEL_H
