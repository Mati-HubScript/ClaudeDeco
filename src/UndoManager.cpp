#include "UndoManager.hpp"

#include <Geode/binding/EditorUI.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>

using namespace geode::prelude;

namespace aid {

namespace {
std::vector<Ref<GameObject>> last;
}

void UndoManager::store(std::vector<Ref<GameObject>> objects) { last = std::move(objects); }
void UndoManager::clear() { last.clear(); }

std::size_t UndoManager::undo(LevelEditorLayer* editor) {
    if (!editor || last.empty()) return 0;
    if (editor->m_editorUI) editor->m_editorUI->deselectAll();

    std::size_t removed = 0;
    for (auto const& object : last) {
        // Puede que el jugador ya lo haya borrado.
        if (!editor->m_objects->containsObject(object.data())) continue;
        editor->removeObject(object.data(), false);
        ++removed;
    }
    last.clear();
    if (editor->m_editorUI) editor->m_editorUI->updateButtons();
    return removed;
}

}
