#include "pipeline/GameModePipeline.h"

#include <cstdio>
#include <filesystem>

namespace sht {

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

    // Always attach the tracker so the audio callback receives head orientation.
    // When OpenTrack is not running, getOrientation() returns (0,0,0) — centred 7.1.
    engine_.setTracker(&tracker_);

    // Start the tracker here (during prepare) so it is live even if the audio
    // stream has not yet started.  This is intentionally non-fatal: if
    // OpenTrack is not running the tracker simply stays at (0,0,0).
    if (!tracker_.start(profile_.tracker.host,
                        static_cast<uint16_t>(profile_.tracker.port))) {
        std::fprintf(stderr,
                     "[GamePipeline] Tracker failed to bind on %s:%u — orientation will be zero\n",
                     profile_.tracker.host.c_str(),
                     static_cast<unsigned>(profile_.tracker.port));
    }

    AudioConfig audioCfg;
    audioCfg.sampleRate     = profile.audio.sampleRate;
    audioCfg.bufferSize     = static_cast<std::size_t>(profile.audio.bufferSize);
    audioCfg.inputDevice    = profile.audio.inputDevice;
    audioCfg.outputDevice   = profile.audio.outputDevice;
    audioCfg.inputChannels  = profile.audio.inputChannels;
    audioCfg.outputChannels = profile.audio.outputChannels;
    audioCfg.exclusiveOutput = profile.audio.exclusiveOutput;
    audioCfg.engineMode     = AudioEngineMode::Surround71Binaural;

    if (!engine_.open(audioCfg)) {
        std::fprintf(stderr, "[GamePipeline] Failed to open audio stream\n");
        tracker_.stop();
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

    // Tracker is already started in prepare(). Ensure it is running in case
    // stopTracker() was called after prepare() but before start().
    if (!tracker_.isRunning()) {
        if (!tracker_.start(profile_.tracker.host,
                            static_cast<uint16_t>(profile_.tracker.port))) {
            std::fprintf(stderr,
                         "[GamePipeline] Failed to (re)start tracker on %s:%u — orientation will be zero\n",
                         profile_.tracker.host.c_str(),
                         static_cast<unsigned>(profile_.tracker.port));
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
    // trackerActive reflects the live socket state rather than profile_.tracker.enabled,
    // because profile_.tracker.enabled can be false in safe-mode-fallback profiles even
    // though the tracker is intentionally running.  isRunning() is the ground truth.
    s.trackerActive  = tracker_.isRunning();
    s.lastCallbackMs = engine_.lastCallbackMs();
    s.activePresetId = profile_.activePresetId;
    return s;
}

void GameModePipeline::startTracker(const std::string& host, int port) {
    if (!tracker_.isRunning()) {
        if (!tracker_.start(host, static_cast<uint16_t>(port))) {
            std::fprintf(stderr,
                         "[GamePipeline] startTracker: failed to bind on %s:%d\n",
                         host.c_str(), port);
        }
    }
}

void GameModePipeline::stopTracker() {
    tracker_.stop();
}

SpatialRadarViewModel GameModePipeline::spatialSnapshot() const {
    SpatialRadarViewModel snap;

    // Query current head orientation from tracker (lock-free)
    if (profile_.tracker.enabled && tracker_.isRunning()) {
        snap.headOrientation = tracker_.getOrientation();
        snap.hasValidTracker = true;
    } else {
        snap.headOrientation = Orientation{};
        snap.hasValidTracker = false;
    }

    // Populate fixed 7.1 surround source positions for Games mode.
    // These represent the virtual speaker positions around the listener.
    // In a real implementation, intensities would come from the audio engine.
    // Colors correspond to standard surround channel assignments.

    // Standard 7.1 speaker positions (azimuth angles, elevation = 0):
    // FL (Front Left):   +30°     FR (Front Right):  -30°
    // FC (Front Center):  0°      LFE: N/A (not visualized)
    // BL (Back Left):   +150°     BR (Back Right):  -150°
    // SL (Side Left):    +90°     SR (Side Right):   -90°

    // Colors: FL/FR cyan, FC white, BL/BR magenta, SL/SR green
    static const struct {
        float azimuth;
        uint32_t color;
    } kSpeakers[7] = {
        {  30.0f, 0x00FFFFFF}, // FL - cyan
        { -30.0f, 0x00FFFFFF}, // FR - cyan
        {   0.0f, 0xFFFFFFFF}, // FC - white
        { 150.0f, 0xFF00FFFF}, // BL - magenta
        {-150.0f, 0xFF00FFFF}, // BR - magenta
        {  90.0f, 0x00FF00FF}, // SL - green
        { -90.0f, 0x00FF00FF}, // SR - green
    };

    // Placeholder intensities (would come from real-time audio analysis)
    for (const auto& spk : kSpeakers) {
        snap.addSource(SpatialSourceInfo{spk.azimuth, 0.0f, 0.5f, spk.color});
    }

    snap.enabled = true;
    return snap;
}

} // namespace sht
