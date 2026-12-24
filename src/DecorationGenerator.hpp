#pragma once

#include "JSONParser.hpp"

#include <cstddef>

namespace aid {

class DecorationGenerator {
public:
    // Crea los objetos en el centro de la vista. Devuelve cuantos se crearon.
    static std::size_t apply(LevelEditorLayer* editor, Decoration const& decoration);
};

}
