#include "ui/TrackingConfigPresenter.h"

#include <sstream>
#include <string>

namespace sht {

TrackingConfigPresenter::TrackingConfigPresenter(const AppConfig& config,
                                                   IAppServices&    services)
    : config_(config)
    , services_(services)
{}

void TrackingConfigPresenter::refresh() {
    const auto& e = config_.engine;

    // Derive `enabled` from the active profile's trackingEnabled flag.
    bool trackingEnabled = false;
    if (auto p = services_.activeProfile(); p.has_value())
        trackingEnabled = p->tracker.enabled;

    vm_.enabled             = trackingEnabled;
    vm_.host                = e.trackerHost;
    vm_.port                = e.trackerPort;
    vm_.predictionHorizonMs = e.predictionHorizonMs;
    // smoothingFactor / sensitivityScale are not yet in EngineConfig;
    // use the preset defaults if available.
    vm_.smoothingFactor     = 0.15f;
    vm_.sensitivityScale    = 1.0f;

    // Live tracker status from pipeline.
    const auto ps = services_.pipelineStatus();
    vm_.isConnected   = ps.trackerActive;
    vm_.statusMessage = ps.trackerActive
        ? "Connected — tracker is active"
        : (trackingEnabled
            ? "Disconnected — check that opentrack is running and sending to "
              + e.trackerHost + ":" + std::to_string(e.trackerPort)
            : "Tracking disabled");

    vm_.isDirty = false;
    saved_ = vm_;

    notify();
}

// ── Mutations ────────────────────────────────────────────────────────────────

void TrackingConfigPresenter::setEnabled(bool enabled) {
    vm_.enabled = enabled;
    updateDirty();
    notify();
}

void TrackingConfigPresenter::setHost(std::string host) {
    vm_.host = std::move(host);
    updateDirty();
    notify();
}

void TrackingConfigPresenter::setPort(int port) {
    vm_.port = port;
    updateDirty();
    notify();
}

void TrackingConfigPresenter::setPredictionHorizonMs(double ms) {
    vm_.predictionHorizonMs = ms;
    updateDirty();
    notify();
}

void TrackingConfigPresenter::setSmoothingFactor(float factor) {
    vm_.smoothingFactor = factor;
    updateDirty();
    notify();
}

void TrackingConfigPresenter::setSensitivityScale(float scale) {
    vm_.sensitivityScale = scale;
    updateDirty();
    notify();
}

void TrackingConfigPresenter::save() {
    // Persist is out-of-scope for the pure presenter layer; AppController owns
    // the live config.  We mark saved_ = vm_ so isDirty resets.
    // The GUI should also call IAppServices::persistConfig() or equivalent.
    saved_    = vm_;
    vm_.isDirty = false;
    notify();
}

void TrackingConfigPresenter::cancel() {
    vm_       = saved_;
    vm_.isDirty = false;
    notify();
}

void TrackingConfigPresenter::testConnection() {
    // A live connectivity test would require sending a UDP probe; since we
    // cannot block the UI thread or own a socket here, we delegate to the
    // pipeline status which already reflects tracker activity.
    const auto ps        = services_.pipelineStatus();
    vm_.isConnected      = ps.trackerActive;
    vm_.statusMessage    = ps.trackerActive
        ? "Connected — received tracker data in this session"
        : "No tracker data received — verify opentrack is running and output is "
          "configured to UDP " + vm_.host + ":" + std::to_string(vm_.port);
    notify();
}

// ── Private ────────────────────────────────────────────────────────────────

void TrackingConfigPresenter::updateDirty() {
    vm_.isDirty = (vm_.enabled             != saved_.enabled             ||
                   vm_.host                != saved_.host                ||
                   vm_.port                != saved_.port                ||
                   vm_.predictionHorizonMs != saved_.predictionHorizonMs ||
                   vm_.smoothingFactor     != saved_.smoothingFactor     ||
                   vm_.sensitivityScale    != saved_.sensitivityScale);
}

} // namespace sht
