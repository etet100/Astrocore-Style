#ifndef AstroCoreStylePLUGIN_H
#define AstroCoreStylePLUGIN_H
#include <QtWidgets/qstyleplugin.h>

class AstroCoreStylePlugin : public QStylePlugin {
  Q_OBJECT
  Q_PLUGIN_METADATA(IID QStyleFactoryInterface_iid FILE
                    "astrocore-style-plugin.json")
public:
  AstroCoreStylePlugin();
  ~AstroCoreStylePlugin();
  QStyle* create(const QString& key) override;
};
#endif

