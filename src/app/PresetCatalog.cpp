#include "app/PresetCatalog.h"

namespace sht {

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
        { 1.0f, 1.0f, 0.05f, 1.0f, 5.0f },
    },
    {
        "games-competitive",
        "Games: Competitive",
        OperatingMode::Games,
        "",
        "competitive",
        true, 5.0,
        "Low prediction horizon for minimal latency and maximum tracking accuracy.",
        { 1.0f, 1.0f, 0.0f, 1.2f, 0.0f },
    },
    {
        "games-comfort",
        "Games: Comfort",
        OperatingMode::Games,
        "",
        "comfort",
        true, 10.0,
        "Slightly higher smoothing for relaxed tracking during long sessions.",
        { 1.0f, 1.0f, 0.15f, 0.85f, 8.0f },
    },
    {
        "games-iracing",
        "iRacing",
        OperatingMode::Games,
        "iracing",
        "default",
        true, 7.0,
        "Tuned for iRacing 7.1 surround output via a virtual audio device.",
        // iRacing: narrow prediction horizon, light smoothing, standard sensitivity.
        { 1.0f, 1.0f, 0.05f, 1.0f, 5.0f },
    },
    {
        "games-acc",
        "Assetto Corsa Competizione",
        OperatingMode::Games,
        "acc",
        "default",
        true, 8.0,
        "Tuned for Assetto Corsa Competizione 7.1 surround output.",
        // ACC: slightly more smoothing and rear elevation to compensate for
        // the engine's higher-frequency surround panning.
        { 1.0f, 1.0f, 0.08f, 1.0f, 10.0f },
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
        { 1.0f, 1.0f, 0.0f, 1.0f, 0.0f },
    },
    {
        "music-reference",
        "Music: Reference",
        OperatingMode::Music,
        "",
        "reference",
        false, 0.0,
        "Transparent binaural rendering optimised for critical listening.",
        // Reference: unity width, full processing, no colouration adjustment.
        { 1.0f, 1.0f, 0.0f, 1.0f, 0.0f },
    },
    {
        "music-cinematic",
        "Music: Cinematic",
        OperatingMode::Music,
        "",
        "cinematic",
        false, 0.0,
        "Wide enveloping binaural image for film soundtracks and immersive content.",
        // Cinematic: wider stereo image, slight rear elevation for immersion.
        { 1.35f, 1.0f, 0.0f, 1.0f, 10.0f },
    },
    {
        "music-comfort",
        "Music: Comfort",
        OperatingMode::Music,
        "",
        "comfort",
        false, 0.0,
        "Gentle binaural processing for extended listening sessions.",
        // Comfort: slightly narrower and lower processing intensity to reduce fatigue.
        { 0.85f, 0.75f, 0.0f, 1.0f, 0.0f },
    },
    {
        "music-tracking",
        "Music: With Head Tracking",
        OperatingMode::Music,
        "",
        "default",
        true, 7.0,
        "World-locked stereo field that rotates with head movement.",
        { 1.0f, 1.0f, 0.05f, 1.0f, 0.0f },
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

} // namespace sht
