#include "ui/SessionPreflightPresenter.h"

#include "app/GameModeReadiness.h"
#include "app/VirtualDeviceValidator.h"

#include <portaudio.h>
#include <sstream>

namespace sht {

SessionPreflightPresenter::SessionPreflightPresenter(const AppConfig&    config,
                                                      const DeviceManager& deviceManager,
                                                      IAppServices&        services)
    : config_(config)
    , deviceMgr_(deviceManager)
    , services_(services)
{}

void SessionPreflightPresenter::run() {
    vm_.items.clear();

    // ── Core readiness ────────────────────────────────────────────────────────
    GameModeReadiness r = checkGameModeReadiness(config_, deviceMgr_);

    // 1. Stereo output (required)
    vm_.items.push_back(checkFromReadiness(
        "output-device", "Headphone / Stereo Output",
        r.outputDevice,
        r.outputDevice ? r.outputDeviceNote : "No stereo output device found.",
        "Connect headphones or a stereo device and set it as the output in settings.",
        true));

    // 2. 7.1 input channels (required)
    vm_.items.push_back(checkFromReadiness(
        "input-channels", "8-Channel Input (7.1)",
        r.inputChannels,
        r.inputChannels ? r.inputChannelNote
                        : "No device with 8 input channels found.",
        "Install a virtual audio cable and route the game's audio output to it.",
        true));

    // 3. Virtual device detected (required)
    {
        VirtualDeviceValidator vdv;
        const auto* vd = vdv.findVirtualDevice(deviceMgr_);
        bool vdOk = (vd != nullptr);
        std::string vdDetail = vdOk
            ? ("Detected: " + vd->name)
            : "No recognised virtual audio cable found.";
        std::string vdRem = vdOk
            ? ""
            : "Install VB-Audio Virtual Cable (Windows) or BlackHole 16ch (macOS).";

#if defined(_WIN32)
        static constexpr const char* kVirtualDeviceInstallCmd =
            "winget install VBAudioSoftware.VB-CABLE";
#elif defined(__APPLE__)
        static constexpr const char* kVirtualDeviceInstallCmd =
            "brew install blackhole-16ch";
#else
        static constexpr const char* kVirtualDeviceInstallCmd = "";
#endif

        auto vdItem = checkFromReadiness(
            "virtual-device", "Virtual Audio Cable",
            vdOk, vdDetail, vdRem, true);
        if (!vdOk) vdItem.installCommand = kVirtualDeviceInstallCmd;
        vm_.items.push_back(std::move(vdItem));
    }

    // 4. HRTF (optional)
    vm_.items.push_back(checkFromReadiness(
        "hrtf", "HRTF Dataset",
        r.hrtfLoaded,
        r.hrtfNote,
        "Provide a SOFA HRTF file via engine.hrtf.path for best results.  "
        "Built-in synthetic HRTF is available as a fallback.",
        false));  // not required — degraded mode is acceptable

    // 5. Head tracker (optional)
    {
#if defined(_WIN32)
        static constexpr const char* kTrackerInstallCmd =
            "winget install opentrack.opentrack";
#else
        static constexpr const char* kTrackerInstallCmd = "";
#endif
        auto trackerItem = checkFromReadiness(
            "tracker", "Head Tracker",
            r.trackerConnected,
            r.trackerConnected
                ? r.trackerNote
                : "Tracker not configured or not responding.",
            "Install opentrack and set output to UDP " + config_.engine.trackerHost +
                ":" + std::to_string(config_.engine.trackerPort) + ".",
            false);  // optional — head-locked mode is fine
        if (!r.trackerConnected) trackerItem.installCommand = kTrackerInstallCmd;
        vm_.items.push_back(std::move(trackerItem));
    }

    // 6. Exclusive output mode (recommended for Games mode)
    {
#ifdef _WIN32
        // Resolve the actual output device index (PortAudio default if -1).
        const int outIdx = config_.engine.outputDevice;
        const int resolvedOutIdx = (outIdx < 0) ? Pa_GetDefaultOutputDevice() : outIdx;

        // Find the selected output device to check if it supports WASAPI exclusive mode.
        bool outputSupportsExclusive = false;
        for (const auto& d : deviceMgr_.devices()) {
            if (d.index == resolvedOutIdx && d.maxOutputChannels >= 2) {
                outputSupportsExclusive = d.supportsExclusive;
                break;
            }
        }
        const bool exclusiveEnabled = config_.engine.exclusiveOutput;
        const bool exclusiveOk = exclusiveEnabled && outputSupportsExclusive;
        std::string exclDetail;
        std::string exclRem;
        if (exclusiveOk) {
            exclDetail = "WASAPI exclusive mode is enabled — Windows audio is blocked from reaching headphones.";
        } else if (exclusiveEnabled && !outputSupportsExclusive) {
            exclDetail = "exclusive_output is enabled but the selected output device is not a WASAPI device.";
            exclRem    = "Select a WASAPI output device (not ASIO/WDM-KS) for exclusive mode to take effect.";
        } else {
            exclDetail = "exclusive_output is disabled: Windows audio may bypass spatial processing and reach headphones directly.";
            exclRem    = "Set engine.audio.exclusive_output=true in config to ensure headphones receive only the processed binaural output.";
        }
        vm_.items.push_back(checkFromReadiness(
            "exclusive-output", "Exclusive Output (WASAPI)",
            exclusiveOk, exclDetail, exclRem,
            false));  // not required — shared mode still works, but spatial effect may be degraded
#endif
    }

    // 7. Pipeline engine (required)
    {
        auto ps    = services_.pipelineStatus();
        bool engOk = !ps.lastError.empty() ? false : true;
        // If not running yet we can still launch; only a hard error blocks.
        std::string detail = ps.lastError.empty()
            ? (ps.running ? "Engine is running." : "Engine is stopped — will start on launch.")
            : ("Engine error: " + ps.lastError);
        vm_.items.push_back(checkFromReadiness(
            "engine", "Spatial Audio Engine",
            ps.lastError.empty(),
            detail,
            "Check audio device settings and restart the app.",
            true));
    }

    // ── Verdict ───────────────────────────────────────────────────────────────
    int failCount = 0;
    int warnCount = 0;
    for (const auto& item : vm_.items) {
        if (item.required && item.status == PreflightStatus::Fail) ++failCount;
        if (item.status == PreflightStatus::Warning) ++warnCount;
    }

    vm_.canLaunch = (failCount == 0);
    if (failCount == 0 && warnCount == 0) {
        vm_.verdict = "All checks passed — ready to start the session.";
    } else if (failCount == 0) {
        vm_.verdict = std::to_string(warnCount) + " warning" +
                      (warnCount > 1 ? "s" : "") +
                      " — session can start but some features may be degraded.";
    } else {
        vm_.verdict = std::to_string(failCount) + " required check" +
                      (failCount > 1 ? "s" : "") +
                      " failed — resolve issues before starting.";
    }

    notify();
}

PreflightCheckItem SessionPreflightPresenter::checkFromReadiness(
    const std::string& id,
    const std::string& label,
    bool               ready,
    const std::string& detail,
    const std::string& remediation,
    bool               required) {
    PreflightCheckItem item;
    item.componentId  = id;
    item.label        = label;
    item.detail       = detail;
    item.required     = required;

    if (ready) {
        item.status      = PreflightStatus::Pass;
        item.remediation = "";
    } else if (required) {
        item.status      = PreflightStatus::Fail;
        item.remediation = remediation;
    } else {
        item.status      = PreflightStatus::Warning;
        item.remediation = remediation;
    }

    return item;
}

} // namespace sht
