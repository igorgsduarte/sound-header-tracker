#include "audio/DeviceManager.h"
#include "audio/ASIOContext.h"

#include <cstdio>
#include <cstring>
#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <objbase.h>
#include <propidl.h>
#endif

namespace sht {

bool DeviceManager::refresh() {
    devices_.clear();

#ifdef _WIN32
    IMMDeviceEnumerator* enumerator = nullptr;
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                   __uuidof(IMMDeviceEnumerator),
                                   reinterpret_cast<void**>(&enumerator));
    if (FAILED(hr)) {
        std::fprintf(stderr, "[DeviceManager] CoCreateInstance failed: 0x%08X\n",
                     static_cast<unsigned>(hr));
        return false;
    }

    IMMDeviceCollection* collection = nullptr;
    hr = enumerator->EnumAudioEndpoints(eAll, DEVICE_STATE_ACTIVE, &collection);
    if (FAILED(hr)) {
        std::fprintf(stderr, "[DeviceManager] EnumAudioEndpoints failed: 0x%08X\n",
                     static_cast<unsigned>(hr));
        enumerator->Release();
        return false;
    }

    UINT count = 0;
    collection->GetCount(&count);

    for (UINT i = 0; i < count; ++i) {
        IMMDevice* device = nullptr;
        if (FAILED(collection->Item(i, &device))) continue;

        // Endpoint ID string
        LPWSTR idStr = nullptr;
        bool gotId = SUCCEEDED(device->GetId(&idStr));

        // Data flow (eRender / eCapture)
        IMMEndpoint* endpoint = nullptr;
        EDataFlow flow = eRender;
        if (SUCCEEDED(device->QueryInterface(__uuidof(IMMEndpoint),
                                              reinterpret_cast<void**>(&endpoint)))) {
            endpoint->GetDataFlow(&flow);
            endpoint->Release();
        }

        // Friendly name via property store
        std::string friendlyName = "(unknown)";
        IPropertyStore* props = nullptr;
        if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, &props))) {
            PROPVARIANT var;
            PropVariantInit(&var);
            if (SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &var)) &&
                var.vt == VT_LPWSTR && var.pwszVal) {
                const int len = WideCharToMultiByte(CP_UTF8, 0, var.pwszVal, -1,
                                                     nullptr, 0, nullptr, nullptr);
                if (len > 0) {
                    friendlyName.resize(static_cast<std::size_t>(len - 1));
                    WideCharToMultiByte(CP_UTF8, 0, var.pwszVal, -1,
                                        &friendlyName[0], len, nullptr, nullptr);
                }
            }
            PropVariantClear(&var);
            props->Release();
        }

        // Channel count and sample rate via IAudioClient::GetMixFormat
        int    channels   = (flow == eRender) ? 2 : 1;
        double sampleRate = 48000.0;
        IAudioClient* client = nullptr;
        if (SUCCEEDED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                                        reinterpret_cast<void**>(&client)))) {
            WAVEFORMATEX* mixFmt = nullptr;
            if (SUCCEEDED(client->GetMixFormat(&mixFmt)) && mixFmt) {
                channels   = mixFmt->nChannels;
                sampleRate = mixFmt->nSamplesPerSec;
                CoTaskMemFree(mixFmt);
            }
            client->Release();
        }

        AudioDeviceInfo d;
        d.index             = static_cast<int>(i);
        d.name              = friendlyName;
        d.defaultSampleRate = sampleRate;
        d.supportsASIO      = false;
        d.supportsExclusive = true;
        d.isRenderEndpoint  = (flow == eRender);
        if (d.isRenderEndpoint) {
            d.maxInputChannels  = 0;
            d.maxOutputChannels = channels;
        } else {
            d.maxInputChannels  = channels;
            d.maxOutputChannels = 0;
        }
        if (gotId && idStr) {
            d.wasapiId = idStr;
            CoTaskMemFree(idStr);
        }

        devices_.push_back(std::move(d));
        device->Release();
    }

    collection->Release();
    enumerator->Release();
    return true;

#else
    std::fprintf(stderr, "[DeviceManager] WASAPI not available on this platform\n");
    return false;
#endif
}

int DeviceManager::refreshASIO() {
    // Remove any previously enumerated ASIO entries (keep WASAPI entries).
    devices_.erase(
        std::remove_if(devices_.begin(), devices_.end(),
            [](const AudioDeviceInfo& d) { return d.backend == DeviceBackend::ASIO; }),
        devices_.end());

    ASIOContext ctx;
    const int found = ctx.enumerate();
    if (found == 0) return 0;

    // Start index after last WASAPI entry.
    int nextIdx = 0;
    for (const auto& d : devices_) nextIdx = (std::max)(nextIdx, d.index + 1);

    for (const auto& drv : ctx.drivers()) {
        AudioDeviceInfo d;
        d.index              = nextIdx++;
        d.name               = drv.name;
        d.backend            = DeviceBackend::ASIO;
        d.asioDriverName     = drv.name;
        d.supportsASIO       = true;
        d.supportsExclusive  = true;
        d.defaultSampleRate  = 48000.0;
        // ASIO drivers provide full-duplex — report 8ch in / 2ch out as
        // default; actual channel count is queried when the driver is opened.
        d.maxInputChannels   = 8;
        d.maxOutputChannels  = 2;
#ifdef _WIN32
        d.isRenderEndpoint   = false; // not applicable for ASIO
        d.wasapiId           = L"";   // not applicable
#endif
        devices_.push_back(std::move(d));
    }
    return found;
}

int DeviceManager::findByName(const std::string& pattern,
                               bool requireInput,
                               bool requireOutput) const noexcept {
    std::string patLower = pattern;
    for (char& c : patLower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    for (const auto& d : devices_) {
        if (requireInput  && d.maxInputChannels  <= 0) continue;
        if (requireOutput && d.maxOutputChannels <= 0) continue;

        std::string nameLower = d.name;
        for (char& c : nameLower)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

        if (nameLower.find(patLower) != std::string::npos)
            return d.index;
    }
    return -1;
}

void DeviceManager::printDevices() const {
    std::printf("%-4s %-6s %-5s %-5s  %s\n", "Idx", "Back", "In", "Out", "Name");
    std::printf("-----------------------------------------------------------\n");
    for (const auto& d : devices_) {
        const char* backend = (d.backend == DeviceBackend::ASIO) ? "ASIO" : "WAPI";
#ifdef _WIN32
        const char* flow = (d.backend == DeviceBackend::ASIO)
                             ? "ASIO"
                             : (d.isRenderEndpoint ? "OUT" : "IN");
#else
        const char* flow = backend;
#endif
        (void)flow;
        std::printf("%-4d %-6s %-5d %-5d  %s\n",
                    d.index, backend,
                    d.maxInputChannels, d.maxOutputChannels,
                    d.name.c_str());
    }
}

DeviceValidationReport DeviceManager::validateSelection(const AudioStreamRequest& request) const {
    DeviceValidationReport report;
    report.resolvedInputIndex  = request.inputDevice;
    report.resolvedOutputIndex = request.outputDevice;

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
            "Sample rate must be greater than zero.",
            "Requested sample rate was " + std::to_string(request.sampleRate) + ".",
            "Set engine.audio.sample_rate to a positive device-supported value.",
            true,
        });
        return report;
    }

    const AudioDeviceInfo* in  = (request.inputDevice  >= 0) ? findDevice(request.inputDevice)  : nullptr;
    const AudioDeviceInfo* out = (request.outputDevice >= 0) ? findDevice(request.outputDevice) : nullptr;

    if (request.inputDevice >= 0 && !in) {
        report.issues.push_back({
            "devices.input-not-found",
            "Selected input device could not be resolved.",
            "Input device index " + std::to_string(request.inputDevice) +
                " is not part of the current WASAPI enumeration.",
            "Choose a listed device index or use -1 for the default input device.",
            true,
        });
    }

    if (request.outputDevice >= 0 && !out) {
        report.issues.push_back({
            "devices.output-not-found",
            "Selected output device could not be resolved.",
            "Output device index " + std::to_string(request.outputDevice) +
                " is not part of the current WASAPI enumeration.",
            "Choose a listed device index or use -1 for the default output device.",
            true,
        });
    }

    if (!report.ok()) return report;

    if (in) {
#ifdef _WIN32
        const int effectiveCh = in->isRenderEndpoint ? in->maxOutputChannels : in->maxInputChannels;
#else
        const int effectiveCh = in->maxInputChannels;
#endif
        if (effectiveCh < request.inputChannels) {
            report.issues.push_back({
                "devices.input-channel-capacity",
                "Selected input device does not expose enough channels.",
                "Input device '" + in->name + "' provides " + std::to_string(effectiveCh) +
                    " channels, but the stream requires " + std::to_string(request.inputChannels) + ".",
                "Choose a multichannel capture device or reduce the requested input channel count.",
                true,
            });
        }
    }

    if (out && out->maxOutputChannels < request.outputChannels) {
        report.issues.push_back({
            "devices.output-channel-capacity",
            "Selected output device does not expose enough channels.",
            "Output device '" + out->name + "' provides " + std::to_string(out->maxOutputChannels) +
                " channels, but the stream requires " + std::to_string(request.outputChannels) + ".",
            "Choose a stereo-capable output device or reduce the requested output channel count.",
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
