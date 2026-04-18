#pragma once

#include "app/Config.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <thread>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// GlobalHotkeys
//
// Registers Ctrl+Fx hotkeys via Windows RegisterHotKey() on a dedicated
// Win32 message-loop thread.  Callbacks (std::function<void()>) are invoked
// on that thread — callers must marshal to the UI thread if needed
// (use QMetaObject::invokeMethod with Qt::QueuedConnection).
//
// On non-Windows platforms all methods are harmless no-ops.
// ─────────────────────────────────────────────────────────────────────────────
class GlobalHotkeys {
public:
    using Callback = std::function<void()>;

    GlobalHotkeys() = default;
    ~GlobalHotkeys();

    GlobalHotkeys(const GlobalHotkeys&)            = delete;
    GlobalHotkeys& operator=(const GlobalHotkeys&) = delete;

    // Set callbacks before calling start().  May be called from any thread.
    void setOnToggleProcessing(Callback cb) { onToggleProcessing_ = std::move(cb); }
    void setOnToggleTracking  (Callback cb) { onToggleTracking_   = std::move(cb); }
    void setOnZeroTracker     (Callback cb) { onZeroTracker_      = std::move(cb); }

    // Start the hotkey message loop in a background thread.
    // No-op if already running or if cfg.hotkeysEnabled is false.
    void start(const HotkeysConfig& cfg);

    // Stop the message loop and join the background thread.
    void stop();

    [[nodiscard]] bool isRunning() const noexcept {
        return running_.load(std::memory_order_acquire);
    }

private:
#ifdef _WIN32
    void messageLoop(HotkeysConfig cfg);
#endif

    std::thread           thread_;
    std::atomic<bool>     running_{false};
    std::atomic<uint32_t> threadId_{0};

    Callback onToggleProcessing_;
    Callback onToggleTracking_;
    Callback onZeroTracker_;
};

} // namespace sht
