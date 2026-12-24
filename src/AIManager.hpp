#pragma once

#include "OpenRouterProvider.hpp"

#include <Geode/utils/async.hpp>

#include <memory>

namespace aid {

class AIManager {
public:
    using Callback = geode::Function<void(geode::Result<std::string>)>;

    static AIManager& get();

    // Asincrono: el callback se ejecuta en el hilo principal.
    void generate(std::string const& prompt, Callback callback, std::string const& imageBase64 = "");
    void cancel();
    bool isBusy() const;

private:
    AIManager();

    std::unique_ptr<AIProvider> m_provider;
    geode::async::TaskHolder<geode::utils::web::WebResponse> m_task;
};

}
