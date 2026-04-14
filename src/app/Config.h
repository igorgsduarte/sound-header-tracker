#pragma once

#include "app/Validation.h"

#include <string>
#include <vector>

namespace usa {

inline constexpr int kCurrentConfigSchemaVersion = 2;

struct EngineConfig {
    double      sampleRate = 48000.0;
    int         bufferSize = 64;
    std::string trackerHost = "127.0.0.1";
    int         trackerPort = 4242;
    int         inputDevice = -1;
    int         outputDevice = -1;
    int         inputChannels = 8;
    int         outputChannels = 2;
    double      predictionHorizonMs = 7.0;
    std::string hrtfPath;
};

struct AppPreferences {
    bool        debugLogging = false;
    std::string preferredGuiStack = "qt6-widgets";
};

struct ProfileConfig {
    std::string id = "default-games";
    std::string name = "Default Games";
    std::string mode = "games";
    bool        trackingEnabled = true;
};

struct AppConfig {
    int                     schemaVersion = kCurrentConfigSchemaVersion;
    EngineConfig            engine;
    AppPreferences          app;
    std::string             activeProfileId = "default-games";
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

} // namespace usa
