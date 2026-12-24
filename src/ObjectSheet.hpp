#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace aid {

// Lamina con la foto de cada objeto y su ID, para que la IA los vea.
class ObjectSheet {
public:
    static constexpr std::size_t MAX_OBJECTS = 48;

    static bool save(std::vector<int> const& ids, std::filesystem::path const& path);

    // PNG en base64, o texto vacio si no se pudo crear.
    static std::string render(std::vector<int> const& ids);
};

}
