#include "audio/PortAudioContext.h"

#include <portaudio.h>

namespace usa {

PortAudioContext::~PortAudioContext() {
    terminate();
}

bool PortAudioContext::initialize() {
    if (initialized_) {
        return true;
    }

    const PaError err = Pa_Initialize();
    if (err != paNoError) {
        lastError_ = Pa_GetErrorText(err);
        return false;
    }

    initialized_ = true;
    lastError_.clear();
    return true;
}

void PortAudioContext::terminate() {
    if (!initialized_) {
        return;
    }

    Pa_Terminate();
    initialized_ = false;
}

} // namespace usa
