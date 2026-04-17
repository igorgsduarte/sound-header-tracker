#include "audio/DeviceManager.h"

#include <portaudio.h>
#ifdef _WIN32
#include <pa_win_wasapi.h>
#endif

#include <cstdio>
#include <cstring>
#include <utility>

namespace sht {

bool DeviceManager::refresh() {
    devices_.clear();
    const int numDevices = Pa_GetDeviceCount();
    if (numDevices < 0) {
        std::fprintf(stderr, "[DeviceManager] Pa_GetDeviceCount error: %s\n",
                     Pa_GetErrorText(static_cast<PaError>(numDevices)));
        return false;
    }

#ifdef _WIN32
    const PaHostApiIndex wasapiIdx = Pa_HostApiTypeIdToHostApiIndex(paWASAPI);
#endif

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
#ifdef _WIN32
        d.supportsExclusive   = (wasapiIdx >= 0 && info->hostApi == wasapiIdx);
#else
        d.supportsExclusive   = false;
#endif

        devices_.push_back(std::move(d));
    }
    return true;
}

int DeviceManager::findByName(const std::string& pattern,
                              bool requireInput,
                              bool requireOutput) const noexcept {
    // Lower-case the pattern once.
    std::string patLower = pattern;
    for (char& c : patLower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    for (const auto& d : devices_) {
        if (requireInput  && d.maxInputChannels  <= 0) continue;
        if (requireOutput && d.maxOutputChannels <= 0) continue;

        std::string nameLower = d.name;
        for (char& c : nameLower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

        if (nameLower.find(patLower) != std::string::npos)
            return d.index;
    }
    return -1;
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

DeviceValidationReport DeviceManager::validateSelection(const AudioStreamRequest& request) const {
    DeviceValidationReport report;

    const int inIdx = (request.inputDevice < 0) ? Pa_GetDefaultInputDevice() : request.inputDevice;
    const int outIdx = (request.outputDevice < 0) ? Pa_GetDefaultOutputDevice() : request.outputDevice;
    report.resolvedInputIndex = inIdx;
    report.resolvedOutputIndex = outIdx;

    auto findDevice = [&](int idx) -> const AudioDeviceInfo* {
        for (const auto& d : devices_) {
            if (d.index == idx) {
                return &d;
            }
        }
        return nullptr;
    };

    if (request.inputChannels <= 0) {
        report.issues.push_back({
            "devices.input-channel-count",
            "Input channel count must be greater than zero.",
            "Requested input channel count was " + std::to_string(request.inputChannels) + ".",
            "Set engine.audio.input_channels to a positive value supported by the active pipeline.",
            true,
        });
    }

    if (request.outputChannels <= 0) {
        report.issues.push_back({
            "devices.output-channel-count",
            "Output channel count must be greater than zero.",
            "Requested output channel count was " + std::to_string(request.outputChannels) + ".",
            "Set engine.audio.output_channels to a positive value supported by the active pipeline.",
            true,
        });
    }

    if (request.sampleRate <= 0.0) {
        report.issues.push_back({
            "devices.sample-rate",
            "Sample rate must be greater than zero before device validation can succeed.",
            "Requested sample rate was " + std::to_string(request.sampleRate) + ".",
            "Set engine.audio.sample_rate to a positive device-supported value.",
            true,
        });
        return report;
    }

    const auto* in = findDevice(inIdx);
    const auto* out = findDevice(outIdx);

    if (inIdx == paNoDevice) {
        report.issues.push_back({
            "devices.default-input-missing",
            "No default input device is available.",
            "The config requested the default input device, but PortAudio reported paNoDevice.",
            "Select a concrete input device index or install/enable a default capture device.",
            true,
        });
    }

    if (outIdx == paNoDevice) {
        report.issues.push_back({
            "devices.default-output-missing",
            "No default output device is available.",
            "The config requested the default output device, but PortAudio reported paNoDevice.",
            "Select a concrete output device index or install/enable a default playback device.",
            true,
        });
    }

    if (!in) {
        report.issues.push_back({
            "devices.input-not-found",
            "Selected input device could not be resolved.",
            "Input device index " + std::to_string(inIdx) + " is not part of the current PortAudio enumeration.",
            "Choose a listed device index or use -1 for the default input device.",
            true,
        });
    }

    if (!out) {
        report.issues.push_back({
            "devices.output-not-found",
            "Selected output device could not be resolved.",
            "Output device index " + std::to_string(outIdx) + " is not part of the current PortAudio enumeration.",
            "Choose a listed device index or use -1 for the default output device.",
            true,
        });
    }

    if (!in || !out) {
        return report;
    }

    if (in->maxInputChannels < request.inputChannels) {
        report.issues.push_back({
            "devices.input-channel-capacity",
            "Selected input device does not expose enough channels.",
            "Input device '" + in->name + "' provides " + std::to_string(in->maxInputChannels) +
                " channels, but the stream requires " + std::to_string(request.inputChannels) + ".",
            "Choose a multichannel capture device or reduce the requested input channel count.",
            true,
        });
    }

    if (out->maxOutputChannels < request.outputChannels) {
        report.issues.push_back({
            "devices.output-channel-capacity",
            "Selected output device does not expose enough channels.",
            "Output device '" + out->name + "' provides " + std::to_string(out->maxOutputChannels) +
                " channels, but the stream requires " + std::to_string(request.outputChannels) + ".",
            "Choose a stereo-capable output device or reduce the requested output channel count.",
            true,
        });
    }

    if (!report.ok()) {
        return report;
    }

    const PaDeviceInfo* inputInfo = Pa_GetDeviceInfo(inIdx);
    const PaDeviceInfo* outputInfo = Pa_GetDeviceInfo(outIdx);
    if (!inputInfo || !outputInfo) {
        report.issues.push_back({
            "devices.portaudio-info",
            "PortAudio could not resolve one of the selected devices.",
            "Pa_GetDeviceInfo returned null for the requested device pair.",
            "Refresh the device list and choose valid input/output indices.",
            true,
        });
        return report;
    }

    PaStreamParameters inParams{};
    inParams.device = inIdx;
    inParams.channelCount = request.inputChannels;
    inParams.sampleFormat = paFloat32;
    inParams.suggestedLatency = inputInfo->defaultLowInputLatency;

    PaStreamParameters outParams{};
    outParams.device = outIdx;
    outParams.channelCount = request.outputChannels;
    outParams.sampleFormat = paFloat32;
    outParams.suggestedLatency = outputInfo->defaultLowOutputLatency;

    const PaError formatStatus = Pa_IsFormatSupported(&inParams, &outParams, request.sampleRate);
    if (formatStatus != paFormatIsSupported) {
        report.issues.push_back({
            "devices.stream-format",
            "The selected input/output pair cannot open the requested stream format.",
            std::string("PortAudio reported: ") + Pa_GetErrorText(formatStatus),
            "Pick a different device pair or adjust sample_rate/channel counts so the stream format is supported.",
            true,
        });
    }

    return report;
}

const AudioDeviceInfo* DeviceManager::findDevice(int index) const noexcept {
    for (const auto& d : devices_) {
        if (d.index == index) return &d;
    }
    return nullptr;
}

} // namespace sht
