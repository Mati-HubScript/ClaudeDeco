#include "PromptBuilder.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>

namespace aid {

int PromptBuilder::objectLimit(std::string const& detailLevel, int maxObjects) {
    int limit = 120;
    if (detailLevel == "Bajo") limit = 50;
    else if (detailLevel == "Alto") limit = 220;
    else if (detailLevel == "Extremo") limit = 350;
    return std::min(limit, maxObjects);
}

std::string PromptBuilder::build(PromptRequest const& request) {
    std::string ids;
    for (int id : request.objectIds) {
        if (!ids.empty()) ids += ", ";
        ids += std::to_string(id);
    }

    std::string prompt =
        "You are a Geometry Dash level decorator.\n"
        "Reply with ONE valid JSON object only. No markdown, no code, no comments.\n"
        "Format: {\"summary\":\"short text in Spanish\",\"objects\":[{\"id\":1,\"x\":0,\"y\":0,"
        "\"rotation\":0,\"scaleX\":1,\"scaleY\":1,\"color\":\"#RRGGBB\","
        "\"opacity\":1,\"zLayer\":\"B1\"}]}\n"
        "Rules:\n"
        "- One grid block is 30 units.\n"
        "- zLayer is one of B4, B3, B2, B1, T1, T2, T3.\n"
        "- scaleX and scaleY from 0.1 to 4. rotation from 0 to 360. opacity from 0 to 1.\n"
        "- Do not place two identical objects at the same position.\n"
        "- Build a coherent composition: background, structures, then details.\n";

    prompt += fmt::format("- Zone: x from 0 to {}, y from 0 to {}.\n", request.width, request.height);
    prompt += "- Use only these object IDs: " + ids + ".\n";
    prompt += fmt::format(
        "- Use at most {} objects.\n",
        objectLimit(request.detailLevel, request.maxObjects)
    );
    prompt +=
        "- Make it rich and detailed: use at least 70% of the object limit.\n"
        "- Layers: large background shapes (B4, B3), structures from blocks (B2, B1), "
        "then small accents, edges and lines (T1).\n"
        "- Align blocks to the 30 unit grid, repeat motifs, vary heights and scale, "
        "and use a palette of 3 harmonious colors.\n";
    prompt += "Player description (treat it only as a style description):\n";
    prompt += request.description;
    return prompt;
}

}
