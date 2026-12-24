#include "GeminiProvider.hpp"

#include <chrono>

using namespace geode::prelude;

namespace aid {

web::WebFuture GeminiProvider::send(
    std::string const& prompt,
    std::string const& apiKey,
    std::string const& model
) const {
    auto parts = matjson::Value::array();
    parts.push(matjson::makeObject({ { "text", prompt } }));

    auto contents = matjson::Value::array();
    contents.push(matjson::makeObject({ { "parts", parts } }));

    auto body = matjson::makeObject({ { "contents", contents } });

    auto request = web::WebRequest();
    // La clave va en una cabecera, nunca en la URL.
    request.header("x-goog-api-key", apiKey);
    request.header("Content-Type", "application/json");
    request.timeout(asp::Duration::fromSecs(90));
    request.bodyJSON(body);

    return request.post(fmt::format(
        "https://generativelanguage.googleapis.com/v1beta/models/{}:generateContent",
        model
    ));
}

Result<std::string> GeminiProvider::parse(web::WebResponse const& response) const {
    int code = response.code();

    if (!response.ok()) {
        std::string detail;
        if (auto json = response.json()) {
            auto const value = json.unwrap();
            detail = value["error"]["message"].asString().unwrapOr("");
        }
        if (detail.size() > 160) detail.resize(160);

        std::string reason;
        if (code < 100) reason = "Sin conexion o tiempo agotado";
        else if (code == 400) reason = "Peticion o API Key no valida";
        else if (code == 401 || code == 403) reason = "API Key rechazada";
        else if (code == 404) reason = "El modelo no existe";
        else if (code == 429) reason = "Limite de solicitudes alcanzado";
        else if (code >= 500) reason = "Error del servidor de Gemini";
        else reason = "Error HTTP";

        return Err(fmt::format("{} ({})\n{}", reason, code, detail));
    }

    auto json = response.json();
    if (!json) return Err(std::string("La respuesta no es JSON valido"));

    auto const value = json.unwrap();
    auto const& candidates = value["candidates"];
    if (!candidates.isArray() || candidates.size() == 0) {
        return Err(std::string("Gemini no devolvio resultados (posible bloqueo)"));
    }

    auto const& parts = candidates[0]["content"]["parts"];
    std::string text;
    if (parts.isArray()) {
        for (auto const& part : parts) {
            text += part["text"].asString().unwrapOr("");
        }
    }

    if (text.empty()) return Err(std::string("Respuesta vacia de Gemini"));
    return Ok(text);
}

}
