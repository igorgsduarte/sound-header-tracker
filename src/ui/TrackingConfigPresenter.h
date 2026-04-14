#pragma once

#include "app/AppServices.h"
#include "app/Config.h"

#include <functional>
#include <string>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// TrackingConfigPresenter (F4-G3)
//
// Drives the head-tracking configuration panel.  Wraps the tracker connection
// fields from EngineConfig (host, port, prediction horizon) and adds derived
// display state (isConnected, status message).
//
// The presenter is intentionally read-only toward the AppConfig it receives —
// mutations are staged locally and submitted via save().  This lets the GUI
// implement a Cancel / Discard workflow without touching the live config.
// ─────────────────────────────────────────────────────────────────────────────

struct TrackingConfigViewModel {
    // Editable fields (staged, not yet persisted).
    bool        enabled              = false;
    std::string host                 = "127.0.0.1";
    int         port                 = 4242;
    double      predictionHorizonMs  = 7.0;
    float       smoothingFactor      = 0.15f; // applied post-decode
    float       sensitivityScale     = 1.0f;  // yaw/pitch/roll multiplier

    // Derived / live state (read-only from the GUI's perspective).
    bool        isConnected          = false;
    std::string statusMessage;     // e.g. "Connected – last packet 8 ms ago"
    bool        isDirty             = false;   // staged != saved
};

class TrackingConfigPresenter {
public:
    using OnChanged = std::function<void(const TrackingConfigViewModel&)>;

    explicit TrackingConfigPresenter(const AppConfig& config,
                                      IAppServices&    services);

    void onChanged(OnChanged cb) { onChangedCb_ = std::move(cb); }

    // Populate from the current config.
    void refresh();

    [[nodiscard]] const TrackingConfigViewModel& viewModel() const noexcept { return vm_; }

    // ── Mutations (each notifies the UI) ──────────────────────────────────────

    void setEnabled(bool enabled);
    void setHost(std::string host);
    void setPort(int port);
    void setPredictionHorizonMs(double ms);
    void setSmoothingFactor(float factor);
    void setSensitivityScale(float scale);

    // Persist staged values to AppConfig and optionally restart the tracker.
    void save();

    // Discard staged changes; restore from last saved config.
    void cancel();

    // Test connectivity without saving (result appears in statusMessage).
    void testConnection();

private:
    const AppConfig& config_;
    IAppServices&    services_;
    OnChanged        onChangedCb_;
    TrackingConfigViewModel vm_;

    // A snapshot of the last persisted state for isDirty tracking.
    TrackingConfigViewModel saved_;

    void notify() { if (onChangedCb_) onChangedCb_(vm_); }
    void updateDirty();
};

} // namespace sht
