#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// ASIOBackend — ASIO host audio stream for SHT.
//
// Implements open/start/stop/close on top of an IASIO COM driver.
// The ASIO bufferSwitch callback is the audio processing hot-path:
//   bufferSwitch → drainInputBuffers() → processBlock() → writeOutputBuffers()
//
// Same real-time constraints as the WASAPI AudioEngine thread:
//   - No heap allocation in bufferSwitch
//   - No mutex locks in bufferSwitch
//   - No blocking I/O in bufferSwitch
//
// Windows-only. On other platforms all methods return false / no-op.
// ─────────────────────────────────────────────────────────────────────────────

#include "audio/ASIOContext.h"
#include "audio/Ambisonics.h"
#include "audio/BinauralRenderer.h"
#include "audio/BRTContext.h"
#include "audio/DeviceManager.h"
#include "hrtf/HRTFLoader.h"
#include "tracking/OpenTrackUDP.h"
#include "util/Orientation.h"
#include "util/Timer.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>

#ifdef SHT_HAS_ASIO
#include "asio_iface.h"
#endif

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// ASIOStreamConfig — parameters for ASIOBackend::open()
// ─────────────────────────────────────────────────────────────────────────────
struct ASIOStreamConfig {
    std::string  driverName;          // ASIO driver name (from ASIOContext::drivers())
    double       sampleRate     = 48000.0;
    int          bufferSize     = 256; // samples per block (negotiated with driver)
    int          inputChannels  = 8;   // channels to capture (loopback or physical)
    int          outputChannels = 2;   // always 2 (binaural stereo)
    bool         loopbackInput  = true; // capture system loopback (FlexASIO mode)
    // true = 7.1 game path, false = stereo music path
    bool         surround71Mode = true;
    // BRT runtime options (applied when surround71Mode = true and BRT is available)
    std::string  hrtfPath;
    bool         nearFieldEnabled         = true;
    float        headCircumferenceCm      = 57.0f;
    bool         itdEnabled               = true;
    bool         hrtfInterpolationEnabled = true;
    // Tracker-loss recovery timing (milliseconds)
    double       lossTimeoutMs            = 500.0;
    double       returnToNeutralMs        = 1500.0;
};

struct ASIOBRTRuntimeStatus {
    bool        available     = false;
    bool        active        = false;
    bool        sofaLoaded    = false;
    bool        usingFallback = false;
    std::string lastError;
};

// ─────────────────────────────────────────────────────────────────────────────
// ASIOBackend
// ─────────────────────────────────────────────────────────────────────────────
class ASIOBackend {
public:
    ASIOBackend() = default;
    ~ASIOBackend();

    // Non-copyable, non-movable (ASIO driver holds a pointer to this object).
    ASIOBackend(const ASIOBackend&)            = delete;
    ASIOBackend& operator=(const ASIOBackend&) = delete;

    // DSP object setup — must be called before open().
    void setHRTF(const HRTFLoader& loader);
    void setTracker(OpenTrackUDP* tracker) noexcept { tracker_ = tracker; }
    void setBypass(bool bypass) noexcept { bypass_.store(bypass, std::memory_order_release); }
    [[nodiscard]] bool isBypassed() const noexcept { return bypass_.load(std::memory_order_acquire); }
    void setSmoothingFactor(float v) noexcept { smoothingFactor_.store(v, std::memory_order_relaxed); }

    // Opens the ASIO stream. driverName must match an entry from ASIOContext.
    // Returns false if the driver is not found, cannot be initialised, or
    // the buffer size could not be negotiated.
    bool open(const ASIOStreamConfig& cfg);

    // Starts the hardware stream. open() must have succeeded.
    bool start();

    // Stops the stream. May be called while running.
    void stop();

    // Releases all ASIO resources. Calls stop() first.
    void close();

    [[nodiscard]] bool isRunning()       const noexcept { return running_.load(); }
    [[nodiscard]] double lastCallbackMs() const noexcept {
        return lastCallbackMs_.load(std::memory_order_relaxed);
    }
    [[nodiscard]] uint64_t dropoutCount() const noexcept {
        return dropoutCount_.load(std::memory_order_relaxed);
    }
    [[nodiscard]] const std::string& lastError() const noexcept { return lastError_; }
    [[nodiscard]] const ASIOBRTRuntimeStatus& brtStatus() const noexcept { return brtStatus_; }

    // Actual negotiated buffer size set by open() (may differ from requested).
    [[nodiscard]] int negotiatedBufferSize() const noexcept { return negotiatedBufferSize_; }

    // ── ASIO callback entry points (called by the driver — must be public) ───
    // These are static thunks that forward to the active ASIOBackend instance.
    static void staticBufferSwitch(long doubleBufferIndex, asio_iface::ASIOBool directProcess);
    static void staticSampleRateDidChange(double sRate);
    static long staticAsioMessage(long selector, long value, void* message, double* opt);

private:
    // Called inside bufferSwitch (hot-path — no alloc, no mutex, no I/O).
    void onBufferSwitch(long bufferIndex);

    // Copy interleaved float32 from ASIO input buffers into the ring.
    void drainInputBuffers(long bufferIndex);

    // Run the DSP chain and write output to ASIO output buffers.
    void processBlock(long bufferIndex, std::size_t frames);

#ifdef SHT_HAS_ASIO
    asio_iface::IASIO* driver_{nullptr};

    // Buffer info array — pre-allocated in open(), used in bufferSwitch.
    static constexpr int kMaxASIOChannels = 16;
    asio_iface::ASIOBufferInfo bufferInfos_[kMaxASIOChannels]{};
    asio_iface::ASIOChannelInfo channelInfos_[kMaxASIOChannels]{};
    asio_iface::ASIOCallbacks  callbacks_{};
    int numInputChannels_{0};
    int numOutputChannels_{0};
#endif

    // Scratch ring — same layout as WASAPI AudioEngine.
    static constexpr std::size_t kRingFrames    = 8192;
    static constexpr std::size_t kMaxBlockSize  = 512;
    static constexpr std::size_t kSurroundCh    = 8;

    float captureRing_[kRingFrames * kSurroundCh]{};
    std::size_t ringWriteFrame_{0};
    std::size_t ringReadFrame_{0};

    float bformat_[kAmbiChannels][kMaxBlockSize]{};
    float outLeft_ [kMaxBlockSize]{};
    float outRight_[kMaxBlockSize]{};
    float expandedInput_[kMaxBlockSize * kSurroundCh]{};

    // DSP objects (pre-allocated, no heap in callback).
    Ambisonics       ambisonics_;
    BinauralRenderer renderer_;
    BRTContext       brtContext_;

    // Tracker
    OpenTrackUDP* tracker_{nullptr};
    uint32_t      lastSeenGeneration_{0};
    uint64_t      staleSamples_{0};
    Orientation   smoothOrientation_{};

    // Config set by open()
    int    inputChannels_{8};
    int    negotiatedBufferSize_{256};
    double sampleRate_{48000.0};
    bool   surround71Mode_{true};
    uint64_t lossTimeoutSamples_{24000};       // 500 ms @ 48 kHz
    uint64_t returnToNeutralSamples_{72000};   // 1500 ms @ 48 kHz

    std::atomic<bool>     running_{false};
    std::atomic<bool>     bypass_{false};
    std::atomic<float>    smoothingFactor_{0.0f};
    std::atomic<double>   lastCallbackMs_{0.0};
    std::atomic<uint64_t> dropoutCount_{0};
    Timer                 callbackTimer_;
    std::string           lastError_;
    ASIOBRTRuntimeStatus  brtStatus_;

    // ASIO requires a single global instance pointer for the static callbacks.
    // open() sets this; close() clears it. Not thread-safe across instances
    // (only one ASIOBackend may be active per process — ASIO limitation).
    static ASIOBackend* s_instance;
};

} // namespace sht
