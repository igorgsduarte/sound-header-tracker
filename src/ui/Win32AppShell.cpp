#include "ui/Win32AppShell.h"

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "ui/AppController.h"
#include "ui/AppStateMachine.h"
#include "ui/DashboardPresenter.h"
#include "ui/SetupWizardPresenter.h"
#include "ui/SplashPresenter.h"

#include <optional>
#include <sstream>
#include <string>
#include <utility>

namespace {

constexpr UINT kMsgStartBootstrap = WM_APP + 1;

enum ControlId : int {
    kTitleLabelId = 1001,
    kStatusLabelId,
    kBodyEditId,
    kInputLabelId,
    kInputComboId,
    kOutputLabelId,
    kOutputComboId,
    kPrimaryButtonId,
    kSecondaryButtonId,
    kTertiaryButtonId,
    kQuaternaryButtonId,
};

std::string modeLabel(sht::OperatingMode mode) {
    return mode == sht::OperatingMode::Games ? "Games" : "Music";
}

std::string boolLabel(bool value) {
    return value ? "Yes" : "No";
}

std::string statusTag(sht::ValidationStatus status) {
    switch (status) {
        case sht::ValidationStatus::Passed:  return "[OK]";
        case sht::ValidationStatus::Warning: return "[WARN]";
        case sht::ValidationStatus::Failed:  return "[FAIL]";
    }
    return "[?]";
}

std::string formatValidationReport(const sht::ValidationReport& report) {
    if (report.issues.empty()) {
        return "No validation issues were reported.";
    }

    std::ostringstream out;
    for (const auto& issue : report.issues) {
        out << statusTag(issue.status) << ' '
            << (issue.summary.empty() ? "Unnamed validation issue" : issue.summary) << "\r\n";
        if (!issue.detail.empty()) {
            out << "  Detail: " << issue.detail << "\r\n";
        }
        if (!issue.remediation.empty()) {
            out << "  Fix: " << issue.remediation << "\r\n";
        }
        out << "\r\n";
    }
    return out.str();
}

std::string formatSplashBody(const sht::SplashViewModel& vm,
                             const sht::ValidationReport& report) {
    std::ostringstream out;
    out << "Mode: " << modeLabel(vm.mode) << "\r\n";
    out << "Status: " << vm.statusMessage << "\r\n";
    out << "Blocking issues: " << boolLabel(vm.hasBlockingIssues) << "\r\n";
    out << "Warnings: " << vm.warningCount << "\r\n\r\n";

    if (!vm.checks.empty()) {
        out << "Checklist\r\n";
        out << "---------\r\n";
        for (const auto& check : vm.checks) {
            out << statusTag(check.status) << ' ' << check.label << "\r\n";
            if (!check.detail.empty()) {
                out << "  Detail: " << check.detail << "\r\n";
            }
            if (!check.remediation.empty() && check.isBlocking()) {
                out << "  Fix: " << check.remediation << "\r\n";
            }
        }
        out << "\r\n";
    }

    out << "Validation report\r\n";
    out << "-----------------\r\n";
    out << formatValidationReport(report);
    return out.str();
}

std::string formatWizardBody(const sht::WizardViewModel& vm,
                             const sht::ValidationReport& report) {
    const auto& step = vm.currentStep();

    std::ostringstream out;
    out << "Step " << (vm.currentStepIndex + 1) << " of " << vm.steps.size() << "\r\n";
    out << step.title << "\r\n";
    out << std::string(step.title.size(), '=') << "\r\n\r\n";
    out << step.description << "\r\n\r\n";

    if (!step.instructions.empty()) {
        out << "Instructions\r\n";
        out << "------------\r\n";
        for (const auto& instruction : step.instructions) {
            out << "- " << instruction << "\r\n";
        }
        out << "\r\n";
    }

    if (!step.links.empty()) {
        out << "Helpful links\r\n";
        out << "------------\r\n";
        for (const auto& link : step.links) {
            out << "- " << link << "\r\n";
        }
        out << "\r\n";
    }

    if (step.step == sht::WizardStep::AudioDevice) {
        out << "Use the selectors below to choose the capture and headphone devices.\r\n\r\n";
    }

    if (step.hasError && !step.errorMessage.empty()) {
        out << "Current issue\r\n";
        out << "-------------\r\n";
        out << step.errorMessage << "\r\n\r\n";
    }

    out << "Why setup is required\r\n";
    out << "---------------------\r\n";
    out << formatValidationReport(report);
    return out.str();
}

std::string formatDashboardBody(const sht::DashboardViewModel& vm,
                                const sht::ValidationReport& startupReport) {
    std::ostringstream out;
    out << "Mode: " << modeLabel(vm.mode) << "\r\n";
    out << "Profile: " << vm.activeProfileName << " (" << vm.activeProfileId << ")\r\n";
    out << "Processing active: " << boolLabel(vm.processingEnabled) << "\r\n";
    out << "Tracker active: " << boolLabel(vm.tracker.active) << "\r\n";
    out << "Input device: " << vm.devices.inputName << "\r\n";
    out << "Output device: " << vm.devices.outputName << "\r\n";
    out << "Spatial radar enabled: " << boolLabel(vm.spatialRadar.enabled) << "\r\n\r\n";

    out << "Live health\r\n";
    out << "-----------\r\n";
    out << formatValidationReport(vm.healthReport) << "\r\n";

    if (!startupReport.issues.empty()) {
        out << "Startup warnings\r\n";
        out << "----------------\r\n";
        out << formatValidationReport(startupReport);
    }
    return out.str();
}

std::string formatSafeModeBody(const std::string& reason,
                               const std::string& configPath) {
    std::ostringstream out;
    out << "SHT entered Safe Mode and could not continue to the dashboard.\r\n\r\n";
    if (!reason.empty()) {
        out << "Reason\r\n";
        out << "------\r\n";
        out << reason << "\r\n\r\n";
    }
    out << "Config path\r\n";
    out << "-----------\r\n";
    out << configPath << "\r\n\r\n";
    out << "You can retry startup after fixing the issue, or close the application.";
    return out.str();
}

class Win32AppShell {
public:
    Win32AppShell(sht::AppConfig config,
                  std::string configPath,
                  sht::ValidationReport startupReport)
        : configPath_(std::move(configPath))
        , startupReport_(std::move(startupReport))
        , controller_(stateMachine_, std::move(config), configPath_)
    {}

    int run() {
        instance_ = GetModuleHandleA(nullptr);
        if (instance_ == nullptr) {
            return 1;
        }

        WNDCLASSA windowClass{};
        windowClass.lpfnWndProc   = &Win32AppShell::windowProc;
        windowClass.hInstance     = instance_;
        windowClass.lpszClassName = "SHTWin32Shell";
        windowClass.hCursor       = LoadCursorA(nullptr, IDC_ARROW);
        windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

        if (!RegisterClassA(&windowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            return 1;
        }

        window_ = CreateWindowExA(0,
                                  windowClass.lpszClassName,
                                  "SHT",
                                  WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                  CW_USEDEFAULT,
                                  CW_USEDEFAULT,
                                  920,
                                  700,
                                  nullptr,
                                  nullptr,
                                  instance_,
                                  this);
        if (window_ == nullptr) {
            return 1;
        }

        MSG message{};
        while (GetMessageA(&message, nullptr, 0, 0) > 0) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
        return static_cast<int>(message.wParam);
    }

private:
    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    HWND titleLabel_ = nullptr;
    HWND statusLabel_ = nullptr;
    HWND bodyEdit_ = nullptr;
    HWND inputLabel_ = nullptr;
    HWND inputCombo_ = nullptr;
    HWND outputLabel_ = nullptr;
    HWND outputCombo_ = nullptr;
    HWND primaryButton_ = nullptr;
    HWND secondaryButton_ = nullptr;
    HWND tertiaryButton_ = nullptr;
    HWND quaternaryButton_ = nullptr;
    HFONT font_ = nullptr;

    std::string configPath_;
    std::string safeModeReason_;
    sht::ValidationReport startupReport_;
    sht::ValidationReport lastValidationReport_;
    sht::AppStateMachine stateMachine_;
    sht::AppController controller_;
    std::optional<sht::SplashPresenter> splash_;
    std::optional<sht::SetupWizardPresenter> wizard_;
    std::optional<sht::DashboardPresenter> dashboard_;
    sht::OperatingMode currentMode_ = sht::OperatingMode::Games;

    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
        Win32AppShell* shell = nullptr;
        if (message == WM_NCCREATE) {
            auto* create = reinterpret_cast<CREATESTRUCTA*>(lParam);
            shell = static_cast<Win32AppShell*>(create->lpCreateParams);
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(shell));
            shell->window_ = hwnd;
        } else {
            shell = reinterpret_cast<Win32AppShell*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
        }

        if (shell == nullptr) {
            return DefWindowProcA(hwnd, message, wParam, lParam);
        }

        switch (message) {
            case WM_CREATE:
                return shell->onCreate() ? 0 : -1;
            case WM_SIZE:
                shell->layoutControls();
                return 0;
            case WM_COMMAND:
                shell->onCommand(LOWORD(wParam), HIWORD(wParam));
                return 0;
            case kMsgStartBootstrap:
                shell->startBootstrap();
                return 0;
            case WM_CLOSE:
                DestroyWindow(hwnd);
                return 0;
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            default:
                return DefWindowProcA(hwnd, message, wParam, lParam);
        }
    }

    bool onCreate() {
        font_ = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));

        titleLabel_ = CreateWindowExA(0,
                                      "STATIC",
                                      "SHT",
                                      WS_CHILD | WS_VISIBLE,
                                      0,
                                      0,
                                      0,
                                      0,
                                      window_,
                                      reinterpret_cast<HMENU>(kTitleLabelId),
                                      instance_,
                                      nullptr);
        statusLabel_ = CreateWindowExA(0,
                                       "STATIC",
                                       "Starting the graphical shell...",
                                       WS_CHILD | WS_VISIBLE,
                                       0,
                                       0,
                                       0,
                                       0,
                                       window_,
                                       reinterpret_cast<HMENU>(kStatusLabelId),
                                       instance_,
                                       nullptr);
        bodyEdit_ = CreateWindowExA(WS_EX_CLIENTEDGE,
                                    "EDIT",
                                    "",
                                    WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_LEFT |
                                        ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
                                    0,
                                    0,
                                    0,
                                    0,
                                    window_,
                                    reinterpret_cast<HMENU>(kBodyEditId),
                                    instance_,
                                    nullptr);
        inputLabel_ = CreateWindowExA(0,
                                      "STATIC",
                                      "Input device",
                                      WS_CHILD,
                                      0,
                                      0,
                                      0,
                                      0,
                                      window_,
                                      reinterpret_cast<HMENU>(kInputLabelId),
                                      instance_,
                                      nullptr);
        inputCombo_ = CreateWindowExA(0,
                                      "COMBOBOX",
                                      "",
                                      WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
                                      0,
                                      0,
                                      0,
                                      0,
                                      window_,
                                      reinterpret_cast<HMENU>(kInputComboId),
                                      instance_,
                                      nullptr);
        outputLabel_ = CreateWindowExA(0,
                                       "STATIC",
                                       "Output device",
                                       WS_CHILD,
                                       0,
                                       0,
                                       0,
                                       0,
                                       window_,
                                       reinterpret_cast<HMENU>(kOutputLabelId),
                                       instance_,
                                       nullptr);
        outputCombo_ = CreateWindowExA(0,
                                       "COMBOBOX",
                                       "",
                                       WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
                                       0,
                                       0,
                                       0,
                                       0,
                                       window_,
                                       reinterpret_cast<HMENU>(kOutputComboId),
                                       instance_,
                                       nullptr);
        primaryButton_ = CreateWindowExA(0,
                                         "BUTTON",
                                         "",
                                         WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         0,
                                         0,
                                         0,
                                         0,
                                         window_,
                                         reinterpret_cast<HMENU>(kPrimaryButtonId),
                                         instance_,
                                         nullptr);
        secondaryButton_ = CreateWindowExA(0,
                                           "BUTTON",
                                           "",
                                           WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                           0,
                                           0,
                                           0,
                                           0,
                                           window_,
                                           reinterpret_cast<HMENU>(kSecondaryButtonId),
                                           instance_,
                                           nullptr);
        tertiaryButton_ = CreateWindowExA(0,
                                          "BUTTON",
                                          "",
                                          WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          0,
                                          0,
                                          0,
                                          0,
                                          window_,
                                          reinterpret_cast<HMENU>(kTertiaryButtonId),
                                          instance_,
                                          nullptr);
        quaternaryButton_ = CreateWindowExA(0,
                                            "BUTTON",
                                            "",
                                            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                            0,
                                            0,
                                            0,
                                            0,
                                            window_,
                                            reinterpret_cast<HMENU>(kQuaternaryButtonId),
                                            instance_,
                                            nullptr);

        const HWND controls[] = {
            titleLabel_, statusLabel_, bodyEdit_, inputLabel_, inputCombo_, outputLabel_,
            outputCombo_, primaryButton_, secondaryButton_, tertiaryButton_, quaternaryButton_,
        };
        for (HWND control : controls) {
            SendMessageA(control, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
        }

        setAudioSelectorsVisible(false);
        layoutControls();
        PostMessageA(window_, kMsgStartBootstrap, 0, 0);
        return true;
    }

    void layoutControls() {
        RECT rect{};
        GetClientRect(window_, &rect);

        constexpr int margin = 16;
        constexpr int labelHeight = 24;
        constexpr int comboHeight = 240;
        constexpr int buttonWidth = 160;
        constexpr int buttonHeight = 30;
        constexpr int buttonGap = 8;
        constexpr int comboGap = 12;

        const bool selectorsVisible = IsWindowVisible(inputCombo_) == TRUE;
        const int bodyBottomInset = selectorsVisible ? 130 : 72;
        const int width = rect.right - rect.left;
        const int height = rect.bottom - rect.top;

        MoveWindow(titleLabel_, margin, margin, width - (margin * 2), 28, TRUE);
        MoveWindow(statusLabel_, margin, margin + 34, width - (margin * 2), 22, TRUE);
        MoveWindow(bodyEdit_,
                   margin,
                   margin + 64,
                   width - (margin * 2),
                   height - (margin * 2) - bodyBottomInset,
                   TRUE);

        const int comboTop = height - margin - buttonHeight - 56;
        const int comboWidth = (width - (margin * 2) - comboGap) / 2;
        MoveWindow(inputLabel_, margin, comboTop, comboWidth, labelHeight, TRUE);
        MoveWindow(inputCombo_, margin, comboTop + labelHeight, comboWidth, comboHeight, TRUE);
        MoveWindow(outputLabel_, margin + comboWidth + comboGap, comboTop, comboWidth, labelHeight, TRUE);
        MoveWindow(outputCombo_,
                   margin + comboWidth + comboGap,
                   comboTop + labelHeight,
                   comboWidth,
                   comboHeight,
                   TRUE);

        const int buttonTop = height - margin - buttonHeight;
        const int buttonX4 = width - margin - buttonWidth;
        const int buttonX3 = buttonX4 - buttonGap - buttonWidth;
        const int buttonX2 = buttonX3 - buttonGap - buttonWidth;
        const int buttonX1 = buttonX2 - buttonGap - buttonWidth;
        MoveWindow(primaryButton_, buttonX1, buttonTop, buttonWidth, buttonHeight, TRUE);
        MoveWindow(secondaryButton_, buttonX2, buttonTop, buttonWidth, buttonHeight, TRUE);
        MoveWindow(tertiaryButton_, buttonX3, buttonTop, buttonWidth, buttonHeight, TRUE);
        MoveWindow(quaternaryButton_, buttonX4, buttonTop, buttonWidth, buttonHeight, TRUE);
    }

    void startBootstrap() {
        if (!controller_.initialise()) {
            safeModeReason_ = "Audio services could not be initialised. "
                              "Check the audio driver installation and device availability.";
            stateMachine_.send(sht::AppEvent::ForceSafeMode);
            renderCurrentState();
            return;
        }

        if (!controller_.loadStartupProfile() || !controller_.activeProfile().has_value()) {
            safeModeReason_ = "No valid startup profile could be loaded.";
            stateMachine_.send(sht::AppEvent::ForceSafeMode);
            renderCurrentState();
            return;
        }

        currentMode_ = controller_.activeProfile()->mode;
        runValidation();
    }

    void runValidation() {
        splash_.emplace(stateMachine_, controller_.config(), controller_.deviceManager());
        wizard_.reset();
        dashboard_.reset();

        lastValidationReport_ = startupReport_;
        splash_->runValidation(currentMode_);
        if (splash_->hasLastReport()) {
            sht::appendValidationReport(lastValidationReport_, splash_->lastReport());
        }

        if (stateMachine_.currentState() == sht::AppState::Dashboard) {
            dashboard_.emplace(stateMachine_, controller_, controller_.deviceManager());
            dashboard_->refresh();
        } else if (stateMachine_.currentState() == sht::AppState::GuidedSetup) {
            wizard_.emplace(stateMachine_, controller_.config(), controller_.deviceManager(), currentMode_);
        }

        renderCurrentState();
    }

    void renderCurrentState() {
        switch (stateMachine_.currentState()) {
            case sht::AppState::Splash:
            case sht::AppState::Validating:
                renderSplash();
                break;
            case sht::AppState::GuidedSetup:
                renderGuidedSetup();
                break;
            case sht::AppState::Dashboard:
                renderDashboard();
                break;
            case sht::AppState::SafeMode:
                renderSafeMode();
                break;
        }
    }

    void renderSplash() {
        setAudioSelectorsVisible(false);

        if (!splash_.has_value()) {
            setWindowText(titleLabel_, "SHT");
            setWindowText(statusLabel_, "Preparing startup validation...");
            setWindowText(bodyEdit_, "SHT is preparing the graphical startup flow.");
        } else {
            const auto& vm = splash_->viewModel();
            setWindowText(titleLabel_, "SHT startup");
            setWindowText(statusLabel_, vm.statusMessage);
            setWindowText(bodyEdit_, formatSplashBody(vm, lastValidationReport_));
        }

        configureButton(primaryButton_, "", false);
        configureButton(secondaryButton_, "", false);
        configureButton(tertiaryButton_, "", false);
        configureButton(quaternaryButton_, "Exit", true);
        layoutControls();
    }

    void renderGuidedSetup() {
        if (!wizard_.has_value()) {
            return;
        }

        const auto& vm = wizard_->viewModel();
        const auto& step = vm.currentStep();

        setWindowText(titleLabel_, "Guided setup");
        setWindowText(statusLabel_, "Resolve the blocking issues and apply the configuration.");
        setWindowText(bodyEdit_, formatWizardBody(vm, lastValidationReport_));

        const bool showSelectors = step.step == sht::WizardStep::AudioDevice;
        setAudioSelectorsVisible(showSelectors);
        if (showSelectors) {
            populateDeviceCombos();
        }

        configureButton(primaryButton_, "Back", vm.canGoBack);
        configureButton(secondaryButton_, "Next", vm.canGoForward);
        configureButton(tertiaryButton_, "Finish", vm.canFinish);
        configureButton(quaternaryButton_, "Cancel", true);
        layoutControls();
    }

    void renderDashboard() {
        if (!dashboard_.has_value()) {
            dashboard_.emplace(stateMachine_, controller_, controller_.deviceManager());
        }

        dashboard_->refresh();
        const auto& vm = dashboard_->viewModel();
        setAudioSelectorsVisible(false);
        setWindowText(titleLabel_, "SHT dashboard");
        setWindowText(statusLabel_, vm.processingEnabled
            ? "Audio processing is running."
            : "Ready. Start processing when you want to activate spatial audio.");
        setWindowText(bodyEdit_, formatDashboardBody(vm, startupReport_));

        configureButton(primaryButton_,
                        vm.processingEnabled ? "Stop audio" : "Start audio",
                        true);
        configureButton(secondaryButton_, "Run validation", true);
        configureButton(tertiaryButton_, "Guided setup", true);
        configureButton(quaternaryButton_, "Exit", true);
        layoutControls();
    }

    void renderSafeMode() {
        setAudioSelectorsVisible(false);
        setWindowText(titleLabel_, "SHT safe mode");
        setWindowText(statusLabel_, "The application could not continue to the dashboard.");
        setWindowText(bodyEdit_, formatSafeModeBody(safeModeReason_, configPath_));

        configureButton(primaryButton_, "Retry", true);
        configureButton(secondaryButton_, "", false);
        configureButton(tertiaryButton_, "", false);
        configureButton(quaternaryButton_, "Exit", true);
        layoutControls();
    }

    void onCommand(int controlId, int notificationCode) {
        if (controlId == kInputComboId && notificationCode == CBN_SELCHANGE) {
            onWizardDeviceSelectionChanged();
            return;
        }
        if (controlId == kOutputComboId && notificationCode == CBN_SELCHANGE) {
            onWizardDeviceSelectionChanged();
            return;
        }
        if (notificationCode != BN_CLICKED) {
            return;
        }

        switch (controlId) {
            case kPrimaryButtonId:
                handlePrimaryAction();
                break;
            case kSecondaryButtonId:
                handleSecondaryAction();
                break;
            case kTertiaryButtonId:
                handleTertiaryAction();
                break;
            case kQuaternaryButtonId:
                handleQuaternaryAction();
                break;
            default:
                break;
        }
    }

    void handlePrimaryAction() {
        switch (stateMachine_.currentState()) {
            case sht::AppState::GuidedSetup:
                if (wizard_->viewModel().canGoBack) {
                    wizard_->back();
                    renderGuidedSetup();
                }
                break;
            case sht::AppState::Dashboard: {
                const bool wasEnabled = dashboard_->viewModel().processingEnabled;
                dashboard_->toggleProcessing();
                dashboard_->refresh();
                if (!wasEnabled && !dashboard_->viewModel().processingEnabled) {
                    MessageBoxA(window_,
                                "SHT could not start audio processing. Review the device setup and validation results.",
                                "Audio start failed",
                                MB_OK | MB_ICONWARNING);
                }
                renderDashboard();
                break;
            }
            case sht::AppState::SafeMode:
                stateMachine_.send(sht::AppEvent::Reset);
                startBootstrap();
                break;
            default:
                break;
        }
    }

    void handleSecondaryAction() {
        switch (stateMachine_.currentState()) {
            case sht::AppState::GuidedSetup:
                if (wizard_->viewModel().canGoForward) {
                    wizard_->next();
                    renderGuidedSetup();
                }
                break;
            case sht::AppState::Dashboard:
                runValidation();
                break;
            default:
                break;
        }
    }

    void handleTertiaryAction() {
        switch (stateMachine_.currentState()) {
            case sht::AppState::GuidedSetup:
                if (!wizard_->viewModel().canFinish) {
                    return;
                }

                controller_.applyConfigDelta(wizard_->configDelta().inputDevice,
                                             wizard_->configDelta().outputDevice,
                                             wizard_->configDelta().trackerHost,
                                             wizard_->configDelta().trackerPort,
                                             wizard_->configDelta().hrtfPath,
                                             wizard_->configDelta().trackingEnabled);
                if (!controller_.persistConfig()) {
                    MessageBoxA(window_,
                                "SHT could not save the updated configuration file. The new settings were kept only for this session.",
                                "Config save failed",
                                MB_OK | MB_ICONWARNING);
                }
                wizard_->finish();
                runValidation();
                break;
            case sht::AppState::Dashboard:
                stateMachine_.send(sht::AppEvent::ValidationStarted);
                stateMachine_.send(sht::AppEvent::ValidationFailed);
                wizard_.emplace(stateMachine_, controller_.config(), controller_.deviceManager(), currentMode_);
                dashboard_.reset();
                renderGuidedSetup();
                break;
            default:
                break;
        }
    }

    void handleQuaternaryAction() {
        switch (stateMachine_.currentState()) {
            case sht::AppState::GuidedSetup:
                wizard_->cancel();
                safeModeReason_ = "Guided setup was cancelled before startup requirements were met.";
                renderSafeMode();
                break;
            default:
                DestroyWindow(window_);
                break;
        }
    }

    void onWizardDeviceSelectionChanged() {
        if (!wizard_.has_value() || wizard_->viewModel().currentStep().step != sht::WizardStep::AudioDevice) {
            return;
        }

        wizard_->setInputDevice(selectedComboDevice(inputCombo_));
        wizard_->setOutputDevice(selectedComboDevice(outputCombo_));
        renderGuidedSetup();
    }

    void populateDeviceCombos() {
        populateDeviceCombo(inputCombo_, controller_.deviceManager().inputIndex(), true);
        populateDeviceCombo(outputCombo_, controller_.deviceManager().outputIndex(), false);
    }

    void populateDeviceCombo(HWND combo, int selectedIndex, bool input) {
        SendMessageA(combo, CB_RESETCONTENT, 0, 0);

        const LRESULT defaultRow = SendMessageA(combo, CB_ADDSTRING, 0,
                                                reinterpret_cast<LPARAM>("Use system default"));
        SendMessageA(combo, CB_SETITEMDATA, static_cast<WPARAM>(defaultRow), static_cast<LPARAM>(-1));

        int selection = 0;
        int row = 1;
        for (const auto& device : controller_.listDevices()) {
            const int channels = input ? device.maxInputChannels : device.maxOutputChannels;
            if (channels <= 0) {
                continue;
            }

            std::ostringstream label;
            label << device.name << " (" << channels << " ch)";
            const LRESULT item = SendMessageA(combo, CB_ADDSTRING, 0,
                                              reinterpret_cast<LPARAM>(label.str().c_str()));
            SendMessageA(combo, CB_SETITEMDATA, static_cast<WPARAM>(item), static_cast<LPARAM>(device.index));
            if (device.index == selectedIndex) {
                selection = row;
            }
            ++row;
        }

        SendMessageA(combo, CB_SETCURSEL, static_cast<WPARAM>(selection), 0);
    }

    int selectedComboDevice(HWND combo) const {
        const LRESULT selection = SendMessageA(combo, CB_GETCURSEL, 0, 0);
        if (selection == CB_ERR) {
            return -1;
        }
        return static_cast<int>(SendMessageA(combo, CB_GETITEMDATA, static_cast<WPARAM>(selection), 0));
    }

    void setAudioSelectorsVisible(bool visible) {
        const int show = visible ? SW_SHOW : SW_HIDE;
        ShowWindow(inputLabel_, show);
        ShowWindow(inputCombo_, show);
        ShowWindow(outputLabel_, show);
        ShowWindow(outputCombo_, show);
    }

    void configureButton(HWND button, const char* text, bool enabled) {
        SetWindowTextA(button, text);
        EnableWindow(button, enabled ? TRUE : FALSE);
        ShowWindow(button, (text != nullptr && text[0] != '\0') ? SW_SHOW : SW_HIDE);
    }

    void setWindowText(HWND control, const std::string& text) {
        SetWindowTextA(control, text.c_str());
    }
};

} // namespace

namespace sht {

int runWin32AppShell(AppConfig config,
                     std::string configPath,
                     ValidationReport startupReport) {
    Win32AppShell shell(std::move(config), std::move(configPath), std::move(startupReport));
    return shell.run();
}

} // namespace sht

#endif
