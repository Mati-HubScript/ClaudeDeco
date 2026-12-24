#include "Catalog.hpp"
#include "ObjectSheet.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/ObjectToolbox.hpp>
#include <Geode/utils/file.hpp>

#include <algorithm>
#include <memory>

using namespace geode::prelude;

namespace aid {

namespace {

struct Job {
    std::vector<int> ids;
    matjson::Value entries = matjson::Value::array();
    std::size_t next = 0;
    int page = 1;
};

bool running = false;

// Una lamina por fotograma para no congelar el juego.
void step(std::shared_ptr<Job> job) {
    auto folder = Mod::get()->getSaveDir() / "catalog";

    std::vector<int> page;
    while (job->next < job->ids.size() && page.size() < ObjectSheet::MAX_OBJECTS) {
        int id = job->ids[job->next++];
        auto object = GameObject::createWithKey(id);
        if (!object) continue;

        auto type = object->m_objectType;
        std::string kind;
        if (type == GameObjectType::Decoration) kind = "decoracion";
        else if (type == GameObjectType::Solid) kind = "bloque";
        else if (type == GameObjectType::Slope) kind = "rampa";
        else continue;

        auto size = object->getContentSize();
        job->entries.push(matjson::makeObject({
            { "id", id },
            { "type", kind },
            { "width", size.width },
            { "height", size.height },
            { "image", fmt::format("page_{}.png", job->page) }
        }));
        page.push_back(id);
    }

    if (!page.empty()) {
        ObjectSheet::save(page, folder / fmt::format("page_{}.png", job->page));
        ++job->page;
    }

    if (job->next < job->ids.size()) {
        queueInMainThread([job] { step(job); });
        return;
    }

    auto result = file::writeString(folder / "catalog.json", job->entries.dump());
    running = false;
    FLAlertLayer::create(
        "AI Decorator",
        result ? fmt::format("Catalogo listo: {} objetos", job->entries.size())
               : std::string("No se pudo guardar el catalogo"),
        "OK"
    )->show();
}

}

void Catalog::start() {
    if (running) return;

    auto job = std::make_shared<Job>();
    for (auto const& [id, frame] : ObjectToolbox::sharedState()->m_allKeys) {
        job->ids.push_back(id);
    }
    std::sort(job->ids.begin(), job->ids.end());

    if (!file::createDirectoryAll(Mod::get()->getSaveDir() / "catalog")) return;
    running = true;
    Notification::create("Creando catalogo...", NotificationIcon::Loading, 3.f)->show();
    step(job);
}

}
