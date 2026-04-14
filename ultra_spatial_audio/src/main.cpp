#include "audio/AudioEngine.h"
#include "audio/DeviceManager.h"
#include "hrtf/HRTFLoader.h"
#include "tracking/OpenTrackUDP.h"
#include "tracking/MotionPredictor.h"
#include "util/Timer.h"

#include <portaudio.h>
#include <nlohmann/json.hpp>

#include <atomic>
#include <csignal>
#include <cstdio>
#include <fstream>
#include <string>
#include <thread>
#include <chrono>

using json = nlohmann::json;

// ─────────────────────────────────────────────────────────────────────────────
// Graceful shutdown on Ctrl-C
// ─────────────────────────────────────────────────────────────────────────────
static std::atomic<bool> gRunning{true};

static void handleSignal(int /*sig*/) {
    gRunning.store(false, std::memory_order_release);
}

// ─────────────────────────────────────────────────────────────────────────────

static json loadConfig(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) {
        std::fprintf(stderr, "[main] Config not found at '%s', using defaults\n", path.c_str());
        return json{
            {"sample_rate",         48000},
            {"buffer_size",         64},
            {"tracker_port",        4242},
            {"tracker_host",        "127.0.0.1"},
            {"input_device",        -1},
            {"output_device",       -1},
            {"input_channels",      8},
            {"prediction_horizon_ms", 7.0},
            {"hrtf_path",           ""},
            {"debug_logging",       false}
        };
    }
    try {
        json j;
        f >> j;
        return j;
    } catch (const std::exception& ex) {
        std::fprintf(stderr, "[main] Config parse error: %s — using defaults\n", ex.what());
        return json{};
    }
}

// ─────────────────────────────────────────────────────────────────────────────

int main(int argc, char* argv[]) {
    std::signal(SIGINT,  handleSignal);
    std::signal(SIGTERM, handleSignal);

    // ── Configuration ──────────────────────────────────────────────────────
    std::string configPath = "../config/config.json";
    if (argc > 1) configPath = argv[1];

    json cfg = loadConfig(configPath);

    const double  sampleRate     = cfg.value("sample_rate",     48000.0);
    const int     bufferSize     = cfg.value("buffer_size",     64);
    const int     trackerPort    = cfg.value("tracker_port",    4242);
    const std::string trackerHost = cfg.value("tracker_host",   std::string("127.0.0.1"));
    const int     inputDevice    = cfg.value("input_device",    -1);
    const int     outputDevice   = cfg.value("output_device",   -1);
    const int     inputChannels  = cfg.value("input_channels",  8);
    const double  predHorizonMs  = cfg.value("prediction_horizon_ms", 7.0);
    const std::string hrtfPath   = cfg.value("hrtf_path",       std::string(""));
    const bool    debugLog       = cfg.value("debug_logging",   false);

    std::fprintf(stderr,
        "[main] Configuration:\n"
        "       sample_rate=%g  buffer=%d  tracker=%s:%d\n"
        "       input_ch=%d  pred_horizon=%.1f ms\n",
        sampleRate, bufferSize,
        trackerHost.c_str(), trackerPort,
        inputChannels, predHorizonMs);

    // ── PortAudio initialisation ───────────────────────────────────────────
    PaError paErr = Pa_Initialize();
    if (paErr != paNoError) {
        std::fprintf(stderr, "[main] Pa_Initialize: %s\n", Pa_GetErrorText(paErr));
        return 1;
    }

    // ── Device enumeration ────────────────────────────────────────────────
    usa::DeviceManager devMgr;
    if (!devMgr.initialise()) {
        Pa_Terminate();
        return 1;
    }
    devMgr.printDevices();
    devMgr.selectInput(inputDevice);
    devMgr.selectOutput(outputDevice);

    // ── HRTF loading ──────────────────────────────────────────────────────
    usa::HRTFLoader hrtf;
    if (!hrtfPath.empty()) {
        if (!hrtf.loadCIPIC(hrtfPath) && !hrtf.loadSOFA(hrtfPath)) {
            std::fprintf(stderr, "[main] HRTF load failed — using synthetic dataset\n");
        }
    } else {
        hrtf.loadSynthetic();
        std::fprintf(stderr, "[main] No HRTF path specified — using synthetic dataset\n");
    }

    // ── Head tracking ─────────────────────────────────────────────────────
    usa::OpenTrackUDP tracker;
    usa::MotionPredictor predictor(predHorizonMs);

    if (!tracker.start(trackerHost, static_cast<uint16_t>(trackerPort))) {
        std::fprintf(stderr, "[main] Failed to start OpenTrack listener — orientation will be zero\n");
    }

    // ── Audio engine ──────────────────────────────────────────────────────
    usa::AudioEngine engine;
    engine.setHRTF(hrtf);
    engine.setTracker(&tracker);
    engine.setPredictor(&predictor);

    usa::AudioConfig audioCfg;
    audioCfg.sampleRate    = sampleRate;
    audioCfg.bufferSize    = static_cast<std::size_t>(bufferSize);
    audioCfg.inputDevice   = inputDevice;
    audioCfg.outputDevice  = outputDevice;
    audioCfg.inputChannels = inputChannels;
    audioCfg.hrtfPath      = hrtfPath;

    if (!engine.open(audioCfg)) {
        std::fprintf(stderr, "[main] Failed to open audio stream\n");
        tracker.stop();
        Pa_Terminate();
        return 1;
    }

    if (!engine.start()) {
        std::fprintf(stderr, "[main] Failed to start audio engine\n");
        tracker.stop();
        Pa_Terminate();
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
    Pa_Terminate();

    return 0;
}
