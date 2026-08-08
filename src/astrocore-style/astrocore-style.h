// AstroCoreStyle â€” rewrite. See ANALYSIS.md for the design notes and for what
// was kept from the previous implementation (AstroCoreStyle_old.cpp).
//
// Base class note: QStyle itself is fully abstract and provides no geometry or
// layout logic. QCommonStyle is that geometry layer without any look of its
// own, and is what Fusion, Breeze, Qlementine and Lilac all build on. Every
// QStyle entry point is overridden explicitly below, so the list of things this
// style still takes from the base class is visible in one place. Switching to a
// plain QStyle later means changing the `Base` alias only.

#ifndef AstroCoreStyle_H
#define AstroCoreStyle_H

#include <QtWidgets/qcommonstyle.h>

class AstroCoreStylePrivate;

class AstroCoreStyle : public QCommonStyle {
  Q_OBJECT

public:
  using Base = QCommonStyle;

  AstroCoreStyle();
  ~AstroCoreStyle() override;

  // --- palette ------------------------------------------------------------
  QPalette standardPalette() const override;

  // --- painting -----------------------------------------------------------
  void drawPrimitive(PrimitiveElement element, const QStyleOption* option,
                     QPainter* painter,
                     const QWidget* widget = nullptr) const override;
  void drawControl(ControlElement element, const QStyleOption* option,
                   QPainter* painter,
                   const QWidget* widget = nullptr) const override;
  void drawComplexControl(ComplexControl control,
                          const QStyleOptionComplex* option, QPainter* painter,
                          const QWidget* widget = nullptr) const override;
  void drawItemText(QPainter* painter, const QRect& rect, int flags,
                    const QPalette& pal, bool enabled, const QString& text,
                    QPalette::ColorRole textRole = QPalette::NoRole) const override;
  void drawItemPixmap(QPainter* painter, const QRect& rect, int alignment,
                      const QPixmap& pixmap) const override;

  // --- geometry -----------------------------------------------------------
  QRect subElementRect(SubElement element, const QStyleOption* option,
                       const QWidget* widget = nullptr) const override;
  QRect subControlRect(ComplexControl control, const QStyleOptionComplex* option,
                       SubControl subControl,
                       const QWidget* widget = nullptr) const override;
  QSize sizeFromContents(ContentsType type, const QStyleOption* option,
                         const QSize& contentsSize,
                         const QWidget* widget = nullptr) const override;
  QRect itemTextRect(const QFontMetrics& metrics, const QRect& rect, int flags,
                     bool enabled, const QString& text) const override;
  QRect itemPixmapRect(const QRect& rect, int flags,
                       const QPixmap& pixmap) const override;
  SubControl hitTestComplexControl(ComplexControl control,
                                   const QStyleOptionComplex* option,
                                   const QPoint& position,
                                   const QWidget* widget = nullptr) const override;

  // --- metrics and hints --------------------------------------------------
  int pixelMetric(PixelMetric metric, const QStyleOption* option = nullptr,
                  const QWidget* widget = nullptr) const override;
  int layoutSpacing(QSizePolicy::ControlType control1,
                    QSizePolicy::ControlType control2, Qt::Orientation orientation,
                    const QStyleOption* option = nullptr,
                    const QWidget* widget = nullptr) const override;
  int styleHint(StyleHint hint, const QStyleOption* option = nullptr,
                const QWidget* widget = nullptr,
                QStyleHintReturn* returnData = nullptr) const override;

  // --- icons --------------------------------------------------------------
  QIcon standardIcon(StandardPixmap standardPixmap,
                     const QStyleOption* option = nullptr,
                     const QWidget* widget = nullptr) const override;
  QPixmap generatedIconPixmap(QIcon::Mode iconMode, const QPixmap& pixmap,
                              const QStyleOption* option) const override;

  // --- widget setup -------------------------------------------------------
  void polish(QApplication* app) override;
  void polish(QPalette& palette) override;
  void polish(QWidget* widget) override;
  void unpolish(QApplication* app) override;
  void unpolish(QWidget* widget) override;

private:
  Q_DISABLE_COPY(AstroCoreStyle)

  AstroCoreStylePrivate* const d;
};

#endif // AstroCoreStyle_H

