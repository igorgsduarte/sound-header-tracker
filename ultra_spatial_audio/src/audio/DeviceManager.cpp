#include "audio/DeviceManager.h"
#include <portaudio.h>
#include <cstdio>
#include <cstring>

namespace usa {

bool DeviceManager::initialise() {
    PaError err = Pa_Initialize();
    if (err != paNoError) {
        std::fprintf(stderr, "[DeviceManager] Pa_Initialize failed: %s\n", Pa_GetErrorText(err));
        return false;
    }

    devices_.clear();
    int numDevices = Pa_GetDeviceCount();
    if (numDevices < 0) {
        std::fprintf(stderr, "[DeviceManager] Pa_GetDeviceCount error: %s\n",
                     Pa_GetErrorText(static_cast<PaError>(numDevices)));
        return false;
    }

    for (int i = 0; i < numDevices; ++i) {
        const PaDeviceInfo* info = Pa_GetDeviceInfo(i);
        if (!info) continue;

        AudioDeviceInfo d;
        d.index               = i;
        d.name                = info->name ? info->name : "(unknown)";
        d.maxInputChannels    = info->maxInputChannels;
        d.maxOutputChannels   = info->maxOutputChannels;
        d.defaultSampleRate   = info->defaultSampleRate;
        d.supportsASIO        = (d.name.find("ASIO") != std::string::npos);
        d.supportsExclusive   = false; // WASAPI exclusive set via flags

        devices_.push_back(std::move(d));
    }
    return true;
}

void DeviceManager::terminate() {
    Pa_Terminate();
}

void DeviceManager::printDevices() const {
    std::printf("%-4s %-6s %-6s  %s\n", "Idx", "In", "Out", "Name");
    std::printf("─────────────────────────────────────────────────\n");
    for (const auto& d : devices_) {
        std::printf("%-4d %-6d %-6d  %s%s\n",
                    d.index,
                    d.maxInputChannels,
                    d.maxOutputChannels,
                    d.name.c_str(),
                    d.supportsASIO ? " [ASIO]" : "");
    }
}

bool DeviceManager::validateSelection(int inChannels, int outChannels) const {
    // Resolve default indices
    int inIdx  = (inputIndex_  < 0) ? Pa_GetDefaultInputDevice()  : inputIndex_;
    int outIdx = (outputIndex_ < 0) ? Pa_GetDefaultOutputDevice() : outputIndex_;

    auto findDevice = [&](int idx) -> const AudioDeviceInfo* {
        for (const auto& d : devices_) if (d.index == idx) return &d;
        return nullptr;
    };

    const auto* in  = findDevice(inIdx);
    const auto* out = findDevice(outIdx);

    if (!in) {
        std::fprintf(stderr, "[DeviceManager] Input device %d not found\n", inIdx);
        return false;
    }
    if (!out) {
        std::fprintf(stderr, "[DeviceManager] Output device %d not found\n", outIdx);
        return false;
    }
    if (in->maxInputChannels < inChannels) {
        std::fprintf(stderr, "[DeviceManager] Input device supports only %d ch (need %d)\n",
                     in->maxInputChannels, inChannels);
        return false;
    }
    if (out->maxOutputChannels < outChannels) {
        std::fprintf(stderr, "[DeviceManager] Output device supports only %d ch (need %d)\n",
                     out->maxOutputChannels, outChannels);
        return false;
    }
    return true;
}

} // namespace usa
