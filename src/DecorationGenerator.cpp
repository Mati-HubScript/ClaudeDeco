#include "DecorationGenerator.hpp"
#include "UndoManager.hpp"

#include <Geode/binding/EditorUI.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace aid {

namespace {

ZLayer toZLayer(std::string const& name) {
    if (name == "B4") return ZLayer::B4;
    if (name == "B3") return ZLayer::B3;
    if (name == "B2") return ZLayer::B2;
    if (name == "T1") return ZLayer::T1;
    if (name == "T2") return ZLayer::T2;
    if (name == "T3") return ZLayer::T3;
    return ZLayer::B1;
}

}

std::size_t DecorationGenerator::apply(LevelEditorLayer* editor, Decoration const& decoration, CCPoint origin) {
    if (!editor) return 0;

    std::vector<Ref<GameObject>> created;
    for (auto const& data : decoration.objects) {
        // noUndo = false: cada objeto queda en el historial del editor.
        auto object = editor->createObject(data.id, origin + CCPoint { data.x, data.y }, false);
        if (!object) continue;

        object->setRotation(data.rotation);
        object->updateCustomScaleX(data.scaleX);
        object->updateCustomScaleY(data.scaleY);
        object->m_zLayer = toZLayer(data.zLayer);
        // Es decoracion: no debe afectar al jugador.
        object->m_isNoTouch = true;
        created.push_back(object);
    }

    if (editor->m_editorUI) editor->m_editorUI->updateButtons();
    auto count = created.size();
    UndoManager::store(std::move(created));
    return count;
}

}
