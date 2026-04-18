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

void MusicModePipeline::setExternalTracker(OpenTrackUDP* tracker) {
    externalTracker_ = tracker;
}

bool MusicModePipeline::prepare(const AppProfile& profile, DeviceManager& devMgr) {
    profile_  = profile;
    prepared_ = false;

    loadHRTFMusic(profile.audio.hrtfPath, hrtf_);
    engine_.setHRTF(hrtf_);

    // Attach the externally managed tracker so the audio callback receives
    // head orientation. The tracker lifecycle is managed by AppController.
    engine_.setTracker(externalTracker_);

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
        return false;
    }

    if (!engine_.open(audioCfg, devMgr)) {
        SHT_LOG_ERROR("MusicPipeline", "Failed to open audio stream");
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

    if (!engine_.start()) {
        SHT_LOG_ERROR("MusicPipeline", "Failed to start audio engine");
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

std::string MusicModePipeline::lastError() const {
    return engine_.lastError();
}

PipelineStatus MusicModePipeline::status() const {
    PipelineStatus s;
    s.running        = engine_.isRunning();
    s.trackerActive  = externalTracker_ && externalTracker_->isRunning();
    const BRTRuntimeStatus brt = engine_.brtStatus();
    s.brtAvailable   = brt.available;
    s.brtActive      = brt.active;
    s.sofaLoaded     = brt.sofaLoaded;
    s.hrtfUsingFallback = brt.usingFallback;
    s.lastError      = brt.lastError;
    s.lastCallbackMs = engine_.lastCallbackMs();
    s.dropoutCount   = engine_.dropoutCount();
    s.activePresetId = profile_.activePresetId;
    s.lastPacketGeneration = externalTracker_ ? externalTracker_->lastPacketGeneration() : 0u;
    return s;
}

void MusicModePipeline::startTracker(const std::string& host, int port) {
    if (externalTracker_ && !externalTracker_->isRunning()) {
        if (!externalTracker_->start(host, static_cast<uint16_t>(port))) {
            SHT_LOG_WARN("MusicPipeline",
                         "startTracker: failed to bind on " + host +
                         ":" + std::to_string(port));
        }
    }
}

void MusicModePipeline::stopTracker() {
    if (externalTracker_) externalTracker_->stop();
}

void MusicModePipeline::zeroTracker() noexcept {
    if (externalTracker_) externalTracker_->zero();
}

void MusicModePipeline::setSmoothingFactor(float v) noexcept {
    engine_.setSmoothingFactor(v);
}

SpatialRadarViewModel MusicModePipeline::spatialSnapshot() const {
    SpatialRadarViewModel snap;

    // Query current head orientation from tracker (lock-free) if available
    if (externalTracker_ && externalTracker_->isRunning()) {
        snap.headOrientation = externalTracker_->getOrientation();
        snap.headPosition    = externalTracker_->getPosition();
        snap.hasValidTracker = true;
    } else {
        snap.headOrientation = Orientation{};
        snap.headPosition    = HeadPosition{};
        snap.hasValidTracker = false;
    }

    // Music mode: stereo field represented as two virtual sources (L/R)
    snap.addSource(SpatialSourceInfo{ 30.0f, 0.0f, 0.6f, 0x00FFFFFF}); // Left  - cyan
    snap.addSource(SpatialSourceInfo{-30.0f, 0.0f, 0.6f, 0x00FFFFFF}); // Right - cyan

    snap.enabled = true;
    return snap;
}

} // namespace sht
