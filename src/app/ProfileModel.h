#pragma once

#include "app/OperatingMode.h"
#include "audio/AudioEngine.h"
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
    // When true the output device is opened in WASAPI exclusive mode on Windows,
    // preventing any other audio from reaching the headphones and breaking the
    // WASAPI loopback feedback loop. Falls back to shared mode if the hardware
    // rejects exclusive mode.
    bool        exclusiveOutput = true;
    // Enable near-field attenuation in the BRT binaural renderer.
    bool        nearFieldEnabled = true;
    // Head circumference (cm) → ITD head radius for BRT. Default 57 cm ≈ 0.0907 m.
    float       headCircumferenceCm = 57.0f;
    // Enable ITD simulation in BRT. Default true.
    bool        itdEnabled = true;
    // Enable HRTF interpolation in BRT. Default true (Alta Qualidade).
    bool        hrtfInterpolationEnabled = true;
    // Audio driver backend: WASAPI (default) or ASIO (requires FlexASIO).
    AudioBackend backend        = AudioBackend::WASAPI;
    // ASIO driver name (used when backend == ASIO). Empty = use "FlexASIO".
    std::string  asioDriverName;
    // IIR smoothing factor for orientation (0.0 = raw; approaching 1.0 = maximum).
    float        smoothingFactor = 0.0f;
    // Return-to-centre timing — mirrors EngineConfig values.
    double       lossTimeoutMs      = 500.0;
    double       returnToNeutralMs  = 1500.0;
};

struct TrackerProfile {
    bool        enabled             = true;
    std::string host                = "127.0.0.1";
    int         port                = 4242;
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
