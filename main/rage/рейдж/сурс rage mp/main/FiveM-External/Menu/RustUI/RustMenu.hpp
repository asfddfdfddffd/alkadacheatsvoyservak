#pragma once

#include <Windows.h>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <d3d11.h>
#include <shellapi.h>

#include "../../ImGui/imgui.h"
#include "../../ImGui/imgui_internal.h"
#include "../../Utils/Globals/Globals.h"
#include "../../Utils/Globals/Configs.hpp"
#include "fonts.h"
#include "unicodes.hpp"

namespace RustMenu
{
    // =========================================================================
    // FONTS & GLOBAL THEME (GHOST / RUST STYLE)
    // =========================================================================
    inline ImFont* g_FontNormal      = nullptr; // b_font 14px (primary UI font from Image 5)
    inline ImFont* g_FontSmall       = nullptr; // b_font 12px
    inline ImFont* g_FontBold        = nullptr; // b_font 16px
    inline ImFont* g_FontIcons       = nullptr; // glyphter 14px (sidebar & UI icons)
    inline ImFont* g_FontIconsSmall  = nullptr; // glyphter 12px
    inline ImFont* g_FontIconsLarge  = nullptr; // glyphter 18px

    inline int g_CurrentTab = 1; // Default to Visuals (Tab 1) matching Image 5
    inline int g_SubTabs[5] = { 0, 0, 0, 0, 0 };
    inline int g_Lang = 0; // 0 = English, 1 = Russian
    inline char g_SearchBuf[64] = "";
    inline int* g_CapturingKey = nullptr;
    inline ImVec4 g_AccentColor = ImVec4(0.42f, 0.22f, 0.88f, 1.0f); // Ghost Client Purple from Image 5
    inline bool g_ShowWatermark = false;
    inline bool g_Initialized = false;

    // Translation helper
    inline const char* Tr(const char* en, const char* ru)
    {
        return (g_Lang == 1) ? ru : en;
    }

    // Case-insensitive substring match
    inline bool StrContainsLower(const std::string& haystack, const std::string& needle)
    {
        if (needle.empty()) return true;
        auto it = std::search(
            haystack.begin(), haystack.end(),
            needle.begin(), needle.end(),
            [](char ch1, char ch2) { return std::tolower(ch1) == std::tolower(ch2); }
        );
        return it != haystack.end();
    }

    // =========================================================================
    // INITIALIZATION & FONT MERGE
    // =========================================================================
    inline void InitFonts(ImGuiIO& io)
    {
        if (g_FontNormal) return;

        // 1. Primary UI Font (b_font - Verdana style)
        ImFontConfig cfg;
        cfg.FontDataOwnedByAtlas = false;
        g_FontNormal = io.Fonts->AddFontFromMemoryTTF((void*)b_font, sizeof(b_font), 14.0f, &cfg, io.Fonts->GetGlyphRangesCyrillic());
        g_FontSmall  = io.Fonts->AddFontFromMemoryTTF((void*)b_font, sizeof(b_font), 12.0f, &cfg, io.Fonts->GetGlyphRangesCyrillic());
        g_FontBold   = io.Fonts->AddFontFromMemoryTTF((void*)b_font, sizeof(b_font), 16.0f, &cfg, io.Fonts->GetGlyphRangesCyrillic());

        // 2. Glyphter Icons Font (range: 16001 to 17171, matching rust/internal/gui)
        const static ImWchar icons_ranges[] = { 16001, 17171, 0 };

        // Standalone icon fonts with proper sizes for sharp, beautiful rendering
        ImFontConfig icon_cfg;
        icon_cfg.FontDataOwnedByAtlas = false;
        g_FontIcons      = io.Fonts->AddFontFromMemoryTTF((void*)glyphter, sizeof(glyphter), 18.0f, &icon_cfg, icons_ranges);
        g_FontIconsSmall = io.Fonts->AddFontFromMemoryTTF((void*)glyphter, sizeof(glyphter), 14.0f, &icon_cfg, icons_ranges);
        g_FontIconsLarge = io.Fonts->AddFontFromMemoryTTF((void*)glyphter, sizeof(glyphter), 20.0f, &icon_cfg, icons_ranges);
    }

    inline void Init(ID3D11Device* device)
    {
        if (g_Initialized) return;
        g_Initialized = true;
    }

    // =========================================================================
    // CUSTOM GHOST / RUST WIDGETS (MATCHING IMAGE 5)
    // =========================================================================

    // Circular Color Edit Swatch (matching round circles in Image 5)
    inline bool ColorEditCircle(const char* label, ImVec4* col)
    {
        ImGui::PushID(label);
        const float sz = 13.0f;
        ImVec2 avail = ImGui::GetContentRegionAvail();
        ImVec2 cur = ImGui::GetCursorPos();

        ImVec2 btn_pos = ImVec2(cur.x + avail.x - sz - 2.0f, cur.y + 1.0f);
        ImGui::SetCursorPos(btn_pos);

        bool clicked = ImGui::InvisibleButton("##cbtn", ImVec2(sz, sz));

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 center = ImVec2(ImGui::GetItemRectMin().x + sz * 0.5f, ImGui::GetItemRectMin().y + sz * 0.5f);

        dl->AddCircleFilled(center, sz * 0.5f, ImColor(col->x, col->y, col->z, col->w), 32);
        dl->AddCircle(center, sz * 0.5f, IM_COL32(45, 45, 55, 255), 32, 1.0f);

        char popup_id[64];
        snprintf(popup_id, sizeof(popup_id), "##pop_%s", label);
        if (clicked) {
            ImGui::OpenPopup(popup_id);
        }

        bool changed = false;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.08f, 0.08f, 0.10f, 0.98f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.26f, 0.20f, 0.42f, 1.0f));

        if (ImGui::BeginPopup(popup_id)) {
            ImGuiColorEditFlags flags = ImGuiColorEditFlags_AlphaBar 
                                      | ImGuiColorEditFlags_NoSidePreview 
                                      | ImGuiColorEditFlags_NoInputs 
                                      | ImGuiColorEditFlags_PickerHueBar;
            changed = ImGui::ColorPicker4("##picker", &col->x, flags);

            ImGui::Dummy(ImVec2(0, 4));
            ImGui::Separator();
            ImGui::Dummy(ImVec2(0, 4));

            // Quick color presets row (Red, Green, Blue, Yellow, Cyan, Purple, Pink, Orange, White, Grey)
            static const ImVec4 presets[] = {
                ImVec4(1.0f, 0.20f, 0.20f, 1.0f),
                ImVec4(0.20f, 0.90f, 0.30f, 1.0f),
                ImVec4(0.20f, 0.55f, 1.00f, 1.0f),
                ImVec4(1.00f, 0.85f, 0.10f, 1.0f),
                ImVec4(0.15f, 0.95f, 0.95f, 1.0f),
                ImVec4(0.70f, 0.25f, 1.00f, 1.0f),
                ImVec4(1.00f, 0.40f, 0.75f, 1.0f),
                ImVec4(1.00f, 0.55f, 0.10f, 1.0f),
                ImVec4(1.00f, 1.00f, 1.00f, 1.0f),
                ImVec4(0.45f, 0.45f, 0.50f, 1.0f)
            };

            for (int pi = 0; pi < 10; pi++) {
                if (pi > 0) ImGui::SameLine(0, 5);
                ImGui::PushID(pi);
                if (ImGui::ColorButton("##preset", presets[pi], ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_NoTooltip, ImVec2(18, 18))) {
                    col->x = presets[pi].x;
                    col->y = presets[pi].y;
                    col->z = presets[pi].z;
                    changed = true;
                }
                ImGui::PopID();
            }

            ImGui::EndPopup();
        }

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(3);
        ImGui::PopID();
        return changed;
    }

    inline bool ColorEditCircle(const char* label, ImColor* col)
    {
        ImVec4 c = (ImVec4)*col;
        if (ColorEditCircle(label, &c)) {
            *col = ImColor(c);
            return true;
        }
        return false;
    }

    // Color Picker row (Text on left, Circle on right)
    inline void ColorPickerRow(const char* label, ImColor* col)
    {
        ImGui::PushFont(g_FontNormal ? g_FontNormal : ImGui::GetFont());
        ImGui::TextColored(ImVec4(0.85f, 0.85f, 0.85f, 1.0f), "%s", label);
        ImGui::SameLine();
        ColorEditCircle(label, col);
        ImGui::PopFont();
    }

    inline void ColorPickerRowVec(const char* label, ImVec4* col)
    {
        ImGui::PushFont(g_FontNormal ? g_FontNormal : ImGui::GetFont());
        ImGui::TextColored(ImVec4(0.85f, 0.85f, 0.85f, 1.0f), "%s", label);
        ImGui::SameLine();
        ColorEditCircle(label, col);
        ImGui::PopFont();
    }

    // Keybind picker
    inline void Keybind(const char* label, int* key, int* mode = nullptr)
    {
        ImGui::PushFont(g_FontNormal ? g_FontNormal : ImGui::GetFont());

        static const char* KeyNamesShort[] = {
            "NONE","M1","M2","BRK","M3","M4","M5","","BS","TAB","","","CLR","ENT","","",
            "SHIFT","CTRL","ALT","PAUSE","CAPS","","","","","","","ESC","","","","",
            "SPACE","PGUP","PGDN","END","HOME","LEFT","UP","RIGHT","DOWN","","","","PRT","INS","DEL","",
            "0","1","2","3","4","5","6","7","8","9","","","","","","",
            "","A","B","C","D","E","F","G","H","I","J","K","L","M","N","O",
            "P","Q","R","S","T","U","V","W","X","Y","Z","LWIN","RWIN","","","",
            "NUM0","NUM1","NUM2","NUM3","NUM4","NUM5","NUM6","NUM7","NUM8","NUM9",
            "NUM*","NUM+","","NUM-","NUM.","NUM/",
            "F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12"
        };
        const int key_names_count = 124;

        bool capturing = (g_CapturingKey == key);

        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_Border, capturing ? g_AccentColor : ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Button, capturing ? ImVec4(g_AccentColor.x * 0.4f, g_AccentColor.y * 0.4f, g_AccentColor.z * 0.4f, 1.0f) : ImVec4(0.09f, 0.09f, 0.11f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.15f, 0.18f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, g_AccentColor);

        char btn_lbl[128];
        if (capturing) {
            snprintf(btn_lbl, sizeof(btn_lbl), "[...] %s##kb_%s", Tr("Press Key", "Нажмите клавишу"), label);
        } else {
            const char* kname = (*key > 0 && *key < key_names_count) ? KeyNamesShort[*key] : "NONE";
            snprintf(btn_lbl, sizeof(btn_lbl), "%s: [%s]##kb_%s", label, kname, label);
        }

        float btn_w = (mode != nullptr) ? (ImGui::GetContentRegionAvail().x - 46.0f) : ImGui::GetContentRegionAvail().x;
        if (ImGui::Button(btn_lbl, ImVec2(btn_w, 22.0f))) {
            if (capturing) g_CapturingKey = nullptr;
            else g_CapturingKey = key;
        }

        if (capturing) {
            for (int vk = 1; vk < 256; vk++) {
                if (GetAsyncKeyState(vk) & 0x8000) {
                    *key = vk;
                    g_CapturingKey = nullptr;
                    break;
                }
            }
        }

        ImGui::PopStyleColor(4);

        if (mode != nullptr) {
            ImGui::SameLine(0, 4);
            bool is_tgl = (*mode == 1);
            ImGui::PushStyleColor(ImGuiCol_Button, is_tgl ? g_AccentColor : ImVec4(0.11f, 0.11f, 0.13f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, g_AccentColor);
            ImGui::PushStyleColor(ImGuiCol_Text, is_tgl ? ImVec4(1,1,1,1) : ImVec4(0.6f, 0.6f, 0.6f, 1));

            char mode_id[64];
            snprintf(mode_id, sizeof(mode_id), "%s##kbmode_%s", is_tgl ? "TGL" : "HLD", label);
            if (ImGui::Button(mode_id, ImVec2(42.0f, 22.0f))) {
                *mode = is_tgl ? 0 : 1;
            }
            ImGui::PopStyleColor(4);
        }

        ImGui::PopStyleVar(2);
        ImGui::PopFont();
    }

    // Ghost Checkbox with Filled Purple Box & White Checkmark (Matching Image 5)
    inline bool Checkbox(const char* label, bool* v, int* key = nullptr, int* keyMode = nullptr, ImColor* col = nullptr, ImVec4* colVec = nullptr)
    {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiContext& g_im = *GImGui;
        const ImGuiStyle& style = g_im.Style;
        const ImGuiID id = window->GetID(label);
        const ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);

        const float square_sz = 15.0f;
        const ImVec2 pos = window->DC.CursorPos;
        const ImRect total_bb(pos, pos + ImVec2(square_sz + (label_size.x > 0.0f ? 8.0f + label_size.x : 0.0f), square_sz + 4.0f));
        ImGui::ItemSize(total_bb, 0.0f);
        if (!ImGui::ItemAdd(total_bb, id)) return false;

        bool hovered, held;
        bool pressed = ImGui::ButtonBehavior(total_bb, id, &hovered, &held);
        if (pressed) {
            *v = !(*v);
            ImGui::MarkItemEdited(id);
        }

        const ImRect check_bb(pos + ImVec2(0, 2.0f), pos + ImVec2(square_sz, 2.0f + square_sz));
        ImDrawList* dl = window->DrawList;

        if (*v) {
            dl->AddRectFilled(check_bb.Min, check_bb.Max, ImColor(g_AccentColor), 3.0f);
            ImGui::RenderCheckMark(dl, check_bb.Min + ImVec2(3.0f, 3.0f), IM_COL32(255, 255, 255, 255), square_sz - 6.0f);
        } else {
            dl->AddRectFilled(check_bb.Min, check_bb.Max, IM_COL32(18, 18, 22, 255), 3.0f);
            dl->AddRect(check_bb.Min, check_bb.Max, hovered ? IM_COL32(65, 65, 80, 255) : IM_COL32(38, 38, 48, 255), 3.0f, 0, 1.0f);
        }

        ImVec2 label_pos = ImVec2(check_bb.Max.x + 8.0f, check_bb.Min.y + 0.5f);
        ImU32 text_col = *v ? IM_COL32(235, 235, 240, 255) : (hovered ? IM_COL32(195, 195, 205, 255) : IM_COL32(145, 145, 155, 255));
        dl->AddText(label_pos, text_col, label);

        if (col != nullptr) {
            ImGui::SameLine();
            ColorEditCircle(label, col);
        } else if (colVec != nullptr) {
            ImGui::SameLine();
            ColorEditCircle(label, colVec);
        }

        if (key != nullptr) {
            ImGui::SameLine();
            static const char* KeyNamesShort[] = {
                "NONE","M1","M2","BRK","M3","M4","M5","","BS","TAB","","","CLR","ENT","","",
                "SHIFT","CTRL","ALT","PAUSE","CAPS","","","","","","","ESC","","","","",
                "SPACE","PGUP","PGDN","END","HOME","LEFT","UP","RIGHT","DOWN","","","","PRT","INS","DEL","",
                "0","1","2","3","4","5","6","7","8","9","","","","","","",
                "","A","B","C","D","E","F","G","H","I","J","K","L","M","N","O",
                "P","Q","R","S","T","U","V","W","X","Y","Z","LWIN","RWIN","","","",
                "NUM0","NUM1","NUM2","NUM3","NUM4","NUM5","NUM6","NUM7","NUM8","NUM9",
                "NUM*","NUM+","","NUM-","NUM.","NUM/",
                "F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12"
            };
            bool capturing = (g_CapturingKey == key);
            char k_lbl[64];
            if (capturing) snprintf(k_lbl, sizeof(k_lbl), "...##ikb_%s", label);
            else snprintf(k_lbl, sizeof(k_lbl), "%s##ikb_%s", (*key > 0 && *key < 124) ? KeyNamesShort[*key] : "NONE", label);

            float right_off = (col != nullptr || colVec != nullptr) ? 75.0f : 55.0f;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - right_off);

            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3.0f);
            ImGui::PushStyleColor(ImGuiCol_Button, capturing ? g_AccentColor : ImVec4(0.12f, 0.12f, 0.14f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, g_AccentColor);
            if (ImGui::Button(k_lbl, ImVec2(50.0f, 18.0f))) {
                if (capturing) g_CapturingKey = nullptr;
                else g_CapturingKey = key;
            }
            if (capturing) {
                for (int vk = 1; vk < 256; vk++) {
                    if (GetAsyncKeyState(vk) & 0x8000) {
                        *key = vk;
                        g_CapturingKey = nullptr;
                        break;
                    }
                }
            }
            ImGui::PopStyleColor(3);
            ImGui::PopStyleVar();
        }

        return pressed;
    }

    // Ghost Slider Float (Label Left, Value Right, Track with Purple Fill & White Thumb)
    inline bool SliderFloat(const char* label, float* v, float mn, float mx, const char* fmt = "%.1f")
    {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiContext& g_im = *GImGui;
        const ImGuiStyle& style = g_im.Style;
        const ImGuiID id = window->GetID(label);

        char val_buf[64];
        snprintf(val_buf, sizeof(val_buf), fmt, *v);

        const float w = ImGui::GetContentRegionAvail().x;
        const float label_h = 16.0f;
        const float track_h = 4.0f;
        const float total_h = label_h + track_h + 8.0f;

        const ImVec2 pos = window->DC.CursorPos;
        const ImRect total_bb(pos, pos + ImVec2(w, total_h));
        ImGui::ItemSize(total_bb, 0.0f);
        if (!ImGui::ItemAdd(total_bb, id)) return false;

        const ImRect track_bb(pos + ImVec2(0, label_h + 3.0f), pos + ImVec2(w, label_h + 3.0f + track_h));

        bool hovered, held;
        ImGui::ButtonBehavior(track_bb, id, &hovered, &held);

        if (held) {
            float mouse_x = g_im.IO.MousePos.x;
            float norm = ImClamp((mouse_x - track_bb.Min.x) / track_bb.GetWidth(), 0.0f, 1.0f);
            *v = mn + norm * (mx - mn);
            ImGui::MarkItemEdited(id);
        }

        float norm = ImClamp((*v - mn) / (mx - mn), 0.0f, 1.0f);
        float grab_x = track_bb.Min.x + norm * track_bb.GetWidth();

        ImDrawList* dl = window->DrawList;

        dl->AddText(pos, IM_COL32(180, 180, 190, 255), label);
        ImVec2 val_sz = ImGui::CalcTextSize(val_buf);
        dl->AddText(ImVec2(pos.x + w - val_sz.x, pos.y), IM_COL32(230, 230, 240, 255), val_buf);

        dl->AddRectFilled(track_bb.Min, track_bb.Max, IM_COL32(24, 24, 30, 255), 2.0f);

        if (norm > 0.001f) {
            dl->AddRectFilled(track_bb.Min, ImVec2(grab_x, track_bb.Max.y), ImColor(g_AccentColor), 2.0f);
        }

        dl->AddCircleFilled(ImVec2(grab_x, track_bb.GetCenter().y), 5.5f, IM_COL32(240, 240, 245, 255), 32);
        dl->AddCircle(ImVec2(grab_x, track_bb.GetCenter().y), 5.5f, ImColor(g_AccentColor), 32, 1.2f);

        return held;
    }

    // Ghost Slider Int
    inline bool SliderInt(const char* label, int* v, int mn, int mx, const char* fmt = "%d")
    {
        float fval = (float)*v;
        bool changed = SliderFloat(label, &fval, (float)mn, (float)mx, fmt);
        *v = (int)fval;
        return changed;
    }

    // Ghost Styled Combo Box (Full width, label on top, never truncated, sleek purple dropdown)
    inline bool Combo(const char* label, int* v, const char* const* items, int count)
    {
        if (!items || count <= 0 || !v) return false;
        if (*v < 0 || *v >= count) *v = 0;

        ImGui::PushID(label);

        // 1. Draw Label cleanly with 100% available width so it never truncates
        if (label && label[0]) {
            ImGui::PushFont(g_FontNormal ? g_FontNormal : ImGui::GetFont());
            ImGui::TextColored(ImVec4(0.78f, 0.78f, 0.83f, 1.0f), "%s", label);
            ImGui::PopFont();
            ImGui::Dummy(ImVec2(0, 1));
        }

        // 2. Draw Combo Selector Button (Spans 100% available width, height 24px)
        const float w = ImGui::GetContentRegionAvail().x;
        const float h = 24.0f;
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const ImRect bb(pos, ImVec2(pos.x + w, pos.y + h));

        ImGuiWindow* window = ImGui::GetCurrentWindow();
        const ImGuiID id = window->GetID("##cbtn");
        ImGui::ItemSize(bb, 0.0f);
        if (!ImGui::ItemAdd(bb, id)) {
            ImGui::PopID();
            return false;
        }

        bool hovered, held;
        bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);

        char popup_name[64];
        snprintf(popup_name, sizeof(popup_name), "##cpop_%s", label);

        if (pressed) {
            ImGui::OpenPopup(popup_name);
        }

        ImDrawList* dl = ImGui::GetWindowDrawList();

        // Background & Border
        ImU32 bg_col = hovered ? IM_COL32(24, 24, 30, 255) : IM_COL32(14, 14, 18, 255);
        ImU32 border_col = hovered ? ImGui::GetColorU32(g_AccentColor) : IM_COL32(36, 36, 46, 255);
        dl->AddRectFilled(bb.Min, bb.Max, bg_col, 3.0f);
        dl->AddRect(bb.Min, bb.Max, border_col, 3.0f, 0, 1.0f);

        // Selected item text
        ImFont* font = g_FontNormal ? g_FontNormal : ImGui::GetFont();
        float fs = 13.0f;
        const char* cur_text = items[*v];
        ImVec2 text_pos = ImVec2(bb.Min.x + 8.0f, bb.Min.y + (h - fs) * 0.5f);
        dl->AddText(font, fs, text_pos, IM_COL32(235, 235, 242, 255), cur_text);

        // Elegant chevron / down arrow on right
        float arrow_x = bb.Max.x - 14.0f;
        float arrow_y = bb.Min.y + h * 0.5f;
        dl->AddTriangleFilled(
            ImVec2(arrow_x - 4.0f, arrow_y - 2.0f),
            ImVec2(arrow_x + 4.0f, arrow_y - 2.0f),
            ImVec2(arrow_x, arrow_y + 3.0f),
            hovered ? ImGui::GetColorU32(g_AccentColor) : IM_COL32(150, 150, 165, 255)
        );

        // 3. Dropdown Popup
        bool value_changed = false;
        ImGui::SetNextWindowPos(ImVec2(bb.Min.x, bb.Max.y + 2.0f));
        ImGui::SetNextWindowSizeConstraints(ImVec2(w, 20.0f), ImVec2(w, 210.0f));

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4, 4));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 4.0f);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.08f, 0.08f, 0.10f, 0.98f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.26f, 0.20f, 0.42f, 1.0f));

        if (ImGui::BeginPopup(popup_name, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize))
        {
            for (int i = 0; i < count; i++)
            {
                bool is_selected = (*v == i);
                ImGui::PushID(i);

                ImVec2 item_pos = ImGui::GetCursorScreenPos();
                ImVec2 item_sz = ImVec2(w - 8.0f, 22.0f);
                ImRect item_bb(item_pos, ImVec2(item_pos.x + item_sz.x, item_pos.y + item_sz.y));

                ImGuiID item_id = ImGui::GetID("##item");
                ImGui::ItemSize(item_bb, 0.0f);
                if (ImGui::ItemAdd(item_bb, item_id))
                {
                    bool item_hov, item_held;
                    if (ImGui::ButtonBehavior(item_bb, item_id, &item_hov, &item_held))
                    {
                        *v = i;
                        value_changed = true;
                        ImGui::CloseCurrentPopup();
                    }

                    ImDrawList* pop_dl = ImGui::GetWindowDrawList();
                    if (is_selected) {
                        pop_dl->AddRectFilled(item_bb.Min, item_bb.Max, ImColor(g_AccentColor), 3.0f);
                    } else if (item_hov) {
                        pop_dl->AddRectFilled(item_bb.Min, item_bb.Max, IM_COL32(35, 30, 48, 255), 3.0f);
                    }

                    ImU32 item_text_col = is_selected ? IM_COL32(255, 255, 255, 255) : (item_hov ? IM_COL32(235, 235, 245, 255) : IM_COL32(175, 175, 185, 255));
                    pop_dl->AddText(font, fs, ImVec2(item_bb.Min.x + 8.0f, item_bb.Min.y + (22.0f - fs) * 0.5f), item_text_col, items[i]);
                }

                ImGui::PopID();
            }
            ImGui::EndPopup();
        }

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
        ImGui::PopID();

        ImGui::Dummy(ImVec2(0, 3));
        return value_changed;
    }

    // Position Combo (9 distinct positions)
    inline void PositionCombo(const char* label, int* pos)
    {
        static const char* items_en[] = {
            "Left", "Right", "Bottom", "Top",
            "Top-Left", "Top-Right", "Bottom-Left", "Bottom-Right", "Center"
        };
        static const char* items_ru[] = {
            "Слева", "Справа", "Снизу", "Сверху",
            "Сверху-Слева", "Сверху-Справа", "Снизу-Слева", "Снизу-Справа", "По центру"
        };
        Combo(label, pos, (g_Lang == 1) ? items_ru : items_en, 9);
    }

    // Snapline Origin Combo (Bottom, Center, Top)
    inline void SnaplineOriginCombo(const char* label, int* origin)
    {
        static const char* items_en[] = { "Bottom of screen", "Center of screen", "Top of screen" };
        static const char* items_ru[] = { "Снизу экрана", "Центр экрана", "Сверху экрана" };
        Combo(label, origin, (g_Lang == 1) ? items_ru : items_en, 3);
    }

    // Ghost Frame Button
    inline bool Button(const char* label, ImVec2 sz = ImVec2(0, 0), ImVec4 custom_col = ImVec4(0,0,0,0))
    {
        ImGui::PushFont(g_FontNormal ? g_FontNormal : ImGui::GetFont());
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);

        bool use_custom = (custom_col.w > 0.0f);
        ImVec4 base_bg = use_custom ? custom_col : ImVec4(0.10f, 0.10f, 0.12f, 1.0f);
        ImVec4 hov_bg  = use_custom ? ImVec4(custom_col.x * 1.15f, custom_col.y * 1.15f, custom_col.z * 1.15f, 1.0f) : g_AccentColor;
        ImVec4 act_bg  = use_custom ? ImVec4(custom_col.x * 1.30f, custom_col.y * 1.30f, custom_col.z * 1.30f, 1.0f) : ImVec4(g_AccentColor.x * 1.15f, g_AccentColor.y * 1.15f, g_AccentColor.z * 1.15f, 1.0f);

        ImGui::PushStyleColor(ImGuiCol_Border, use_custom ? custom_col : ImVec4(0.20f, 0.20f, 0.24f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Button, base_bg);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hov_bg);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, act_bg);

        if (sz.x == 0.0f) sz.x = ImGui::GetContentRegionAvail().x;
        if (sz.y == 0.0f) sz.y = 24.0f;

        bool pressed = ImGui::Button(label, sz);

        ImGui::PopStyleColor(4);
        ImGui::PopStyleVar(2);
        ImGui::PopFont();
        return pressed;
    }

    // Ghost Child Container
    inline void BeginChildContainer(const char* title, ImVec2 size = ImVec2(0, 0))
    {
        ImGui::BeginGroup();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.06f, 0.06f, 0.065f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.13f, 0.13f, 0.15f, 1.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 4.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 12));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 8));

        char child_id[128];
        snprintf(child_id, sizeof(child_id), "##c_%s", title);
        ImGui::BeginChild(child_id, size, true, 0);

        if (title && title[0]) {
            ImGui::PushFont(g_FontNormal ? g_FontNormal : ImGui::GetFont());
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.50f, 0.50f, 0.55f, 1.0f));
            ImGui::TextUnformatted(title);
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::Dummy(ImVec2(0, 2));
        }
    }

    inline void EndChildContainer()
    {
        ImGui::EndChild();
        ImGui::PopStyleVar(4);
        ImGui::PopStyleColor(2);
        ImGui::EndGroup();
    }

    // =========================================================================
    // SEARCH RESULTS RENDERER ("Сделай что бы поиск работал")
    // =========================================================================
    inline void RenderSearchResults(float content_w, float page_h)
    {
        BeginChildContainer(Tr("Search Results", "Результаты Поиска"), ImVec2(content_w, page_h));
        {
            std::string q = g_SearchBuf;
            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.65f, 1.0f), "%s \"%s\":", Tr("Settings matching", "Настройки по запросу"), g_SearchBuf);
            ImGui::Dummy(ImVec2(0, 4));

            int count = 0;
            auto SearchRow = [&](const char* cat, const char* name, auto widget_fn) {
                if (StrContainsLower(name, q) || StrContainsLower(cat, q)) {
                    count++;
                    ImGui::PushID(count);
                    ImGui::TextColored(ImVec4(0.45f, 0.45f, 0.50f, 1.0f), "%s", cat);
                    widget_fn();
                    ImGui::Separator();
                    ImGui::Dummy(ImVec2(0, 2));
                    ImGui::PopID();
                }
            };

            // Aimbot items
            SearchRow("AimAssistance > Aimbot", "Enable Aim (Vector Aimbot)", [&]() {
                Checkbox(Tr("Enable Aim", "Включить Аимбот"), &g.VectorAim, &g.VectorKey, &g.VectorKeyMode);
            });
            SearchRow("AimAssistance > Aimbot", "Aim FOV", [&]() {
                SliderFloat(Tr("Aim FOV", "Радиус FOV"), &g.VectorFOV, 10.0f, 600.0f, "%.0f");
            });
            SearchRow("AimAssistance > Aimbot", "Smooth (Aimbot Smoothness)", [&]() {
                SliderFloat(Tr("Smooth", "Плавность"), &g.VectorSmooth, 1.0f, 25.0f, "%.1f");
            });
            SearchRow("AimAssistance > Aimbot", "Silent Aim", [&]() {
                Checkbox(Tr("Silent Aim", "Сайлент Аим"), &g.SilentAim, &g.SilentKey, &g.SilentKeyMode);
            });
            SearchRow("AimAssistance > Aimbot", "Silent Wallshot", [&]() {
                Checkbox(Tr("Silent Wallshot", "Сайлент Сквозь Стены"), &g.SilentWallshot);
            });
            SearchRow("AimAssistance > Aimbot", "Triggerbot", [&]() {
                Checkbox(Tr("Triggerbot", "Триггербот"), &g.Triggerbot, &g.TriggerKey, &g.TriggerKeyMode);
            });
            SearchRow("AimAssistance > Drawing", "Draw Aim Fov", [&]() {
                Checkbox(Tr("Draw Aim Fov", "Отрисовка Aim Fov"), &g.VectorDrawFOV);
                ColorPickerRow(Tr("Aim Fov Color", "Цвет Aim Fov"), &g.VectorFOVColor);
            });

            // Visuals items
            SearchRow("Visuals > ESP", "Master ESP", [&]() {
                Checkbox(Tr("Enable ESP", "Включить ESP"), &g.ESP);
            });
            SearchRow("Visuals > ESP", "2D Box", [&]() {
                Checkbox(Tr("Box", "Боксы"), &g.ESP_Box);
                ColorPickerRow(Tr("Box Color", "Цвет Боксов"), &g.ESP_BoxColor);
            });
            SearchRow("Visuals > ESP", "Weapon Icon", [&]() {
                Checkbox(Tr("Weapon Icon", "Иконка Оружия"), &g.ESP_WeaponIcon);
                ColorPickerRow(Tr("Icon Color", "Цвет Иконки"), &g.ESP_WeaponIconColor);
            });
            SearchRow("Visuals > ESP", "Health Bar", [&]() {
                Checkbox(Tr("Health", "Здоровье"), &g.ESP_HealthBar);
                ColorPickerRow(Tr("Health Color", "Цвет Здоровья"), &g.ESP_HealthColor);
                PositionCombo(Tr("HP Bar Position", "Расположение HP Бара"), &g.ESP_HealthBarPos);
            });
            SearchRow("Visuals > ESP", "Distance", [&]() {
                Checkbox(Tr("Distance", "Дистанция"), &g.ESP_Distance);
                ColorPickerRow(Tr("Distance Color", "Цвет Дистанции"), &g.ESP_DistanceColor);
            });
            SearchRow("Visuals > ESP", "Skeleton", [&]() {
                bool skel = g.ESP_Skeleton2;
                if (Checkbox(Tr("Skeleton", "Скелет"), &skel)) {
                    g.ESP_Skeleton2 = skel;
                    g.ESP_Skeleton = skel;
                }
                ColorPickerRow(Tr("Skeleton Color", "Цвет Скелета"), &g.ESP_SkeletonColor);
                SliderFloat(Tr("Skeleton Thickness", "Толщина Скелета"), &g.ESP_SkeletonThickness, 0.5f, 4.0f, "%.1f px");
            });
            SearchRow("Visuals > ESP", "Snaplines (Lines)", [&]() {
                Checkbox(Tr("Snaplines", "Линии (Snaplines)"), &g.ESP_Line);
                ColorPickerRow(Tr("Snapline Color", "Цвет Линий"), &g.col_Visible);
                SnaplineOriginCombo(Tr("Snapline Origin", "Откуда вести линии"), &g.ESP_LineOrigin);
            });
            SearchRow("Visuals > ESP", "Armor (Bar & Text)", [&]() {
                Checkbox(Tr("Armor Bar", "Полоса Брони"), &g.ESP_ArmorBar);
                PositionCombo(Tr("Armor Bar Pos", "Позиция Armor Бара"), &g.ESP_ArmorBarPos);
                Checkbox(Tr("Armor Text", "Текст Брони"), &g.ESP_Armor);
                ColorPickerRow(Tr("Armor Color", "Цвет Брони"), &g.ESP_ArmorColor);
            });
            SearchRow("Visuals > Friends", "Friends ESP", [&]() {
                Checkbox(Tr("Enable Friend ESP", "Включить ESP Друзей"), &g.FriendESP_Enabled);
                Keybind(Tr("Add Nearby Key", "Клавиша Добавления"), &g.FriendAddNearbyKey);
                SliderFloat(Tr("Friend Radius", "Радиус Добавления"), &g.FriendRadius, 5.0f, 200.0f, "%.0f m");
                ColorPickerRow(Tr("Friend Box Color", "Цвет Боксов Друзей"), &g.FriendESP_BoxColor);
            });
            SearchRow("Visuals > Arrows & Weapons", "Offscreen Arrows", [&]() {
                Checkbox(Tr("Enable Arrows", "Включить Стрелки"), &g.ESP_Arrows);
                ColorPickerRow(Tr("Arrow Color", "Цвет Стрелок"), &g.ESP_ArrowColor);
                SliderFloat(Tr("Arrow Radius / FOV", "Радиус Стрелок"), &g.ESP_ArrowFOV, 50.0f, 350.0f, "%.0f px");
            });

            // Weapon items
            SearchRow("Weapon > Exploits", "No Recoil", [&]() {
                Checkbox(Tr("No Recoil", "Анти-Отдача"), &g.NoRecoil);
            });
            SearchRow("Weapon > Exploits", "No Spread", [&]() {
                Checkbox(Tr("No Spread", "Анти-Разброс"), &g.NoSpread);
            });
            SearchRow("Weapon > Exploits", "No Reload", [&]() {
                Checkbox(Tr("No Reload", "Быстрая Перезарядка (No Reload)"), &g.NoReload);
            });
            SearchRow("Weapon > Exploits", "Damager", [&]() {
                Checkbox(Tr("Damager (Full-Auto)", "Дамагер (Зажать ЛКМ и стрелять бесконечно)"), &g.Damager);
            });
            SearchRow("Weapon > Custom Crosshair", "Crosshair", [&]() {
                Checkbox(Tr("Custom Crosshair", "Кастомный Прицел"), &g.Crosshair);
                ColorPickerRow(Tr("Crosshair Color", "Цвет Прицела"), &g.CrosshairColor);
            });

            // Movement items
            SearchRow("Miscellaneous > Movement", "Noclip", [&]() {
                Checkbox(Tr("Noclip", "Ноуклип"), &g.Noclip, &g.NoclipKey);
                SliderFloat(Tr("Noclip Speed", "Скорость Ноуклипа"), &g.NoclipSpeed, 0.05f, 2.0f, "%.2f");
            });
            SearchRow("Miscellaneous > Movement", "Waypoint Teleport", [&]() {
                Checkbox(Tr("Waypoint Teleport", "Телепорт на Метку"), &g.TpWaypoint, &g.TpWaypointKey);
            });
            SearchRow("Miscellaneous > Movement", "Skip Animation", [&]() {
                Checkbox(Tr("Skip Animation", "Сброс Анимаций"), &g.SkipAnimEnabled, &g.SkipAnimKey);
                if (Button(Tr("Skip Animation Now", "Сбросить Сейчас"))) g.SkipAnimEnabled = true;
            });

            // Misc & Security
            SearchRow("Miscellaneous > Misc", "Godmode", [&]() {
                Checkbox(Tr("Godmode", "Бессмертие"), &g.Godmode);
            });
            SearchRow("Miscellaneous > Misc", "Fast Run Speed", [&]() {
                Checkbox(Tr("Fast Run", "Быстрый Бег"), &g.FastRun);
                SliderFloat(Tr("Run Speed", "Скорость Бега"), &g.FastRunSpeed, 1.0f, 10.0f, "%.1fx");
            });
            SearchRow("Configs > Security", "StreamProof (OBS Bypass)", [&]() {
                Checkbox(Tr("StreamProof (OBS Bypass)", "Скрытие на Записи / OBS"), &g.StreamProof);
            });
            SearchRow("Miscellaneous > HUDs", "Player Count HUD", [&]() {
                Checkbox(Tr("Player Count HUD", "Счетчик Игроков"), &g.PlayerCount);
            });
            SearchRow("Miscellaneous > HUDs", "Keybinds HUD", [&]() {
                Checkbox(Tr("Keybinds HUD", "Окно Кейбиндов"), &g.ShowKeybinds);
            });
            SearchRow("Miscellaneous > HUDs", "Watermark", [&]() {
                Checkbox(Tr("Watermark", "Водяной Знак"), &g_ShowWatermark);
            });

            if (count == 0) {
                ImGui::TextDisabled("%s", Tr("No settings found matching your query.", "Настроек по вашему запросу не найдено."));
            }
        }
        EndChildContainer();
    }

    // =========================================================================
    // TAB 0: AIMBOT (AimAssistance)
    // =========================================================================
    inline void RenderAimbotTab(float col_w, float col_h)
    {
        static const char* bones_en[] = { "Nearest", "Head", "Neck", "Chest", "Pelvis", "Left Hand", "Right Hand", "Left Ankle", "Right Ankle", "Left Foot", "Right Foot" };
        static const char* bones_ru[] = { "Ближайшая", "Голова", "Шея", "Грудь", "Таз", "Левая рука", "Правая рука", "Левая лодыжка", "Правая лодыжка", "Левая стопа", "Правая стопа" };

        int sub = g_SubTabs[0];
        if (sub == 0) // General
        {
            BeginChildContainer(Tr("Aimbot", "Аимбот"), ImVec2(col_w, col_h));
            {
                Checkbox(Tr("Enable Aim", "Включить Аимбот"), &g.VectorAim, &g.VectorKey, &g.VectorKeyMode);

                Combo(Tr("Bone", "Кость Прицеливания"), &g.VectorBone, (g_Lang == 1) ? bones_ru : bones_en, 11);

                SliderFloat(Tr("Fov", "Радиус FOV"), &g.VectorFOV, 10.0f, 600.0f, "%.0f");
                SliderFloat(Tr("Smooth", "Плавность"), &g.VectorSmooth, 1.0f, 25.0f, "%.1f");
                SliderFloat(Tr("Max Distance", "Макс. Дистанция"), &g.VectorMaxDist, 20.0f, 1000.0f, "%.0f m");
            }
            EndChildContainer();

            ImGui::SameLine(0, 8);

            BeginChildContainer(Tr("Filters", "Фильтры"), ImVec2(col_w, col_h));
            {
                Checkbox(Tr("Visible Check", "Проверка Видимости"), &g.VectorVisibleOnly);
                Checkbox(Tr("Ignore Dead", "Игнорировать Мертвых"), &g.VectorIgnoreDead);
                Checkbox(Tr("Ignore Team", "Игнорировать Друзей/Команду"), &g.VectorIgnoreFriends);

                ImGui::Dummy(ImVec2(0, 6));
                ImGui::Separator();
                ImGui::Dummy(ImVec2(0, 4));

                Checkbox(Tr("Silent Aim", "Сайлент Аим"), &g.SilentAim, &g.SilentKey, &g.SilentKeyMode);
                Combo(Tr("Silent Bone", "Кость Сайлента"), &g.SilentBone, (g_Lang == 1) ? bones_ru : bones_en, 11);
                SliderFloat(Tr("Silent FOV", "Радиус Сайлента"), &g.SilentFOV, 10.0f, 400.0f, "%.0f");
                Checkbox(Tr("Silent Wallshot", "Сайлент Сквозь Стены"), &g.SilentWallshot);

                ImGui::Dummy(ImVec2(0, 4));
                Checkbox(Tr("Triggerbot", "Триггербот"), &g.Triggerbot, &g.TriggerKey, &g.TriggerKeyMode);
                SliderFloat(Tr("Reaction Delay", "Задержка Реакции"), &g.TriggerDelay, 0.0f, 250.0f, "%.0f ms");
                SliderFloat(Tr("Trigger Range", "Дистанция Триггера"), &g.TriggerMaxDist, 10.0f, 500.0f, "%.0f m");
            }
            EndChildContainer();
        }
        else if (sub == 1) // Drawing
        {
            BeginChildContainer(Tr("Drawing", "Отображение"), ImVec2(col_w, col_h));
            {
                Checkbox(Tr("Draw Aim Fov", "Отрисовка Aim Fov"), &g.VectorDrawFOV);
                ColorPickerRow(Tr("Aim Fov Color", "Цвет Aim Fov"), &g.VectorFOVColor);

                ImGui::Dummy(ImVec2(0, 6));
                Checkbox(Tr("Draw Silent Fov", "Отрисовка Silent Fov"), &g.SilentDrawFOV);
                ColorPickerRow(Tr("Silent Fov Color", "Цвет Silent Fov"), &g.SilentFOVColor);

                ImGui::Dummy(ImVec2(0, 6));
                Checkbox(Tr("Draw Aim Target", "Подсветка Текущей Цели"), &g.ESP_TargetColorEnable);
                ColorPickerRow(Tr("Aim Target Color", "Цвет Цели"), &g.ESP_TargetColor);
            }
            EndChildContainer();
        }
    }

    // =========================================================================
    // =========================================================================
    // TAB 1: VISUALS (NO CHAMS - REMOVED AS REQUESTED)
    // =========================================================================
    inline void RenderVisualsTab(float col_w, float col_h)
    {
        int sub = g_SubTabs[1];
        if (sub == 0) // Players
        {
            ImGui::BeginGroup();
            {
                BeginChildContainer(Tr("ESP Elements", "Элементы ESP"), ImVec2(col_w, col_h));
                {
                    Checkbox(Tr("Enable ESP", "Включить ESP"), &g.ESP);

                    ImGui::Dummy(ImVec2(0, 2));
                    ImGui::Separator();
                    ImGui::Dummy(ImVec2(0, 4));

                    Checkbox(Tr("Box", "Боксы"), &g.ESP_Box);
                    Checkbox(Tr("Box Fill", "Заливка Боксов"), &g.ESP_BoxFill);

                    bool skel_on = g.ESP_Skeleton2;
                    if (Checkbox(Tr("Skeleton", "Скелет"), &skel_on)) {
                        g.ESP_Skeleton2 = skel_on;
                        g.ESP_Skeleton = skel_on;
                    }
                    SliderFloat(Tr("Skeleton Thickness", "Толщина Скелета"), &g.ESP_SkeletonThickness, 0.5f, 4.0f, "%.1f px");

                    Checkbox(Tr("Snaplines", "Линии (Snaplines)"), &g.ESP_Line);
                    SnaplineOriginCombo(Tr("Snapline Origin", "Откуда вести линии"), &g.ESP_LineOrigin);

                    Checkbox(Tr("Health Bar", "Полоса Здоровья"), &g.ESP_HealthBar);
                    Checkbox(Tr("Armor Bar", "Полоса Брони"), &g.ESP_ArmorBar);
                    Checkbox(Tr("Armor Text", "Текст Брони"), &g.ESP_Armor);
                    Checkbox(Tr("Distance", "Дистанция"), &g.ESP_Distance);
                    Checkbox(Tr("Weapon Text", "Оружие в руках"), &g.ESP_Weapon);
                    Checkbox(Tr("Weapon Icon", "Иконка Оружия"), &g.ESP_WeaponIcon);
                }
                EndChildContainer();
            }
            ImGui::EndGroup();

            ImGui::SameLine(0, 8);

            ImGui::BeginGroup();
            {
                BeginChildContainer(Tr("Positions & Colors", "Позиции и Цвета"), ImVec2(col_w, col_h));
                {
                    ImGui::TextColored(ImVec4(0.75f, 0.75f, 0.85f, 1.0f), "%s", Tr("ESP Positions:", "Позиции элементов ESP:"));
                    ImGui::Dummy(ImVec2(0, 2));

                    PositionCombo(Tr("HP Bar Position", "Позиция HP Бара"), &g.ESP_HealthBarPos);
                    PositionCombo(Tr("Armor Bar Position", "Позиция Armor Бара"), &g.ESP_ArmorBarPos);
                    PositionCombo(Tr("Distance Position", "Позиция Дистанции"), &g.ESP_DistancePos);
                    PositionCombo(Tr("Weapon Position", "Позиция Оружия"), &g.ESP_WeaponPos);
                    PositionCombo(Tr("Weapon Icon Pos", "Позиция Иконки Оружия"), &g.ESP_WeaponIconPos);
                    SliderFloat(Tr("Weapon Icon Size", "Размер Иконки Оружия"), &g.ESP_WeaponIconSize, 10.0f, 40.0f, "%.0f px");

                    ImGui::Dummy(ImVec2(0, 6));
                    ImGui::Separator();
                    ImGui::Dummy(ImVec2(0, 4));

                    ImGui::TextColored(ImVec4(0.75f, 0.75f, 0.85f, 1.0f), "%s", Tr("ESP Colors & Filters:", "Цвета и Фильтры ESP:"));
                    ImGui::Dummy(ImVec2(0, 2));

                    ColorPickerRow(Tr("Box Color", "Цвет Боксов"), &g.ESP_BoxColor);
                    ColorPickerRow(Tr("Box Fill Color", "Цвет Заливки"), &g.ESP_BoxFillColor);
                    ColorPickerRow(Tr("Skeleton Color", "Цвет Скелета"), &g.ESP_SkeletonColor);
                    ColorPickerRow(Tr("Snapline Color", "Цвет Линий"), &g.col_Visible);
                    ColorPickerRow(Tr("Health Color", "Цвет Здоровья"), &g.ESP_HealthColor);
                    ColorPickerRow(Tr("Armor Color", "Цвет Брони"), &g.ESP_ArmorColor);
                    ColorPickerRow(Tr("Distance Color", "Цвет Дистанции"), &g.ESP_DistanceColor);
                    ColorPickerRow(Tr("Default Weapon Color", "Дефолтный Цвет Оружия"), &g.ESP_WeaponColor);
                    ColorPickerRow(Tr("Default Weapon Icon Color", "Дефолтный Цвет Иконки"), &g.ESP_WeaponIconColor);

                    ImGui::Dummy(ImVec2(0, 4));
                    Checkbox(Tr("Dynamic Health Color", "Динамический Цвет HP"), &g.ESP_HealthDynamicColor);
                    SliderFloat(Tr("Render Distance", "Дистанция Отрисовки"), &g.ESP_RenderDistance, 50.0f, 1000.0f, "%.0f m");
                    Checkbox(Tr("Ignore Npc", "Игнорировать NPC"), &g.TriggerIgnoreNPC);
                    Checkbox(Tr("Ignore Sleepers / Dead", "Игнорировать Мертвых"), &g.IgnoreDead);
                    Checkbox(Tr("Hold Key Only", "Только при Зажатой Клавише"), &g.ESP_HoldKey, &g.ESP_HoldKeyCode);
                }
                EndChildContainer();
            }
            ImGui::EndGroup();
        }
        else if (sub == 1) // Friends
        {
            ImGui::BeginGroup();
            {
                BeginChildContainer(Tr("Friends ESP", "ESP Друзей"), ImVec2(col_w, col_h));
                {
                    Checkbox(Tr("Enable Friend ESP", "Включить ESP Друзей"), &g.FriendESP_Enabled);
                    Checkbox(Tr("Friend Box", "Бокс Друзей"), &g.FriendESP_Box);
                    Checkbox(Tr("Friend Skeleton", "Скелет Друзей"), &g.FriendESP_Skeleton);
                    Checkbox(Tr("Friend Snapline", "Линия до Друзей"), &g.FriendESP_Line);
                    SnaplineOriginCombo(Tr("Snapline Origin##f", "Откуда вести линии##f"), &g.FriendESP_LineOrigin);

                    Checkbox(Tr("Friend Health Bar", "Полоса Здоровья##f"), &g.FriendESP_HealthBar);
                    PositionCombo(Tr("Friend HP Pos", "Позиция HP Бара##f"), &g.FriendESP_HealthBarPos);

                    Checkbox(Tr("Friend Armor Bar", "Полоса Брони##f"), &g.FriendESP_ArmorBar);
                    PositionCombo(Tr("Friend Armor Pos", "Позиция Armor Бара##f"), &g.FriendESP_ArmorBarPos);

                    Checkbox(Tr("Friend Armor Text", "Текст Брони##f"), &g.FriendESP_Armor);
                    Checkbox(Tr("Friend Distance", "Дистанция##f"), &g.FriendESP_Distance);
                    PositionCombo(Tr("Friend Dist Pos", "Позиция Дистанции##f"), &g.FriendESP_DistancePos);

                    Checkbox(Tr("Friend Weapon Text", "Оружие Друга"), &g.FriendESP_Weapon);
                    PositionCombo(Tr("Friend Weapon Pos", "Позиция Оружия##f"), &g.FriendESP_WeaponPos);

                    Checkbox(Tr("Friend Weapon Icon", "Иконка Оружия Друга"), &g.FriendESP_WeaponIcon);
                    PositionCombo(Tr("Friend Weapon Icon Pos", "Позиция Иконки Оружия##f"), &g.FriendESP_WeaponIconPos);
                }
                EndChildContainer();
            }
            ImGui::EndGroup();

            ImGui::SameLine(0, 8);

            ImGui::BeginGroup();
            {
                BeginChildContainer(Tr("Friend Management & Colors", "Управление Друзьями и Цвета"), ImVec2(col_w, col_h));
                {
                    ImGui::TextColored(ImVec4(0.85f, 0.85f, 0.90f, 1.0f), "%s", Tr("Quick Add Nearby Friends:", "Добавление друзей в радиусе:"));
                    Keybind(Tr("Add Nearby Key", "Клавиша Добавления"), &g.FriendAddNearbyKey);
                    SliderFloat(Tr("Friend Radius", "Радиус Добавления"), &g.FriendRadius, 5.0f, 200.0f, "%.0f m");
                    SliderFloat(Tr("Friend Max Dist", "Макс. Дистанция ESP Друзей"), &g.FriendMaxDist, 10.0f, 600.0f, "%.0f m");

                    ImGui::Dummy(ImVec2(0, 4));
                    ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.4f, 1.0f), "%s: %zu", Tr("Friends Count", "Друзей в списке"), g.Friends.size());
                    if (Button(Tr("Clear Friends List", "Очистить Список Друзей"))) {
                        g.Friends.clear();
                    }

                    ImGui::Dummy(ImVec2(0, 6));
                    ImGui::Separator();
                    ImGui::Dummy(ImVec2(0, 4));

                    ColorPickerRow(Tr("Friend Box Color", "Цвет Боксов"), &g.FriendESP_BoxColor);
                    ColorPickerRow(Tr("Friend Skeleton Color", "Цвет Скелета"), &g.FriendESP_SkeletonColor);
                    ColorPickerRow(Tr("Friend Snapline Color", "Цвет Линий"), &g.FriendESP_LineColor);
                    ColorPickerRow(Tr("Friend Health Color", "Цвет Здоровья"), &g.FriendESP_HealthColor);
                    ColorPickerRow(Tr("Friend Armor Color", "Цвет Брони"), &g.FriendESP_ArmorColor);
                    ColorPickerRow(Tr("Friend Distance Color", "Цвет Дистанции"), &g.FriendESP_DistanceColor);
                    ColorPickerRow(Tr("Friend Weapon Color", "Цвет Оружия"), &g.FriendESP_WeaponColor);
                    ColorPickerRow(Tr("Friend Weapon Icon Color", "Цвет Иконки Оружия"), &g.FriendESP_WeaponIconColor);
                }
                EndChildContainer();
            }
            ImGui::EndGroup();
        }
        else if (sub == 2) // Weapons & Arrows
        {
            BeginChildContainer(Tr("Offscreen Arrows", "Стрелки на Краях Экрана"), ImVec2(col_w, col_h));
            {
                Checkbox(Tr("Enable Arrows", "Включить Стрелки"), &g.ESP_Arrows);
                ColorPickerRow(Tr("Arrow Color", "Дефолтный Цвет Стрелок"), &g.ESP_ArrowColor);
                ColorPickerRow(Tr("Arrow Target / HS Color", "Цвет Цели / Головы"), &g.ESP_ArrowColor_HS);
                SliderFloat(Tr("Arrow Radius / FOV", "Радиус Стрелок (FOV)"), &g.ESP_ArrowFOV, 50.0f, 350.0f, "%.0f px");
                SliderFloat(Tr("Arrow Size", "Размер Стрелок"), &g.ESP_ArrowSize, 4.0f, 30.0f, "%.0f px");
                Checkbox(Tr("Weapon Icon on Arrow", "Иконка Оружия на Стрелке"), &g.ESP_ArrowWeaponIcon);
                SliderFloat(Tr("Arrow Icon Size", "Размер Иконки на Стрелке"), &g.ESP_ArrowWeaponIconSize, 8.0f, 36.0f, "%.0f px");
            }
            EndChildContainer();

            ImGui::SameLine(0, 8);

            BeginChildContainer(Tr("Per-Weapon Colors (In Hands & Arrows)", "Цвета Оружия (В Руках и на Стрелках)"), ImVec2(col_w, col_h));
            {
                ColorPickerRow(Tr("Default Weapon Text Color", "Дефолтный Цвет Текста Оружия"), &g.ESP_WeaponColor);
                ColorPickerRow(Tr("Default Weapon Icon Color", "Дефолтный Цвет Иконки Оружия"), &g.ESP_WeaponIconColor);

                ImGui::Dummy(ImVec2(0, 2));
                ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.65f, 1.0f), "%s", Tr("Custom colors for each weapon:", "Кастомные цвета для каждой пушки:"));

                static char wep_search[32] = "";
                ImGui::InputTextWithHint("##wepfilter", Tr("Filter weapon...", "Поиск оружия..."), wep_search, sizeof(wep_search));

                if (ImGui::BeginChild("##WepListScroll", ImVec2(0, col_h - 150), true)) {
                    for (int i = 0; i < k_all_weps_count; i++) {
                        const WepDef& w = k_all_weps[i];
                        const char* wname = (g_Lang == 1) ? w.ru : w.en;

                        if (wep_search[0] != '\0') {
                            std::string s_query = wep_search;
                            std::transform(s_query.begin(), s_query.end(), s_query.begin(), ::tolower);
                            std::string s_en = w.en; std::transform(s_en.begin(), s_en.end(), s_en.begin(), ::tolower);
                            std::string s_ru = w.ru; std::transform(s_ru.begin(), s_ru.end(), s_ru.begin(), ::tolower);
                            if (s_en.find(s_query) == std::string::npos && s_ru.find(s_query) == std::string::npos)
                                continue;
                        }

                        ImGui::PushID(i);
                        ImGui::TextUnformatted(wname);

                        // 1. Icon Color in hands
                        ImVec4& colIcon = g_wepIconCustomColors[w.hash];
                        if (colIcon.w == 0.0f && colIcon.x == 0.0f && colIcon.y == 0.0f && colIcon.z == 0.0f) colIcon = ImVec4(1,1,1,1);
                        ImGui::SameLine(col_w - 90);
                        ColorEditCircle("##icon", &colIcon);
                        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", Tr("In-hands icon color", "Цвет иконки в руках"));

                        // 2. Arrow Color
                        ImVec4& colArrow = g_arrowCustomColors[w.hash];
                        if (colArrow.w == 0.0f && colArrow.x == 0.0f && colArrow.y == 0.0f && colArrow.z == 0.0f) colArrow = ImVec4(1,1,1,1);
                        ImGui::SameLine(col_w - 60);
                        ColorEditCircle("##arrow", &colArrow);
                        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", Tr("Offscreen arrow color", "Цвет стрелки"));

                        // 3. Text Color
                        ImVec4& colText = g_wepCustomColors[w.hash];
                        if (colText.w == 0.0f && colText.x == 0.0f && colText.y == 0.0f && colText.z == 0.0f) colText = ImVec4(1,1,1,1);
                        ImGui::SameLine(col_w - 30);
                        ColorEditCircle("##text", &colText);
                        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", Tr("Weapon text color", "Цвет текста"));

                        ImGui::PopID();
                    }
                }
                ImGui::EndChild();
            }
            EndChildContainer();
        }
    }

    // =========================================================================
    // TAB 2: WEAPON (Combat)
    // =========================================================================
    inline void RenderWeaponTab(float col_w, float col_h)
    {
        BeginChildContainer(Tr("Weapon Exploits", "Эксплойты Оружия"), ImVec2(col_w, col_h));
        {
            Checkbox(Tr("No Recoil", "Анти-Отдача (No Recoil)"), &g.NoRecoil);
            Checkbox(Tr("No Spread", "Анти-Разброс (No Spread)"), &g.NoSpread);
            Checkbox(Tr("No Reload", "Быстрая Перезарядка (No Reload)"), &g.NoReload);
            Checkbox(Tr("Damager (Full-Auto)", "Дамагер (Зажать ЛКМ и стрелять бесконечно)"), &g.Damager);
            if (g.Damager) {
                SliderFloat(Tr("Shot Delay (ms)", "Задержка выстрела (мс)"), &g.DamagerDelay, 15.f, 100.f, "%.0f ms");
            }
        }
        EndChildContainer();

        ImGui::SameLine(0, 8);

        BeginChildContainer(Tr("Custom Crosshair", "Кастомный Прицел"), ImVec2(col_w, col_h));
        {
            Checkbox(Tr("Custom Crosshair", "Кастомный Прицел"), &g.Crosshair);
            ColorPickerRow(Tr("Crosshair Color", "Цвет Прицела"), &g.CrosshairColor);

            if (g.Crosshair) {
                static const char* cstyles_en[] = { "Dot", "Cross", "Circle" };
                static const char* cstyles_ru[] = { "Точка", "Крест", "Круг" };
                int cidx = (int)g.CrosshairStyle;
                if (Combo(Tr("Crosshair Style", "Стиль Прицела"), &cidx, (g_Lang == 1) ? cstyles_ru : cstyles_en, 3)) {
                    g.CrosshairStyle = (Globals::CrosshairType)cidx;
                }
                SliderFloat(Tr("Crosshair Size", "Размер Прицела"), &g.CrosshairSize, 1.0f, 30.0f, "%.0f px");
                SliderFloat(Tr("Crosshair Thickness", "Толщина Линий"), &g.CrosshairThickness, 0.5f, 6.0f, "%.1f px");
                SliderFloat(Tr("Crosshair Gap", "Зазор в Центре"), &g.CrosshairGap, 0.0f, 20.0f, "%.0f px");
            }
        }
        EndChildContainer();
    }

    // =========================================================================
    // TAB 3: MISCELLANEOUS (Movement, Misc, HUDs)
    // =========================================================================
    inline void RenderMiscTab(float col_w, float col_h)
    {
        int sub = g_SubTabs[3];
        if (sub == 0) // Movement
        {
            BeginChildContainer(Tr("Noclip", "Ноуклип"), ImVec2(col_w, col_h));
            {
                Checkbox(Tr("Noclip", "Ноуклип (Noclip)"), &g.Noclip, &g.NoclipKey);
                if (g.Noclip) {
                    SliderFloat(Tr("Noclip Speed", "Скорость Ноуклипа"), &g.NoclipSpeed, 0.05f, 2.0f, "%.2f");
                }
            }
            EndChildContainer();

            ImGui::SameLine(0, 8);

            BeginChildContainer(Tr("Waypoint Teleport & Animation Skip", "Телепорт на Метку и Скип Анимаций"), ImVec2(col_w, col_h));
            {
                Checkbox(Tr("Waypoint Teleport", "Телепорт на Метку Карты"), &g.TpWaypoint, &g.TpWaypointKey);
                Checkbox(Tr("Smooth Ground Glide", "Плавное Приземление на Землю"), &g.TpWaypointGlide);
                ImGui::Dummy(ImVec2(0, 2));
                if (Button(Tr("Teleport to Waypoint Now", "Телепортироваться Сейчас"))) {
                    g.TpWaypoint = true;
                }

                ImGui::Dummy(ImVec2(0, 6));
                ImGui::Separator();
                ImGui::Dummy(ImVec2(0, 4));

                Checkbox(Tr("Skip Animation", "Сброс Анимаций (Skip Anim)"), &g.SkipAnimEnabled, &g.SkipAnimKey);
                ImGui::Dummy(ImVec2(0, 2));
                if (Button(Tr("Skip Animation Now", "Сбросить Анимации Сейчас"))) {
                    g.SkipAnimEnabled = true;
                }
            }
            EndChildContainer();
        }
        else if (sub == 1) // Misc
        {
            BeginChildContainer(Tr("Player Exploits", "Эксплойты Игрока"), ImVec2(col_w, col_h));
            {
                Checkbox(Tr("Godmode", "Бессмертие (Godmode)"), &g.Godmode);
                Checkbox(Tr("Fast Run", "Быстрый Бег"), &g.FastRun);
                if (g.FastRun) {
                    SliderFloat(Tr("Run Speed Multiplier", "Множитель Скорости Бега"), &g.FastRunSpeed, 1.0f, 10.0f, "%.1fx");
                }
                Checkbox(Tr("Infinite Stamina", "Бесконечная Выносливость"), &g.InfiniteStamina);
                Checkbox(Tr("Anti-AFK", "Анти-АФК"), &g.AntiAFK);

                ImGui::Dummy(ImVec2(0, 4));
                ImGui::Separator();
                ImGui::Dummy(ImVec2(0, 4));

                if (Button(Tr("Give 50 Health", "Выдать 50 Здоровья"))) {
                    // cheat loop GiveHealthAmount
                }
                ImGui::Dummy(ImVec2(0, 2));
                if (Button(Tr("Suicide / Kill Self", "Самоубийство"))) {
                    // suicide trigger
                }
            }
            EndChildContainer();

            ImGui::SameLine(0, 8);

            BeginChildContainer(Tr("Information", "Информация"), ImVec2(col_w, col_h));
            {
                ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.65f, 1.0f), "%s: %s", Tr("User", "Пользователь"), g.username.empty() ? "SystemX" : g.username.c_str());
                ImGui::TextColored(ImVec4(0.25f, 0.95f, 0.45f, 1.0f), "%s: Active (Lifetime)", Tr("License", "Лицензия"));
                ImGui::Dummy(ImVec2(0, 4));
                ColorPickerRowVec(Tr("Interface Accent Color", "Акцентный Цвет Меню"), &g_AccentColor);
            }
            EndChildContainer();
        }
        else if (sub == 2) // HUDs (ONLY 1 Player Count HUD)
        {
            BeginChildContainer(Tr("Screen Overlays & HUDs", "Оверлеи и Элементы Интерфейса"), ImVec2(col_w, col_h));
            {
                Checkbox(Tr("Keybinds HUD", "Окно Активных Кейбиндов"), &g.ShowKeybinds);

                ImGui::Dummy(ImVec2(0, 2));
                Checkbox(Tr("Player Count HUD", "Счетчик Игроков Рядом"), &g.PlayerCount);
                ColorPickerRow(Tr("Player Count Color", "Цвет Счетчика Игроков"), &g.PlayerCountColor);



                ImGui::Dummy(ImVec2(0, 2));
                Checkbox(Tr("Watermark", "Водяной Знак (Watermark)"), &g_ShowWatermark);
            }
            EndChildContainer();

            ImGui::SameLine(0, 8);

            BeginChildContainer(Tr("Interface Customization", "Кастомизация Интерфейса"), ImVec2(col_w, col_h));
            {
                ColorPickerRowVec(Tr("Accent Color", "Акцентный Цвет Меню"), &g_AccentColor);
            }
            EndChildContainer();
        }
    }

    // =========================================================================
    // TAB 4: CONFIGS (PROPER RUST CLIENT STYLE WITH FILE ICONS & STREAMPROOF)
    // =========================================================================
    inline void RenderConfigsTab(float col_w, float col_h)
    {
        static char cfg_name_buf[64] = "default";
        static int selected_cfg_idx = 0;
        static std::vector<std::string> cfg_list;
        static bool cfg_init = false;
        if (!cfg_init) {
            cfg_list = configs->list();
            cfg_init = true;
        }

        // Left Container: Configurations List (Matching Rust Client lines 583-610)
        BeginChildContainer(Tr("Configurations", "Конфигурации"), ImVec2(col_w, col_h));
        {
            ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.60f, 1.0f), "%s", Tr("Saved Config Presets:", "Сохраненные пресеты:"));
            ImGui::Dummy(ImVec2(0, 2));

            // Custom Scrollable Config Item List with i_file_04 icon
            if (ImGui::BeginChild("##CfgScrollList", ImVec2(0, col_h - 100), true, 0)) {
                if (cfg_list.empty()) {
                    ImGui::TextDisabled("%s", Tr("No configs found", "Конфигов не найдено"));
                }

                for (int i = 0; i < (int)cfg_list.size(); i++) {
                    bool is_sel = (selected_cfg_idx == i);
                    ImVec2 p = ImGui::GetCursorScreenPos();
                    float row_w = ImGui::GetContentRegionAvail().x;
                    float row_h = 28.0f;
                    ImRect bb(p, p + ImVec2(row_w, row_h));

                    ImGui::PushID(i);
                    bool hovered = ImGui::IsMouseHoveringRect(bb.Min, bb.Max);
                    bool clicked = hovered && ImGui::IsMouseClicked(0);

                    if (clicked) {
                        selected_cfg_idx = i;
                        strcpy_s(cfg_name_buf, cfg_list[i].c_str());
                    }

                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    if (is_sel) {
                        dl->AddRectFilled(bb.Min, bb.Max, ImColor(g_AccentColor.x, g_AccentColor.y, g_AccentColor.z, 0.22f), 3.0f);
                        dl->AddRectFilled(ImVec2(bb.Min.x, bb.Min.y + 2), ImVec2(bb.Min.x + 3, bb.Max.y - 2), ImColor(g_AccentColor), 2.0f);
                    } else if (hovered) {
                        dl->AddRectFilled(bb.Min, bb.Max, IM_COL32(22, 22, 26, 255), 3.0f);
                    }

                    // File icon i_file_04
                    ImFont* icFont = g_FontIcons ? g_FontIcons : ImGui::GetFont();
                    ImU32 icCol = is_sel ? (ImU32)ImColor(g_AccentColor) : (hovered ? IM_COL32(180, 180, 190, 255) : IM_COL32(100, 100, 110, 255));
                    dl->AddText(icFont, 14.0f, ImVec2(bb.Min.x + 8, bb.Min.y + 7), icCol, i_file_04);

                    // Config Name
                    ImU32 txtCol = is_sel ? IM_COL32(245, 245, 250, 255) : (hovered ? IM_COL32(200, 200, 210, 255) : IM_COL32(140, 140, 150, 255));
                    dl->AddText(ImVec2(bb.Min.x + 28, bb.Min.y + 6), txtCol, cfg_list[i].c_str());

                    ImGui::Dummy(ImVec2(row_w, row_h));
                    ImGui::PopID();
                }
            }
            ImGui::EndChild();

            ImGui::Dummy(ImVec2(0, 4));
            // Input Text for new or selected config name
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3.0f);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.08f, 0.08f, 0.10f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
            ImGui::InputTextWithHint("##CfgInput", Tr("Config name...", "Имя конфига..."), cfg_name_buf, sizeof(cfg_name_buf));
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar();
        }
        EndChildContainer();

        ImGui::SameLine(0, 8);

        // Right Container: Config Actions & Security (StreamProof HERE as requested!)
        BeginChildContainer(Tr("Config Actions & System", "Действия и Безопасность"), ImVec2(col_w, col_h));
        {
            const char* cur_sel_name = (!cfg_list.empty() && selected_cfg_idx >= 0 && selected_cfg_idx < (int)cfg_list.size()) ? cfg_list[selected_cfg_idx].c_str() : cfg_name_buf;
            ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.60f, 1.0f), "%s: %s", Tr("Active Target", "Выбран"), cur_sel_name);
            ImGui::Dummy(ImVec2(0, 2));

            // Config buttons
            if (Button(Tr("Save Config", "Сохранить Конфиг"))) {
                if (strlen(cfg_name_buf) > 0) {
                    configs->savecfg(cfg_name_buf);
                    cfg_list = configs->list();
                }
            }

            ImGui::Dummy(ImVec2(0, 2));
            if (Button(Tr("Load Config", "Загрузить Конфиг"))) {
                const char* target = (strlen(cfg_name_buf) > 0) ? cfg_name_buf : cur_sel_name;
                configs->loadcfg(target);
            }

            ImGui::Dummy(ImVec2(0, 2));
            // Delete button in RED (Matching Rust Client lines 651-673)
            if (Button(Tr("Delete Config", "Удалить Конфиг"), ImVec2(0, 24), ImVec4(0.65f, 0.18f, 0.18f, 1.0f))) {
                const char* target = (strlen(cfg_name_buf) > 0) ? cfg_name_buf : cur_sel_name;
                configs->deletecfg(target);
                cfg_list = configs->list();
                selected_cfg_idx = 0;
            }

            ImGui::Dummy(ImVec2(0, 2));
            if (Button(Tr("Refresh List", "Обновить Список"))) {
                cfg_list = configs->list();
            }

            ImGui::Dummy(ImVec2(0, 6));
            ImGui::Separator();
            ImGui::Dummy(ImVec2(0, 4));

            // STREAMPROOF (OBS BYPASS) - PLACED HERE IN CONFIGS AS REQUESTED!
            Checkbox(Tr("StreamProof (OBS Bypass)", "StreamProof (Скрытие на Записи / OBS)"), &g.StreamProof);

            ImGui::Dummy(ImVec2(0, 4));
            Keybind(Tr("Menu Open Key", "Клавиша Меню"), &g.MenuKey);
            Keybind(Tr("Unload Key", "Клавиша Выгрузки"), &g.UnloadKey);

            ImGui::Dummy(ImVec2(0, 4));
            ColorPickerRowVec(Tr("Accent Color", "Акцентный Цвет"), &g_AccentColor);

            ImGui::Dummy(ImVec2(0, 6));
            if (Button(Tr("Unload / Emergency Exit", "Выгрузить / Экстренный Выход"), ImVec2(0, 24), ImVec4(0.55f, 0.15f, 0.15f, 1.0f))) {
                g.Run = false;
                ExitProcess(0);
            }
        }
        EndChildContainer();
    }

    // =========================================================================
    // MAIN GHOST / RUST MENU RENDER (EXACT IMAGE 5 STRUCTURE & FONTS)
    // =========================================================================
    inline void Render(void* cheatInstance)
    {
        if (!g.ShowMenu) return;

        const float MENU_WIDTH  = 760.0f;
        const float MENU_HEIGHT = 500.0f;

        ImGui::SetNextWindowSize(ImVec2(MENU_WIDTH, MENU_HEIGHT), ImGuiCond_FirstUseEver);

        // ALWAYS PUSH b_font (g_FontNormal) so every single text uses the exact Rust font from Image 5!
        if (g_FontNormal) ImGui::PushFont(g_FontNormal);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 4.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.04f, 0.04f, 0.045f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.12f, 0.12f, 0.14f, 1.0f));

        if (ImGui::Begin("##GhostClientMenu", &g.ShowMenu,
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoResize))
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 wPos = ImGui::GetWindowPos();
            ImVec2 wSz  = ImGui::GetWindowSize();

            const float sidebar_w = 165.0f;

            // 1. Sidebar Background & Border
            dl->AddRectFilled(wPos, ImVec2(wPos.x + sidebar_w, wPos.y + wSz.y), IM_COL32(12, 12, 14, 255), 4.0f, ImDrawFlags_RoundCornersLeft);
            dl->AddLine(ImVec2(wPos.x + sidebar_w, wPos.y), ImVec2(wPos.x + sidebar_w, wPos.y + wSz.y), IM_COL32(30, 30, 36, 255), 1.0f);

            // 2. Sidebar Search Bar with Magnifying Glass Icon (Matching Image 5)
            ImVec2 s_box_min = ImVec2(wPos.x + 10, wPos.y + 12);
            ImVec2 s_box_max = ImVec2(wPos.x + sidebar_w - 10, wPos.y + 38);
            dl->AddRectFilled(s_box_min, s_box_max, IM_COL32(18, 18, 22, 255), 3.0f);
            dl->AddRect(s_box_min, s_box_max, IM_COL32(36, 36, 44, 255), 3.0f);

            // Draw i_search_md icon on the left
            ImFont* icFont = g_FontIcons ? g_FontIcons : ImGui::GetFont();
            dl->AddText(icFont, 14.0f, ImVec2(s_box_min.x + 8, s_box_min.y + 6), IM_COL32(140, 140, 150, 255), i_search_md);

            // Input Text starting right after icon
            ImGui::SetCursorPos(ImVec2(34, 13));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 3));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
            ImGui::PushItemWidth(sidebar_w - 52.0f);
            ImGui::InputTextWithHint("##sidebar_search", Tr("Search...", "Поиск..."), g_SearchBuf, sizeof(g_SearchBuf));
            ImGui::PopItemWidth();
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar();

            // Clear 'X' button if search is active
            if (strlen(g_SearchBuf) > 0) {
                ImVec2 x_pos = ImVec2(s_box_max.x - 16, s_box_min.y + 5);
                dl->AddText(x_pos, IM_COL32(180, 180, 190, 255), "x");
                if (ImGui::IsMouseHoveringRect(ImVec2(s_box_max.x - 20, s_box_min.y), s_box_max) && ImGui::IsMouseClicked(0)) {
                    g_SearchBuf[0] = '\0';
                }
            }

            // Divider under search
            dl->AddLine(ImVec2(wPos.x + 10, wPos.y + 44), ImVec2(wPos.x + sidebar_w - 10, wPos.y + 44), IM_COL32(26, 26, 32, 255), 1.0f);

            // 3. Navigation Tabs (Exact 5 Tabs from Image 5 with original icons)
            struct NavTabDef {
                const char* icon;
                const char* label_en;
                const char* label_ru;
            };
            static const NavTabDef nav_tabs[5] = {
                { i_target_01,       "AimAssistance", "Аимбот" },
                { i_eye,             "Visuals",       "Визуалы" },
                { i_announcement_01, "Weapon",        "Оружие" },
                { i_plus_circle,     "Miscellaneous", "Разное" },
                { i_folder,          "Configs",       "Конфиги" }
            };

            float tab_y = 52.0f;
            const float tab_h = 32.0f;

            for (int i = 0; i < 5; i++) {
                ImVec2 t_min = ImVec2(wPos.x + 8, wPos.y + tab_y);
                ImVec2 t_max = ImVec2(wPos.x + sidebar_w - 8, wPos.y + tab_y + tab_h);

                bool is_selected = (g_CurrentTab == i);
                bool is_hovered = ImGui::IsMouseHoveringRect(t_min, t_max);

                if (is_hovered && ImGui::IsMouseClicked(0)) {
                    g_CurrentTab = i;
                    g_SearchBuf[0] = '\0'; // clear search when switching tabs
                }

                if (is_selected) {
                    dl->AddRectFilled(t_min, t_max, ImColor(g_AccentColor.x, g_AccentColor.y, g_AccentColor.z, 0.18f), 3.0f);
                    dl->AddRectFilled(ImVec2(t_min.x, t_min.y + 3), ImVec2(t_min.x + 3, t_max.y - 3), ImColor(g_AccentColor), 2.0f);
                } else if (is_hovered) {
                    dl->AddRectFilled(t_min, t_max, IM_COL32(20, 20, 24, 255), 3.0f);
                }

                // Icon (using g_FontIcons glyphter)
                ImU32 icCol = is_selected ? (ImU32)ImColor(g_AccentColor) : (is_hovered ? IM_COL32(180, 180, 190, 255) : IM_COL32(100, 100, 110, 255));
                dl->AddText(icFont, 14.0f, ImVec2(t_min.x + 10, t_min.y + 9), icCol, nav_tabs[i].icon);

                // Text
                ImU32 tCol = is_selected ? IM_COL32(245, 245, 250, 255) : (is_hovered ? IM_COL32(190, 190, 200, 255) : IM_COL32(120, 120, 130, 255));
                const char* tText = (g_Lang == 1) ? nav_tabs[i].label_ru : nav_tabs[i].label_en;
                dl->AddText(ImVec2(t_min.x + 32, t_min.y + 8), tCol, tText);

                tab_y += tab_h + 3.0f;
            }

            // 4. Sidebar Bottom: Language Selector (English / Русский)
            ImVec2 lang_btn_min = ImVec2(wPos.x + 8, wPos.y + wSz.y - 38.0f);
            ImVec2 lang_btn_max = ImVec2(wPos.x + sidebar_w - 8, wPos.y + wSz.y - 12.0f);
            bool lang_hovered = ImGui::IsMouseHoveringRect(lang_btn_min, lang_btn_max);

            if (lang_hovered && ImGui::IsMouseClicked(0)) {
                g_Lang = 1 - g_Lang;
            }

            dl->AddRectFilled(lang_btn_min, lang_btn_max, lang_hovered ? IM_COL32(24, 24, 28, 255) : IM_COL32(16, 16, 20, 255), 3.0f);
            dl->AddRect(lang_btn_min, lang_btn_max, IM_COL32(32, 32, 38, 255), 3.0f);

            dl->AddText(icFont, 14.0f, ImVec2(lang_btn_min.x + 8, lang_btn_min.y + 6), (ImU32)ImColor(g_AccentColor), i_translate_02);

            const char* lang_str = (g_Lang == 1) ? "Русский" : "English";
            dl->AddText(ImVec2(lang_btn_min.x + 28, lang_btn_min.y + 5), IM_COL32(200, 200, 210, 255), lang_str);

            // 5. Main Content Area (Right of sidebar)
            const float content_x = sidebar_w + 14.0f;
            const float content_w = wSz.x - content_x - 14.0f;
            const float page_h   = wSz.y - 14.0f;

            // IF SEARCH IS ACTIVE: RENDER LIVE SEARCH RESULTS!
            if (strlen(g_SearchBuf) > 0)
            {
                ImGui::SetCursorPos(ImVec2(content_x, 10));
                RenderSearchResults(content_w, page_h - 14.0f);
            }
            else
            {
                // Normal Subtabs Bar across top (NO CHAMS)
                struct SubTabGroup {
                    std::vector<const char*> en;
                    std::vector<const char*> ru;
                };
                static const SubTabGroup sub_groups[5] = {
                    // 0: AimAssistance
                    { { "General", "Drawing" }, { "Основное", "Отображение" } },
                    // 1: Visuals
                    { { "Players", "Friends", "Weapons & Arrows" }, { "Игроки", "Друзья", "Оружие и Стрелки" } },
                    // 2: Weapon
                    { { "Combat" }, { "Оружие" } },
                    // 3: Miscellaneous
                    { { "Movement", "Misc", "HUDs" }, { "Движение", "Разное", "Оверлеи" } },
                    // 4: Configs
                    { { "Configurations" }, { "Конфигурации" } }
                };

                const auto& cur_subtabs = sub_groups[g_CurrentTab];
                int sub_count = (int)cur_subtabs.en.size();

                ImGui::SetCursorPos(ImVec2(content_x, 10));
                ImGui::BeginGroup();
                {
                    float sub_btn_w = (content_w - (float)(sub_count - 1) * 6.0f) / (float)sub_count;

                    for (int si = 0; si < sub_count; si++) {
                        if (si > 0) ImGui::SameLine(0, 6);
                        bool is_sel = (g_SubTabs[g_CurrentTab] == si);

                        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3.0f);
                        ImGui::PushStyleColor(ImGuiCol_Button, is_sel ? ImVec4(g_AccentColor.x * 0.35f, g_AccentColor.y * 0.35f, g_AccentColor.z * 0.35f, 1.0f) : ImVec4(0.08f, 0.08f, 0.09f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, is_sel ? ImVec4(g_AccentColor.x * 0.45f, g_AccentColor.y * 0.45f, g_AccentColor.z * 0.45f, 1.0f) : ImVec4(0.12f, 0.12f, 0.14f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonActive, g_AccentColor);
                        ImGui::PushStyleColor(ImGuiCol_Text, is_sel ? ImVec4(1,1,1,1) : ImVec4(0.6f, 0.6f, 0.65f, 1.0f));

                        const char* s_label = (g_Lang == 1) ? cur_subtabs.ru[si] : cur_subtabs.en[si];
                        char s_btn_id[64];
                        snprintf(s_btn_id, sizeof(s_btn_id), "%s##sub_%d_%d", s_label, g_CurrentTab, si);

                        if (ImGui::Button(s_btn_id, ImVec2(sub_btn_w, 26.0f))) {
                            g_SubTabs[g_CurrentTab] = si;
                        }

                        if (is_sel) {
                            ImVec2 b_min = ImGui::GetItemRectMin();
                            ImVec2 b_max = ImGui::GetItemRectMax();
                            dl->AddRectFilled(ImVec2(b_min.x, b_max.y - 2), ImVec2(b_max.x, b_max.y), ImColor(g_AccentColor), 1.0f);
                        }

                        ImGui::PopStyleColor(4);
                        ImGui::PopStyleVar();
                    }
                }
                ImGui::EndGroup();

                // 5b. Content Columns Area
                const float page_top = 42.0f;
                const float inner_page_h = wSz.y - page_top - 12.0f;
                const float col_w = (content_w - 8.0f) * 0.5f;

                ImGui::SetCursorPos(ImVec2(content_x, page_top));

                switch (g_CurrentTab) {
                    case 0: RenderAimbotTab(col_w, inner_page_h); break;
                    case 1: RenderVisualsTab(col_w, inner_page_h); break;
                    case 2: RenderWeaponTab(col_w, inner_page_h); break;
                    case 3: RenderMiscTab(col_w, inner_page_h); break;
                    case 4: RenderConfigsTab(col_w, inner_page_h); break;
                }
            }

            ImGui::End();
        }

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(3);

        if (g_FontNormal) ImGui::PopFont();
    }

    // =========================================================================
    // KEYBINDS HUD (GHOST STYLE)
    // =========================================================================
    inline void DrawKeybindsHUD()
    {
        if (!g.ShowKeybinds) return;

        struct BindInfo {
            const char* name;
            const char* mode;
        };

        std::vector<BindInfo> binds;

        if (g.VectorAim && g.VectorKey > 0) {
            bool act = (g.VectorKeyMode == 1) ? g.VectorKeyActive : IsKeyDown(g.VectorKey);
            if (act) binds.push_back({ "Vector Aim", (g.VectorKeyMode == 1) ? "[toggle]" : "[holding]" });
        }
        if (g.SilentAim && g.SilentKey > 0) {
            bool act = (g.SilentKeyMode == 1) ? g.SilentKeyActive : IsKeyDown(g.SilentKey);
            if (act) binds.push_back({ "Silent Aim", (g.SilentKeyMode == 1) ? "[toggle]" : "[holding]" });
        }
        if (g.Triggerbot && g.TriggerKey > 0) {
            bool act = (g.TriggerKeyMode == 1) ? g.TriggerKeyToggled : IsKeyDown(g.TriggerKey);
            if (act) binds.push_back({ "Triggerbot", (g.TriggerKeyMode == 1) ? "[toggle]" : "[holding]" });
        }
        if (g.Noclip && g.NoclipKey > 0) {
            binds.push_back({ "Noclip", "[active]" });
        }

        if (g.TpWaypoint && g.TpWaypointKey > 0) {
            binds.push_back({ "Waypoint Teleport", "[active]" });
        }
        if (g.SkipAnimEnabled && g.SkipAnimKey > 0) {
            binds.push_back({ "Skip Animation", "[ready]" });
        }
        if (g.ESP_HoldKey && g.ESP_HoldKeyCode > 0) {
            bool act = IsKeyDown(g.ESP_HoldKeyCode);
            binds.push_back({ "ESP Hold", act ? "[holding]" : "[inactive]" });
        }

        const float hud_w = 180.0f;
        const float hud_h = 26.0f + (float)binds.size() * 19.0f + (binds.empty() ? 20.0f : 6.0f);

        if (g.KeybindPosX < 0.0f) g.KeybindPosX = 30.0f;
        if (g.KeybindPosY < 0.0f) g.KeybindPosY = 300.0f;

        ImGui::SetNextWindowPos(ImVec2(g.KeybindPosX, g.KeybindPosY), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(hud_w, hud_h));

        if (g_FontSmall) ImGui::PushFont(g_FontSmall);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 3.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.05f, 0.05f, 0.06f, 0.92f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.16f, 0.16f, 0.20f, 0.90f));

        if (ImGui::Begin("##GhostKeybindsHUD", &g.ShowKeybinds,
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoResize))
        {
            ImVec2 pos = ImGui::GetWindowPos();
            ImVec2 sz  = ImGui::GetWindowSize();
            ImDrawList* dl = ImGui::GetWindowDrawList();

            g.KeybindPosX = pos.x;
            g.KeybindPosY = pos.y;

            // Header line & accent strip
            dl->AddLine(ImVec2(pos.x, pos.y + 22), ImVec2(pos.x + sz.x, pos.y + 22), IM_COL32(32, 32, 40, 255), 1.0f);
            dl->AddRectFilled(ImVec2(pos.x, pos.y), ImVec2(pos.x + sz.x, pos.y + 2), ImColor(g_AccentColor), 3.0f, ImDrawFlags_RoundCornersTop);

            // Title
            dl->AddText(ImVec2(pos.x + 8, pos.y + 4), IM_COL32(230, 230, 235, 255), "Bind List");

            if (binds.empty()) {
                dl->AddText(ImVec2(pos.x + 8, pos.y + 26), IM_COL32(110, 110, 120, 255), "No active keys");
            } else {
                float y = pos.y + 25.0f;
                for (const auto& b : binds) {
                    dl->AddText(ImVec2(pos.x + 8, y), IM_COL32(215, 215, 220, 255), b.name);
                    ImVec2 m_sz = ImGui::CalcTextSize(b.mode);
                    dl->AddText(ImVec2(pos.x + sz.x - m_sz.x - 8, y), ImColor(g_AccentColor), b.mode);
                    y += 19.0f;
                }
            }

            ImGui::End();
        }

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(3);

        if (g_FontSmall) ImGui::PopFont();
    }

    // =========================================================================
    // WATERMARK (DISABLED AS REQUESTED)
    // =========================================================================
    inline void DrawWatermark()
    {
        return;
    }
}
