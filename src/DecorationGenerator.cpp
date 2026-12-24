#include "DecorationGenerator.hpp"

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

std::size_t DecorationGenerator::apply(LevelEditorLayer* editor, Decoration const& decoration) {
    if (!editor) return 0;

    auto size = CCDirector::get()->getWinSize();
    auto center = editor->m_objectLayer->convertToNodeSpace({ size.width / 2.f, size.height / 2.f });

    // Esquina inferior izquierda de la zona, alineada a la cuadricula.
    CCPoint origin = {
        std::max(0.f, std::floor((center.x - JSONParser::ZONE_WIDTH / 2.f) / 30.f) * 30.f),
        std::max(0.f, std::floor((center.y - JSONParser::ZONE_HEIGHT / 2.f) / 30.f) * 30.f)
    };

    std::size_t created = 0;
    for (auto const& data : decoration.objects) {
        // noUndo = false: cada objeto queda en el historial del editor.
        auto object = editor->createObject(data.id, origin + CCPoint { data.x, data.y }, false);
        if (!object) continue;

        object->setRotation(data.rotation);
        object->updateCustomScaleX(data.scaleX);
        object->updateCustomScaleY(data.scaleY);
        object->m_zLayer = toZLayer(data.zLayer);
        ++created;
    }

    if (editor->m_editorUI) editor->m_editorUI->updateButtons();
    return created;
}

}
