#include "app/Config.h"
#include "app/DependencyValidator.h"
#include "app/RuntimeContract.h"
#include "app/Validation.h"
#include "audio/AudioEngine.h"
#include "audio/DeviceManager.h"
#include "audio/PortAudioContext.h"
#include "hrtf/HRTFLoader.h"
#include "tracking/MotionPredictor.h"
#include "tracking/OpenTrackUDP.h"

#include <atomic>
#include <csignal>
#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>

// ─────────────────────────────────────────────────────────────────────────────
// Graceful shutdown on Ctrl-C
// ─────────────────────────────────────────────────────────────────────────────
static std::atomic<bool> gRunning{true};

static void handleSignal(int /*sig*/) {
    gRunning.store(false, std::memory_order_release);
}

// ─────────────────────────────────────────────────────────────────────────────

namespace {

struct CliOptions {
    std::string configPath = "../config/config.json";
    bool validateOnly = false;
    bool describeRuntime = false;
};

void printUsage(const char* argv0) {
    std::fprintf(stdout,
                 "Usage: %s [--validate-only] [--describe-runtime] [config.json]\n",
                 argv0);
}

CliOptions parseArgs(int argc, char* argv[]) {
    CliOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--validate-only") {
            options.validateOnly = true;
            continue;
        }
        if (arg == "--describe-runtime") {
            options.describeRuntime = true;
            continue;
        }
        if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            std::exit(0);
        }
        options.configPath = arg;
    }
    return options;
}

void loadHRTF(const usa::EngineConfig& config, usa::HRTFLoader& hrtf) {
    if (config.hrtfPath.empty()) {
        hrtf.loadSynthetic();
        std::fprintf(stderr, "[main] No HRTF path specified — using synthetic dataset\n");
        return;
    }

    const std::filesystem::path hrtfPath(config.hrtfPath);
    std::error_code ec;
    const bool loaded = std::filesystem::is_directory(hrtfPath, ec)
        ? hrtf.loadCIPIC(config.hrtfPath)
        : hrtf.loadSOFA(config.hrtfPath);

    if (!loaded) {
        std::fprintf(stderr, "[main] HRTF load failed — using synthetic dataset\n");
    }
}

} // namespace

// ─────────────────────────────────────────────────────────────────────────────

int main(int argc, char* argv[]) {
    std::signal(SIGINT,  handleSignal);
    std::signal(SIGTERM, handleSignal);

    const CliOptions options = parseArgs(argc, argv);
    if (options.describeRuntime) {
        usa::printRuntimeContract(stdout);
        return 0;
    }

    const usa::ConfigLoadResult configResult = usa::loadAppConfig(options.configPath);
    usa::ValidationReport validation = configResult.report;

    if (validation.hasBlockingIssues()) {
        usa::printValidationReport(validation);
        return 1;
    }

    usa::PortAudioContext portAudio;
    if (!portAudio.initialize()) {
        std::fprintf(stderr, "[main] PortAudio initialization failed: %s\n", portAudio.lastError().c_str());
        return 1;
    }

    usa::DeviceManager devMgr;
    if (!devMgr.refresh()) {
        return 1;
    }

    devMgr.selectInput(configResult.config.engine.inputDevice);
    devMgr.selectOutput(configResult.config.engine.outputDevice);

    const usa::DependencyValidator dependencyValidator;
    usa::appendValidationReport(validation, dependencyValidator.validateStartup(configResult.config, devMgr));

    if (!validation.issues.empty()) {
        usa::printValidationReport(validation);
    }

    if (options.validateOnly) {
        if (!validation.hasBlockingIssues()) {
            std::fprintf(stderr, "[main] Startup validation passed\n");
        }
        return validation.hasBlockingIssues() ? 1 : 0;
    }

    if (validation.hasBlockingIssues()) {
        return 1;
    }

    const auto& engineCfg = configResult.config.engine;
    const bool debugLog = configResult.config.app.debugLogging;

    std::fprintf(stderr,
        "[main] Configuration:\n"
        "       schema=%d  active_profile=%s\n"
        "       sample_rate=%g  buffer=%d  tracker=%s:%d\n"
        "       input_ch=%d  output_ch=%d  pred_horizon=%.1f ms\n",
        configResult.config.schemaVersion,
        configResult.config.activeProfileId.c_str(),
        engineCfg.sampleRate, engineCfg.bufferSize,
        engineCfg.trackerHost.c_str(), engineCfg.trackerPort,
        engineCfg.inputChannels, engineCfg.outputChannels, engineCfg.predictionHorizonMs);

    // ── Device enumeration ────────────────────────────────────────────────
    devMgr.printDevices();

    // ── HRTF loading ──────────────────────────────────────────────────────
    usa::HRTFLoader hrtf;
    loadHRTF(engineCfg, hrtf);

    // ── Head tracking ─────────────────────────────────────────────────────
    usa::OpenTrackUDP tracker;
    usa::MotionPredictor predictor(engineCfg.predictionHorizonMs);

    if (!tracker.start(engineCfg.trackerHost, static_cast<uint16_t>(engineCfg.trackerPort))) {
        std::fprintf(stderr, "[main] Failed to start OpenTrack listener — orientation will be zero\n");
    }

    // ── Audio engine ──────────────────────────────────────────────────────
    usa::AudioEngine engine;
    engine.setHRTF(hrtf);
    engine.setTracker(&tracker);
    engine.setPredictor(&predictor);

    usa::AudioConfig audioCfg;
    audioCfg.sampleRate = engineCfg.sampleRate;
    audioCfg.bufferSize = static_cast<std::size_t>(engineCfg.bufferSize);
    audioCfg.inputDevice = engineCfg.inputDevice;
    audioCfg.outputDevice = engineCfg.outputDevice;
    audioCfg.inputChannels = engineCfg.inputChannels;
    audioCfg.outputChannels = engineCfg.outputChannels;
    audioCfg.hrtfPath = engineCfg.hrtfPath;

    if (!engine.open(audioCfg)) {
        std::fprintf(stderr, "[main] Failed to open audio stream\n");
        tracker.stop();
        return 1;
    }

    if (!engine.start()) {
        std::fprintf(stderr, "[main] Failed to start audio engine\n");
        tracker.stop();
        return 1;
    }

    std::fprintf(stderr, "[main] Ultra Spatial Audio running.  Press Ctrl-C to stop.\n");

    // ── Main loop ─────────────────────────────────────────────────────────
    while (gRunning.load(std::memory_order_acquire)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        if (debugLog) {
            usa::Orientation o = tracker.getOrientation();
            std::fprintf(stderr, "[diag] yaw=%.1f  pitch=%.1f  roll=%.1f  callback=%.3f ms\n",
                         o.yaw, o.pitch, o.roll, engine.lastCallbackMs());
        }
    }

    // ── Shutdown ──────────────────────────────────────────────────────────
    std::fprintf(stderr, "\n[main] Shutting down…\n");
    engine.stop();
    engine.close();
    tracker.stop();

    return 0;
}
