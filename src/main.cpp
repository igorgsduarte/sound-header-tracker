#include "app/Config.h"
#include "app/DependencyValidator.h"
#include "app/OperatingMode.h"
#include "app/ProfileStore.h"
#include "app/RuntimeContract.h"
#include "app/Validation.h"
#include "audio/DeviceManager.h"
#include "audio/PortAudioContext.h"
#include "pipeline/GameModePipeline.h"
#include "pipeline/MusicModePipeline.h"

#include <atomic>
#include <csignal>
#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <memory>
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
        std::fprintf(stderr, "[main] PortAudio initialization failed: %s\n",
                     portAudio.lastError().c_str());
        return 1;
    }

    usa::DeviceManager devMgr;
    if (!devMgr.refresh()) {
        return 1;
    }

    devMgr.selectInput(configResult.config.engine.inputDevice);
    devMgr.selectOutput(configResult.config.engine.outputDevice);

    // Resolve the active profile.
    usa::ProfileStore profileStore;
    const auto activeProfileOpt = profileStore.activeProfile(configResult.config);
    if (!activeProfileOpt.has_value()) {
        std::fprintf(stderr, "[main] No active profile could be resolved\n");
        return 1;
    }
    const usa::AppProfile& profile = *activeProfileOpt;
    const usa::OperatingMode mode  = profile.mode;

    // Mode-aware startup validation.
    const usa::DependencyValidator dependencyValidator;
    usa::appendValidationReport(
        validation,
        dependencyValidator.validateStartup(configResult.config, devMgr, mode));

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

    std::fprintf(stderr,
        "[main] Configuration:\n"
        "       schema=%d  profile=%s  mode=%s\n"
        "       sample_rate=%g  buffer=%d  pred_horizon=%.1f ms\n",
        configResult.config.schemaVersion,
        profile.id.c_str(),
        usa::toString(mode),
        profile.audio.sampleRate,
        profile.audio.bufferSize,
        profile.tracker.predictionHorizonMs);

    devMgr.printDevices();

    // Create and prepare the mode-appropriate pipeline.
    std::unique_ptr<usa::IPipeline> pipeline;
    if (mode == usa::OperatingMode::Games) {
        pipeline = std::make_unique<usa::GameModePipeline>();
    } else {
        pipeline = std::make_unique<usa::MusicModePipeline>();
    }

    if (!pipeline->prepare(profile, devMgr)) {
        std::fprintf(stderr, "[main] Pipeline prepare failed\n");
        return 1;
    }

    if (!pipeline->start()) {
        std::fprintf(stderr, "[main] Pipeline start failed\n");
        return 1;
    }

    std::fprintf(stderr, "[main] Ultra Spatial Audio running.  Press Ctrl-C to stop.\n");

    // ── Main loop ─────────────────────────────────────────────────────────
    const bool debugLog = configResult.config.app.debugLogging;
    while (gRunning.load(std::memory_order_acquire)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        if (debugLog) {
            const usa::PipelineStatus ps = pipeline->status();
            std::fprintf(stderr,
                         "[diag] mode=%s  running=%s  tracker=%s  callback=%.3f ms\n",
                         usa::toString(mode),
                         ps.running ? "yes" : "no",
                         ps.trackerActive ? "active" : "off",
                         ps.lastCallbackMs);
        }
    }

    // ── Shutdown ──────────────────────────────────────────────────────────
    std::fprintf(stderr, "\n[main] Shutting down…\n");
    pipeline->stop();

    return 0;
}
