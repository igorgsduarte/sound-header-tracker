#pragma once

#include "app/AppServices.h"
#include "app/ProfileModel.h"
#include "audio/DeviceManager.h"
#include "tracking/OpenTrackUDP.h"
#include "ui/SpatialRadarViewModel.h"

namespace sht {

// Base interface for all audio processing pipelines.
// Each pipeline owns its engine objects and manages their full lifecycle.
class IPipeline {
public:
    virtual ~IPipeline() = default;

    // Set up all engine objects from the profile.
    // DeviceManager is passed for channel/device validation.
    [[nodiscard]] virtual bool prepare(const AppProfile& profile,
                                       DeviceManager& devMgr) = 0;

    [[nodiscard]] virtual bool start() = 0;
    virtual void               stop()  = 0;

    [[nodiscard]] virtual bool          isRunning() const noexcept = 0;
    [[nodiscard]] virtual OperatingMode mode()      const noexcept = 0;
    [[nodiscard]] virtual PipelineStatus status()   const          = 0;

    // Inject an externally managed tracker. The pointer is borrowed (not owned)
    // and must remain valid for the lifetime of the pipeline. Call before prepare().
    virtual void setExternalTracker(OpenTrackUDP* tracker) { (void)tracker; }

    // ── Tracker control ──────────────────────────────────────────────────────
    // Start/stop the head-tracker for this pipeline without restarting audio.
    // Implementations that have no tracker may provide a no-op.
    virtual void startTracker(const std::string& host, int port) {
        (void)host; (void)port;
    }
    virtual void stopTracker() {}

    // Zero the tracker orientation: captures the current head position as
    // (0,0,0) so all future readings are relative to this snapshot.
    virtual void zeroTracker() noexcept {}

    // Update IIR smoothing factor without restarting the audio stream.
    // v = 0.0 means no smoothing; v = 1.0 means maximum smoothing.
    virtual void setSmoothingFactor(float v) noexcept { (void)v; }

    // ── Bypass ───────────────────────────────────────────────────────────────
    // When bypassed, audio passes through without binaural processing (A/B comparison).
    // The pipeline stays running; setBypass(false) re-enables processing immediately.
    // Both methods are lock-free and safe to call from the UI thread at any time.
    virtual void setBypass(bool bypass) noexcept { (void)bypass; }
    [[nodiscard]] virtual bool isBypassed() const noexcept { return false; }

    // Human-readable description of the last prepare() failure.
    // Empty string when the most recent prepare() succeeded or has not been called.
    [[nodiscard]] virtual std::string lastError() const { return {}; }

    // ── Spatial radar visualization ──────────────────────────────────────────
    // Returns a lightweight snapshot of spatial data for UI visualization.
    // This method is lock-free and safe to call from the UI thread at ~10-30 Hz.
    // When the radar is disabled, returns an empty snapshot to save processing.
    [[nodiscard]] virtual SpatialRadarViewModel spatialSnapshot() const = 0;
};

} // namespace sht
