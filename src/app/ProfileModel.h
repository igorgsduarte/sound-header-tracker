#pragma once

#include "app/OperatingMode.h"
#include <string>

namespace sht {

struct AudioRoutingProfile {
    int         inputDevice    = -1;    // -1 = default
    int         outputDevice   = -1;
    int         inputChannels  = 8;     // 8 for Games, 2 for Music
    int         outputChannels = 2;
    double      sampleRate     = 48000.0;
    int         bufferSize     = 64;
    std::string hrtfPath;
};

struct TrackerProfile {
    bool        enabled             = true;
    std::string host                = "127.0.0.1";
    int         port                = 4242;
    double      predictionHorizonMs = 7.0;
};

// Unified in-memory profile combining mode, audio routing, and tracker settings.
// Built from the flat ProfileConfig + EngineConfig by ProfileStore.
struct AppProfile {
    std::string         id;
    std::string         name;
    OperatingMode       mode    = OperatingMode::Games;
    AudioRoutingProfile audio;
    TrackerProfile      tracker;
    std::string         activePresetId;
};

} // namespace sht
