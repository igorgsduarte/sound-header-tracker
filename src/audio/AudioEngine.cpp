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
    if (cfg.inputChannels != static_cast<int>(kSurroundChannels)) {
        std::fprintf(stderr, "[AudioEngine] Unsupported input channel count: %d (expected %zu)\n",
                     cfg.inputChannels, kSurroundChannels);
        return false;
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
    std::fprintf(stderr, "[AudioEngine] Stream opened  sr=%.0f  buf=%zu\n",
                 cfg.sampleRate, cfg.bufferSize);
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

    // 2. Encode 7.1 → B-format and rotate by listener orientation
    ambisonics_.process(input, static_cast<std::size_t>(frames), orientation, bformat_);

    // 3. Binaural rendering: B-format → stereo
    renderer_.process(bformat_, static_cast<std::size_t>(frames), outLeft_, outRight_);

    // 4. Write interleaved stereo output
    for (unsigned long i = 0; i < frames; ++i) {
        output[i * 2 + 0] = outLeft_[i];
        output[i * 2 + 1] = outRight_[i];
    }

    // Diagnostics
    lastCallbackMs_.store(callbackTimer_.elapsedMs(), std::memory_order_relaxed);

    return paContinue;
}

} // namespace usa
