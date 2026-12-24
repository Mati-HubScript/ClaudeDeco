#include "JSONParser.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>

using namespace geode::prelude;

namespace aid {

namespace {

float number(matjson::Value const& value, float fallback, float min, float max) {
    double result = value.asDouble().unwrapOr(fallback);
    if (!std::isfinite(result)) return fallback;
    return static_cast<float>(std::clamp<double>(result, min, max));
}

ccColor3B parseColor(std::string const& text) {
    ccColor3B white = { 255, 255, 255 };
    if (text.size() != 7 || text[0] != '#') return white;
    for (std::size_t i = 1; i < text.size(); ++i) {
        if (!std::isxdigit(static_cast<unsigned char>(text[i]))) return white;
    }
    auto channel = [&](std::size_t at) {
        return static_cast<GLubyte>(std::stoi(text.substr(at, 2), nullptr, 16));
    };
    return { channel(1), channel(3), channel(5) };
}

bool validLayer(std::string const& layer) {
    static std::set<std::string> const layers = { "B4", "B3", "B2", "B1", "T1", "T2", "T3" };
    return layers.contains(layer);
}

}

Result<Decoration> JSONParser::parse(
    std::string const& response,
    std::vector<int> const& allowedIds,
    std::size_t maxObjects,
    float width,
    float height
) {
    if (response.size() > 200000) return Err(std::string("Respuesta demasiado grande"));

    auto start = response.find('{');
    auto end = response.rfind('}');
    if (start == std::string::npos || end == std::string::npos || end < start) {
        return Err(std::string("La IA no devolvio JSON. Intenta otra vez."));
    }

    auto parsed = matjson::parse(response.substr(start, end - start + 1));
    if (!parsed) {
        return Err(std::string("JSON incompleto o mal formado. Prueba un detalle menor."));
    }

    auto const root = parsed.unwrap();
    auto const& list = root["objects"];
    if (!list.isArray()) return Err(std::string("El JSON no tiene la lista de objetos"));

    Decoration decoration;
    decoration.summary = root["summary"].asString().unwrapOr("Sin resumen");
    if (decoration.summary.size() > 150) decoration.summary.resize(150);

    std::set<std::string> seen;
    for (auto const& item : list) {
        if (decoration.objects.size() >= maxObjects || !item.isObject()
            || !item["id"].isNumber() || !item["x"].isNumber() || !item["y"].isNumber()) {
            ++decoration.rejected;
            continue;
        }

        double rawId = item["id"].asDouble().unwrapOr(0.0);
        auto match = std::find_if(allowedIds.begin(), allowedIds.end(), [&](int id) {
            return rawId == static_cast<double>(id);
        });
        if (match == allowedIds.end()) {
            ++decoration.rejected;
            continue;
        }

        DecorationObject object;
        object.id = *match;
        object.x = number(item["x"], 0.f, 0.f, width);
        object.y = number(item["y"], 0.f, 0.f, height);
        object.rotation = std::fmod(number(item["rotation"], 0.f, -3600.f, 3600.f), 360.f);
        object.scaleX = number(item["scaleX"], 1.f, 0.1f, 4.f);
        object.scaleY = number(item["scaleY"], 1.f, 0.1f, 4.f);
        object.opacity = number(item["opacity"], 1.f, 0.f, 1.f);
        object.color = parseColor(item["color"].asString().unwrapOr("#FFFFFF"));
        object.zLayer = item["zLayer"].asString().unwrapOr("B1");
        if (!validLayer(object.zLayer)) object.zLayer = "B1";

        auto key = fmt::format("{}:{:.0f}:{:.0f}:{:.0f}:{:.1f}:{:.1f}:{}",
            object.id, object.x, object.y, object.rotation,
            object.scaleX, object.scaleY, object.zLayer);
        if (!seen.insert(key).second) {
            ++decoration.rejected;
            continue;
        }

        decoration.objects.push_back(std::move(object));
    }

    if (decoration.objects.empty()) {
        return Err(std::string("Ningun objeto valido. Intenta otra vez."));
    }
    return Ok(std::move(decoration));
}

}
