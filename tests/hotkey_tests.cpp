#include <cstdio>
#include <thread>
#include <chrono>

#include "app/GlobalHotkeys.h"
#include "app/Config.h"

using namespace sht;

static int gTestsPassed = 0;
static int gTestsFailed = 0;

#define EXPECT_TRUE(cond)                                                   \
    do {                                                                    \
        if (cond) {                                                         \
            ++gTestsPassed;                                                 \
        } else {                                                            \
            ++gTestsFailed;                                                 \
            std::fprintf(stderr, "FAIL  %s:%d  %s\n",                      \
                         __FILE__, __LINE__, #cond);                        \
        }                                                                   \
    } while (false)

static void test_hotkeys_config_defaults() {
    HotkeysConfig cfg;
    EXPECT_TRUE(cfg.hotkeysEnabled == true);
    EXPECT_TRUE(cfg.vkToggleProcessing == 0x78); // VK_F9
    EXPECT_TRUE(cfg.vkToggleTracking   == 0x79); // VK_F10
    EXPECT_TRUE(cfg.vkZeroTracker      == 0x7A); // VK_F11
}

static void test_hotkeys_disabled_config_does_not_start() {
    HotkeysConfig cfg;
    cfg.hotkeysEnabled = false;

    GlobalHotkeys hk;
    hk.start(cfg);
    // When disabled, start() must be a no-op — isRunning() stays false.
    EXPECT_TRUE(!hk.isRunning());
}

static void test_hotkeys_start_stop_lifecycle() {
    HotkeysConfig cfg;
    cfg.hotkeysEnabled = true;

    GlobalHotkeys hk;
    hk.start(cfg);

#ifdef _WIN32
    // On Windows the thread spins up and RegisterHotKey runs.
    // Give the message loop time to initialise.
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    EXPECT_TRUE(hk.isRunning());
    hk.stop();
    EXPECT_TRUE(!hk.isRunning());
#else
    // On non-Windows platforms, start() is a stub — always not-running.
    EXPECT_TRUE(!hk.isRunning());
#endif
}

static void test_hotkeys_double_stop_is_safe() {
    HotkeysConfig cfg;
    cfg.hotkeysEnabled = true;

    GlobalHotkeys hk;
    hk.start(cfg);
#ifdef _WIN32
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
#endif
    hk.stop();
    hk.stop(); // second stop must not crash or deadlock
    EXPECT_TRUE(!hk.isRunning());
}

static void test_hotkeys_restart_is_safe() {
    HotkeysConfig cfg;
    cfg.hotkeysEnabled = true;

    GlobalHotkeys hk;
    hk.start(cfg);
#ifdef _WIN32
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
#endif
    hk.stop();
    // Re-start after stop must succeed without crashing.
    hk.start(cfg);
#ifdef _WIN32
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_TRUE(hk.isRunning());
#endif
    hk.stop();
    EXPECT_TRUE(!hk.isRunning());
}

int main() {
    test_hotkeys_config_defaults();
    test_hotkeys_disabled_config_does_not_start();
    test_hotkeys_start_stop_lifecycle();
    test_hotkeys_double_stop_is_safe();
    test_hotkeys_restart_is_safe();

    std::fprintf(stdout,
                 "[hotkey_tests] passed=%d failed=%d\n",
                 gTestsPassed, gTestsFailed);
    return gTestsFailed == 0 ? 0 : 1;
}
