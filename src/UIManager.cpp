#include "UIManager.hpp"
#include "SettingsManager.hpp"

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace aid {

void UIManager::showStatus() {
    // Nunca mostrar la API Key, solo si existe.
    auto text = fmt::format(
        "Modelo: {}\nDetalle: {}\nMax. objetos: {}\nAPI Key: {}",
        SettingsManager::model(),
        SettingsManager::detailLevel(),
        SettingsManager::maxObjects(),
        SettingsManager::hasApiKey() ? "configurada" : "sin configurar"
    );
    FLAlertLayer::create("AI Decorator", text, "OK")->show();
}

}
