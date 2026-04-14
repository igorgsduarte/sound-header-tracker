#pragma once
#include "audio/Ambisonics.h"
#include "audio/BinauralRenderer.h"
#include "audio/DeviceManager.h"
#include "hrtf/HRTFLoader.h"
#include "tracking/OpenTrackUDP.h"
#include "tracking/MotionPredictor.h"
#include "util/Timer.h"

#include <portaudio.h>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace usa {

// Selects the audio processing path used by AudioEngine.
enum class AudioEngineMode {
    // 7.1 surround input → B-format Ambisonics → binaural stereo (Games).
    Surround71Binaural,
    // Stereo input → zero-padded Ambisonics → binaural stereo (Music).
    // Head-locked by default; attach a tracker to enable world-locked mode.
    StereoBinaural,
};

struct AudioConfig {
    double          sampleRate    = 48000.0;
    std::size_t     bufferSize    = 64;
    int             inputDevice   = -1;   // -1 = default
    int             outputDevice  = -1;
    int             inputChannels = 8;
    int             outputChannels = 2;
    std::string     hrtfPath;
    AudioEngineMode engineMode    = AudioEngineMode::Surround71Binaural;
};

// ─────────────────────────────────────────────────────────────────────────────
// Main real-time audio engine.
//
// Callback rules (enforced):
//   - No dynamic memory allocation
//   - No mutex locks
//   - No blocking I/O
//
// Reads the latest predicted orientation from a shared atomic structure,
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
    void setTracker(OpenTrackUDP* tracker)         noexcept { tracker_  = tracker;  }
    void setPredictor(MotionPredictor* predictor)  noexcept { predictor_ = predictor; }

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

private:
    // PortAudio static callback trampoline.
    static int paCallback(const void* inputBuffer, void* outputBuffer,
                          unsigned long framesPerBuffer,
                          const PaStreamCallbackTimeInfo* timeInfo,
                          PaStreamCallbackFlags statusFlags,
                          void* userData);

    int onAudio(const float* input, float* output, unsigned long frames);

    PaStream*       stream_{nullptr};
    OpenTrackUDP*   tracker_{nullptr};
    MotionPredictor* predictor_{nullptr};
    std::atomic<bool> running_{false};
    std::atomic<bool> bypass_{false};

    // Pre-allocated DSP objects (no allocation in callback)
    Ambisonics      ambisonics_;
    BinauralRenderer renderer_;

    // Pre-allocated scratch buffers
    float bformat_[kAmbiChannels][kMaxBlockSize]{};
    float outLeft_ [kMaxBlockSize]{};
    float outRight_[kMaxBlockSize]{};
    // Expansion buffer for StereoBinaural mode: stereo input zero-padded to 7.1
    float expandedInput_[kMaxBlockSize * kSurroundChannels]{};

    std::atomic<double> lastCallbackMs_{0.0};
    Timer               callbackTimer_;
    AudioEngineMode     engineMode_{AudioEngineMode::Surround71Binaural};
};

} // namespace usa
