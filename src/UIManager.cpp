#include "UIManager.hpp"
#include "AIManager.hpp"
#include "DecorationGenerator.hpp"
#include "JSONParser.hpp"
#include "ObjectSheet.hpp"
#include "Catalog.hpp"
#include "PromptBuilder.hpp"
#include "SettingsManager.hpp"
#include "UndoManager.hpp"
#include "Zone.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

#include <cctype>

using namespace geode::prelude;

namespace aid {

namespace {

Ref<Notification> progress;

void alert(std::string const& text) {
    FLAlertLayer::create("AI Decorator", text, "OK")->show();
}

void hideProgress() {
    if (progress) progress->hide();
    progress = nullptr;
}

LevelEditorLayer* currentEditor() {
    return GameManager::get()->m_levelEditorLayer;
}

std::vector<int> palette() {
    return Mod::get()->getSavedValue<std::vector<int>>("palette");
}

class BasePopup : public geode::Popup {
protected:
    void addButton(char const* text, SEL_MenuHandler handler, CCPoint offset) {
        auto sprite = ButtonSprite::create(text);
        sprite->setScale(0.6f);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, handler);
        m_buttonMenu->addChildAtPosition(button, Anchor::Center, offset);
    }
};

class PromptPopup : public BasePopup {
public:
    static PromptPopup* create(std::vector<int> ids) {
        auto popup = new PromptPopup;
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
        if (!Popup::init(340.f, 180.f)) return false;
        this->setTitle("Decorar");

        m_input = TextInput::create(300.f, "Ciudad cyberpunk azul");
        m_input->setCommonFilter(CommonFilter::Any);
        m_input->setMaxCharCount(300);
        m_mainLayer->addChildAtPosition(m_input, Anchor::Center, { 0.f, 15.f });

        this->addButton("Generar", menu_selector(PromptPopup::onGenerate), { -65.f, -45.f });
        this->addButton("Cancelar", menu_selector(PromptPopup::onStop), { 65.f, -45.f });
        return true;
    }

    void onGenerate(CCObject*) {
        if (AIManager::get().isBusy()) return alert("Ya hay una solicitud en curso");
        auto editor = currentEditor();
        std::string description = m_input->getString();
        if (!editor || description.empty()) return alert("Escribe una descripcion");

        auto zone = Zone::get(editor);
        auto detail = SettingsManager::detailLevel();
        auto max = static_cast<int>(SettingsManager::maxObjects());
        auto limit = static_cast<std::size_t>(PromptBuilder::objectLimit(detail, max));
        auto prompt = PromptBuilder::build({
            description, detail, max, m_ids,
            static_cast<int>(zone.size.width), static_cast<int>(zone.size.height)
        });

        auto sheet = ObjectSheet::render(m_ids);
        if (!sheet.empty()) {
            prompt += "\nThe attached image shows the allowed objects, each with its ID below. "
                "Study their shapes and choose each object by how it looks.";
        }

        hideProgress();
        progress = Notification::create("Generando decoracion...", NotificationIcon::Loading, 0.f);
        progress->show();

        AIManager::get().generate(prompt, [ids = m_ids, limit, zone](Result<std::string> result) {
            hideProgress();
            if (!result) return alert(result.unwrapErr());

            auto parsed = JSONParser::parse(
                result.unwrap(), ids, limit, zone.size.width, zone.size.height
            );
            if (!parsed) return alert(parsed.unwrapErr());

            auto decoration = parsed.unwrap();
            auto text = fmt::format(
                "Objetos: {} - Descartados: {}\n{}",
                decoration.objects.size(), decoration.rejected, decoration.summary
            );
            geode::createQuickPopup(
                "Vista previa", text, "No", "Aplicar",
                [decoration = std::move(decoration), origin = zone.origin](auto, bool apply) {
                    if (!apply) return;
                    auto editor = currentEditor();
                    if (!editor) return alert("Abre el editor para crear los objetos");
                    auto count = DecorationGenerator::apply(editor, decoration, origin);
                    alert(fmt::format("Objetos creados: {}", count));
                }
            );
        }, sheet);
    }

    void onStop(CCObject*) {
        if (!AIManager::get().isBusy()) return alert("No hay nada que cancelar");
        AIManager::get().cancel();
        hideProgress();
        alert("Solicitud cancelada");
    }
};

class MainPopup : public BasePopup {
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
        if (!Popup::init(360.f, 280.f)) return false;
        this->setTitle("AI Decorator");

        auto info = CCLabelBMFont::create(
            fmt::format("Paleta: {} objetos", palette().size()).c_str(), "bigFont.fnt"
        );
        info->setScale(0.4f);
        m_mainLayer->addChildAtPosition(info, Anchor::Center, { 0.f, 65.f });

        m_input = TextInput::create(300.f, "API Key");
        m_input->setCommonFilter(CommonFilter::Any);
        m_input->setMaxCharCount(200);
        m_input->setPasswordMode(true);
        m_mainLayer->addChildAtPosition(m_input, Anchor::Center, { 0.f, 32.f });

        this->addButton("Pegar", menu_selector(MainPopup::onPaste), { -110.f, -12.f });
        this->addButton("Guardar", menu_selector(MainPopup::onSave), { 0.f, -12.f });
        this->addButton("Probar", menu_selector(MainPopup::onTest), { 110.f, -12.f });
        this->addButton("Esquina A", menu_selector(MainPopup::onCornerA), { -110.f, -48.f });
        this->addButton("Esquina B", menu_selector(MainPopup::onCornerB), { 0.f, -48.f });
        this->addButton("Paleta", menu_selector(MainPopup::onPalette), { 110.f, -48.f });
        this->addButton("Decorar", menu_selector(MainPopup::onDecorate), { -110.f, -84.f });
        this->addButton("Deshacer", menu_selector(MainPopup::onUndo), { 0.f, -84.f });
        this->addButton("Ajustes", menu_selector(MainPopup::onSettings), { 110.f, -84.f });
        this->addButton("Catalogo", menu_selector(MainPopup::onCatalog), { 0.f, -118.f });
        return true;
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
        if (AIManager::get().isBusy()) return alert("Ya hay una solicitud en curso");
        AIManager::get().generate("Responde solo con la palabra: conectado", [](Result<std::string> result) {
            if (!result) return alert(result.unwrapErr());
            auto text = result.unwrap();
            if (text.size() > 120) text.resize(120);
            alert("La IA responde: " + text);
        });
    }

    void onCornerA(CCObject*) {
        if (auto editor = currentEditor()) Zone::markA(editor);
        this->onClose(nullptr);
        Notification::create("Esquina A marcada")->show();
    }

    void onCornerB(CCObject*) {
        if (auto editor = currentEditor()) Zone::markB(editor);
        this->onClose(nullptr);
        Notification::create("Esquina B marcada")->show();
    }

    void onPalette(CCObject*) {
        if (m_ids.empty()) return alert("Selecciona antes tus objetos de decoracion");
        Mod::get()->setSavedValue<std::vector<int>>("palette", m_ids);
        alert(fmt::format("Paleta guardada: {} objetos", m_ids.size()));
    }

    void onDecorate(CCObject*) {
        if (!SettingsManager::hasApiKey()) return alert("Guarda primero tu API Key");
        auto ids = m_ids.empty() ? palette() : m_ids;
        if (ids.empty()) return alert("Selecciona decoraciones o guarda una paleta");
        if (auto popup = PromptPopup::create(std::move(ids))) popup->show();
    }

    void onUndo(CCObject*) {
        auto count = UndoManager::undo(currentEditor());
        alert(count ? fmt::format("Objetos eliminados: {}", count) : std::string("Nada que deshacer"));
    }

    void onCatalog(CCObject*) {
        Catalog::start();
    }

    void onSettings(CCObject*) {
        geode::openSettingsPopup(Mod::get());
    }
};

}

void UIManager::showStatus(std::vector<int> objectIds) {
    if (auto popup = MainPopup::create(std::move(objectIds))) popup->show();
}

}
