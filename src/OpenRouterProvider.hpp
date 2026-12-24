#pragma once

#include "AIProvider.hpp"

namespace aid {

class OpenRouterProvider final : public AIProvider {
public:
    geode::utils::web::WebFuture send(
        std::string const& prompt,
        std::string const& apiKey,
        std::string const& model,
        std::string const& imageBase64
    ) const override;

    geode::Result<std::string> parse(
        geode::utils::web::WebResponse const& response
    ) const override;
};

}
