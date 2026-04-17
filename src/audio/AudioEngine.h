#pragma once
#include "audio/Ambisonics.h"
#include "audio/BinauralRenderer.h"
#include "audio/DeviceManager.h"
#include "hrtf/HRTFLoader.h"
#include "tracking/OpenTrackUDP.h"
#include "util/Orientation.h"
#include "util/Timer.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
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
    // 7.1 surround loopback from "SHT Virtual Input" → B-format → binaural stereo (Games).
    Surround71Binaural,
    // Mono/stereo capture from a physical device → binaural stereo (Music).
    // Head-locked by default; attach a tracker to enable world-locked mode.
    StereoBinaural,
};

struct AudioConfig {
    double          sampleRate      = 48000.0;
    std::size_t     bufferSize      = 64;
    int             inputDevice     = -1;   // -1 = default
    int             outputDevice    = -1;
    int             inputChannels   = 8;
    int             outputChannels  = 2;
    std::string     hrtfPath;
    AudioEngineMode engineMode      = AudioEngineMode::Surround71Binaural;
    // When true, attempt WASAPI exclusive mode for the output device.
    bool            exclusiveOutput = false;
    // Tracker-loss detection: after this many ms of silence the engine begins
    // slewing the orientation back to (0,0,0).
    double          lossTimeoutMs       = 500.0;
    // Duration (ms) for the full return-to-centre slerp after loss is detected.
    double          returnToNeutralMs   = 1500.0;
};

// ─────────────────────────────────────────────────────────────────────────────
// Main real-time audio engine — WASAPI backend (Windows only).
//
// Audio thread rules (enforced):
//   - No dynamic memory allocation
//   - No mutex locks
//   - No blocking I/O
//
// Games mode: loopback-captures "SHT Virtual Input" (8ch WASAPI render endpoint),
// encodes to B-format Ambisonics, applies head rotation, binaural renders to
// the user-selected physical output device (headphones, BT, etc.).
//
// Music mode: loopback-captures "SHT Virtual Input" (stereo apps output to it),
// extracts FL/FR channels, zero-pads to 8ch, applies the same DSP chain.
// The user sets Chrome/Spotify/etc. to output to "SHT Virtual Input" in Windows
// Sound settings; SHT renders HRTF-processed stereo to the physical headset.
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
    }
    [[nodiscard]] bool isBypassed() const noexcept {
        return bypass_.load(std::memory_order_acquire);
    }

    // dm is used to resolve device indices to WASAPI endpoint IDs.
    bool open(const AudioConfig& cfg, const DeviceManager& dm);
    bool start();
    void stop();
    void close();

    [[nodiscard]] bool isRunning() const noexcept { return running_.load(); }

    // Diagnostics: last audio-thread processing duration (ms).
    [[nodiscard]] double lastCallbackMs() const noexcept {
        return lastCallbackMs_.load(std::memory_order_relaxed);
    }

    // Diagnostics: cumulative count of render-buffer underruns since start().
    [[nodiscard]] uint64_t dropoutCount() const noexcept {
        return dropoutCount_.load(std::memory_order_relaxed);
    }

private:
    void audioThread();
    void drainCapture();
    void processBlock(std::size_t frames, float* output);

#ifdef _WIN32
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

    // Tracking-loss slerp state (audio-thread only — no locking needed).
    OpenTrackUDP* tracker_{nullptr};
    uint32_t      lastSeenGeneration_{0};
    uint64_t      staleSamples_{0};
    Orientation   smoothOrientation_{};

    AudioEngineMode engineMode_{AudioEngineMode::Surround71Binaural};
    int             inputChannels_{8};
    int             captureChannels_{8}; // actual channel count in the WASAPI capture buffer
    double          sampleRate_{48000.0};
    uint64_t        lossTimeoutSamples_{24000};    // 500 ms @ 48 kHz
    uint64_t        returnToNeutralSamples_{72000}; // 1500 ms @ 48 kHz

    std::atomic<double>   lastCallbackMs_{0.0};
    std::atomic<uint64_t> dropoutCount_{0};
    Timer                 callbackTimer_;
};

} // namespace sht
