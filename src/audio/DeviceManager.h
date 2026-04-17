#pragma once
#include <string>
#include <cstdint>
#include <vector>

#ifdef _WIN32
#include <string>   // std::wstring
#endif

namespace sht {

// Audio driver backend for a device entry.
enum class DeviceBackend { WASAPI, ASIO };

struct AudioDeviceInfo {
    int         index;
    std::string name;
    int         maxInputChannels;
    int         maxOutputChannels;
    double      defaultSampleRate;
    bool        supportsASIO;
    bool        supportsExclusive;
    DeviceBackend backend = DeviceBackend::WASAPI;
#ifdef _WIN32
    std::wstring wasapiId;          // IMMDevice endpoint ID string (WASAPI only)
    bool         isRenderEndpoint;  // true = eRender, false = eCapture (WASAPI only)
#endif
    std::string  asioDriverName;    // ASIO driver registry name (ASIO only)
};

struct AudioStreamRequest {
    int    inputDevice = -1;
    int    outputDevice = -1;
    int    inputChannels = 8;
    int    outputChannels = 2;
    double sampleRate = 48000.0;
};

struct DeviceValidationIssue {
    std::string code;
    std::string summary;
    std::string detail;
    std::string remediation;
    bool        blocking = true;
};

struct DeviceValidationReport {
    int resolvedInputIndex = -1;
    int resolvedOutputIndex = -1;
    std::vector<DeviceValidationIssue> issues;

    [[nodiscard]] bool ok() const noexcept { return issues.empty(); }
};

// ─────────────────────────────────────────────────────────────────────────────
// Lists and selects audio devices — WASAPI and ASIO backends.
// Call refresh() to enumerate WASAPI endpoints, then refreshASIO() to append
// installed ASIO drivers. Both lists are merged into devices().
// ─────────────────────────────────────────────────────────────────────────────
class DeviceManager {
public:
    DeviceManager() = default;

    // Enumerate WASAPI endpoints. WASAPIContext must already be initialised.
    bool refresh();

    // Enumerate installed ASIO drivers and append them to the device list.
    // Returns number of ASIO drivers found (0 if none or non-Windows).
    // Indices are assigned continuing from where refresh() left off.
    int refreshASIO();

    // Return all devices (WASAPI + ASIO).
    [[nodiscard]] const std::vector<AudioDeviceInfo>& devices() const noexcept { return devices_; }

    // Print device list to stdout.
    void printDevices() const;

    // Select input/output devices by index (-1 = default).
    void selectInput(int index)  noexcept { inputIndex_  = index; }
    void selectOutput(int index) noexcept { outputIndex_ = index; }

    [[nodiscard]] int inputIndex()  const noexcept { return inputIndex_;  }
    [[nodiscard]] int outputIndex() const noexcept { return outputIndex_; }

    // Find the first device whose name contains the given pattern (case-insensitive).
    // Returns the device index, or -1 if not found.
    // When requireOutput is true only devices with maxOutputChannels > 0 are considered;
    // when requireInput is true only devices with maxInputChannels > 0 are considered.
    [[nodiscard]] int findByName(const std::string& pattern,
                                 bool requireInput  = false,
                                 bool requireOutput = false) const noexcept;

    // Return a pointer to the device with the given index, or nullptr
    // if no such device exists in the current enumeration.
    [[nodiscard]] const AudioDeviceInfo* findDevice(int index) const noexcept;

    // Validate that the selected input/output pair can open the requested stream.
    [[nodiscard]] DeviceValidationReport validateSelection(const AudioStreamRequest& request) const;

private:
    std::vector<AudioDeviceInfo> devices_;
    int inputIndex_  = -1;
    int outputIndex_ = -1;
};

} // namespace sht
