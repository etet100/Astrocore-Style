#include "astrocore-style-plugin.h"
#include "astrocore-style.h"

AstroCoreStylePlugin::AstroCoreStylePlugin() : QStylePlugin() {}
AstroCoreStylePlugin::~AstroCoreStylePlugin() {}
QStyle* AstroCoreStylePlugin::create(const QString& key) {
  if (QString::compare(key, QLatin1String("astrocore-style"), Qt::CaseInsensitive) != 0)
    return nullptr;
  return new AstroCoreStyle();
}

#include "moc_astrocore_style_plugin.cpp"


