#include "app/Config.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <utility>

using json = nlohmann::json;

namespace sht {

namespace {

ProfileConfig makeDefaultMusicProfile() {
    return ProfileConfig{};
}

ProfileConfig makeDefaultGamesProfile() {
    ProfileConfig profile;
    profile.id = "default-games";
    profile.name = "Default Games";
    profile.mode = "games";
    profile.trackingEnabled = true;
    return profile;
}

json objectOrEmpty(const json& value) {
    return value.is_object() ? value : json::object();
}

void ensureProfiles(AppConfig& config, ValidationReport& report) {
    if (config.profiles.empty()) {
        config.profiles.push_back(makeDefaultMusicProfile());
        config.profiles.push_back(makeDefaultGamesProfile());
        report.add({
            "profiles.default-created",
            "config",
            ValidationStatus::Warning,
            ValidationSeverity::Warning,
            "No profiles were defined; created default Music and Games profiles in memory.",
            "Phase 1 prepares profile persistence, but the current runtime still needs one active profile placeholder.",
            "Add a profile entry under profiles.items or save the migrated config layout.",
        });
    }

    if (config.activeProfileId.empty()) {
        config.activeProfileId = config.profiles.front().id;
    }

    bool foundActive = false;
    for (const auto& profile : config.profiles) {
        if (profile.id == config.activeProfileId) {
            foundActive = true;
            break;
        }
    }

    if (!foundActive) {
        const std::string previousId = config.activeProfileId;
        config.activeProfileId = config.profiles.front().id;
        report.add({
            "profiles.active-profile-reset",
            "config",
            ValidationStatus::Warning,
            ValidationSeverity::Warning,
            "The configured active profile does not exist; the first available profile was selected.",
            "Configured active_profile_id='" + previousId + "' could not be resolved.",
            "Update profiles.active_profile_id so it matches one of the entries in profiles.items.",
        });
    }
}

void loadProfiles(const json& profilesNode, AppConfig& config) {
    if (!profilesNode.is_object()) {
        return;
    }

    config.activeProfileId = profilesNode.value("active_profile_id", config.activeProfileId);

    if (!profilesNode.contains("items") || !profilesNode.at("items").is_array()) {
        return;
    }

    config.profiles.clear();
    for (const auto& item : profilesNode.at("items")) {
        if (!item.is_object()) {
            continue;
        }

        ProfileConfig profile;
        profile.id = item.value("id", profile.id);
        profile.name = item.value("name", profile.name);
        profile.mode = item.value("mode", profile.mode);
        profile.trackingEnabled = item.value("tracking_enabled", profile.trackingEnabled);
        config.profiles.push_back(std::move(profile));
    }
}

AppConfig loadLegacyLayout(const json& root, ValidationReport& report) {
    AppConfig config = makeDefaultConfig();

    config.engine.sampleRate = root.value("sample_rate", config.engine.sampleRate);
    config.engine.bufferSize = root.value("buffer_size", config.engine.bufferSize);
    config.engine.trackerHost = root.value("tracker_host", config.engine.trackerHost);
    config.engine.trackerPort = root.value("tracker_port", config.engine.trackerPort);
    config.engine.inputDevice = root.value("input_device", config.engine.inputDevice);
    config.engine.outputDevice = root.value("output_device", config.engine.outputDevice);
    config.engine.inputChannels = root.value("input_channels", config.engine.inputChannels);
    config.engine.outputChannels = root.value("output_channels", config.engine.outputChannels);
    // prediction_horizon_ms is no longer used - gracefully ignore if present in legacy configs
    config.engine.hrtfPath = root.value("hrtf_path", config.engine.hrtfPath);
    config.engine.exclusiveOutput = root.value("exclusive_output", config.engine.exclusiveOutput);
    config.engine.nearFieldEnabled = root.value("near_field_enabled", config.engine.nearFieldEnabled);
    config.engine.headCircumferenceCm = root.value("head_circumference_cm", config.engine.headCircumferenceCm);
    config.engine.itdEnabled = root.value("itd_enabled", config.engine.itdEnabled);
    config.engine.hrtfInterpolationEnabled = root.value("hrtf_interpolation", config.engine.hrtfInterpolationEnabled);
    config.engine.smoothingFactor = root.value("smoothing_factor", config.engine.smoothingFactor);
    config.engine.audioBackend   = root.value("backend",      config.engine.audioBackend);
    config.engine.asioDriverName = root.value("asio_driver",  config.engine.asioDriverName);
    config.engine.lossTimeoutMs     = root.value("loss_timeout_ms",     config.engine.lossTimeoutMs);
    config.engine.returnToNeutralMs = root.value("return_to_neutral_ms", config.engine.returnToNeutralMs);
    config.app.debugLogging   = root.value("debug_logging",   config.app.debugLogging);
    config.app.minimizeToTray = root.value("minimize_to_tray", config.app.minimizeToTray);
    config.app.startWithOS    = root.value("start_with_os",    config.app.startWithOS);

    report.add({
        "config.legacy-layout",
        "config",
        ValidationStatus::Warning,
        ValidationSeverity::Warning,
        "Loaded a legacy flat config layout and migrated it in memory to schema_version=2.",
        "The runtime now expects engine/app/profiles sections so GUI and service state can evolve independently.",
        "Rewrite config/config.json using the new versioned layout to make migrations explicit.",
    });

    return config;
}

AppConfig loadVersionedLayout(const json& root, ValidationReport& report) {
    AppConfig config = makeDefaultConfig();
    config.schemaVersion = root.value("schema_version", kCurrentConfigSchemaVersion);

    if (config.schemaVersion > kCurrentConfigSchemaVersion) {
        report.add({
            "config.future-schema",
            "config",
            ValidationStatus::Warning,
            ValidationSeverity::Warning,
            "The config schema version is newer than this binary expects; loading known fields only.",
            "schema_version=" + std::to_string(config.schemaVersion) +
                ", runtime supports up to " + std::to_string(kCurrentConfigSchemaVersion) + ".",
            "Regenerate the config with this binary or upgrade the application so schema versions match.",
        });
    } else if (config.schemaVersion < kCurrentConfigSchemaVersion) {
        report.add({
            "config.schema-upgrade",
            "config",
            ValidationStatus::Warning,
            ValidationSeverity::Warning,
            "Loaded an older config schema and upgraded known fields in memory.",
            "schema_version=" + std::to_string(config.schemaVersion) +
                ", runtime target is " + std::to_string(kCurrentConfigSchemaVersion) + ".",
            "Persist the config again in schema_version=2 format so future migrations stay predictable.",
        });
        config.schemaVersion = kCurrentConfigSchemaVersion;
    }

    const json engineNode = objectOrEmpty(root.contains("engine") ? root.at("engine") : json::object());
    const json audioNode = objectOrEmpty(engineNode.contains("audio") ? engineNode.at("audio") : json::object());
    const json trackingNode = objectOrEmpty(engineNode.contains("tracking") ? engineNode.at("tracking") : json::object());
    const json hrtfNode = objectOrEmpty(engineNode.contains("hrtf") ? engineNode.at("hrtf") : json::object());
    const json appNode = objectOrEmpty(root.contains("app") ? root.at("app") : json::object());
    const json windowsNode = objectOrEmpty(appNode.contains("windows") ? appNode.at("windows") : json::object());
    const json profilesNode = objectOrEmpty(root.contains("profiles") ? root.at("profiles") : json::object());

    config.engine.sampleRate = audioNode.value("sample_rate", config.engine.sampleRate);
    config.engine.bufferSize = audioNode.value("buffer_size", config.engine.bufferSize);
    config.engine.inputDevice = audioNode.value("input_device", config.engine.inputDevice);
    config.engine.outputDevice = audioNode.value("output_device", config.engine.outputDevice);
    config.engine.inputChannels = audioNode.value("input_channels", config.engine.inputChannels);
    config.engine.outputChannels = audioNode.value("output_channels", config.engine.outputChannels);
    config.engine.trackerHost = trackingNode.value("host", config.engine.trackerHost);
    config.engine.trackerPort = trackingNode.value("port", config.engine.trackerPort);
    // prediction_horizon_ms is no longer used - gracefully ignore if present in configs
    config.engine.hrtfPath = hrtfNode.value("path", config.engine.hrtfPath);
    config.engine.exclusiveOutput = audioNode.value("exclusive_output", config.engine.exclusiveOutput);
    config.engine.nearFieldEnabled = audioNode.value("near_field_enabled", config.engine.nearFieldEnabled);
    config.engine.headCircumferenceCm = audioNode.value("head_circumference_cm", config.engine.headCircumferenceCm);
    config.engine.itdEnabled = audioNode.value("itd_enabled", config.engine.itdEnabled);
    config.engine.hrtfInterpolationEnabled = audioNode.value("hrtf_interpolation", config.engine.hrtfInterpolationEnabled);
    config.engine.smoothingFactor = audioNode.value("smoothing_factor", config.engine.smoothingFactor);
    config.engine.audioBackend    = audioNode.value("backend",      config.engine.audioBackend);
    config.engine.asioDriverName  = audioNode.value("asio_driver",  config.engine.asioDriverName);
    config.engine.lossTimeoutMs     = trackingNode.value("loss_timeout_ms",     config.engine.lossTimeoutMs);
    config.engine.returnToNeutralMs = trackingNode.value("return_to_neutral_ms", config.engine.returnToNeutralMs);
    config.app.debugLogging      = appNode.value("debug_logging",   config.app.debugLogging);
    config.app.preferredGuiStack = windowsNode.value("preferred_gui_stack", config.app.preferredGuiStack);
    config.app.minimizeToTray    = appNode.value("minimize_to_tray", config.app.minimizeToTray);
    config.app.startWithOS       = appNode.value("start_with_os",    config.app.startWithOS);

    const json hotkeysNode = objectOrEmpty(appNode.contains("hotkeys") ? appNode.at("hotkeys") : json::object());
    config.app.hotkeys.hotkeysEnabled     = hotkeysNode.value("enabled",           config.app.hotkeys.hotkeysEnabled);
    config.app.hotkeys.vkToggleProcessing = hotkeysNode.value("toggle_processing", config.app.hotkeys.vkToggleProcessing);
    config.app.hotkeys.vkToggleTracking   = hotkeysNode.value("toggle_tracking",   config.app.hotkeys.vkToggleTracking);
    config.app.hotkeys.vkZeroTracker      = hotkeysNode.value("zero_tracker",      config.app.hotkeys.vkZeroTracker);

    loadProfiles(profilesNode, config);
    return config;
}

} // namespace

AppConfig makeDefaultConfig() {
    AppConfig config;
    config.profiles.push_back(makeDefaultMusicProfile());
    config.profiles.push_back(makeDefaultGamesProfile());
    return config;
}

ConfigLoadResult loadAppConfig(const std::string& path) {
    ConfigLoadResult result;
    result.config = makeDefaultConfig();

    std::ifstream file(path);
    if (!file.is_open()) {
        result.report.add({
            "config.file-missing",
            "config",
            ValidationStatus::Warning,
            ValidationSeverity::Warning,
            "Config file not found; using built-in defaults.",
            "Path '" + path + "' could not be opened.",
            "Create config/config.json or complete the setup flow from the graphical shell.",
        });
        ensureProfiles(result.config, result.report);
        return result;
    }

    result.loadedFromDisk = true;

    json root;
    try {
        file >> root;
    } catch (const std::exception& ex) {
        result.report.add({
            "config.parse-error",
            "config",
            ValidationStatus::Failed,
            ValidationSeverity::Error,
            "Config file is not valid JSON.",
            ex.what(),
            "Fix the JSON syntax or replace the file with a schema_version=2 config.",
        });
        ensureProfiles(result.config, result.report);
        return result;
    }

    if (!root.is_object()) {
        result.report.add({
            "config.invalid-root",
            "config",
            ValidationStatus::Failed,
            ValidationSeverity::Error,
            "Config root must be a JSON object.",
            "The current file uses a different top-level JSON type.",
            "Rewrite the config so the top-level value is an object with engine/app/profiles sections.",
        });
        ensureProfiles(result.config, result.report);
        return result;
    }

    const bool isVersionedLayout = root.contains("engine") || root.contains("app") || root.contains("profiles");
    try {
        if (isVersionedLayout) {
            result.config = loadVersionedLayout(root, result.report);
        } else {
            result.config = loadLegacyLayout(root, result.report);
            result.migratedLegacyLayout = true;
        }
    } catch (const std::exception& ex) {
        result.report.add({
            "config.invalid-value",
            "config",
            ValidationStatus::Failed,
            ValidationSeverity::Error,
            "Config contains a value with an unexpected type.",
            ex.what(),
            "Rewrite the file so each config key matches the documented schema_version=2 types.",
        });
        ensureProfiles(result.config, result.report);
        return result;
    }

    ensureProfiles(result.config, result.report);
    return result;
}

} // namespace sht
