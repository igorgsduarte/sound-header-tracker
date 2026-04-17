// WASAPIContext.cpp
#include "audio/WASAPIContext.h"

#include <cstdio>
#include <objbase.h>

namespace sht {

WASAPIContext::~WASAPIContext() {
    terminate();
}

bool WASAPIContext::initialize() {
    if (initialized_) return true;

#ifdef _WIN32
    const HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "CoInitializeEx failed: 0x%08X",
                      static_cast<unsigned>(hr));
        lastError_ = buf;
        return false;
    }

    HRESULT hr2 = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                   __uuidof(IMMDeviceEnumerator),
                                   reinterpret_cast<void**>(&enumerator_));
    if (FAILED(hr2)) {
        char buf[64];
        std::snprintf(buf, sizeof(buf),
                      "CoCreateInstance(MMDeviceEnumerator) failed: 0x%08X",
                      static_cast<unsigned>(hr2));
        lastError_ = buf;
        CoUninitialize();
        return false;
    }
#endif

    initialized_ = true;
    lastError_.clear();
    return true;
}

void WASAPIContext::terminate() {
    if (!initialized_) return;
#ifdef _WIN32
    if (enumerator_) {
        enumerator_->Release();
        enumerator_ = nullptr;
    }
    CoUninitialize();
#endif
    initialized_ = false;
}

} // namespace sht
