#include "astrocore-config.h"

namespace AstroCore {

Config& config() {
  static Config instance;

  return instance;
}

} // namespace AstroCore


