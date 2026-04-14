#pragma once

#include "app/OperatingMode.h"
#include <string>
#include <vector>

namespace usa {

// Rendering parameters that differentiate presets within the same mode.
// All values are normalised to [0.0, 1.0] unless otherwise noted.
struct PresetParameters {
    // ── Music mode ──────────────────────────────────────────────────────────
    // Stereo width multiplier applied before Ambisonics encoding.
    // 1.0 = natural stereo; >1.0 = wider; <1.0 = narrower/more central.
    float widthFactor          = 1.0f;

    // Overall binaural processing intensity.
    // 0.0 = dry pass-through; 1.0 = full binaural renderer active.
    float processingIntensity  = 1.0f;

    // ── Games mode ──────────────────────────────────────────────────────────
    // IIR smoothing applied to raw tracker orientation before the predictor.
    // 0.0 = no smoothing (raw); 1.0 = maximum smoothing (very sluggish).
    float smoothingFactor      = 0.0f;

    // Tracker sensitivity scale: multiplies yaw/pitch/roll before encoding.
    // 1.0 = 1:1; 0.5 = half-sensitive; 2.0 = double-sensitive.
    float sensitivityScale     = 1.0f;

    // ── Shared ──────────────────────────────────────────────────────────────
    // Rear elevation compensation: raises virtual rear sources so they don't
    // feel below the horizon on typical headphones.
    float rearElevationDeg     = 0.0f;   // degrees, typically 0–15
};

struct Preset {
    std::string      id;
    std::string      name;
    OperatingMode    mode;
    std::string      targetGame;    // "" = applies to any game / any source
    std::string      category;      // "competitive" | "comfort" | "reference" | "cinematic" | "default"
    bool             trackingEnabled     = true;
    double           predictionHorizonMs = 7.0;
    std::string      description;
    PresetParameters params;         // Rendering parameters (F4-M3 / F4-G6)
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
