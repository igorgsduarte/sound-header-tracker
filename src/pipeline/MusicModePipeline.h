#pragma once

#include "pipeline/IPipeline.h"
#include "audio/AudioEngine.h"
#include "hrtf/HRTFLoader.h"
#include "tracking/OpenTrackUDP.h"

namespace sht {

// MusicModePipeline: stereo input → optional binaural rendering → stereo output.
//
// Head tracking is optional and disabled by default, making the sound field
// head-locked (independent of head movement). Enable tracking in the profile
// to obtain a world-locked experience where the stereo image stays in place as
// the listener's head rotates.
//
// DSP path: stereo input is zero-padded to 7.1 before the existing Ambisonics
// encoder, treating channels 0/1 as front-left and front-right. This provides
// a functional stereo binaural path using the current engine; a dedicated
// stereo DSP path can be substituted in a later phase.
class MusicModePipeline final : public IPipeline {
public:
    MusicModePipeline() = default;
    ~MusicModePipeline() override;

    [[nodiscard]] bool prepare(const AppProfile& profile,
                               DeviceManager& devMgr) override;
    [[nodiscard]] bool start() override;
    void               stop()  override;

    [[nodiscard]] bool          isRunning() const noexcept override;
    [[nodiscard]] OperatingMode mode()      const noexcept override { return OperatingMode::Music; }
    [[nodiscard]] PipelineStatus status()   const          override;
    [[nodiscard]] SpatialRadarViewModel spatialSnapshot() const override;

    // Bypass: pass audio through unprocessed for A/B comparison.
    void setBypass(bool bypass) noexcept override;
    [[nodiscard]] bool isBypassed() const noexcept override;
    [[nodiscard]] std::string lastError() const override;

    void setExternalTracker(OpenTrackUDP* tracker) override;
    void startTracker(const std::string& host, int port) override;
    void stopTracker() override;
    void zeroTracker() noexcept override;
    void setSmoothingFactor(float v) noexcept override;

private:
    AppProfile   profile_;
    HRTFLoader   hrtf_;
    AudioEngine  engine_;

    // Borrowed pointer to the global tracker owned by AppController.
    OpenTrackUDP* externalTracker_ = nullptr;

    bool prepared_ = false;
};

} // namespace sht
