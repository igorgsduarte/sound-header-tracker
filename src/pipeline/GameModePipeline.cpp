#include "pipeline/GameModePipeline.h"

#include <cstdio>
#include <filesystem>

namespace usa {

GameModePipeline::~GameModePipeline() {
    stop();
}

namespace {

void loadHRTF(const std::string& hrtfPath, HRTFLoader& hrtf) {
    if (hrtfPath.empty()) {
        hrtf.loadSynthetic();
        std::fprintf(stderr, "[GamePipeline] No HRTF path — using synthetic dataset\n");
        return;
    }
    std::error_code ec;
    const bool loaded = std::filesystem::is_directory(hrtfPath, ec)
                            ? hrtf.loadCIPIC(hrtfPath)
                            : hrtf.loadSOFA(hrtfPath);
    if (!loaded) {
        std::fprintf(stderr, "[GamePipeline] HRTF load failed — using synthetic dataset\n");
    }
}

} // namespace

bool GameModePipeline::prepare(const AppProfile& profile, DeviceManager& /*devMgr*/) {
    profile_  = profile;
    prepared_ = false;

    loadHRTF(profile.audio.hrtfPath, hrtf_);
    engine_.setHRTF(hrtf_);

    predictor_ = MotionPredictor(profile.tracker.predictionHorizonMs);
    engine_.setPredictor(&predictor_);

    if (profile.tracker.enabled) {
        engine_.setTracker(&tracker_);
    }

    AudioConfig audioCfg;
    audioCfg.sampleRate     = profile.audio.sampleRate;
    audioCfg.bufferSize     = static_cast<std::size_t>(profile.audio.bufferSize);
    audioCfg.inputDevice    = profile.audio.inputDevice;
    audioCfg.outputDevice   = profile.audio.outputDevice;
    audioCfg.inputChannels  = profile.audio.inputChannels;
    audioCfg.outputChannels = profile.audio.outputChannels;
    audioCfg.engineMode     = AudioEngineMode::Surround71Binaural;

    if (!engine_.open(audioCfg)) {
        std::fprintf(stderr, "[GamePipeline] Failed to open audio stream\n");
        return false;
    }

    prepared_ = true;
    return true;
}

bool GameModePipeline::start() {
    if (!prepared_) {
        std::fprintf(stderr, "[GamePipeline] start() called before prepare()\n");
        return false;
    }

    if (profile_.tracker.enabled) {
        if (!tracker_.start(profile_.tracker.host,
                            static_cast<uint16_t>(profile_.tracker.port))) {
            std::fprintf(stderr,
                         "[GamePipeline] Failed to start tracker — orientation will be zero\n");
        }
    }

    if (!engine_.start()) {
        std::fprintf(stderr, "[GamePipeline] Failed to start audio engine\n");
        tracker_.stop();
        return false;
    }

    std::fprintf(stderr, "[GamePipeline] Running  profile=%s\n", profile_.id.c_str());
    return true;
}

void GameModePipeline::stop() {
    engine_.stop();
    engine_.close();
    tracker_.stop();
    prepared_ = false;
}

bool GameModePipeline::isRunning() const noexcept {
    return engine_.isRunning();
}

PipelineStatus GameModePipeline::status() const {
    PipelineStatus s;
    s.running        = engine_.isRunning();
    s.trackerActive  = profile_.tracker.enabled && tracker_.isRunning();
    s.lastCallbackMs = engine_.lastCallbackMs();
    s.activePresetId = profile_.activePresetId;
    return s;
}

} // namespace usa
