#pragma once
#include "aim_config.h"
#include "esp_renderer.h"
#include <string>

namespace ConfigManager {
    inline bool Save(const std::string&, const AimConfig&, const EspOptions&, const EspColors&) { return true; }
    inline bool Load(const std::string&, AimConfig&, EspOptions&, EspColors&) { return true; }
}
