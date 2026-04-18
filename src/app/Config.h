#pragma once

#include "app/Validation.h"

#include <string>
#include <vector>

namespace sht {

inline constexpr int kCurrentConfigSchemaVersion = 2;

struct EngineConfig {
    double      sampleRate = 48000.0;
    int         bufferSize = 64;
    std::string trackerHost = "127.0.0.1";
    int         trackerPort = 4242;
    int         inputDevice = -1;
    int         outputDevice = -1;
    int         inputChannels = 1;
    int         outputChannels = 2;
    std::string hrtfPath;
    // When true, the output device is opened in WASAPI exclusive mode on Windows
    // so that only the processed audio from this app reaches the headphones.
    // Default true: exclusive mode removes the endpoint from the Windows shared
    // mixer, preventing WASAPI loopback from capturing SHT's own output (feedback
    // loop). Falls back to shared mode automatically if the device rejects exclusive.
    bool        exclusiveOutput = true;
    // Enable near-field attenuation in the BRT binaural renderer (~0.70m sources).
    bool        nearFieldEnabled = true;
    // Head circumference (cm) used to derive the ITD head radius for BRT's
    // Woodworth spherical-head model. Default 57 cm → ~0.0907 m radius.
    // Only meaningful when SHT_HAS_BRT is defined and a SOFA file is loaded.
    float       headCircumferenceCm = 57.0f;
    // Enable ITD (Interaural Time Difference) simulation in the BRT renderer.
    // When true, BRT applies its built-in ITD model (Woodworth spherical head).
    // Disable to reduce CPU load at the cost of localisation accuracy.
    bool        itdEnabled = true;
    // Enable HRTF interpolation between measurement points in real time.
    // "Alta Qualidade" = true (smoother transitions, higher CPU).
    // "Alta Performance" = false (faster lookup, slight timbral artefacts on fast movement).
    bool        hrtfInterpolationEnabled = true;
    // Head-tracking smoothing factor (0.0 = no smoothing, 1.0 = maximum).
    float       smoothingFactor = 0.5f;
    // Audio driver backend: "wasapi" (default) or "asio".
    // When "asio", SHT uses FlexASIO for loopback capture and headphone render.
    std::string audioBackend = "wasapi";
    // ASIO driver name (used when audioBackend == "asio"). Empty = use "FlexASIO".
    std::string asioDriverName;
};

struct AppPreferences {
    bool        debugLogging = false;
    std::string preferredGuiStack = "qt6-widgets";
};

struct ProfileConfig {
    std::string id = "default-music";
    std::string name = "Default Music";
    std::string mode = "music";
    bool        trackingEnabled = false;
};

struct AppConfig {
    int                     schemaVersion = kCurrentConfigSchemaVersion;
    EngineConfig            engine;
    AppPreferences          app;
    std::string             activeProfileId = "default-music";
    std::vector<ProfileConfig> profiles;
};

struct ConfigLoadResult {
    AppConfig         config;
    ValidationReport  report;
    bool              loadedFromDisk = false;
    bool              migratedLegacyLayout = false;
};

[[nodiscard]] AppConfig makeDefaultConfig();
[[nodiscard]] ConfigLoadResult loadAppConfig(const std::string& path);

} // namespace sht
