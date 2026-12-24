#include "AIManager.hpp"
#include "SettingsManager.hpp"

#include <algorithm>
#include <cctype>

using namespace geode::prelude;

namespace aid {

AIManager::AIManager() : m_provider(std::make_unique<OpenRouterProvider>()) {}

AIManager& AIManager::get() {
    // Se mantiene vivo hasta el cierre del juego a proposito.
    static auto* instance = new AIManager();
    return *instance;
}

void AIManager::generate(std::string const& prompt, Callback callback, std::string const& imageBase64) {
    if (isBusy()) {
        callback(Err(std::string("Ya hay una solicitud en curso")));
        return;
    }

    auto key = SettingsManager::apiKey();
    if (key.empty()) {
        callback(Err(std::string("Falta la API Key")));
        return;
    }

    auto model = SettingsManager::model();
    bool validModel = !model.empty() && std::all_of(model.begin(), model.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '-' || c == '.' || c == '/' || c == ':' || c == '_';
    });
    if (!validModel) {
        callback(Err(std::string("Nombre de modelo no valido")));
        return;
    }

    m_task.spawn(
        m_provider->send(prompt, key, model, imageBase64),
        [this, callback = std::move(callback)](web::WebResponse response) mutable {
            callback(m_provider->parse(response));
        }
    );
}

void AIManager::cancel() {
    m_task.cancel();
}

bool AIManager::isBusy() const {
    return m_task.isPending();
}

}
