#pragma once
#include "../ImGui/imgui.h"
#include "../ImGui/imgui_internal.h"
#include "../ImGui/imgui_impl_win32.h"
#include "../ImGui/imgui_impl_dx11.h"
#include "../Utils/Globals/Globals.h"
#include "../Utils/Globals/namespace.h"
#include "SDK/CPed/CPed.h"
#include <vector>
#include <cmath>
#include <unordered_map>
#include <mutex>

class Cheat
{
public:
    std::mutex entityListMutex;
public:
    void RenderLoaderUI();
    void RenderInfo();
    void RenderMenu();
    void RenderESP();
    void AntiAFK();
    void TriggerBot();
    void VectorAimThread();
    void SilentAimThread();
    void NoclipThread();
    void Misc();
    void Suicide();
    void GiveHealth(float amount);
    void TeleportToWaypoint(bool smoothGlide = true);
    void SkipAnimation();
    void UpdateList();

    // unload / friends
    void CleanAndExit();
    void AddNearbyFriends();
    void AddNearestFriend();
    void RemoveFriend(uintptr_t ptr);
    void ClearFriends();

    int countpeds;
    int countadmins = 0;
    struct Settings {
        bool ESP = true;
        bool ESP_Box = true;
        bool ESP_Line = false;
        bool ESP_Distance = false;
        bool ESP_HealthBar = true;
        bool ESP_HealthDynamicColor = true;
        bool ESP_Skeleton = true;
        bool ESP_Skeleton2 = false;
        bool ESP_Weapon = false;
        bool ESP_WeaponIcon = true;
        int ESP_WeaponIconPos = 2;
        bool ESP_Arrows = true;
        int ESP_HealthBarPos = 0;
        float ESP_ArrowFOV = 150.f;
        float ESP_ArrowSize = 10.f;
        float ESP_MaxDistance = 300.f;
        bool ESP_HoldKey = false;
        int ESP_HoldKeyCode = 0;
        bool PlayerCount = false;
    } settings;

public:
    uintptr_t currentTargetPtr = 0;
private:
    CPed local;
    uintptr_t GWorld;
    uintptr_t ViewPort;
    std::vector<CPed> EntityList;

    void DrawLine(ImVec2 a, ImVec2 b, ImColor color, float width)
    {
        ImGui::GetBackgroundDrawList()->AddLine(a, b, color, width);
    }

    void Circle(float x, float y, float fov_size, ImColor color, float size)
    {
        ImGui::GetBackgroundDrawList()->AddCircle(ImVec2(x / 2.f, y / 2.f), fov_size, color, 100, size);
    }

    void String(ImVec2 pos, ImColor color, const char* text, float fontsize = ImGui::GetFontSize())
    {
        ImGui::GetBackgroundDrawList()->AddText(g.CurrentFont, fontsize, pos, color, text, text + strlen(text), 0, 0);
    }

    void RectFilled(float x0, float y0, float x1, float y1, ImColor color, float rounding, int rounding_corners_flags)
    {
        ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), color, rounding, rounding_corners_flags);
    }

    void drawArrow(ImVec2 arrowpos, float angle, const float ARROW_SIZE)
    {
        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        float tip_x = arrowpos.x + cosf(angle) * ARROW_SIZE;
        float tip_y = arrowpos.y + sinf(angle) * ARROW_SIZE;
        float left_x = arrowpos.x + cosf(angle + 2.3f) * ARROW_SIZE * 1.5f;
        float left_y = arrowpos.y + sinf(angle + 2.3f) * ARROW_SIZE * 1.5f;
        float right_x = arrowpos.x + cosf(angle - 2.3f) * ARROW_SIZE * 1.5f;
        float right_y = arrowpos.y + sinf(angle - 2.3f) * ARROW_SIZE * 1.5f;
        dl->AddTriangleFilled(
            ImVec2(tip_x + 1.f, tip_y + 1.f),
            ImVec2(left_x + 1.f, left_y + 1.f),
            ImVec2(right_x + 1.f, right_y + 1.f),
            IM_COL32(0, 0, 0, 120)
        );
        dl->AddTriangleFilled(
            ImVec2(tip_x, tip_y),
            ImVec2(left_x, left_y),
            ImVec2(right_x, right_y),
            g.ESP_ArrowColor
        );
        dl->AddTriangle(
            ImVec2(tip_x, tip_y),
            ImVec2(left_x, left_y),
            ImVec2(right_x, right_y),
            IM_COL32(255, 255, 255, 200),
            1.f
        );
    }

    void CornerBox(float x, float y, float w, float h, ImColor color, float thickness = 1.5f)
    {
        auto* dl = ImGui::GetBackgroundDrawList();
        float cx = w * 0.22f;
        float cy = h * 0.22f;
        ImU32 col = color;
        ImU32 shadow = IM_COL32(0, 0, 0, 90);
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), IM_COL32(0, 0, 0, 22));
        float o = 1.f;
        auto SL = [&](ImVec2 a, ImVec2 b) { dl->AddLine(a, b, shadow, thickness + 1.2f); };
        SL({ x - o,y - o }, { x + cx,y - o }); SL({ x - o,y - o }, { x - o,y + cy });
        SL({ x + w + o,y - o }, { x + w - cx,y - o }); SL({ x + w + o,y - o }, { x + w + o,y + cy });
        SL({ x - o,y + h + o }, { x + cx,y + h + o }); SL({ x - o,y + h + o }, { x - o,y + h - cy });
        SL({ x + w + o,y + h + o }, { x + w - cx,y + h + o }); SL({ x + w + o,y + h + o }, { x + w + o,y + h - cy });
        auto L = [&](ImVec2 a, ImVec2 b) { dl->AddLine(a, b, col, thickness); };
        L({ x,y }, { x + cx,y }); L({ x,y }, { x,y + cy });
        L({ x + w,y }, { x + w - cx,y }); L({ x + w,y }, { x + w,y + cy });
        L({ x,y + h }, { x + cx,y + h }); L({ x,y + h }, { x,y + h - cy });
        L({ x + w,y + h }, { x + w - cx,y + h }); L({ x + w,y + h }, { x + w,y + h - cy });
    }

    void DrawHealthBar(float x, float y, float w, float h, int value, int v_max, ImColor color)
    {
        auto* dl = ImGui::GetBackgroundDrawList();
        if (v_max <= 0) return;
        float pct = ImClamp((float)value / (float)v_max, 0.f, 1.f);
        float filled = (h - 2.f) * pct;
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), IM_COL32(0, 0, 0, 170), 3.f);
        if (filled > 1.f) {
            dl->AddRectFilled(ImVec2(x + 1.f, y + h - filled - 1.f),
                ImVec2(x + w - 1.f, y + h - 1.f),
                color, 2.f);
        }
        dl->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), IM_COL32(0, 0, 0, 120), 3.f, 0, 1.f);
    }

    void DrawArmorBar(float x, float y, float w, float h, int value, int v_max, ImColor color)
    {
        auto* dl = ImGui::GetBackgroundDrawList();
        if (v_max <= 0) return;
        float pct = ImClamp((float)value / (float)v_max, 0.f, 1.f);
        float filled = (h - 2.f) * pct;
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), IM_COL32(0, 0, 0, 170), 3.f);
        if (filled > 1.f) {
            dl->AddRectFilled(ImVec2(x + 1.f, y + h - filled - 1.f),
                ImVec2(x + w - 1.f, y + h - 1.f),
                color, 2.f);
        }
        dl->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), IM_COL32(0, 0, 0, 120), 3.f, 0, 1.f);
    }

    void DrawHealthBarH(float x, float y, float w, float h, int value, int v_max, ImColor color)
    {
        auto* dl = ImGui::GetBackgroundDrawList();
        if (v_max <= 0) return;
        float pct = ImClamp((float)value / (float)v_max, 0.f, 1.f);
        float filled = (w - 2.f) * pct;
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), IM_COL32(0, 0, 0, 170), 3.f);
        if (filled > 1.f) {
            dl->AddRectFilled(ImVec2(x + 1.f, y + 1.f),
                ImVec2(x + filled, y + h - 1.f),
                color, 2.f);
        }
        dl->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), IM_COL32(0, 0, 0, 120), 3.f, 0, 1.f);
    }

    void DrawArmorBarH(float x, float y, float w, float h, int value, int v_max, ImColor color)
    {
        auto* dl = ImGui::GetBackgroundDrawList();
        if (v_max <= 0) return;
        float pct = ImClamp((float)value / (float)v_max, 0.f, 1.f);
        float filled = (w - 2.f) * pct;
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), IM_COL32(0, 0, 0, 170), 3.f);
        if (filled > 1.f) {
            dl->AddRectFilled(ImVec2(x + 1.f, y + 1.f),
                ImVec2(x + filled, y + h - 1.f),
                color, 2.f);
        }
        dl->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), IM_COL32(0, 0, 0, 120), 3.f, 0, 1.f);
    }

    uintptr_t TriggerAddress = 0;
};

extern Cheat* five;