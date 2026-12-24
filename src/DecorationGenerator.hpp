#pragma once

#include "JSONParser.hpp"

#include <cstddef>

namespace aid {

class DecorationGenerator {
public:
    // Crea los objetos dentro de la zona. Devuelve cuantos se crearon.
    static std::size_t apply(LevelEditorLayer* editor, Decoration const& decoration, cocos2d::CCPoint origin);
};

}
