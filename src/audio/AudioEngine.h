#pragma once
#include "audio/Ambisonics.h"
#include "audio/BinauralRenderer.h"
#include "audio/DeviceManager.h"
#include "hrtf/HRTFLoader.h"
#include "tracking/OpenTrackUDP.h"
#include "util/Orientation.h"
#include "util/Timer.h"

#include <portaudio.h>
#ifdef _WIN32
#include <pa_win_wasapi.h>
#endif
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace sht {

// Selects the audio processing path used by AudioEngine.
enum class AudioEngineMode {
    // 7.1 surround input → B-format Ambisonics → binaural stereo (Games).
    Surround71Binaural,
    // Mono/stereo input → zero-padded Ambisonics → binaural stereo (Music).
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
    // When true, the output device is opened in WASAPI exclusive mode on Windows.
    // This prevents Windows from routing any other audio to the headphones,
    // ensuring they receive only the spatially processed output from this app.
    bool            exclusiveOutput = false;
    // Tracker-loss detection: after this many ms of silence the engine begins
    // slewing the orientation back to (0,0,0).
    double          lossTimeoutMs       = 500.0;
    // Duration (ms) for the full return-to-centre slerp after loss is detected.
    double          returnToNeutralMs   = 1500.0;
};

// ─────────────────────────────────────────────────────────────────────────────
// Main real-time audio engine.
//
// Callback rules (enforced):
//   - No dynamic memory allocation
//   - No mutex locks
//   - No blocking I/O
//
// Reads the latest orientation from the attached tracker (lock-free atomic read),
// encodes + rotates the 7.1 B-format field, applies binaural rendering,
// and writes stereo output.
// ─────────────────────────────────────────────────────────────────────────────
class AudioEngine {
public:
    AudioEngine() = default;
    ~AudioEngine();

    // Must be called before open().
    void setHRTF(const HRTFLoader& loader);

    // Attach tracking (orientation is read from here in the callback).
    void setTracker(OpenTrackUDP* tracker) noexcept { tracker_ = tracker; }

    // Bypass: when true the callback copies input to output unprocessed.
    // Safe to call from any thread — uses an atomic store.
    void setBypass(bool bypass) noexcept {
        bypass_.store(bypass, std::memory_order_release);
    }
    [[nodiscard]] bool isBypassed() const noexcept {
        return bypass_.load(std::memory_order_acquire);
    }

    bool open(const AudioConfig& cfg);
    bool start();
    void stop();
    void close();

    [[nodiscard]] bool isRunning() const noexcept { return running_.load(); }

    // Diagnostics: last callback duration (ms).
    [[nodiscard]] double lastCallbackMs() const noexcept {
        return lastCallbackMs_.load(std::memory_order_relaxed);
    }

    // Diagnostics: cumulative count of output-underflow callbacks since start().
    [[nodiscard]] uint64_t dropoutCount() const noexcept {
        return dropoutCount_.load(std::memory_order_relaxed);
    }

private:
    // PortAudio static callback trampoline.
    static int paCallback(const void* inputBuffer, void* outputBuffer,
                          unsigned long framesPerBuffer,
                          const PaStreamCallbackTimeInfo* timeInfo,
                          PaStreamCallbackFlags statusFlags,
                          void* userData);

    int onAudio(const float* input, float* output, unsigned long frames,
                PaStreamCallbackFlags statusFlags);

    PaStream*       stream_{nullptr};
    OpenTrackUDP*   tracker_{nullptr};
    std::atomic<bool> running_{false};
    std::atomic<bool> bypass_{false};

    // Output stream parameters stored as a member so that any
    // hostApiSpecificStreamInfo pointer remains valid until Pa_CloseStream.
    PaStreamParameters outParams_{};
#ifdef _WIN32
    PaWasapiStreamInfo wasapiOutInfo_{};
#endif

    // Pre-allocated DSP objects (no allocation in callback)
    Ambisonics      ambisonics_;
    BinauralRenderer renderer_;

    // Pre-allocated scratch buffers
    float bformat_[kAmbiChannels][kMaxBlockSize]{};
    float outLeft_ [kMaxBlockSize]{};
    float outRight_[kMaxBlockSize]{};
    // Expansion buffer for StereoBinaural mode: mono/stereo input zero-padded to 7.1
    float expandedInput_[kMaxBlockSize * kSurroundChannels]{};

    // Tracking-loss slerp state (all RT-safe: only accessed from the audio callback).
    // Smooth return to (0,0,0) after the tracker has been silent for lossTimeoutMs_.
    uint32_t    lastSeenGeneration_{0};   // last OpenTrack generation counter seen
    uint64_t    staleSamples_{0};         // samples elapsed with no new packet
    Orientation smoothOrientation_{};     // current lerp target (decays toward identity)

    std::atomic<double>   lastCallbackMs_{0.0};
    std::atomic<uint64_t> dropoutCount_{0};
    Timer                 callbackTimer_;
    AudioEngineMode       engineMode_{AudioEngineMode::Surround71Binaural};
    int                   inputChannels_{2};
    double                sampleRate_{48000.0};
    // Tracker-loss detection thresholds (samples).
    // Default: 500 ms timeout → 1500 ms return-to-neutral at 48 kHz.
    uint64_t              lossTimeoutSamples_{24000};    // 500 ms @ 48 kHz
    uint64_t              returnToNeutralSamples_{72000};// 1500 ms @ 48 kHz
};

} // namespace sht
