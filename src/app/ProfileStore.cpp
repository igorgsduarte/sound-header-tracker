#include "app/ProfileStore.h"
#include "app/Config.h"
#include "app/ModeCapabilities.h"

namespace sht {

std::vector<AppProfile> ProfileStore::loadAll(const AppConfig& config) const {
    std::vector<AppProfile> out;
    out.reserve(config.profiles.size());

    for (const auto& pc : config.profiles) {
        AppProfile ap;
        ap.id   = pc.id;
        ap.name = pc.name;
        ap.mode = operatingModeFromString(pc.mode);

        // Inherit engine-level audio settings as defaults.
        ap.audio.inputDevice    = config.engine.inputDevice;
        ap.audio.outputDevice   = config.engine.outputDevice;
        ap.audio.outputChannels = config.engine.outputChannels;
        ap.audio.sampleRate     = config.engine.sampleRate;
        ap.audio.bufferSize     = config.engine.bufferSize;
        ap.audio.hrtfPath       = config.engine.hrtfPath;
        ap.audio.exclusiveOutput = config.engine.exclusiveOutput;
        ap.audio.nearFieldEnabled = config.engine.nearFieldEnabled;
        ap.audio.headCircumferenceCm = config.engine.headCircumferenceCm;
        ap.audio.itdEnabled = config.engine.itdEnabled;
        ap.audio.hrtfInterpolationEnabled = config.engine.hrtfInterpolationEnabled;
        ap.audio.smoothingFactor = config.engine.smoothingFactor;
        ap.audio.lossTimeoutMs      = config.engine.lossTimeoutMs;
        ap.audio.returnToNeutralMs  = config.engine.returnToNeutralMs;
        // Map engine-level backend selection into the profile.
        ap.audio.backend       = (config.engine.audioBackend == "asio")
                                     ? AudioBackend::ASIO
                                     : AudioBackend::WASAPI;
        ap.audio.asioDriverName = config.engine.asioDriverName;

        // Use mode-required input channels if defined; otherwise fall back to engine config.
        const ModeRequirements req = requirementsFor(ap.mode);
        if (req.requiredInputChannels > 0) {
            ap.audio.inputChannels = req.requiredInputChannels;
        } else {
            int channels = config.engine.inputChannels;
            if (channels < req.minInputChannels || channels > req.maxInputChannels) {
                channels = (ap.mode == OperatingMode::Music) ? 2 : req.minInputChannels;
            }
            if (ap.mode == OperatingMode::Music && channels > 2) {
                channels = 2;
            }
            ap.audio.inputChannels = channels;
        }

        ap.tracker.enabled             = pc.trackingEnabled;
        ap.tracker.host                = config.engine.trackerHost;
        ap.tracker.port                = config.engine.trackerPort;

        out.push_back(std::move(ap));
    }
    return out;
}

std::optional<AppProfile> ProfileStore::findById(
    const std::vector<AppProfile>& profiles,
    const std::string& id) noexcept {
    for (const auto& p : profiles) {
        if (p.id == id) return p;
    }
    return std::nullopt;
}

std::optional<AppProfile> ProfileStore::activeProfile(const AppConfig& config) const {
    const std::vector<AppProfile> all = loadAll(config);
    return findById(all, config.activeProfileId);
}

ValidationReport ProfileStore::validate(const AppProfile& profile) const {
    ValidationReport report;

    if (profile.id.empty()) {
        report.add({
            "profile.id-empty", "profile",
            ValidationStatus::Failed, ValidationSeverity::Error,
            "Profile id cannot be empty.",
            "",
            "Assign a unique string id to the profile.",
        });
    }

    const ModeRequirements req = requirementsFor(profile.mode);

    if (req.requiredInputChannels > 0 &&
        profile.audio.inputChannels != req.requiredInputChannels) {
        report.add({
            "profile.input-channels", "profile",
            ValidationStatus::Failed, ValidationSeverity::Error,
            "Input channel count does not match mode requirements.",
            "mode=" + std::string(toString(profile.mode)) +
                " requires " + std::to_string(req.requiredInputChannels) +
                " channels, profile has " + std::to_string(profile.audio.inputChannels) + ".",
            "Set audio.inputChannels to match the mode requirement.",
        });
    }

    if (req.trackingRequired && !profile.tracker.enabled) {
        report.add({
            "profile.tracking-disabled", "profile",
            ValidationStatus::Warning, ValidationSeverity::Warning,
            "Head tracking is disabled but required by the active mode.",
            "mode=" + std::string(toString(profile.mode)) + " requires active tracking.",
            "Enable tracking in the profile or switch to Music mode.",
        });
    }

    return report;
}

} // namespace sht
