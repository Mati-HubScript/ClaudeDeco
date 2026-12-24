#include "UIManager.hpp"
#include "UndoManager.hpp"
#include "Zone.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

#include <algorithm>
#include <vector>

using namespace geode::prelude;

class $modify(AIDEditorUI, EditorUI) {
    struct Fields {
        CCMenu* m_menu = nullptr;
    };

    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;
        aid::UndoManager::clear();
        aid::Zone::reset();

        auto sprite = ButtonSprite::create("AI", "goldFont.fnt", "GJ_button_01.png", 0.8f);
        sprite->setScale(0.7f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AIDEditorUI::onAIDecorator)
        );
        button->setID("open-button"_spr);

        auto size = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setID("menu"_spr);
        menu->setPosition({ size.width - 30.f, size.height - 100.f });
        menu->addChild(button);
        this->addChild(menu, 10);
        m_fields->m_menu = menu;

        return true;
    }

    // Oculta el boton junto con el resto de la interfaz (p. ej. al probar).
    void showUI(bool show) {
        EditorUI::showUI(show);
        if (m_fields->m_menu) m_fields->m_menu->setVisible(show);
    }

    void onAIDecorator(CCObject*) {
        // La IA solo puede usar los IDs de los objetos seleccionados.
        std::vector<int> ids;
        for (auto object : CCArrayExt<GameObject*>(this->getSelectedObjects())) {
            // Decoracion y bloques: nada de pinchos, orbes ni portales.
            auto type = object->m_objectType;
            if (type != GameObjectType::Decoration && type != GameObjectType::Solid
                && type != GameObjectType::Slope) continue;
            int id = object->m_objectID;
            if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
        }
        aid::UIManager::showStatus(std::move(ids));
    }
};
