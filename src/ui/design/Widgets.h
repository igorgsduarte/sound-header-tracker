#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// SHT Design System — Reusable UI widgets built on top of Dear ImGui.
//
// All functions are thin wrappers that enforce the design token palette while
// delegating to ImGui primitives.  Call them inside a Begin/End block.
// ─────────────────────────────────────────────────────────────────────────────

#include "imgui.h"
#include <string_view>
#include <functional>

namespace sht::ds {

// ─────────────────────────────────────────────────────────────────────────────
// Status chip / LED indicator
// ─────────────────────────────────────────────────────────────────────────────
enum class ChipVariant { Success, Warning, Error, Info, Neutral };

// Draws a small colored dot followed by a label text.
void StatusChip(std::string_view label, ChipVariant variant);

// Compact inline LED dot (no text).
void StatusLed(bool active, std::string_view tooltip = {});

// ─────────────────────────────────────────────────────────────────────────────
// Buttons
// ─────────────────────────────────────────────────────────────────────────────

// Full-width (or explicit-width) primary action button (purple fill).
// Pass width > 0 to override the default "expand to fill" behaviour.
bool PrimaryButton(std::string_view label, bool enabled = true, float width = 0.0f);

// Full-width (or explicit-width) secondary button (transparent, purple border).
bool SecondaryButton(std::string_view label, bool enabled = true, float width = 0.0f);

// Danger button (red tint).  Defaults to auto-width; pass width > 0 for fixed size.
bool DangerButton(std::string_view label, bool enabled = true, float width = 0.0f);

// Ghost button (no border until hover).  Defaults to auto-width; pass width > 0 for fixed size.
bool GhostButton(std::string_view label, bool enabled = true, float width = 0.0f);

// ─────────────────────────────────────────────────────────────────────────────
// Toggle switch
// ─────────────────────────────────────────────────────────────────────────────
// Returns true when the value changed.  Pass the current value by reference.
bool ToggleSwitch(std::string_view label, bool& value);

// ─────────────────────────────────────────────────────────────────────────────
// Card container
// ─────────────────────────────────────────────────────────────────────────────
// Renders a rounded card with optional title.  The body lambda is called inside
// the card area.  Returns false if the card is clipped.
bool BeginCard(std::string_view title = {}, ImVec2 size = {0, 0});
void EndCard();

// ─────────────────────────────────────────────────────────────────────────────
// Labeled slider
// ─────────────────────────────────────────────────────────────────────────────
// Returns true when the value changed.
bool LabeledSliderFloat(std::string_view label,
                        float& value,
                        float  vmin,
                        float  vmax,
                        std::string_view format = "%.2f",
                        std::string_view tooltip = {});

bool LabeledSliderInt(std::string_view label,
                      int& value,
                      int  vmin,
                      int  vmax,
                      std::string_view tooltip = {});

// ─────────────────────────────────────────────────────────────────────────────
// Labeled input helpers
// ─────────────────────────────────────────────────────────────────────────────
// Returns true when the value changed (on Enter or focus-loss).
bool LabeledInputText(std::string_view label,
                      char*            buf,
                      std::size_t      bufSize,
                      ImGuiInputTextFlags flags = 0);

// ─────────────────────────────────────────────────────────────────────────────
// Section header separator
// ─────────────────────────────────────────────────────────────────────────────
void SectionHeader(std::string_view title);

// ─────────────────────────────────────────────────────────────────────────────
// Progress bar (used on splash screen)
// ─────────────────────────────────────────────────────────────────────────────
// fraction ∈ [0, 1].  Draws a full-width bar in the current cursor position.
void ProgressBar(float fraction, float height = 6.0f);

// ─────────────────────────────────────────────────────────────────────────────
// Validation status item (splash/wizard checklist)
// ─────────────────────────────────────────────────────────────────────────────
enum class CheckStatus { Pending, Running, Ok, Warning, Failed };
void ChecklistItem(CheckStatus status, std::string_view label, std::string_view detail = {});

// ─────────────────────────────────────────────────────────────────────────────
// Centered text helpers
// ─────────────────────────────────────────────────────────────────────────────
void TextCentered(std::string_view text);

} // namespace sht::ds
