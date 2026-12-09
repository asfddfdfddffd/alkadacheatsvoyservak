#pragma once

#include "imgui.h"

namespace colors
{
    // Theme: Pure Black
    inline ImVec4 accent = { 180.f / 255.f, 60.f / 255.f, 220.f / 255.f, 1.f }; // Magenta-Purple #B43CDC

    inline constexpr ImVec4 bg            = { 0.f, 0.f, 0.f, 1.f };  // Full Pure Black
    inline constexpr ImVec4 panel         = { 0.f, 0.f, 0.f, 1.f };  // Main panel pure black
    inline constexpr ImVec4 sidebar       = { 0.f, 0.f, 0.f, 1.f };  // Sidebar pure black
    inline constexpr ImVec4 box           = { 0.f, 0.f, 0.f, 1.f };  // Pure black cards/boxes
    inline constexpr ImVec4 control       = { 10.f / 255.f, 10.f / 255.f, 10.f / 255.f, 1.f };   // Dark minimalist controls
    inline constexpr ImVec4 control_hover = { 20.f / 255.f, 20.f / 255.f, 20.f / 255.f, 1.f };
    inline constexpr ImVec4 circle_checkbox_hover = { 35.f / 255.f, 35.f / 255.f, 35.f / 255.f, 1.f };
    inline constexpr ImVec4 widget        = control;
    inline constexpr ImVec4 widget_hover  = control_hover;
    inline constexpr ImVec4 text          = { 0.95f, 0.95f, 0.95f, 1.f };
    inline constexpr ImVec4 text_muted    = { 0.50f, 0.50f, 0.50f, 1.f };
    inline constexpr ImVec4 header_text   = { 0.75f, 0.75f, 0.75f, 1.f };
    inline constexpr ImVec4 separator     = { 25.f / 255.f, 25.f / 255.f, 25.f / 255.f, 0.50f };
    inline constexpr ImVec4 sidebar_sep   = { 25.f / 255.f, 25.f / 255.f, 25.f / 255.f, 0.50f };
    inline constexpr ImVec4 dropdown_bg   = { 0.f, 0.f, 0.f, 1.f };  // Pure Black dropdown
    inline constexpr ImVec4 config_sel    = { 180.f / 255.f, 60.f / 255.f, 220.f / 255.f, 0.18f };
    inline constexpr ImVec4 config_hover  = { 180.f / 255.f, 60.f / 255.f, 220.f / 255.f, 0.08f };
    inline constexpr ImVec4 success       = { 180.f / 255.f, 60.f / 255.f, 220.f / 255.f, 1.f };
    inline constexpr ImVec4 danger        = { 220.f / 255.f, 50.f / 255.f, 90.f / 255.f, 1.f };
}