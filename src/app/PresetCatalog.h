#pragma once

#include "app/OperatingMode.h"
#include <string>
#include <vector>

namespace usa {

struct Preset {
    std::string   id;
    std::string   name;
    OperatingMode mode;
    std::string   targetGame;    // "" = applies to any game / any source
    std::string   category;      // "competitive" | "comfort" | "reference" | "cinematic" | "default"
    bool          trackingEnabled     = true;
    double        predictionHorizonMs = 7.0;
    std::string   description;
};

class PresetCatalog {
public:
    // All built-in presets.
    [[nodiscard]] static const std::vector<Preset>& defaults();

    // Filter by operating mode.
    [[nodiscard]] static std::vector<Preset> forMode(OperatingMode mode);

    // Filter by target game ID (empty string returns mode-wide presets only).
    [[nodiscard]] static std::vector<Preset> forGame(const std::string& gameId);

    // Find a preset by ID. Returns nullptr if not found.
    [[nodiscard]] static const Preset* findById(const std::string& id);
};

} // namespace usa
