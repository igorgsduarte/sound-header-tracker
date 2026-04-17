#include "pipeline/MusicModePipeline.h"

#include <cstdio>
#include <filesystem>

namespace sht {

MusicModePipeline::~MusicModePipeline() {
    stop();
}

namespace {

void loadHRTFMusic(const std::string& hrtfPath, HRTFLoader& hrtf) {
    if (hrtfPath.empty()) {
        hrtf.loadSynthetic();
        std::fprintf(stderr, "[MusicPipeline] No HRTF path — using synthetic dataset\n");
        return;
    }
    std::error_code ec;
    const bool loaded = std::filesystem::is_directory(hrtfPath, ec)
                            ? hrtf.loadCIPIC(hrtfPath)
                            : hrtf.loadSOFA(hrtfPath);
    if (!loaded) {
        std::fprintf(stderr, "[MusicPipeline] HRTF load failed — using synthetic dataset\n");
    }
}

} // namespace

bool MusicModePipeline::prepare(const AppProfile& profile, DeviceManager& /*devMgr*/) {
    profile_  = profile;
    prepared_ = false;

    loadHRTFMusic(profile.audio.hrtfPath, hrtf_);
    engine_.setHRTF(hrtf_);

    // Always create and attach the tracker so the audio callback receives head orientation
    // when OpenTrack is running.  Start it now (during prepare) so it is live independently
    // of whether the audio stream opens successfully.
    tracker_ = std::make_unique<OpenTrackUDP>();
    engine_.setTracker(tracker_.get());

    if (!tracker_->start(profile_.tracker.host,
                         static_cast<uint16_t>(profile_.tracker.port))) {
        std::fprintf(stderr,
                     "[MusicPipeline] Tracker failed to bind on %s:%u — using head-locked mode\n",
                     profile_.tracker.host.c_str(),
                     static_cast<unsigned>(profile_.tracker.port));
    }

    AudioConfig audioCfg;
    audioCfg.sampleRate     = profile.audio.sampleRate;
    audioCfg.bufferSize     = static_cast<std::size_t>(profile.audio.bufferSize);
    audioCfg.inputDevice    = profile.audio.inputDevice;
    audioCfg.outputDevice   = profile.audio.outputDevice;
    audioCfg.inputChannels  = profile.audio.inputChannels;  // 1 or 2 for Music mode
    audioCfg.outputChannels = profile.audio.outputChannels;
    audioCfg.exclusiveOutput = profile.audio.exclusiveOutput;
    audioCfg.engineMode     = AudioEngineMode::StereoBinaural;

    if (!engine_.open(audioCfg)) {
        std::fprintf(stderr, "[MusicPipeline] Failed to open audio stream\n");
        tracker_->stop();
        return false;
    }

    prepared_ = true;
    return true;
}

bool MusicModePipeline::start() {
    if (!prepared_) {
        std::fprintf(stderr, "[MusicPipeline] start() called before prepare()\n");
        return false;
    }

    // Tracker is already started in prepare(). Restart only if it was stopped via
    // stopTracker() between prepare() and start().
    if (tracker_ && !tracker_->isRunning()) {
        if (!tracker_->start(profile_.tracker.host,
                             static_cast<uint16_t>(profile_.tracker.port))) {
            std::fprintf(stderr,
                         "[MusicPipeline] Failed to (re)start tracker on %s:%u — using head-locked mode\n",
                         profile_.tracker.host.c_str(),
                         static_cast<unsigned>(profile_.tracker.port));
        }
    }

    if (!engine_.start()) {
        std::fprintf(stderr, "[MusicPipeline] Failed to start audio engine\n");
        if (tracker_) tracker_->stop();
        return false;
    }

    std::fprintf(stderr, "[MusicPipeline] Running  profile=%s  tracking=%s\n",
                 profile_.id.c_str(),
                 profile_.tracker.enabled ? "on" : "off");
    return true;
}

void MusicModePipeline::stop() {
    engine_.stop();
    engine_.close();
    if (tracker_) tracker_->stop();
    prepared_ = false;
}

bool MusicModePipeline::isRunning() const noexcept {
    return engine_.isRunning();
}

void MusicModePipeline::setBypass(bool bypass) noexcept {
    engine_.setBypass(bypass);
}

bool MusicModePipeline::isBypassed() const noexcept {
    return engine_.isBypassed();
}

PipelineStatus MusicModePipeline::status() const {
    PipelineStatus s;
    s.running        = engine_.isRunning();
    // trackerActive reflects whether the tracker socket is live.
    s.trackerActive  = tracker_ != nullptr && tracker_->isRunning();
    s.lastCallbackMs = engine_.lastCallbackMs();
    s.activePresetId = profile_.activePresetId;
    return s;
}

void MusicModePipeline::startTracker(const std::string& host, int port) {
    if (tracker_ && !tracker_->isRunning()) {
        if (!tracker_->start(host, static_cast<uint16_t>(port))) {
            std::fprintf(stderr,
                         "[MusicPipeline] startTracker: failed to bind on %s:%d\n",
                         host.c_str(), port);
        }
    }
}

void MusicModePipeline::stopTracker() {
    if (tracker_) tracker_->stop();
}

SpatialRadarViewModel MusicModePipeline::spatialSnapshot() const {
    SpatialRadarViewModel snap;

    // Query current head orientation from tracker (lock-free) if available
    if (tracker_ && tracker_->isRunning()) {
        snap.headOrientation = tracker_->getOrientation();
        snap.hasValidTracker = true;
    } else {
        snap.headOrientation = Orientation{};
        snap.hasValidTracker = false;
    }

    // Music mode: stereo field represented as two virtual sources (L/R)
    // FL at +30°, FR at -30° (standard stereo speaker layout)
    // Colors: matching cyan for L/R stereo pair
    snap.addSource(SpatialSourceInfo{ 30.0f, 0.0f, 0.6f, 0x00FFFFFF}); // Left  - cyan
    snap.addSource(SpatialSourceInfo{-30.0f, 0.0f, 0.6f, 0x00FFFFFF}); // Right - cyan

    snap.enabled = true;
    return snap;
}

} // namespace sht
