#include "app/GameModeReadiness.h"

#include "app/DriverManager.h"
#include "audio/Ambisonics.h"  // kSurroundChannels
#include "audio/ASIOContext.h"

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

    // ── ASIO driver check (preferred — ultra-low latency) ─────────────────────
    // ASIO with FlexASIO replaces the virtual audio cable: FlexASIO provides
    // a WASAPI loopback input channel so games/music apps are captured without
    // routing through a virtual device.
    ASIOContext asioCtx;
    asioCtx.enumerate();
    if (asioCtx.hasAnyDriver()) {
        r.inputChannels    = true;
        r.virtualDevice    = true;

        if (asioCtx.hasFlexASIO()) {
            r.inputChannelNote  = "FlexASIO (ASIO loopback — ultra-low latency)";
            r.virtualDeviceNote = "FlexASIO installed — WASAPI loopback capture ready.";
        } else {
            r.inputChannelNote  = "ASIO driver: " + asioCtx.driverListSummary();
            r.virtualDeviceNote =
                "ASIO driver found. For best game routing install FlexASIO "
                "(bundled with SHT) to enable WASAPI loopback capture.";
        }
    } else {
        // Fallback: check device manager for WASAPI 8-channel input / virtual cable
        for (const auto& d : devices) {
            if (d.maxInputChannels >= static_cast<int>(kSurroundChannels)) {
                if (config.engine.inputDevice < 0 || d.index == config.engine.inputDevice) {
                    r.inputChannels    = true;
                    r.inputChannelNote = d.name + " (" +
                        std::to_string(d.maxInputChannels) + " ch)";
                    break;
                }
            }
        }
        if (!r.inputChannels) {
            r.inputChannelNote =
                "No 8-channel audio input found. Install FlexASIO (ASIO) "
                "for automatic loopback capture, or install a virtual audio cable.";
        }

        // Check for legacy virtual cable patterns as fallback
        static constexpr const char* kVirtualPatterns[] = {
            "VB-Audio", "CABLE Input", "Virtual Audio Cable",
            "Voicemeeter", "BlackHole",
        };
        for (const auto& d : devices) {
            if (d.maxInputChannels >= static_cast<int>(kSurroundChannels)) {
                for (const auto* pat : kVirtualPatterns) {
                    if (d.name.find(pat) != std::string::npos) {
                        r.virtualDevice     = true;
                        r.virtualDeviceNote = "Detected: " + d.name +
                            " (legacy virtual cable — consider switching to FlexASIO)";
                        break;
                    }
                }
            }
            if (r.virtualDevice) break;
        }
        if (!r.virtualDevice) {
            r.virtualDeviceNote =
                "No ASIO driver or virtual audio cable detected. "
                "Install FlexASIO via the SHT setup wizard for automatic "
                "game audio capture with ultra-low latency.";
        }
    }

    // ── Head tracker (optional) ───────────────────────────────────────────────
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
