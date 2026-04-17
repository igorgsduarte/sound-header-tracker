#include "ui/screens/DiagnosticsScreen.h"
#include "ui/design/DesignSystem.h"
#include "ui/design/Widgets.h"

#include "imgui.h"
#include "implot.h"

#include <cstdio>
#include <algorithm>

namespace sht::screens {

DiagnosticsAction RenderDiagnostics(const DiagnosticsData&    data,
                                    const DiagnosticsSettings& settings,
                                    std::deque<std::string>&  logLines) {
    using namespace ds;
    DiagnosticsAction action = DiagnosticsAction::None;

    const ImGuiIO& io = ImGui::GetIO();
    const float W = io.DisplaySize.x;
    const float H = io.DisplaySize.y;
    const float contentY = kNavBarHeight + kMargin;
    const float panelH   = H - contentY - kMargin;
    const float panelW   = W - kMargin * 2.0f;

    ImGui::SetNextWindowPos({ 0, contentY });
    ImGui::SetNextWindowSize({ W, panelH });
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kColorBgBase);
    ImGui::Begin("##diagnostics", nullptr,
                 ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoMove       |
                 ImGuiWindowFlags_NoSavedSettings |
                 ImGuiWindowFlags_NoScrollbar);

    const float colGap = kGapMedium;
    const float leftW  = panelW * 0.60f - colGap * 0.5f;
    const float rightW = panelW * 0.40f - colGap * 0.5f;

    // ── LEFT: Latency graph + orientation ───────────────────────────────────
    ImGui::SetCursorPos({ kMargin, kMargin });
    if (BeginCard("Audio Latency", { leftW, 200.0f })) {

        if (data.latencySamples && !data.latencySamples->empty()) {
            // Build a flat vector for ImPlot
            static float plotBuf[150];
            static float xBuf[150];
            const int n = static_cast<int>(
                std::min(data.latencySamples->size(), static_cast<std::size_t>(150)));
            for (int i = 0; i < n; ++i) {
                plotBuf[i] = (*data.latencySamples)[static_cast<std::size_t>(i)];
                xBuf[i]    = static_cast<float>(i);
            }

            if (ImPlot::BeginPlot("##lat_plot", { -1, 130.0f },
                                  ImPlotFlags_NoTitle | ImPlotFlags_NoMenus)) {
                ImPlot::SetupAxes("Sample", "ms",
                                  ImPlotAxisFlags_NoLabel | ImPlotAxisFlags_NoTickLabels,
                                  ImPlotAxisFlags_AutoFit);
                ImPlot::SetupAxisLimits(ImAxis_Y1, 0.0, 20.0, ImGuiCond_Once);

                // Target line at 5 ms
                const float targetY[2] = { 5.0f, 5.0f };
                const float targetX[2] = { 0.0f, static_cast<float>(n - 1) };
                ImPlot::PlotLine("Target 5ms", targetX, targetY, 2,
                    ImPlotSpec(ImPlotProp_LineColor, ImVec4(0.96f, 0.62f, 0.04f, 0.47f)));

                // Latency line
                ImPlot::PlotLine("Latency", xBuf, plotBuf, n,
                    ImPlotSpec(ImPlotProp_LineColor, ds::kColorPurpleGlow));

                ImPlot::EndPlot();
            }
        } else {
            ImGui::TextColored(kColorTextMuted, "No latency data — start audio processing.");
        }

        // Current callback time badge
        char cbBuf[48];
        std::snprintf(cbBuf, sizeof(cbBuf), "Last callback: %.2f ms", data.lastCallbackMs);
        ImGui::TextColored(
            data.lastCallbackMs < 5.0 ? kColorSuccess : kColorWarning,
            "%s", cbBuf);
    }
    EndCard();

    // Orientation readout
    ImGui::SetCursorPos({ kMargin, kMargin + 200.0f + kGapMedium });
    if (BeginCard("Head Orientation", { leftW, 120.0f })) {
        const auto& ori = data.headOrientation;

        const auto gauge = [](const char* label, float value, float rangeMax) {
            char fmt[32];
            std::snprintf(fmt, sizeof(fmt), "%+.1f°", static_cast<double>(value));
            ImGui::TextColored(ds::kColorTextSecondary, "%-9s", label);
            ImGui::SameLine();
            const float fraction = (value + rangeMax) / (2.0f * rangeMax);
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ds::kColorPurplePrimary);
            ImGui::ProgressBar(fraction, { 140.0f, 14.0f }, "");
            ImGui::PopStyleColor();
            ImGui::SameLine();
            ImGui::TextColored(ds::kColorPurpleGlow, "%s", fmt);
        };

        gauge("Yaw",   ori.yaw,   180.0f);
        ImGui::Spacing();
        gauge("Pitch", ori.pitch, 90.0f);
        ImGui::Spacing();
        gauge("Roll",  ori.roll,  90.0f);
    }
    EndCard();

    // Connection test
    const float connY = kMargin + 200.0f + kGapMedium + 120.0f + kGapMedium;
    ImGui::SetCursorPos({ kMargin, connY });
    if (BeginCard("Connection Test", { leftW, 100.0f })) {
        ImGui::TextColored(kColorTextSecondary, "Test UDP tracker connection:");
        ImGui::Spacing();
        if (SecondaryButton("Test Connection")) {
            action = DiagnosticsAction::TestConnection;
        }
        if (!data.connectionTestResult.empty()) {
            ImGui::Spacing();
            const bool ok = data.connectionTestResult.find("OK") != std::string::npos;
            ImGui::TextColored(ok ? kColorSuccess : kColorError,
                               "%s", data.connectionTestResult.c_str());
        }
    }
    EndCard();

    // ── RIGHT: Log + actions ─────────────────────────────────────────────────
    ImGui::SetCursorPos({ kMargin + leftW + colGap, kMargin });
    if (BeginCard("Debug Log", { rightW, panelH - kMargin * 2.0f - 100.0f })) {

        ImGui::PushStyleColor(ImGuiCol_ChildBg, kColorBgBase);
        ImGui::BeginChild("##log_scroll", { -1, -1 }, ImGuiChildFlags_None,
                          ImGuiWindowFlags_HorizontalScrollbar);
        for (const auto& line : logLines) {
            const bool isErr  = line.find("[ERROR]")   != std::string::npos ||
                                line.find("[FAIL]")    != std::string::npos;
            const bool isWarn = line.find("[WARN]")    != std::string::npos ||
                                line.find("[WARNING]") != std::string::npos;
            if (isErr)
                ImGui::TextColored(kColorError, "%s", line.c_str());
            else if (isWarn)
                ImGui::TextColored(kColorWarning, "%s", line.c_str());
            else
                ImGui::TextColored(kColorTextMuted, "%s", line.c_str());
        }
        // Auto-scroll to bottom
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
            ImGui::SetScrollHereY(1.0f);
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }
    EndCard();

    // Actions panel
    const float actY = panelH - kMargin * 2.0f - 100.0f + kGapMedium;
    ImGui::SetCursorPos({ kMargin + leftW + colGap, actY });
    if (BeginCard({}, { rightW, 80.0f })) {
        if (GhostButton("Clear Log"))
            action = DiagnosticsAction::ClearLog;
        ImGui::SameLine();
        if (DangerButton("Force Safe Mode"))
            action = DiagnosticsAction::ForceSafeMode;
        ImGui::Spacing();
        if (SecondaryButton("Close"))
            action = DiagnosticsAction::Close;
    }
    EndCard();

    ImGui::End();
    ImGui::PopStyleColor();

    return action;
}

} // namespace sht::screens
