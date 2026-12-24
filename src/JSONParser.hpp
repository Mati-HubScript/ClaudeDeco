#pragma once

#include <Geode/Geode.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace aid {

struct DecorationObject {
    int id;
    float x, y;
    float rotation;
    float scaleX, scaleY;
    cocos2d::ccColor3B color;
    float opacity;
    std::string zLayer;
};

struct Decoration {
    std::string summary;
    std::vector<DecorationObject> objects;
    std::size_t rejected = 0;
};

class JSONParser {
public:
    static constexpr float ZONE_WIDTH = 600.f;
    static constexpr float ZONE_HEIGHT = 300.f;

    // Nunca ejecuta nada: solo lee datos y descarta lo que no cumpla.
    static geode::Result<Decoration> parse(
        std::string const& response,
        std::vector<int> const& allowedIds,
        std::size_t maxObjects
    );
};

}
