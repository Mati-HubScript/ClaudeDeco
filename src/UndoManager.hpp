#pragma once

#include <Geode/Geode.hpp>

#include <cstddef>
#include <vector>

namespace aid {

// Deshace la ultima decoracion completa.
class UndoManager {
public:
    static void store(std::vector<geode::Ref<GameObject>> objects);
    static std::size_t undo(LevelEditorLayer* editor);
    static void clear();
};

}
