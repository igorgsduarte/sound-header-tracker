#pragma once

#include "pipeline/IPipeline.h"
#include "audio/AudioEngine.h"
#include "hrtf/HRTFLoader.h"
#include "tracking/OpenTrackUDP.h"

namespace sht {

// GameModePipeline: 7.1 surround → B-format Ambisonics → binaural stereo.
// Requires an active head tracker and an 8-channel input device.
class GameModePipeline final : public IPipeline {
public:
    GameModePipeline() = default;
    ~GameModePipeline() override;

    [[nodiscard]] bool prepare(const AppProfile& profile,
                               DeviceManager& devMgr) override;
    [[nodiscard]] bool start() override;
    void               stop()  override;

    [[nodiscard]] bool          isRunning() const noexcept override;
    [[nodiscard]] OperatingMode mode()      const noexcept override { return OperatingMode::Games; }
    [[nodiscard]] PipelineStatus status()   const          override;
    [[nodiscard]] SpatialRadarViewModel spatialSnapshot() const override;

    void setExternalTracker(OpenTrackUDP* tracker) override;
    void startTracker(const std::string& host, int port) override;
    void stopTracker() override;
    void zeroTracker() noexcept override;
    void setSmoothingFactor(float v) noexcept override;
    void setBypass(bool bypass) noexcept override;
    [[nodiscard]] bool isBypassed() const noexcept override;
    [[nodiscard]] std::string lastError() const override;

private:
    AppProfile      profile_;
    HRTFLoader      hrtf_;
    // Borrowed pointer to the global tracker owned by AppController.
    OpenTrackUDP*   externalTracker_ = nullptr;
    AudioEngine     engine_;
    bool            prepared_ = false;
};

} // namespace sht
