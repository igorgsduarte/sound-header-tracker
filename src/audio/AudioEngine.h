#pragma once
#include "audio/Ambisonics.h"
#include "audio/ASIOBackend.h"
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
#include <memory>
#include <string>
#include <thread>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#endif

namespace sht {

// Selects the audio processing path used by AudioEngine.
enum class AudioEngineMode {
    // 7.1 surround loopback → B-format → binaural stereo (Games).
    Surround71Binaural,
    // Mono/stereo capture → binaural stereo (Music).
    StereoBinaural,
};

// Selects the underlying audio driver backend.
enum class AudioBackend {
    // WASAPI (Windows Audio Session API) — default, no extra drivers required.
    // Output supports shared and exclusive modes. Input via WASAPI loopback.
    WASAPI,
    // ASIO (Steinberg Audio Stream Input/Output) — ultra-low latency.
    // Requires an ASIO driver (e.g. FlexASIO) installed on the system.
    // When selected, ASIOBackend handles both capture (loopback) and render.
    ASIO,
};

struct BRTRuntimeStatus {
    bool        available     = false;
    bool        active        = false;
    bool        sofaLoaded    = false;
    bool        usingFallback = false;
    std::string lastError;
};

struct AudioConfig {
    double          sampleRate      = 48000.0;
    std::size_t     bufferSize      = 256;
    int             inputDevice     = -1;   // -1 = default (WASAPI only)
    int             outputDevice    = -1;   // -1 = default (WASAPI only)
    int             inputChannels   = 8;
    int             outputChannels  = 2;
    std::string     hrtfPath;
    AudioEngineMode engineMode      = AudioEngineMode::Surround71Binaural;
    AudioBackend    backend         = AudioBackend::WASAPI;
    // ASIO driver name (used when backend == ASIO), e.g. "FlexASIO".
    std::string     asioDriverName;
    // WASAPI exclusive mode (backend == WASAPI only).
    // Default true: exclusive mode removes the endpoint from the Windows shared
    // mixer, preventing WASAPI loopback from capturing SHT's own output (feedback
    // loop). Falls back to shared mode automatically if the device rejects exclusive.
    bool            exclusiveOutput = true;
    // Tracker-loss detection: after this many ms of silence the engine begins
    // slewing the orientation back to (0,0,0).
    double          lossTimeoutMs       = 500.0;
    // Duration (ms) for the full return-to-centre slerp after loss is detected.
    double          returnToNeutralMs   = 1500.0;
    // IIR smoothing factor applied to each new tracker packet.
    // 0.0 = no smoothing (raw orientation); approaching 1.0 = maximum smoothing.
    float           smoothingFactor     = 0.0f;
    // BRT near-field effect: distance-based ILD compensation (~0.70 m source distance).
    // Default true; only effective when SHT_HAS_BRT is defined.
    bool            nearFieldEnabled    = true;
    // Head circumference (cm) for ITD Woodworth spherical-head model. Default 57 cm.
    // Converts to head radius m via: r = circumferenceCm / (200 * π).
    // Only effective when SHT_HAS_BRT is defined.
    float           headCircumferenceCm = 57.0f;
    // Enable ITD (Interaural Time Difference) simulation in the BRT renderer.
    // Default true. Disable to reduce CPU at the cost of localisation accuracy.
    // Only effective when SHT_HAS_BRT is defined.
    bool            itdEnabled = true;
    // Enable HRTF interpolation between measurement points in real time.
    // Default true (Alta Qualidade). Disable for lower CPU (Alta Performance).
    // Only effective when SHT_HAS_BRT is defined.
    bool            hrtfInterpolationEnabled = true;
};

// ─────────────────────────────────────────────────────────────────────────────
// Main real-time audio engine — supports WASAPI (default) and ASIO backends.
//
// Audio thread rules (enforced):
//   - No dynamic memory allocation
//   - No mutex locks
//   - No blocking I/O
//
// WASAPI mode:
//   Games/Music mode: loopback-captures system audio via WASAPI loopback,
//   encodes to B-format Ambisonics, applies head rotation, binaural renders
//   to the user-selected physical output device (headphones, BT, etc.).
//
// ASIO mode (AudioBackend::ASIO):
//   Delegates entirely to ASIOBackend. The ASIO bufferSwitch callback is the
//   hot-path instead of the WASAPI render thread. Requires an ASIO driver such
//   as FlexASIO to be installed. FlexASIO exposes WASAPI loopback as an ASIO
//   input channel, eliminating the need for a virtual audio device driver.
// ─────────────────────────────────────────────────────────────────────────────
class AudioEngine {
public:
    AudioEngine() = default;
    ~AudioEngine();

    // Must be called before open().
    void setHRTF(const HRTFLoader& loader);

    // Attach tracking (orientation is read lock-free in the audio thread).
    void setTracker(OpenTrackUDP* tracker) noexcept { tracker_ = tracker; }

    // Bypass: when true the audio thread copies capture to output unprocessed.
    // Safe to call from any thread — uses an atomic store.
    void setBypass(bool bypass) noexcept {
        bypass_.store(bypass, std::memory_order_release);
        if (asioBackend_) asioBackend_->setBypass(bypass);
    }
    [[nodiscard]] bool isBypassed() const noexcept {
        return bypass_.load(std::memory_order_acquire);
    }

    // Update the IIR smoothing factor without restarting the audio stream.
    // Thread-safe: uses atomic store with relaxed ordering.
    void setSmoothingFactor(float v) noexcept {
        smoothingFactor_.store(v, std::memory_order_relaxed);
        if (asioBackend_) asioBackend_->setSmoothingFactor(v);
    }

    // dm is used to resolve device indices to WASAPI endpoint IDs.
    // Ignored when cfg.backend == AudioBackend::ASIO (ASIO uses driver names).
    bool open(const AudioConfig& cfg, const DeviceManager& dm);
    bool start();
    void stop();
    void close();

    [[nodiscard]] bool isRunning() const noexcept { return running_.load(); }

    // Diagnostics: last audio-thread processing duration (ms).
    [[nodiscard]] double lastCallbackMs() const noexcept {
        if (activeBackend_ == AudioBackend::ASIO && asioBackend_)
            return asioBackend_->lastCallbackMs();
        return lastCallbackMs_.load(std::memory_order_relaxed);
    }

    // Diagnostics: cumulative count of render-buffer underruns since start().
    [[nodiscard]] uint64_t dropoutCount() const noexcept {
        if (activeBackend_ == AudioBackend::ASIO && asioBackend_)
            return asioBackend_->dropoutCount();
        return dropoutCount_.load(std::memory_order_relaxed);
    }

    // Active backend (set after open() succeeds).
    [[nodiscard]] AudioBackend activeBackend() const noexcept { return activeBackend_; }

    // Human-readable description of the last open() failure. Empty on success.
    [[nodiscard]] const std::string& lastError() const noexcept { return lastError_; }
    [[nodiscard]] const BRTRuntimeStatus& brtStatus() const noexcept { return brtStatus_; }

private:
    // WASAPI-specific helpers
    void audioThread();
    void drainCapture();
    void processBlock(std::size_t frames, float* output);

    AudioBackend activeBackend_{AudioBackend::WASAPI};

    // ── ASIO backend (heap-allocated on demand when cfg.backend == ASIO) ──────
    // Stored as unique_ptr to avoid placing the 256KB ASIO ring buffer on the
    // stack when AudioEngine is a value member of GameModePipeline / tests.
    std::unique_ptr<ASIOBackend> asioBackend_;

#ifdef _WIN32
    // ── WASAPI backend resources ───────────────────────────────────────────────
    IMMDevice*           captureDevice_{nullptr};
    IAudioClient*        captureClient_{nullptr};
    IAudioCaptureClient* captureReader_{nullptr};

    IMMDevice*           renderDevice_{nullptr};
    IAudioClient*        renderClient_{nullptr};
    IAudioRenderClient*  renderWriter_{nullptr};

    HANDLE renderEvent_{nullptr};
    bool   renderExclusive_{false};
    UINT32 renderBufferFrames_{0};
#endif

    std::thread       thread_;
    std::atomic<bool> running_{false};
    std::atomic<bool> bypass_{false};

    // Pre-allocated DSP objects (no heap allocation in audio thread)
    Ambisonics       ambisonics_;
    BinauralRenderer renderer_;
    BRTContext       brtContext_;  // BRT binaural engine (active when SHT_HAS_BRT defined)

    // Pre-allocated scratch buffers
    float bformat_[kAmbiChannels][kMaxBlockSize]{};
    float outLeft_ [kMaxBlockSize]{};
    float outRight_[kMaxBlockSize]{};
    // Always 8ch interleaved; used for both Surround71 (direct) and Stereo (zero-padded)
    float expandedInput_[kMaxBlockSize * kSurroundChannels]{};

    // Capture ring buffer: float32 8ch interleaved, written by drainCapture(),
    // consumed by processBlock(). Sized to hold ~170 ms of 8ch audio @ 48 kHz.
    static constexpr std::size_t kRingFrames = 8192;
    float captureRing_[kRingFrames * kSurroundChannels]{};
    std::size_t ringWriteFrame_{0};
    std::size_t ringReadFrame_{0};

    // Tracker and HRTF references (set before open())
    OpenTrackUDP*       tracker_{nullptr};
    const HRTFLoader*   hrtfLoader_{nullptr};  // cached for lazy ASIO backend init
    uint32_t      lastSeenGeneration_{0};
    uint64_t      staleSamples_{0};
    Orientation   smoothOrientation_{};

    AudioEngineMode engineMode_{AudioEngineMode::Surround71Binaural};
    int             inputChannels_{8};
    int             captureChannels_{8}; // actual channel count in the WASAPI capture buffer
    double          sampleRate_{48000.0};
    uint64_t        lossTimeoutSamples_{24000};    // 500 ms @ 48 kHz
    uint64_t        returnToNeutralSamples_{72000}; // 1500 ms @ 48 kHz

    std::atomic<float>    smoothingFactor_{0.0f};
    std::atomic<double>   lastCallbackMs_{0.0};
    std::atomic<uint64_t> dropoutCount_{0};
    Timer                 callbackTimer_;
    std::string           lastError_;  // set by open() on failure; cleared on success
    BRTRuntimeStatus      brtStatus_;
};

} // namespace sht
