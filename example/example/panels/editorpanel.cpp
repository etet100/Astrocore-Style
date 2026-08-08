#include "panels/editorpanel.h"
#include "ui_editorpanel.h"

#include <QTextCursor>

EditorPanel::EditorPanel(QWidget* parent)
    : QWidget(parent), ui(new Ui::EditorPanel) {
  ui->setupUi(this);

  // Put the caret on the line the status bar advertises.
  QTextCursor cursor = ui->sourceView->textCursor();
  cursor.movePosition(QTextCursor::Down, QTextCursor::MoveAnchor, 14);
  ui->sourceView->setTextCursor(cursor);
}

EditorPanel::~EditorPanel() { delete ui; }
