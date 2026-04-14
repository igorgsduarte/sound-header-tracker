#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace usa {

struct AudioDeviceInfo {
    int         index;
    std::string name;
    int         maxInputChannels;
    int         maxOutputChannels;
    double      defaultSampleRate;
    bool        supportsASIO;
    bool        supportsExclusive;
};

// ─────────────────────────────────────────────────────────────────────────────
// Lists and selects audio devices using PortAudio.
// ─────────────────────────────────────────────────────────────────────────────
class DeviceManager {
public:
    DeviceManager() = default;

    // Initialise PortAudio and enumerate devices.
    bool initialise();
    void terminate();

    // Return all devices.
    [[nodiscard]] const std::vector<AudioDeviceInfo>& devices() const noexcept { return devices_; }

    // Print device list to stdout.
    void printDevices() const;

    // Select input/output devices by index (-1 = default).
    void selectInput(int index)  noexcept { inputIndex_  = index; }
    void selectOutput(int index) noexcept { outputIndex_ = index; }

    [[nodiscard]] int inputIndex()  const noexcept { return inputIndex_;  }
    [[nodiscard]] int outputIndex() const noexcept { return outputIndex_; }

    // Validate that selected devices support requested channel counts.
    [[nodiscard]] bool validateSelection(int inChannels, int outChannels) const;

private:
    std::vector<AudioDeviceInfo> devices_;
    int inputIndex_  = -1;
    int outputIndex_ = -1;
};

} // namespace usa
