#include "Zone.hpp"

#include <Geode/binding/LevelEditorLayer.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

using namespace geode::prelude;

namespace aid {

namespace {

std::optional<CCPoint> cornerA;
std::optional<CCPoint> cornerB;

CCPoint viewCenter(LevelEditorLayer* editor) {
    auto size = CCDirector::get()->getWinSize();
    return editor->m_objectLayer->convertToNodeSpace({ size.width / 2.f, size.height / 2.f });
}

float snap(float value) {
    return std::max(0.f, std::floor(value / 30.f) * 30.f);
}

}

void Zone::reset() {
    cornerA.reset();
    cornerB.reset();
}

void Zone::markA(LevelEditorLayer* editor) { cornerA = viewCenter(editor); }
void Zone::markB(LevelEditorLayer* editor) { cornerB = viewCenter(editor); }

CCRect Zone::get(LevelEditorLayer* editor) {
    if (cornerA && cornerB) {
        float x = snap(std::min(cornerA->x, cornerB->x));
        float y = snap(std::min(cornerA->y, cornerB->y));
        float width = std::clamp(std::fabs(cornerA->x - cornerB->x), 90.f, 3000.f);
        float height = std::clamp(std::fabs(cornerA->y - cornerB->y), 90.f, 1500.f);
        return { x, y, width, height };
    }
    auto center = viewCenter(editor);
    return { snap(center.x - 300.f), snap(center.y - 150.f), 600.f, 300.f };
}

}
