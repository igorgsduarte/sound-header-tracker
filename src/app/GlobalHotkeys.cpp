#include "app/GlobalHotkeys.h"

#include <cstdio>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace sht {

// ─── Hotkey IDs (thread-local, only meaningful within the message loop) ───────
static constexpr int kIdToggleProcessing = 1;
static constexpr int kIdToggleTracking   = 2;
static constexpr int kIdZeroTracker      = 3;

// ─────────────────────────────────────────────────────────────────────────────

GlobalHotkeys::~GlobalHotkeys() {
    stop();
}

void GlobalHotkeys::start(const HotkeysConfig& cfg) {
    if (running_.load(std::memory_order_acquire)) return;
    if (!cfg.hotkeysEnabled) return;

    running_.store(true, std::memory_order_release);
#ifdef _WIN32
    thread_ = std::thread([this, cfg] { messageLoop(cfg); });
#endif
}

void GlobalHotkeys::stop() {
    if (!running_.exchange(false, std::memory_order_acq_rel)) return;
#ifdef _WIN32
    // Post WM_QUIT if the thread has already stored its ID.
    // If not (very tight race), the 50 ms MsgWaitForMultipleObjectsEx
    // timeout will cause the thread to observe running_=false and exit.
    const DWORD tid = static_cast<DWORD>(threadId_.load(std::memory_order_acquire));
    if (tid != 0) PostThreadMessageW(tid, WM_QUIT, 0, 0);
    if (thread_.joinable()) thread_.join();
    threadId_.store(0, std::memory_order_release);
#endif
}

// ─── Win32 message loop ───────────────────────────────────────────────────────
#ifdef _WIN32
void GlobalHotkeys::messageLoop(HotkeysConfig cfg) {
    threadId_.store(static_cast<uint32_t>(GetCurrentThreadId()),
                    std::memory_order_release);

    // PeekMessage forces creation of the thread message queue so that
    // PostThreadMessageW from another thread cannot race before the queue exists.
    MSG msg{};
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);

    const UINT mod = MOD_CONTROL | MOD_NOREPEAT;

    auto tryRegister = [&](int id, int vk) {
        if (vk == 0) return;
        if (!RegisterHotKey(nullptr, id, mod, static_cast<UINT>(vk)))
            std::fprintf(stderr, "[GlobalHotkeys] RegisterHotKey id=%d vk=0x%02X failed (err=%lu)\n",
                         id, vk, GetLastError());
    };

    tryRegister(kIdToggleProcessing, cfg.vkToggleProcessing);
    tryRegister(kIdToggleTracking,   cfg.vkToggleTracking);
    tryRegister(kIdZeroTracker,      cfg.vkZeroTracker);

    while (running_.load(std::memory_order_acquire)) {
        // Use a 50 ms timeout so we notice running_=false even if WM_QUIT
        // was missed due to a tight stop() race.
        const DWORD rc = MsgWaitForMultipleObjectsEx(0, nullptr, 50,
                                                     QS_ALLPOSTMESSAGE, 0);
        if (rc == WAIT_TIMEOUT) continue;

        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) goto done;
            if (msg.message == WM_HOTKEY) {
                switch (static_cast<int>(msg.wParam)) {
                case kIdToggleProcessing:
                    if (onToggleProcessing_) onToggleProcessing_();
                    break;
                case kIdToggleTracking:
                    if (onToggleTracking_) onToggleTracking_();
                    break;
                case kIdZeroTracker:
                    if (onZeroTracker_) onZeroTracker_();
                    break;
                }
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
done:
    UnregisterHotKey(nullptr, kIdToggleProcessing);
    UnregisterHotKey(nullptr, kIdToggleTracking);
    UnregisterHotKey(nullptr, kIdZeroTracker);
}
#endif

} // namespace sht
