#pragma once

#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>

#include <string>

namespace aid {

// Interfaz comun para poder agregar otros proveedores de IA.
class AIProvider {
public:
    virtual ~AIProvider() = default;

    virtual geode::utils::web::WebFuture send(
        std::string const& prompt,
        std::string const& apiKey,
        std::string const& model,
        std::string const& imageBase64
    ) const = 0;

    // Devuelve el texto generado o un mensaje de error para el usuario.
    virtual geode::Result<std::string> parse(
        geode::utils::web::WebResponse const& response
    ) const = 0;
};

}
