#include "SettingsManager.hpp"

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace aid {

std::string SettingsManager::model() {
    return Mod::get()->getSettingValue<std::string>("ai-model");
}

std::string SettingsManager::detailLevel() {
    return Mod::get()->getSettingValue<std::string>("detail-level");
}

std::int64_t SettingsManager::maxObjects() {
    return Mod::get()->getSettingValue<int64_t>("max-objects");
}

std::string SettingsManager::apiKey() {
    return Mod::get()->getSavedValue<std::string>("openrouter-api-key");
}

void SettingsManager::setApiKey(std::string const& key) {
    Mod::get()->setSavedValue<std::string>("openrouter-api-key", key);
}

bool SettingsManager::hasApiKey() {
    return !apiKey().empty();
}

}
