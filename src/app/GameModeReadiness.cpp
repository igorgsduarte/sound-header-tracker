#include "app/GameModeReadiness.h"

#include "audio/Ambisonics.h"  // kSurroundChannels

#include <filesystem>
#include <string>

namespace sht {

GameModeReadiness checkGameModeReadiness(const AppConfig&     config,
                                          const DeviceManager& deviceManager) {
    GameModeReadiness r;
    const auto& devices = deviceManager.devices();

    // ── Stereo output device ─────────────────────────────────────────────────
    for (const auto& d : devices) {
        if (d.maxOutputChannels >= 2) {
            if (config.engine.outputDevice < 0 || d.index == config.engine.outputDevice) {
                r.outputDevice     = true;
                r.outputDeviceNote = d.name;
                break;
            }
        }
    }
    if (!r.outputDevice) {
        r.outputDeviceNote = "No stereo output device found. Connect headphones.";
    }

    // ── 7.1 input (virtual audio cable) ──────────────────────────────────────
    // We rely on VirtualDeviceValidator for naming details; here we just check
    // that at least one input device satisfies the 8-channel requirement.
    for (const auto& d : devices) {
        if (d.maxInputChannels >= static_cast<int>(kSurroundChannels)) {
            if (config.engine.inputDevice < 0 || d.index == config.engine.inputDevice) {
                r.inputChannels     = true;
                r.inputChannelNote  = d.name + " (" +
                    std::to_string(d.maxInputChannels) + " ch)";
                break;
            }
        }
    }
    if (!r.inputChannels) {
        r.inputChannelNote = "No 8-channel input found. Install a virtual audio cable.";
    }

    // ── Virtual device presence (named-pattern heuristic) ───────────────────
    // Full details are delegated to VirtualDeviceValidator; here we mirror the
    // check so GameModeReadiness is self-contained and GUI-ready.
    // SHT's own driver is checked first, then third-party cables as fallback.
    static constexpr const char* kVirtualPatterns[] = {
        "SHT Virtual Input", "SHT Virtual",
        "VB-Audio", "CABLE Input", "Virtual Audio Cable",
        "Voicemeeter", "BlackHole",
    };
    for (const auto& d : devices) {
        if (d.maxInputChannels >= static_cast<int>(kSurroundChannels)) {
            for (const auto* pat : kVirtualPatterns) {
                if (d.name.find(pat) != std::string::npos) {
                    r.virtualDevice     = true;
                    r.virtualDeviceNote = "Detected: " + d.name;
                    break;
                }
            }
        }
        if (r.virtualDevice) break;
    }
    if (!r.virtualDevice) {
        r.virtualDeviceNote =
            "No virtual audio cable detected. "
            "Reinstall SHT to install the bundled SHT Virtual Audio driver, "
            "or install VB-Audio Cable / BlackHole 16ch as an alternative.";
    }

    // ── Head tracker (optional) ───────────────────────────────────────────────
    // We cannot actually ping the daemon here without owning a socket, so we
    // derive readiness from config: if trackerHost/Port are non-default, the
    // user has configured tracking and we optimistically flag it as ready.
    // The TrackingConfigPresenter owns the live connectivity check.
    if (!config.engine.trackerHost.empty() &&
        config.engine.trackerPort > 0 &&
        config.engine.trackerPort < 65536) {
        r.trackerConnected = true;
        r.trackerNote      = config.engine.trackerHost + ":" +
                             std::to_string(config.engine.trackerPort);
    } else {
        r.trackerNote = "Tracker not configured (optional). Use opentrack + UDP output.";
    }

    // ── HRTF (optional) ───────────────────────────────────────────────────────
    if (!config.engine.hrtfPath.empty()) {
        std::error_code ec;
        r.hrtfLoaded = std::filesystem::exists(config.engine.hrtfPath, ec) && !ec;
        r.hrtfNote   = r.hrtfLoaded
            ? "HRTF loaded: " + config.engine.hrtfPath
            : "HRTF file missing: " + config.engine.hrtfPath;
    } else {
        r.hrtfLoaded = true;  // built-in synthetic is always available
        r.hrtfNote   = "Using built-in synthetic HRTF.";
    }

    // ── Overall ──────────────────────────────────────────────────────────────
    r.overall = r.outputDevice && r.inputChannels && r.virtualDevice;

    return r;
}

} // namespace sht
