#pragma once

#include <string>
#include <vector>

namespace aid {

struct PromptRequest {
    std::string description;
    std::string detailLevel;
    int maxObjects;
    std::vector<int> objectIds;
    int width = 600;
    int height = 300;
};

class PromptBuilder {
public:
    // Limite de objetos segun el nivel, sin superar el maximo del jugador.
    static int objectLimit(std::string const& detailLevel, int maxObjects);
    static std::string build(PromptRequest const& request);
};

}
