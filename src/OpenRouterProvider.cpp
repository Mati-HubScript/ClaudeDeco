#include "OpenRouterProvider.hpp"

using namespace geode::prelude;

namespace aid {

web::WebFuture OpenRouterProvider::send(
    std::string const& prompt,
    std::string const& apiKey,
    std::string const& model,
    std::string const& imageBase64
) const {
    auto messages = matjson::Value::array();
    matjson::Value content = prompt;
    if (!imageBase64.empty()) {
        content = matjson::Value::array();
        content.push(matjson::makeObject({ { "type", "text" }, { "text", prompt } }));
        content.push(matjson::makeObject({
            { "type", "image_url" },
            { "image_url", matjson::makeObject({ { "url", "data:image/png;base64," + imageBase64 } }) }
        }));
    }
    messages.push(matjson::makeObject({ { "role", "user" }, { "content", content } }));

    auto body = matjson::makeObject({ { "model", model }, { "messages", messages } });

    auto request = web::WebRequest();
    request.header("Authorization", "Bearer " + apiKey);
    request.header("Content-Type", "application/json");
    request.timeout(asp::Duration::fromSecs(120));
    request.bodyJSON(body);

    return request.post("https://openrouter.ai/api/v1/chat/completions");
}

Result<std::string> OpenRouterProvider::parse(web::WebResponse const& response) const {
    int code = response.code();

    std::string detail;
    std::string text;
    if (auto json = response.json()) {
        auto const value = json.unwrap();
        detail = value["error"]["message"].asString().unwrapOr("");
        auto const& choices = value["choices"];
        if (choices.isArray() && choices.size() > 0) {
            text = choices[0]["message"]["content"].asString().unwrapOr("");
        }
    }
    if (detail.size() > 160) detail.resize(160);

    if (!response.ok()) {
        std::string reason;
        if (code < 100) reason = "Sin conexion o tiempo agotado";
        else if (code == 401 || code == 403) reason = "API Key rechazada o acceso denegado";
        else if (code == 402) reason = "El modelo requiere saldo";
        else if (code == 404) reason = "Modelo no disponible";
        else if (code == 429) reason = "Limite de solicitudes alcanzado";
        else if (code >= 500) reason = "Error del servidor";
        else reason = "Error HTTP";
        return Err(fmt::format("{} ({})\n{}", reason, code, detail));
    }

    if (text.empty()) return Err("Respuesta vacia o no valida\n" + detail);
    return Ok(text);
}

}
