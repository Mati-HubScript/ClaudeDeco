#include "ObjectSheet.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/utils/base64.hpp>
#include <Geode/utils/file.hpp>

#include <algorithm>

using namespace geode::prelude;

namespace aid {

bool ObjectSheet::save(std::vector<int> const& ids, asp::fs::Path const& path) {
    int count = static_cast<int>(std::min(ids.size(), MAX_OBJECTS));
    if (count == 0) return false;

    constexpr int columns = 8;
    constexpr float cell = 60.f;
    int rows = (count + columns - 1) / columns;
    float width = columns * cell;
    float height = rows * cell;

    auto sheet = CCNode::create();
    for (int i = 0; i < count; ++i) {
        CCPoint center = {
            (i % columns + 0.5f) * cell,
            height - (i / columns + 0.5f) * cell
        };

        if (auto object = GameObject::createWithKey(ids[i])) {
            auto size = object->getContentSize();
            float longest = std::max({ size.width, size.height, 1.f });
            object->setScale(std::min(1.f, 40.f / longest));
            object->setPosition(center + CCPoint { 0.f, 6.f });
            sheet->addChild(object);
        }

        auto label = CCLabelBMFont::create(std::to_string(ids[i]).c_str(), "bigFont.fnt");
        label->setScale(0.3f);
        label->setPosition(center - CCPoint { 0.f, 22.f });
        sheet->addChild(label);
    }

    auto texture = CCRenderTexture::create(static_cast<int>(width), static_cast<int>(height));
    if (!texture) return false;
    texture->beginWithClear(0.2f, 0.2f, 0.2f, 1.f);
    sheet->visit();
    texture->end();

    auto image = texture->newCCImage(true);
    if (!image) return false;
    // En Geode v6 las rutas son asp::fs::Path.
    std::string file(path.string());
    bool saved = image->saveToFile(file.c_str(), false);
    image->release();
    return saved;
}

std::string ObjectSheet::render(std::vector<int> const& ids) {
    auto path = Mod::get()->getSaveDir() / "sheet.png";
    if (!save(ids, path)) return "";

    auto bytes = geode::utils::file::readBinary(path);
    if (!bytes) return "";
    auto data = bytes.unwrap();
    return geode::utils::base64::encode(data);
}

}
