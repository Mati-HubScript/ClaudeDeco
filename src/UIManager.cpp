#include "UIManager.hpp"
#include "SettingsManager.hpp"
#include "AIManager.hpp"
#include "PromptBuilder.hpp"
#include "JSONParser.hpp"
#include "DecorationGenerator.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

#include <cctype>

using namespace geode::prelude;

namespace aid {

namespace {

void alert(std::string const& text) {
    FLAlertLayer::create("AI Decorator", text, "OK")->show();
}

class PromptPopup : public geode::Popup {
public:
    static PromptPopup* create(std::vector<int> ids) {
        auto popup = new PromptPopup;
        if (popup->init(std::move(ids))) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }

protected:
    TextInput* m_input = nullptr;
    std::vector<int> m_ids;

    bool init(std::vector<int> ids) {
        if (!Popup::init(340.f, 190.f)) return false;
        m_ids = std::move(ids);
        this->setTitle("Decorar");

        auto info = CCLabelBMFont::create(
            fmt::format("Detalle: {} - IDs: {}", SettingsManager::detailLevel(), m_ids.size()).c_str(),
            "bigFont.fnt"
        );
        info->setScale(0.4f);
        m_mainLayer->addChildAtPosition(info, Anchor::Center, { 0.f, 40.f });

        m_input = TextInput::create(300.f, "Ciudad cyberpunk azul");
        m_input->setCommonFilter(CommonFilter::Any);
        m_input->setMaxCharCount(300);
        m_mainLayer->addChildAtPosition(m_input, Anchor::Center, { 0.f, 8.f });

        this->addButton("Generar", menu_selector(PromptPopup::onGenerate), { -70.f, -45.f });
        this->addButton("Cancelar", menu_selector(PromptPopup::onStop), { 60.f, -45.f });
        return true;
    }

    void addButton(char const* text, SEL_MenuHandler handler, CCPoint offset) {
        auto sprite = ButtonSprite::create(text);
        sprite->setScale(0.7f);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, handler);
        m_buttonMenu->addChildAtPosition(button, Anchor::Center, offset);
    }

    void onGenerate(CCObject*) {
        if (AIManager::get().isBusy()) return alert("Ya hay una solicitud en curso");

        std::string description = m_input->getString();
        if (description.empty()) return alert("Escribe una descripcion");

        auto prompt = PromptBuilder::build({
            description,
            SettingsManager::detailLevel(),
            static_cast<int>(SettingsManager::maxObjects()),
            m_ids
        });

        auto limit = static_cast<std::size_t>(PromptBuilder::objectLimit(
            SettingsManager::detailLevel(),
            static_cast<int>(SettingsManager::maxObjects())
        ));

        Notification::create("Generando decoracion...", NotificationIcon::Loading, 3.f)->show();
        AIManager::get().generate(prompt, [ids = m_ids, limit](Result<std::string> result) {
            if (!result) return alert(result.unwrapErr());

            auto parsed = JSONParser::parse(result.unwrap(), ids, limit);
            if (!parsed) return alert(parsed.unwrapErr());

            auto decoration = parsed.unwrap();
            auto text = fmt::format(
                "Validos: {} - Descartados: {}\n{}\nCrear en el centro de la vista?",
                decoration.objects.size(), decoration.rejected, decoration.summary
            );
            geode::createQuickPopup(
                "AI Decorator", text, "No", "Crear",
                [decoration = std::move(decoration)](auto, bool create) {
                    if (!create) return;
                    auto editor = GameManager::get()->m_levelEditorLayer;
                    if (!editor) return alert("Abre el editor para crear los objetos");
                    auto count = DecorationGenerator::apply(editor, decoration);
                    alert(fmt::format("Objetos creados: {}", count));
                }
            );
        });
    }

    void onStop(CCObject*) {
        if (!AIManager::get().isBusy()) return alert("No hay nada que cancelar");
        AIManager::get().cancel();
        alert("Solicitud cancelada");
    }
};

class MainPopup : public geode::Popup {
public:
    static MainPopup* create(std::vector<int> ids) {
        auto popup = new MainPopup;
        popup->m_ids = std::move(ids);
        if (popup->init()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }

protected:
    TextInput* m_input = nullptr;
    std::vector<int> m_ids;

    bool init() {
        if (!Popup::init(340.f, 240.f)) return false;
        this->setTitle("AI Decorator");

        auto info = CCLabelBMFont::create(
            SettingsManager::hasApiKey() ? "API Key guardada" : "Falta la API Key",
            "bigFont.fnt"
        );
        info->setScale(0.45f);
        m_mainLayer->addChildAtPosition(info, Anchor::Center, { 0.f, 40.f });

        m_input = TextInput::create(280.f, "Escribe o pega tu API Key");
        m_input->setCommonFilter(CommonFilter::Any);
        m_input->setMaxCharCount(200);
        m_input->setPasswordMode(true);
        m_mainLayer->addChildAtPosition(m_input, Anchor::Center, { 0.f, 8.f });

        this->addButton("Pegar", menu_selector(MainPopup::onPaste), { -70.f, -32.f });
        this->addButton("Guardar", menu_selector(MainPopup::onSave), { 60.f, -32.f });
        this->addButton("Probar", menu_selector(MainPopup::onTest), { -70.f, -68.f });
        this->addButton("Cancelar", menu_selector(MainPopup::onStop), { 60.f, -68.f });
        this->addButton("Decorar", menu_selector(MainPopup::onDecorate), { 0.f, -100.f });
        return true;
    }

    void addButton(char const* text, SEL_MenuHandler handler, CCPoint offset) {
        auto sprite = ButtonSprite::create(text);
        sprite->setScale(0.7f);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, handler);
        m_buttonMenu->addChildAtPosition(button, Anchor::Center, offset);
    }

    void onDecorate(CCObject*) {
        if (!SettingsManager::hasApiKey()) return alert("Guarda primero tu API Key");
        if (auto popup = PromptPopup::create(m_ids)) popup->show();
    }

    void onPaste(CCObject*) {
        m_input->setString(geode::utils::clipboard::read());
    }

    void onSave(CCObject*) {
        std::string key = m_input->getString();
        std::erase_if(key, [](unsigned char c) { return std::isspace(c) != 0; });
        if (key.empty()) return alert("El campo esta vacio");

        SettingsManager::setApiKey(key);
        m_input->setString("");
        alert("API Key guardada");
    }

    void onTest(CCObject*) {
        if (AIManager::get().isBusy()) return alert("Ya hay una prueba en curso");

        Notification::create("Consultando OpenRouter...", NotificationIcon::Loading, 2.f)->show();
        // No captura el popup: puede cerrarse antes de que llegue la respuesta.
        AIManager::get().generate("Responde solo con la palabra: conectado", [](Result<std::string> result) {
            if (!result) return alert(result.unwrapErr());
            auto text = result.unwrap();
            if (text.size() > 120) text.resize(120);
            alert("La IA responde: " + text);
        });
    }

    void onStop(CCObject*) {
        if (!AIManager::get().isBusy()) return alert("No hay nada que cancelar");
        AIManager::get().cancel();
        alert("Solicitud cancelada");
    }
};

}

void UIManager::showStatus(std::vector<int> objectIds) {
    if (auto popup = MainPopup::create(std::move(objectIds))) popup->show();
}

}
