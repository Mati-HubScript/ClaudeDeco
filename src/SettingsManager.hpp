#pragma once

#include <cstdint>
#include <string>

namespace aid {

// Unico punto de acceso a la configuracion del mod.
class SettingsManager {
public:
    static std::string model();
    static std::string detailLevel();
    static std::int64_t maxObjects();

    // La clave se guarda en los datos locales del mod (sin cifrar).
    static std::string apiKey();
    static void setApiKey(std::string const& key);
    static bool hasApiKey();
};

}
