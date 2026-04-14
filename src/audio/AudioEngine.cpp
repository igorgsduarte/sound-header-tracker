#include "audio/AudioEngine.h"
#include <cstring>
#include <cstdio>

namespace usa {

AudioEngine::~AudioEngine() {
    stop();
    close();
}

void AudioEngine::setHRTF(const HRTFLoader& loader) {
    renderer_.setHRTF(loader);
}

bool AudioEngine::open(const AudioConfig& cfg) {
    if (cfg.sampleRate <= 0.0) {
        std::fprintf(stderr, "[AudioEngine] Invalid sample rate: %.3f\n", cfg.sampleRate);
        return false;
    }
    if (cfg.bufferSize == 0 || cfg.bufferSize > kMaxBlockSize) {
        std::fprintf(stderr, "[AudioEngine] Invalid buffer size: %zu (supported 1..%zu)\n",
                     cfg.bufferSize, kMaxBlockSize);
        return false;
    }
    if (cfg.engineMode == AudioEngineMode::Surround71Binaural) {
        if (cfg.inputChannels != static_cast<int>(kSurroundChannels)) {
            std::fprintf(stderr,
                         "[AudioEngine] Surround71Binaural requires %zu input channels, got %d\n",
                         kSurroundChannels, cfg.inputChannels);
            return false;
        }
    } else if (cfg.engineMode == AudioEngineMode::StereoBinaural) {
        if (cfg.inputChannels != 2) {
            std::fprintf(stderr,
                         "[AudioEngine] StereoBinaural requires 2 input channels, got %d\n",
                         cfg.inputChannels);
            return false;
        }
    }
    if (cfg.outputChannels != 2) {
        std::fprintf(stderr, "[AudioEngine] Unsupported output channel count: %d (expected 2)\n",
                     cfg.outputChannels);
        return false;
    }

    PaStreamParameters inParams{};
    inParams.device           = (cfg.inputDevice < 0)
                                    ? Pa_GetDefaultInputDevice()
                                    : cfg.inputDevice;
    inParams.channelCount     = cfg.inputChannels;
    inParams.sampleFormat     = paFloat32;
    inParams.suggestedLatency = Pa_GetDeviceInfo(inParams.device)
                                    ? Pa_GetDeviceInfo(inParams.device)->defaultLowInputLatency
                                    : 0.005;

    PaStreamParameters outParams{};
    outParams.device          = (cfg.outputDevice < 0)
                                    ? Pa_GetDefaultOutputDevice()
                                    : cfg.outputDevice;
    outParams.channelCount    = cfg.outputChannels;
    outParams.sampleFormat    = paFloat32;
    outParams.suggestedLatency = Pa_GetDeviceInfo(outParams.device)
                                     ? Pa_GetDeviceInfo(outParams.device)->defaultLowOutputLatency
                                     : 0.005;

    PaError err = Pa_OpenStream(
        &stream_,
        &inParams,
        &outParams,
        cfg.sampleRate,
        static_cast<unsigned long>(cfg.bufferSize),
        paClipOff,
        &AudioEngine::paCallback,
        this);

    if (err != paNoError) {
        std::fprintf(stderr, "[AudioEngine] Pa_OpenStream failed: %s\n",
                     Pa_GetErrorText(err));
        stream_ = nullptr;
        return false;
    }
    engineMode_ = cfg.engineMode;
    std::fprintf(stderr, "[AudioEngine] Stream opened  sr=%.0f  buf=%zu  mode=%s\n",
                 cfg.sampleRate, cfg.bufferSize,
                 cfg.engineMode == AudioEngineMode::StereoBinaural ? "stereo-binaural" : "surround71-binaural");
    return true;
}

bool AudioEngine::start() {
    if (!stream_) return false;
    PaError err = Pa_StartStream(stream_);
    if (err != paNoError) {
        std::fprintf(stderr, "[AudioEngine] Pa_StartStream failed: %s\n", Pa_GetErrorText(err));
        return false;
    }
    running_.store(true, std::memory_order_release);
    std::fprintf(stderr, "[AudioEngine] Stream started\n");
    return true;
}

void AudioEngine::stop() {
    if (!stream_) return;
    running_.store(false, std::memory_order_release);
    Pa_StopStream(stream_);
}

void AudioEngine::close() {
    if (!stream_) return;
    Pa_CloseStream(stream_);
    stream_ = nullptr;
}

// ─────────────────────────────────────────────────────────────────────────────
// PortAudio callback trampoline
// ─────────────────────────────────────────────────────────────────────────────
int AudioEngine::paCallback(const void* inputBuffer, void* outputBuffer,
                             unsigned long framesPerBuffer,
                             const PaStreamCallbackTimeInfo* /*timeInfo*/,
                             PaStreamCallbackFlags /*statusFlags*/,
                             void* userData) {
    auto* engine = static_cast<AudioEngine*>(userData);
    return engine->onAudio(static_cast<const float*>(inputBuffer),
                            static_cast<float*>(outputBuffer),
                            framesPerBuffer);
}

// ─────────────────────────────────────────────────────────────────────────────
// Real-time callback — NO allocation, NO locking, NO blocking
// ─────────────────────────────────────────────────────────────────────────────
int AudioEngine::onAudio(const float* input, float* output, unsigned long frames) {
    if (!output) {
        return paAbort;
    }

    if (frames > kMaxBlockSize) {
        std::memset(output, 0, frames * 2 * sizeof(float));
        return paAbort;
    }

    if (!input) {
        std::memset(output, 0, frames * 2 * sizeof(float));
        return paContinue;
    }

    callbackTimer_.reset();

    // Bypass: pass input directly to output without any DSP processing.
    if (bypass_.load(std::memory_order_acquire)) {
        if (engineMode_ == AudioEngineMode::StereoBinaural) {
            // Input is already stereo — copy straight through.
            std::memcpy(output, input, frames * 2 * sizeof(float));
        } else {
            // For surround input, output the front-left / front-right pair (ch0+ch1).
            for (unsigned long i = 0; i < frames; ++i) {
                output[i * 2 + 0] = input[i * kSurroundChannels + 0];
                output[i * 2 + 1] = input[i * kSurroundChannels + 1];
            }
        }
        lastCallbackMs_.store(callbackTimer_.elapsedMs(), std::memory_order_relaxed);
        return paContinue;
    }

    // 1. Read latest predicted orientation (lock-free atomic read)
    Orientation orientation;
    if (tracker_) {
        Orientation measured = tracker_->getOrientation();
        if (predictor_) {
            orientation = predictor_->update(measured);
        } else {
            orientation = measured;
        }
    }
    // StereoBinaural without an attached tracker uses identity orientation (head-locked).

    // 2. Prepare the input buffer passed to Ambisonics
    const float* processInput = input;
    if (engineMode_ == AudioEngineMode::StereoBinaural) {
        // Zero-pad stereo to 8-channel interleaved: ch0=FrontLeft, ch1=FrontRight, rest=0.
        for (unsigned long i = 0; i < frames; ++i) {
            expandedInput_[i * kSurroundChannels + 0] = input[i * 2 + 0];
            expandedInput_[i * kSurroundChannels + 1] = input[i * 2 + 1];
            for (std::size_t ch = 2; ch < kSurroundChannels; ++ch)
                expandedInput_[i * kSurroundChannels + ch] = 0.0f;
        }
        processInput = expandedInput_;
    }

    // 3. Encode → B-format and rotate by listener orientation
    ambisonics_.process(processInput, static_cast<std::size_t>(frames), orientation, bformat_);

    // 4. Binaural rendering: B-format → stereo
    renderer_.process(bformat_, static_cast<std::size_t>(frames), outLeft_, outRight_);

    // 5. Write interleaved stereo output
    for (unsigned long i = 0; i < frames; ++i) {
        output[i * 2 + 0] = outLeft_[i];
        output[i * 2 + 1] = outRight_[i];
    }

    // Diagnostics
    lastCallbackMs_.store(callbackTimer_.elapsedMs(), std::memory_order_relaxed);

    return paContinue;
}

} // namespace usa
