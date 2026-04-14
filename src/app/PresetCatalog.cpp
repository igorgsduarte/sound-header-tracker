#include "app/PresetCatalog.h"

namespace usa {

namespace {

const std::vector<Preset> kBuiltinPresets = {

    // ── Games ────────────────────────────────────────────────────────────────

    {
        "games-default",
        "Games: Default",
        OperatingMode::Games,
        "",
        "default",
        true, 7.0,
        "Balanced head tracking and binaural rendering for general sim racing.",
    },
    {
        "games-competitive",
        "Games: Competitive",
        OperatingMode::Games,
        "",
        "competitive",
        true, 5.0,
        "Low prediction horizon for minimal latency and maximum tracking accuracy.",
    },
    {
        "games-comfort",
        "Games: Comfort",
        OperatingMode::Games,
        "",
        "comfort",
        true, 10.0,
        "Slightly higher smoothing for relaxed tracking during long sessions.",
    },
    {
        "games-iracing",
        "iRacing",
        OperatingMode::Games,
        "iracing",
        "default",
        true, 7.0,
        "Tuned for iRacing 7.1 surround output via a virtual audio device.",
    },
    {
        "games-acc",
        "Assetto Corsa Competizione",
        OperatingMode::Games,
        "acc",
        "default",
        true, 8.0,
        "Tuned for Assetto Corsa Competizione 7.1 surround output.",
    },

    // ── Music ─────────────────────────────────────────────────────────────────

    {
        "music-default",
        "Music: Default",
        OperatingMode::Music,
        "",
        "default",
        false, 0.0,
        "Head-locked stereo to binaural conversion without head tracking.",
    },
    {
        "music-reference",
        "Music: Reference",
        OperatingMode::Music,
        "",
        "reference",
        false, 0.0,
        "Transparent binaural rendering optimised for critical listening.",
    },
    {
        "music-cinematic",
        "Music: Cinematic",
        OperatingMode::Music,
        "",
        "cinematic",
        false, 0.0,
        "Wide enveloping binaural image for film soundtracks and immersive content.",
    },
    {
        "music-comfort",
        "Music: Comfort",
        OperatingMode::Music,
        "",
        "comfort",
        false, 0.0,
        "Gentle binaural processing for extended listening sessions.",
    },
    {
        "music-tracking",
        "Music: With Head Tracking",
        OperatingMode::Music,
        "",
        "default",
        true, 7.0,
        "World-locked stereo field that rotates with head movement.",
    },
};

} // namespace

const std::vector<Preset>& PresetCatalog::defaults() {
    return kBuiltinPresets;
}

std::vector<Preset> PresetCatalog::forMode(OperatingMode mode) {
    std::vector<Preset> result;
    for (const auto& p : kBuiltinPresets) {
        if (p.mode == mode) result.push_back(p);
    }
    return result;
}

std::vector<Preset> PresetCatalog::forGame(const std::string& gameId) {
    std::vector<Preset> result;
    for (const auto& p : kBuiltinPresets) {
        if (p.targetGame == gameId) result.push_back(p);
    }
    return result;
}

const Preset* PresetCatalog::findById(const std::string& id) {
    for (const auto& p : kBuiltinPresets) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

} // namespace usa
