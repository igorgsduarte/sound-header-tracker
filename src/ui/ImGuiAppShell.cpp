// ─────────────────────────────────────────────────────────────────────────────
// ImGuiAppShell.cpp
//
// Win32 + OpenGL3 host for Dear ImGui.
// This translation unit is compiled only on Windows (see CMakeLists.txt).
// ─────────────────────────────────────────────────────────────────────────────

#include "ui/ImGuiAppShell.h"

#include "app/Config.h"
#include "app/Validation.h"
#include "app/OperatingMode.h"
#include "ui/AppController.h"
#include "ui/AppStateMachine.h"
#include "ui/SplashPresenter.h"
#include "ui/DashboardPresenter.h"
#include "ui/SettingsPresenter.h"
#include "ui/TrackingConfigPresenter.h"
#include "ui/SetupWizardPresenter.h"

// Design system
#include "ui/design/Theme.h"
#include "ui/design/DesignSystem.h"

// Screens
#include "ui/screens/SplashScreen.h"
#include "ui/screens/DashboardScreen.h"
#include "ui/screens/AdvancedSettingsScreen.h"
#include "ui/screens/DiagnosticsScreen.h"
#include "ui/screens/SetupWizardScreen.h"
#include "ui/screens/SafeModeScreen.h"
#include "ui/screens/NavigationBar.h"

// ImGui
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_opengl3.h"
#include "implot.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <GL/gl.h>

#include <algorithm>
#include <deque>
#include <memory>
#include <string>
#include <vector>

// Forward declaration required by imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace sht {

namespace {

// ── OpenGL context helpers ────────────────────────────────────────────────────

struct GLContext {
    HWND  hwnd  = nullptr;
    HDC   hdc   = nullptr;
    HGLRC hglrc = nullptr;
};

bool createOpenGLContext(HWND hwnd, GLContext& ctx) {
    ctx.hwnd = hwnd;
    ctx.hdc  = GetDC(hwnd);
    if (!ctx.hdc) return false;

    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize        = sizeof(pfd);
    pfd.nVersion     = 1;
    pfd.dwFlags      = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType   = PFD_TYPE_RGBA;
    pfd.cColorBits   = 32;
    pfd.cDepthBits   = 24;
    pfd.cStencilBits = 8;
    pfd.iLayerType   = PFD_MAIN_PLANE;

    const int fmt = ChoosePixelFormat(ctx.hdc, &pfd);
    if (!fmt || !SetPixelFormat(ctx.hdc, fmt, &pfd)) return false;

    ctx.hglrc = wglCreateContext(ctx.hdc);
    if (!ctx.hglrc) return false;

    return wglMakeCurrent(ctx.hdc, ctx.hglrc) != FALSE;
}

void destroyOpenGLContext(GLContext& ctx) {
    if (ctx.hglrc) {
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(ctx.hglrc);
        ctx.hglrc = nullptr;
    }
    if (ctx.hdc && ctx.hwnd) {
        ReleaseDC(ctx.hwnd, ctx.hdc);
        ctx.hdc = nullptr;
    }
}

// ── Win32 window procedure ────────────────────────────────────────────────────

static bool g_wantQuit = false;

LRESULT CALLBACK AppWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam))
        return TRUE;

    switch (msg) {
        case WM_DESTROY:
            g_wantQuit = true;
            PostQuitMessage(0);
            return 0;
        case WM_CLOSE:
            g_wantQuit = true;
            DestroyWindow(hwnd);
            return 0;
        default:
            break;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// ── Log helper ────────────────────────────────────────────────────────────────

constexpr std::size_t kMaxLogLines = 200;

void appendLog(std::deque<std::string>& log, std::string line) {
    log.emplace_back(std::move(line));
    if (log.size() > kMaxLogLines)
        log.pop_front();
}

} // namespace

// ─────────────────────────────────────────────────────────────────────────────
// runImGuiAppShell
// ─────────────────────────────────────────────────────────────────────────────

int runImGuiAppShell(AppConfig config, std::string configPath,
                     ValidationReport startupReport) {
    using namespace ds;

    // ── Register window class ─────────────────────────────────────────────────
    const HINSTANCE hInst = GetModuleHandleA(nullptr);
    WNDCLASSEXA wc        = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_OWNDC;
    wc.lpfnWndProc   = AppWndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorA(nullptr, IDC_ARROW);
    wc.hIcon         = LoadIconA(nullptr, IDI_APPLICATION);
    wc.lpszClassName = "SHT_ImGuiWnd";
    RegisterClassExA(&wc);

    // ── Create fixed-size window ──────────────────────────────────────────────
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;

    // Calculate window rect from desired client area
    RECT rc = { 0, 0, static_cast<LONG>(kWindowWidth), static_cast<LONG>(kWindowHeight) };
    AdjustWindowRect(&rc, style, FALSE);
    const int winW = rc.right  - rc.left;
    const int winH = rc.bottom - rc.top;

    // Center on primary monitor
    const int screenW = GetSystemMetrics(SM_CXSCREEN);
    const int screenH = GetSystemMetrics(SM_CYSCREEN);
    const int posX    = (screenW - winW) / 2;
    const int posY    = (screenH - winH) / 2;

    HWND hwnd = CreateWindowExA(
        0, "SHT_ImGuiWnd", "Sound Head Tracker",
        style, posX, posY, winW, winH,
        nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;

    // ── OpenGL context ────────────────────────────────────────────────────────
    GLContext glCtx;
    if (!createOpenGLContext(hwnd, glCtx)) {
        DestroyWindow(hwnd);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    // ── ImGui init ────────────────────────────────────────────────────────────
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;   // No imgui.ini saved to disk
    io.LogFilename = nullptr;

    applyTheme();

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplOpenGL3_Init("#version 130");

    // ── App layer ─────────────────────────────────────────────────────────────
    AppStateMachine sm;

    // AppController owns pipeline, device manager, etc.
    AppController controller(sm, config, configPath);
    if (!controller.initialise()) {
        sm.send(AppEvent::ForceSafeMode);
    }

    // Enumerate devices once
    std::vector<AudioDeviceInfo> allDevices = controller.listDevices();
    std::vector<AudioDeviceInfo> inputDevices, outputDevices;
    for (const auto& d : allDevices) {
        if (d.maxInputChannels  > 0) inputDevices.push_back(d);
        if (d.maxOutputChannels > 0) outputDevices.push_back(d);
    }

    // Determine initial operating mode from active profile (default: Games)
    OperatingMode currentMode = OperatingMode::Games;
    {
        const auto prof = controller.activeProfile();
        if (prof) currentMode = prof->mode;
    }

    // Wizard-specific device lists:
    //   Input  — only virtual audio sources (enough channels for the mode).
    //   Output — physical playback devices (any device with stereo output).
    const int wizMinInputCh = (currentMode == OperatingMode::Games) ? 8 : 2;
    std::vector<AudioDeviceInfo> wizardInputDevices, wizardOutputDevices;
    for (const auto& d : allDevices) {
        if (d.maxInputChannels  >= wizMinInputCh) wizardInputDevices.push_back(d);
        if (d.maxOutputChannels >= 2)             wizardOutputDevices.push_back(d);
    }

    // ── Presenters ────────────────────────────────────────────────────────────

    // Splash
    SplashPresenter splashPresenter(sm, config, controller.deviceManager());
    SplashViewModel splashVm = splashPresenter.viewModel();
    splashPresenter.onViewModelChanged([&](const SplashViewModel& vm) {
        splashVm = vm;
    });

    // Dashboard
    DashboardPresenter dashPresenter(sm, controller, controller.deviceManager());
    DashboardViewModel dashVm = dashPresenter.viewModel();
    dashPresenter.onViewModelChanged([&](const DashboardViewModel& vm) {
        dashVm = vm;
    });

    // Settings
    SettingsPresenter settingsPresenter(config, controller.deviceManager());
    SettingsViewModel settingsVm = settingsPresenter.viewModel();
    settingsPresenter.onViewModelChanged([&](const SettingsViewModel& vm) {
        settingsVm = vm;
    });

    // Tracking config
    TrackingConfigPresenter trackingPresenter(config, controller);
    TrackingConfigViewModel trackingVm = trackingPresenter.viewModel();
    trackingPresenter.onChanged([&](const TrackingConfigViewModel& vm) {
        trackingVm = vm;
    });

    // Wizard (created lazily when GuidedSetup state is entered)
    std::unique_ptr<SetupWizardPresenter> wizardPresenter;
    WizardViewModel wizardVm;
    const auto ensureWizard = [&]() {
        if (!wizardPresenter) {
            wizardPresenter = std::make_unique<SetupWizardPresenter>(
                sm, config, controller.deviceManager(), currentMode);
            wizardVm = wizardPresenter->viewModel();
            wizardPresenter->onViewModelChanged([&](const WizardViewModel& vm) {
                wizardVm = vm;
            });
        }
    };

    // ── Per-screen state ──────────────────────────────────────────────────────
    float splashProgress = 0.0f;
    bool  splashExitRequested = false;

    NavTab activeTab = NavTab::Dashboard;

    // Device selection state (local UI state)
    int selectedInputIdx  = config.engine.inputDevice;
    int selectedOutputIdx = config.engine.outputDevice;
    int wizInputIdx  = -1;
    int wizOutputIdx = -1;

    // Diagnostics data
    DiagnosticsData diagData;
    std::deque<float>         latencyRing;
    diagData.latencySamples = &latencyRing;
    std::deque<std::string>   logLines;
    appendLog(logLines, "[INFO] SHT started.");

    // ── Start async validation ────────────────────────────────────────────────
    splashPresenter.runValidationAsync(currentMode);

    // ── State machine observer ────────────────────────────────────────────────
    sm.onStateChange([&](AppState /*from*/, AppState to, AppEvent /*event*/) {
        if (to == AppState::Dashboard) {
            dashPresenter.refresh();
            trackingPresenter.refresh();
        } else if (to == AppState::GuidedSetup) {
            ensureWizard();
        }
    });

    // ── Main loop ─────────────────────────────────────────────────────────────
    while (!g_wantQuit) {
        // Process Win32 messages
        MSG msg;
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (g_wantQuit) break;

        // Start ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        const AppState state = sm.currentState();

        // Refresh spatial radar at ~30 Hz (every frame is fine for the demo)
        if (state == AppState::Dashboard) {
            dashPresenter.refreshSpatialRadar();
            dashVm = dashPresenter.viewModel();

            // Update diagnostics data from pipeline status
            const auto ps = controller.pipelineStatus();
            diagData.lastCallbackMs   = ps.lastCallbackMs;
            diagData.trackerConnected = ps.trackerActive;
            diagData.audioRunning     = ps.running;
            if (ps.running) {
                latencyRing.push_back(static_cast<float>(ps.lastCallbackMs));
                if (latencyRing.size() > 150) latencyRing.pop_front();
            }
        }

        // Animate splash progress
        if (state == AppState::Splash || state == AppState::Validating) {
            splashProgress = splashVm.progress;
        }

        // ── Navigation bar (visible when in Dashboard or deeper) ────────────
        if (state == AppState::Dashboard) {
            const screens::NavBarEvent navEvt = screens::RenderNavigationBar(
                activeTab, currentMode, "1.0.0");

            if (navEvt.tabChanged) {
                activeTab = navEvt.selectedTab;
            }
            if (navEvt.modeChanged) {
                currentMode = navEvt.mode;
                dashPresenter.switchMode(currentMode);
            }
        }

        // ── Screen dispatch ───────────────────────────────────────────────────
        switch (state) {
            case AppState::Splash:
            case AppState::Validating: {
                screens::RenderSplash(splashVm, splashPresenter.lastReport(),
                                       splashProgress, splashExitRequested);
                if (splashExitRequested)
                    g_wantQuit = true;
                break;
            }

            case AppState::GuidedSetup: {
                ensureWizard();
                const auto wizEvt = screens::RenderSetupWizard(
                    wizardVm, wizardInputDevices, wizardOutputDevices,
                    wizInputIdx, wizOutputIdx);

                if (wizEvt.action == screens::WizardAction::DeviceSelectionChanged) {
                    if (wizardPresenter) {
                        if (wizEvt.inputDevIdx  >= 0) wizardPresenter->setInputDevice(wizEvt.inputDevIdx);
                        if (wizEvt.outputDevIdx >= 0) wizardPresenter->setOutputDevice(wizEvt.outputDevIdx);
                    }
                } else if (wizEvt.action == screens::WizardAction::Next && wizardPresenter) {
                    wizardPresenter->next();
                } else if (wizEvt.action == screens::WizardAction::Back && wizardPresenter) {
                    wizardPresenter->back();
                } else if (wizEvt.action == screens::WizardAction::Finish && wizardPresenter) {
                    wizardPresenter->finish();
                } else if (wizEvt.action == screens::WizardAction::Cancel && wizardPresenter) {
                    wizardPresenter->cancel();
                }
                break;
            }

            case AppState::Dashboard: {
                if (activeTab == NavTab::Dashboard) {
                    const auto dashEvt = screens::RenderDashboard(
                        dashVm, inputDevices, outputDevices,
                        selectedInputIdx, selectedOutputIdx);

                    switch (dashEvt.action) {
                        case DashboardAction::StartAudio:
                        case DashboardAction::StopAudio:
                            dashPresenter.toggleProcessing();
                            break;
                        case DashboardAction::OpenSettings:
                            activeTab = NavTab::Settings;
                            break;
                        case DashboardAction::OpenDiagnostics:
                            activeTab = NavTab::Diagnostics;
                            break;
                        case DashboardAction::RunValidation:
                            dashPresenter.requestRevalidation();
                            break;
                        case DashboardAction::SwitchModeGames:
                            dashPresenter.switchMode(OperatingMode::Games);
                            currentMode = OperatingMode::Games;
                            break;
                        case DashboardAction::SwitchModeMusic:
                            dashPresenter.switchMode(OperatingMode::Music);
                            currentMode = OperatingMode::Music;
                            break;
                        case DashboardAction::SwitchPreset:
                            if (!dashEvt.payload.empty())
                                dashPresenter.applyPreset(dashEvt.payload);
                            break;
                        default: break;
                    }
                } else if (activeTab == NavTab::Settings) {
                    const auto settEvt = screens::RenderAdvancedSettings(
                        settingsVm, trackingVm, inputDevices, outputDevices);

                    switch (settEvt) {
                        case screens::SettingsAction::Save:
                            settingsPresenter.save();
                            trackingPresenter.save();
                            break;
                        case screens::SettingsAction::Discard:
                            settingsPresenter.discard();
                            trackingPresenter.cancel();
                            break;
                        case screens::SettingsAction::TestConnection:
                            trackingPresenter.testConnection();
                            break;
                        case screens::SettingsAction::Close:
                            activeTab = NavTab::Dashboard;
                            break;
                        default: break;
                    }
                } else if (activeTab == NavTab::Diagnostics) {
                    const DiagnosticsSettings& diagSettings = settingsVm.diagnostics;
                    const auto diagEvt = screens::RenderDiagnostics(
                        diagData, diagSettings, logLines);

                    switch (diagEvt) {
                        case screens::DiagnosticsAction::TestConnection:
                            trackingPresenter.testConnection();
                            diagData.connectionTestResult = trackingVm.statusMessage;
                            break;
                        case screens::DiagnosticsAction::ForceSafeMode:
                            sm.send(AppEvent::ForceSafeMode);
                            break;
                        case screens::DiagnosticsAction::ClearLog:
                            logLines.clear();
                            break;
                        case screens::DiagnosticsAction::Close:
                            activeTab = NavTab::Dashboard;
                            break;
                        default: break;
                    }
                }
                break;
            }

            case AppState::SafeMode: {
                const std::string safeReason =
                    dashVm.isSafeMode ? dashVm.safeModeReason : "An unrecoverable error occurred.";
                const auto safeEvt = screens::RenderSafeMode(safeReason, configPath);
                if (safeEvt == screens::SafeModeAction::Retry) {
                    sm.send(AppEvent::Reset);
                    splashPresenter.runValidationAsync(currentMode);
                } else if (safeEvt == screens::SafeModeAction::Exit) {
                    g_wantQuit = true;
                }
                break;
            }
        }

        // ── Render ────────────────────────────────────────────────────────────
        ImGui::Render();
        glViewport(0, 0, static_cast<GLsizei>(io.DisplaySize.x),
                         static_cast<GLsizei>(io.DisplaySize.y));
        glClearColor(ds::kColorBgBase.x, ds::kColorBgBase.y,
                     ds::kColorBgBase.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SwapBuffers(glCtx.hdc);
    }

    // ── Cleanup ───────────────────────────────────────────────────────────────
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
    destroyOpenGLContext(glCtx);
    DestroyWindow(hwnd);
    UnregisterClassA("SHT_ImGuiWnd", hInst);

    return 0;
}

} // namespace sht
