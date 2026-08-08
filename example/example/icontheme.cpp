#include "icontheme.h"

#include <QAbstractButton>
#include <QAction>
#include <QGuiApplication>
#include <QIconEngine>
#include <QListWidget>
#include <QPainter>
#include <QPalette>
#include <QTabWidget>
#include <QTableWidget>
#include <QTreeWidget>
#include <QWidget>

namespace {

// Reported from iconName() so an already wrapped icon can be recognised. The
// icons in icons.qrc carry no XDG theme name, so the field is free to use.
const char TintMarker[] = "icontheme-tint";

// Paints the source icon in a palette colour. The colour is read while
// painting, not when the icon is built: QStyleHints::colorSchemeChanged fires
// before the palette is re-resolved, so anything that snapshots the colour
// early ends up one scheme behind.
class TintedIconEngine : public QIconEngine {
public:
  explicit TintedIconEngine(const QIcon& source) : m_source(source) {}

  void paint(QPainter* painter, const QRect& rect, QIcon::Mode mode,
             QIcon::State state) override {
    const QPixmap pixmap = scaledPixmap(rect.size(), mode, state,
                                        painter->device()->devicePixelRatio());
    if (pixmap.isNull()) {
      return;
    }

    QRect target(QPoint(), pixmap.deviceIndependentSize().toSize());
    target.moveCenter(rect.center());
    painter->drawPixmap(target, pixmap);
  }

  QPixmap pixmap(const QSize& size, QIcon::Mode mode,
                 QIcon::State state) override {
    return scaledPixmap(size, mode, state, 1.0);
  }

  QPixmap scaledPixmap(const QSize& size, QIcon::Mode mode, QIcon::State state,
                       qreal scale) override {
    // The source is always rendered in Normal mode -- the mode is expressed by
    // the tint colour below, so Qt must not grey the pixmap out beforehand.
    QPixmap pixmap = m_source.pixmap(size, scale, QIcon::Normal, state);
    if (pixmap.isNull()) {
      return pixmap;
    }

    QPainter painter(&pixmap);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(pixmap.rect(), tintColor(mode));
    painter.end();

    return pixmap;
  }

  QSize actualSize(const QSize& size, QIcon::Mode, QIcon::State state) override {
    return m_source.actualSize(size, QIcon::Normal, state);
  }

  QList<QSize> availableSizes(QIcon::Mode, QIcon::State state) override {
    return m_source.availableSizes(QIcon::Normal, state);
  }

  bool isNull() override { return m_source.isNull(); }

  QString iconName() override { return QLatin1String(TintMarker); }

  QString key() const override { return QLatin1String(TintMarker); }

  QIconEngine* clone() const override { return new TintedIconEngine(m_source); }

private:
  static QColor tintColor(QIcon::Mode mode) {
    const QPalette palette = QGuiApplication::palette();
    switch (mode) {
    case QIcon::Disabled:
      return palette.color(QPalette::Disabled, QPalette::WindowText);
    case QIcon::Selected:
      return palette.color(QPalette::HighlightedText);
    default:
      return palette.color(QPalette::WindowText);
    }
  }

  QIcon m_source;
};

void tintTreeItem(QTreeWidgetItem* item) {
  for (int column = 0; column < item->columnCount(); ++column) {
    const QIcon icon = item->icon(column);
    if (!icon.isNull()) {
      item->setIcon(column, IconTheme::tinted(icon));
    }
  }
  for (int i = 0; i < item->childCount(); ++i) {
    tintTreeItem(item->child(i));
  }
}

} // namespace

QIcon IconTheme::tinted(const QIcon& source) {
  if (source.isNull() || source.name() == QLatin1String(TintMarker)) {
    return source;
  }

  return QIcon(new TintedIconEngine(source));
}

void IconTheme::apply(QWidget* root) {
  for (QAction* action : root->findChildren<QAction*>()) {
    action->setIcon(tinted(action->icon()));
  }

  for (QAbstractButton* button : root->findChildren<QAbstractButton*>()) {
    button->setIcon(tinted(button->icon()));
  }

  for (QTabWidget* tabs : root->findChildren<QTabWidget*>()) {
    for (int i = 0; i < tabs->count(); ++i) {
      tabs->setTabIcon(i, tinted(tabs->tabIcon(i)));
    }
  }

  for (QTreeWidget* tree : root->findChildren<QTreeWidget*>()) {
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
      tintTreeItem(tree->topLevelItem(i));
    }
  }

  for (QListWidget* list : root->findChildren<QListWidget*>()) {
    for (int i = 0; i < list->count(); ++i) {
      QListWidgetItem* item = list->item(i);
      item->setIcon(tinted(item->icon()));
    }
  }

  for (QTableWidget* table : root->findChildren<QTableWidget*>()) {
    for (int row = 0; row < table->rowCount(); ++row) {
      for (int column = 0; column < table->columnCount(); ++column) {
        QTableWidgetItem* item = table->item(row, column);
        if (item) {
          item->setIcon(tinted(item->icon()));
        }
      }
    }
  }
}
