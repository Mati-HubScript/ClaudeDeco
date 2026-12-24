#pragma once

#include <Geode/Geode.hpp>

namespace aid {

// Zona marcada con dos esquinas. Cada esquina es el centro de la vista.
class Zone {
public:
    static void reset();
    static void markA(LevelEditorLayer* editor);
    static void markB(LevelEditorLayer* editor);
    // Sin las dos esquinas: 600x300 centrada en la vista.
    static cocos2d::CCRect get(LevelEditorLayer* editor);
};

}
