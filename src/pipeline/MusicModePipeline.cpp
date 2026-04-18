#include "pipeline/MusicModePipeline.h"

#include "util/Logger.h"
#include <filesystem>
#include <string>

namespace sht {

MusicModePipeline::~MusicModePipeline() {
    stop();
}

namespace {

void loadHRTFMusic(const std::string& hrtfPath, HRTFLoader& hrtf) {
    if (hrtfPath.empty()) {
        hrtf.loadSynthetic();
        SHT_LOG_WARN("MusicPipeline", "No HRTF path — using synthetic dataset");
        return;
    }
    std::error_code ec;
    const bool loaded = std::filesystem::is_directory(hrtfPath, ec)
                            ? hrtf.loadCIPIC(hrtfPath)
                            : hrtf.loadSOFA(hrtfPath);
    if (!loaded) {
        SHT_LOG_WARN("MusicPipeline", "HRTF load failed — using synthetic dataset");
    }
}

} // namespace

bool MusicModePipeline::prepare(const AppProfile& profile, DeviceManager& devMgr) {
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
        SHT_LOG_WARN("MusicPipeline",
                     "Tracker failed to bind on " + profile_.tracker.host +
                     ":" + std::to_string(profile_.tracker.port) +
                     " — using head-locked mode");
    }

    AudioConfig audioCfg;
    audioCfg.sampleRate     = profile.audio.sampleRate;
    audioCfg.bufferSize     = static_cast<std::size_t>(profile.audio.bufferSize);
    audioCfg.inputDevice    = profile.audio.inputDevice;
    audioCfg.outputDevice   = profile.audio.outputDevice;
    audioCfg.inputChannels  = profile.audio.inputChannels;  // 1 or 2 for Music mode
    audioCfg.outputChannels = profile.audio.outputChannels;
    audioCfg.exclusiveOutput = profile.audio.exclusiveOutput;
    audioCfg.nearFieldEnabled = profile.audio.nearFieldEnabled;
    audioCfg.headCircumferenceCm = profile.audio.headCircumferenceCm;
    audioCfg.itdEnabled = profile.audio.itdEnabled;
    audioCfg.hrtfInterpolationEnabled = profile.audio.hrtfInterpolationEnabled;
    audioCfg.backend        = profile.audio.backend;
    audioCfg.asioDriverName = profile.audio.asioDriverName;
    audioCfg.smoothingFactor = profile.audio.smoothingFactor;
    audioCfg.lossTimeoutMs      = profile.audio.lossTimeoutMs;
    audioCfg.returnToNeutralMs  = profile.audio.returnToNeutralMs;
    audioCfg.engineMode     = AudioEngineMode::StereoBinaural;

    AudioStreamRequest request;
    request.inputDevice    = profile.audio.inputDevice;
    request.outputDevice   = profile.audio.outputDevice;
    request.inputChannels  = profile.audio.inputChannels;
    request.outputChannels = profile.audio.outputChannels;
    request.sampleRate     = profile.audio.sampleRate;

    const DeviceValidationReport report = devMgr.validateSelection(request);
    for (const auto& issue : report.issues) {
        if (issue.blocking) {
            SHT_LOG_ERROR("MusicPipeline",
                          "Device validation failed [" + issue.code + "]: " + issue.summary);
        } else {
            SHT_LOG_WARN("MusicPipeline",
                         "Device validation warning [" + issue.code + "]: " + issue.summary);
        }
    }
    if (!report.ok()) {
        tracker_->stop();
        return false;
    }

    if (!engine_.open(audioCfg, devMgr)) {
        SHT_LOG_ERROR("MusicPipeline", "Failed to open audio stream");
        tracker_->stop();
        return false;
    }

    prepared_ = true;
    return true;
}

bool MusicModePipeline::start() {
    if (!prepared_) {
        SHT_LOG_ERROR("MusicPipeline", "start() called before prepare()");
        return false;
    }

    // Tracker is already started in prepare(). Restart only if it was stopped via
    // stopTracker() between prepare() and start().
    if (tracker_ && !tracker_->isRunning()) {
        if (!tracker_->start(profile_.tracker.host,
                             static_cast<uint16_t>(profile_.tracker.port))) {
            SHT_LOG_WARN("MusicPipeline",
                         "Failed to (re)start tracker on " + profile_.tracker.host +
                         ":" + std::to_string(profile_.tracker.port) +
                         " — using head-locked mode");
        }
    }

    if (!engine_.start()) {
        SHT_LOG_ERROR("MusicPipeline", "Failed to start audio engine");
        if (tracker_) tracker_->stop();
        return false;
    }

    SHT_LOG_INFO("MusicPipeline",
                 "Running  profile=" + profile_.id +
                 "  tracking=" + (profile_.tracker.enabled ? "on" : "off"));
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
    s.dropoutCount   = engine_.dropoutCount();
    s.activePresetId = profile_.activePresetId;
    s.lastPacketGeneration = tracker_ ? tracker_->lastPacketGeneration() : 0u;
    return s;
}

void MusicModePipeline::startTracker(const std::string& host, int port) {
    if (tracker_ && !tracker_->isRunning()) {
        if (!tracker_->start(host, static_cast<uint16_t>(port))) {
            SHT_LOG_WARN("MusicPipeline",
                         "startTracker: failed to bind on " + host +
                         ":" + std::to_string(port));
        }
    }
}

void MusicModePipeline::stopTracker() {
    if (tracker_) tracker_->stop();
}

void MusicModePipeline::zeroTracker() noexcept {
    if (tracker_) tracker_->zero();
}

void MusicModePipeline::setSmoothingFactor(float v) noexcept {
    engine_.setSmoothingFactor(v);
}

SpatialRadarViewModel MusicModePipeline::spatialSnapshot() const {
    SpatialRadarViewModel snap;

    // Query current head orientation from tracker (lock-free) if available
    if (tracker_ && tracker_->isRunning()) {
        snap.headOrientation = tracker_->getOrientation();
        snap.headPosition    = tracker_->getPosition();
        snap.hasValidTracker = true;
    } else {
        snap.headOrientation = Orientation{};
        snap.headPosition    = HeadPosition{};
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
