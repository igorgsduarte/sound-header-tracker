#include "pipeline/GameModePipeline.h"

#include "util/Logger.h"
#include <filesystem>
#include <string>

namespace sht {

GameModePipeline::~GameModePipeline() {
    stop();
}

namespace {

void loadHRTF(const std::string& hrtfPath, HRTFLoader& hrtf) {
    if (hrtfPath.empty()) {
        hrtf.loadSynthetic();
        SHT_LOG_WARN("GamePipeline", "No HRTF path — using synthetic dataset");
        return;
    }
    std::error_code ec;
    const bool loaded = std::filesystem::is_directory(hrtfPath, ec)
                            ? hrtf.loadCIPIC(hrtfPath)
                            : hrtf.loadSOFA(hrtfPath);
    if (!loaded) {
        SHT_LOG_WARN("GamePipeline", "HRTF load failed — using synthetic dataset");
    }
}

} // namespace

void GameModePipeline::setExternalTracker(OpenTrackUDP* tracker) {
    externalTracker_ = tracker;
}

bool GameModePipeline::prepare(const AppProfile& profile, DeviceManager& devMgr) {
    profile_  = profile;
    prepared_ = false;

    loadHRTF(profile.audio.hrtfPath, hrtf_);
    engine_.setHRTF(hrtf_);

    // Attach the externally managed tracker so the audio callback receives
    // head orientation. The tracker lifecycle is managed by AppController.
    engine_.setTracker(externalTracker_);

    AudioConfig audioCfg;
    audioCfg.sampleRate     = profile.audio.sampleRate;
    audioCfg.bufferSize     = static_cast<std::size_t>(profile.audio.bufferSize);
    audioCfg.inputDevice    = profile.audio.inputDevice;
    audioCfg.outputDevice   = profile.audio.outputDevice;
    audioCfg.inputChannels  = profile.audio.inputChannels;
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
    audioCfg.engineMode     = AudioEngineMode::Surround71Binaural;

    AudioStreamRequest request;
    request.inputDevice    = profile.audio.inputDevice;
    request.outputDevice   = profile.audio.outputDevice;
    request.inputChannels  = profile.audio.inputChannels;
    request.outputChannels = profile.audio.outputChannels;
    request.sampleRate     = profile.audio.sampleRate;

    const DeviceValidationReport report = devMgr.validateSelection(request);
    for (const auto& issue : report.issues) {
        if (issue.blocking) {
            SHT_LOG_ERROR("GamePipeline",
                          "Device validation failed [" + issue.code + "]: " + issue.summary);
        } else {
            SHT_LOG_WARN("GamePipeline",
                         "Device validation warning [" + issue.code + "]: " + issue.summary);
        }
    }
    if (!report.ok()) {
        return false;
    }

    if (!engine_.open(audioCfg, devMgr)) {
        SHT_LOG_ERROR("GamePipeline", "Failed to open audio stream");
        return false;
    }

    prepared_ = true;
    return true;
}

bool GameModePipeline::start() {
    if (!prepared_) {
        SHT_LOG_ERROR("GamePipeline", "start() called before prepare()");
        return false;
    }

    if (!engine_.start()) {
        SHT_LOG_ERROR("GamePipeline", "Failed to start audio engine");
        return false;
    }

    SHT_LOG_INFO("GamePipeline", "Running  profile=" + profile_.id);
    return true;
}

void GameModePipeline::stop() {
    engine_.stop();
    engine_.close();
    prepared_ = false;
}

bool GameModePipeline::isRunning() const noexcept {
    return engine_.isRunning();
}

PipelineStatus GameModePipeline::status() const {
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

void GameModePipeline::startTracker(const std::string& host, int port) {
    if (externalTracker_ && !externalTracker_->isRunning()) {
        if (!externalTracker_->start(host, static_cast<uint16_t>(port))) {
            SHT_LOG_WARN("GamePipeline",
                         "startTracker: failed to bind on " + host +
                         ":" + std::to_string(port));
        }
    }
}

void GameModePipeline::stopTracker() {
    if (externalTracker_) externalTracker_->stop();
}

void GameModePipeline::zeroTracker() noexcept {
    if (externalTracker_) externalTracker_->zero();
}

void GameModePipeline::setSmoothingFactor(float v) noexcept {
    engine_.setSmoothingFactor(v);
}

void GameModePipeline::setBypass(bool bypass) noexcept {
    engine_.setBypass(bypass);
}

bool GameModePipeline::isBypassed() const noexcept {
    return engine_.isBypassed();
}

std::string GameModePipeline::lastError() const {
    return engine_.lastError();
}

SpatialRadarViewModel GameModePipeline::spatialSnapshot() const {
    SpatialRadarViewModel snap;

    // Query current head orientation from tracker (lock-free)
    if (externalTracker_ && externalTracker_->isRunning()) {
        snap.headOrientation = externalTracker_->getOrientation();
        snap.headPosition    = externalTracker_->getPosition();
        snap.hasValidTracker = true;
    } else {
        snap.headOrientation = Orientation{};
        snap.headPosition    = HeadPosition{};
        snap.hasValidTracker = false;
    }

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

    for (const auto& spk : kSpeakers) {
        snap.addSource(SpatialSourceInfo{spk.azimuth, 0.0f, 0.5f, spk.color});
    }

    snap.enabled = true;
    return snap;
}

} // namespace sht
