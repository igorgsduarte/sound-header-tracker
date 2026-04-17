#pragma once

#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#endif

namespace sht {

// Initialises COM and owns the IMMDeviceEnumerator for the process lifetime.
// Must be initialised before DeviceManager::refresh() or AudioEngine::open().
class WASAPIContext {
public:
    WASAPIContext() = default;
    ~WASAPIContext();

    bool initialize();
    void terminate();

    [[nodiscard]] bool              isInitialized() const noexcept { return initialized_; }
    [[nodiscard]] const std::string& lastError()   const noexcept { return lastError_; }

#ifdef _WIN32
    [[nodiscard]] IMMDeviceEnumerator* enumerator() const noexcept { return enumerator_; }
#endif

private:
    bool initialized_{false};
    std::string lastError_;
#ifdef _WIN32
    IMMDeviceEnumerator* enumerator_{nullptr};
#endif
};

} // namespace sht
