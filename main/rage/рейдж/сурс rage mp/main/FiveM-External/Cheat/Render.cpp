// Render.cpp - Р СџР С•Р В»Р Р…Р С•РЎРѓРЎвЂљРЎРЉРЎР‹ Р С•Р В±Р Р…Р С•Р Р†Р В»РЎвЂР Р…Р Р…Р В°РЎРЏ Р Р†Р ВµРЎР‚РЎРѓР С‘РЎРЏ
// РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚

#include "imgui.h"
#include "imgui_internal.h"

#include "Cheat.h"
#include "..\Overlay\Overlay.h"
#include "SDK/CPed/CPed.h"
#include "SDK/weapon.hpp"
#include "SDK/weapon_icons.h"
#include "../Utils/Globals/Configs.hpp"
#include "../Utils/Cleaner/TraceCleaner.hpp"

#include <filesystem>
#include <map>
#include <thread>
#include <vector>
#include <string>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdarg>

#include "../Menu/theme/colors.h"
#include "../Menu/theme/layout.h"
#include "../Menu/theme/ui_scale.h"
#include "../Menu/helpers/fonts.h"
#include "../Menu/helpers/icons.h"
#include "../Menu/helpers/widgets.h"
#include "../Menu/helpers/settings_panel.h"
#include "../Menu/helpers/glow.h"
#include "../Utils/Globals/LicenseManager.hpp"

#include "../Menu/data/logo_image.h"
#include "../Menu/data/rage_image.h"
#include "../Menu/data/altv_image.h"
#include "../Menu/data/loader_anims.h"
#include "../Menu/helpers/stb_image.h"
#include <d3d11.h>
#include "../Menu/RustUI/RustMenu.hpp"

extern ID3D11Device* g_pd3dDevice;
static ID3D11ShaderResourceView* g_pSidebarLogoSRV = nullptr;

static ID3D11ShaderResourceView* GetLogoTextureSRV() {
    if (g_pSidebarLogoSRV) return g_pSidebarLogoSRV;
    if (!g_pd3dDevice) return nullptr;

    int w = 0, h = 0, ch = 0;
    stbi_uc* rgba = stbi_load_from_memory(logo_image::data, (int)logo_image::size, &w, &h, &ch, 4);
    if (!rgba) return nullptr;

    int pixels = w * h;
    std::vector<unsigned char> bgra(pixels * 4);
    for (int i = 0; i < pixels; ++i) {
        bgra[i * 4 + 0] = rgba[i * 4 + 2];
        bgra[i * 4 + 1] = rgba[i * 4 + 1];
        bgra[i * 4 + 2] = rgba[i * 4 + 0];
        bgra[i * 4 + 3] = rgba[i * 4 + 3];
    }
    stbi_image_free(rgba);

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = (UINT)w;
    desc.Height = (UINT)h;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = bgra.data();
    initData.SysMemPitch = (UINT)(w * 4);

    ID3D11Texture2D* tex = nullptr;
    if (SUCCEEDED(g_pd3dDevice->CreateTexture2D(&desc, &initData, &tex))) {
        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = 1;
        srvDesc.Texture2D.MostDetailedMip = 0;
        g_pd3dDevice->CreateShaderResourceView(tex, &srvDesc, &g_pSidebarLogoSRV);
        tex->Release();
    }

    return g_pSidebarLogoSRV;
}

// --- Tab state ---
static int g_Tab = 0;
static int g_VisualsTab = 0;
static bool g_KeybindDragging = false;
static float g_tab_fade = 1.f;
static int g_prevTab = 0;
static bool g_IsMenuDragging = false;

static void ApplyStyle() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 10.f;
    s.ChildRounding = 8.f;
    s.FrameRounding = 5.f;
    s.PopupRounding = 8.f;
    s.ScrollbarRounding = 6.f;
    s.GrabRounding = 4.f;
    s.TabRounding = 6.f;
    s.WindowBorderSize = 0.f;
    s.ChildBorderSize = 0.f;
    s.FrameBorderSize = 0.f;
    s.WindowPadding = { 0.f, 0.f };
    s.FramePadding = { 8.f, 4.f };
    s.ItemSpacing = { 8.f, 4.f };
    s.ItemInnerSpacing = { 4.f, 4.f };
    s.ScrollbarSize = 8.f;
    s.GrabMinSize = 8.f;

    colors::accent = ImVec4(180.f / 255.f, 60.f / 255.f, 220.f / 255.f, 1.f);

    s.Colors[ImGuiCol_Text] = colors::text;
    s.Colors[ImGuiCol_TextDisabled] = colors::text_muted;
    s.Colors[ImGuiCol_WindowBg] = { 0.f, 0.f, 0.f, 1.f };
    s.Colors[ImGuiCol_ChildBg] = { 0.f, 0.f, 0.f, 1.f };
    s.Colors[ImGuiCol_PopupBg] = { 0.f, 0.f, 0.f, 1.f };
    s.Colors[ImGuiCol_Border] = { 0.15f, 0.15f, 0.15f, 0.60f };
    s.Colors[ImGuiCol_BorderShadow] = { 0.f, 0.f, 0.f, 0.f };
    s.Colors[ImGuiCol_FrameBg] = { 0.04f, 0.04f, 0.04f, 1.0f };
    s.Colors[ImGuiCol_FrameBgHovered] = { 0.08f, 0.08f, 0.08f, 1.0f };
    s.Colors[ImGuiCol_FrameBgActive] = { 0.12f, 0.12f, 0.12f, 1.0f };
    s.Colors[ImGuiCol_TitleBg] = { 0.f, 0.f, 0.f, 1.f };
    s.Colors[ImGuiCol_TitleBgActive] = { 0.f, 0.f, 0.f, 1.f };
    s.Colors[ImGuiCol_TitleBgCollapsed] = { 0.f, 0.f, 0.f, 1.f };
    s.Colors[ImGuiCol_MenuBarBg] = { 0.f, 0.f, 0.f, 1.f };
    s.Colors[ImGuiCol_ScrollbarBg] = { 0.f, 0.f, 0.f, 1.f };
    s.Colors[ImGuiCol_ScrollbarGrab] = { 0.15f, 0.15f, 0.15f, 0.70f };
    s.Colors[ImGuiCol_ScrollbarGrabHovered] = { 0.25f, 0.25f, 0.25f, 0.85f };
    s.Colors[ImGuiCol_ScrollbarGrabActive] = { 0.35f, 0.35f, 0.35f, 1.00f };
    s.Colors[ImGuiCol_CheckMark] = colors::accent;
    s.Colors[ImGuiCol_SliderGrab] = colors::accent;
    s.Colors[ImGuiCol_SliderGrabActive] = { colors::accent.x, colors::accent.y, colors::accent.z, 0.8f };
    s.Colors[ImGuiCol_Button] = { 0.05f, 0.05f, 0.05f, 1.0f };
    s.Colors[ImGuiCol_ButtonHovered] = { 0.10f, 0.10f, 0.10f, 1.0f };
    s.Colors[ImGuiCol_ButtonActive] = { 0.15f, 0.15f, 0.15f, 1.0f };
    s.Colors[ImGuiCol_Header] = { 0.08f, 0.08f, 0.08f, 1.0f };
    s.Colors[ImGuiCol_HeaderHovered] = { 0.14f, 0.14f, 0.14f, 1.0f };
    s.Colors[ImGuiCol_HeaderActive] = { 0.20f, 0.20f, 0.20f, 1.0f };
    s.Colors[ImGuiCol_Separator] = { 0.12f, 0.12f, 0.12f, 0.60f };
    s.Colors[ImGuiCol_SeparatorHovered] = { colors::accent.x, colors::accent.y, colors::accent.z, 0.50f };
    s.Colors[ImGuiCol_SeparatorActive] = { colors::accent.x, colors::accent.y, colors::accent.z, 0.70f };
    s.Colors[ImGuiCol_ResizeGrip] = { 0.10f, 0.10f, 0.10f, 0.50f };
    s.Colors[ImGuiCol_ResizeGripHovered] = { 0.20f, 0.20f, 0.20f, 0.70f };
    s.Colors[ImGuiCol_ResizeGripActive] = { 0.30f, 0.30f, 0.30f, 0.90f };
    s.Colors[ImGuiCol_Tab] = { 0.04f, 0.04f, 0.04f, 1.0f };
    s.Colors[ImGuiCol_TabHovered] = { 0.10f, 0.10f, 0.10f, 1.0f };
    s.Colors[ImGuiCol_TabActive] = { 0.16f, 0.16f, 0.16f, 1.0f };
    s.Colors[ImGuiCol_TabUnfocused] = { 0.02f, 0.02f, 0.02f, 1.0f };
    s.Colors[ImGuiCol_TabUnfocusedActive] = { 0.06f, 0.06f, 0.06f, 1.0f };
    s.Colors[ImGuiCol_PlotLines] = colors::accent;
    s.Colors[ImGuiCol_PlotLinesHovered] = { colors::accent.x, colors::accent.y, colors::accent.z, 0.80f };
    s.Colors[ImGuiCol_PlotHistogram] = colors::accent;
    s.Colors[ImGuiCol_PlotHistogramHovered] = { colors::accent.x, colors::accent.y, colors::accent.z, 0.80f };
    s.Colors[ImGuiCol_TableHeaderBg] = { 0.10f, 0.08f, 0.14f, 0.90f };
    s.Colors[ImGuiCol_TableBorderStrong] = { 0.18f, 0.14f, 0.24f, 1.00f };
    s.Colors[ImGuiCol_TableBorderLight] = { 0.12f, 0.10f, 0.18f, 1.00f };
    s.Colors[ImGuiCol_TableRowBg] = { 0.f, 0.f, 0.f, 0.f };
    s.Colors[ImGuiCol_TableRowBgAlt] = { 0.06f, 0.05f, 0.08f, 0.90f };
    s.Colors[ImGuiCol_TextSelectedBg] = { colors::accent.x, colors::accent.y, colors::accent.z, 0.30f };
    s.Colors[ImGuiCol_DragDropTarget] = colors::accent;
    s.Colors[ImGuiCol_NavHighlight] = colors::accent;
    s.Colors[ImGuiCol_NavWindowingHighlight] = { colors::accent.x, colors::accent.y, colors::accent.z, 0.70f };
    s.Colors[ImGuiCol_NavWindowingDimBg] = { 0.f, 0.f, 0.f, 0.50f };
    s.Colors[ImGuiCol_ModalWindowDimBg] = { 0.f, 0.f, 0.f, 0.50f };
}

// --- Draw Logo ---
static void DrawLogo(ImDrawList* dl, const ImRect& area) {
    const ImVec2 c = area.GetCenter();
    const float  r = ui_scale::s(layout::sidebar_logo_size) * 0.5f;

    ID3D11ShaderResourceView* logoSRV = GetLogoTextureSRV();
    if (logoSRV) {
        ImVec2 pMin(c.x - r, c.y - r);
        ImVec2 pMax(c.x + r, c.y + r);
        dl->AddImage((ImTextureID)logoSRV, pMin, pMax);
    }
}

// Custom Vector Icons for Sidebar Tabs (Trigger, Visuals, Friends, Configs)
static void DrawTabIcon(ImDrawList* dl, int tabIdx, ImVec2 center, float size, ImU32 col) {
    if (tabIdx == 0) { // Trigger Bot Icon: Crosshair reticle with target dot
        float r = size * 0.35f;
        dl->AddCircle(center, r, col, 24, 1.8f);
        dl->AddCircleFilled(center, r * 0.3f, col, 16);
        dl->AddLine({ center.x - r - 4.f, center.y }, { center.x - r + 2.f, center.y }, col, 1.8f);
        dl->AddLine({ center.x + r - 2.f, center.y }, { center.x + r + 4.f, center.y }, col, 1.8f);
        dl->AddLine({ center.x, center.y - r - 4.f }, { center.x, center.y - r + 2.f }, col, 1.8f);
        dl->AddLine({ center.x, center.y + r - 2.f }, { center.x, center.y + r + 4.f }, col, 1.8f);
    }
    else if (tabIdx == 1) { // Visuals ESP Icon: Eye / Box Scanner
        float w = size * 0.42f;
        float h = size * 0.30f;
        ImVec2 pMin(center.x - w, center.y - h);
        ImVec2 pMax(center.x + w, center.y + h);
        dl->AddRect(pMin, pMax, col, 3.f, 0, 1.8f);
        dl->AddCircleFilled(center, size * 0.16f, col, 16);
    }
    else if (tabIdx == 2) { // Friends Icon: People
        float r = size * 0.22f;
        ImVec2 c1(center.x - size * 0.18f, center.y - size * 0.10f);
        ImVec2 c2(center.x + size * 0.18f, center.y - size * 0.10f);
        dl->AddCircleFilled(c1, r, col, 12);
        dl->AddCircleFilled(c2, r, col, 12);
        dl->AddCircle({ center.x, center.y + size * 0.26f }, size * 0.32f, col, 12, 1.5f);
    }
    else if (tabIdx == 3) { // Misc Icon: Slider / Settings wrench
        float r = size * 0.32f;
        dl->AddCircle(center, r, col, 16, 1.8f);
        dl->AddLine({ center.x - r * 0.5f, center.y }, { center.x + r * 0.5f, center.y }, col, 1.8f);
    }
    else { // Configs Icon: Config Folder / Gear
        float w = size * 0.40f;
        float h = size * 0.30f;
        ImVec2 pMin(center.x - w, center.y - h + 2.f);
        ImVec2 pMax(center.x + w, center.y + h);
        dl->AddRect(pMin, pMax, col, 3.f, 0, 1.8f);
        dl->AddRectFilled({ center.x - w, center.y - h - 3.f }, { center.x - w * 0.1f, center.y - h + 1.f }, col, 2.f);
        dl->AddLine({ center.x - w * 0.5f, center.y - 1.f }, { center.x + w * 0.5f, center.y - 1.f }, col, 1.5f);
        dl->AddLine({ center.x - w * 0.5f, center.y + 4.f }, { center.x + w * 0.2f, center.y + 4.f }, col, 1.5f);
    }
}

// --- Tab definitions ---
struct TabDef { const char* glyph; const char* label; };
static const TabDef k_tabs[] = {
    { "TRG", "Trigger" },
    { "VIS", "Visuals" },
    { "FRD", "Friends" },
    { "MSC", "Misc" },
    { "CFG", "Configs" },
};

static ImU32 GetWeaponDrawColor(uint32_t hash, ImColor fallback) {
    auto it = g_wepCustomColors.find(hash);
    if (it != g_wepCustomColors.end())
        return ImGui::GetColorU32(it->second);
    return (ImU32)fallback;
}

static ImU32 GetArrowDrawColor(uint32_t hash, ImColor fallback) {
    auto it = g_arrowCustomColors.find(hash);
    if (it != g_arrowCustomColors.end())
        return ImGui::GetColorU32(it->second);
    return (ImU32)fallback;
}

static ImU32 GetWeaponIconDrawColor(uint32_t hash, ImColor fallback) {
    auto it = g_wepIconCustomColors.find(hash);
    if (it != g_wepIconCustomColors.end())
        return ImGui::GetColorU32(it->second);
    return (ImU32)fallback;
}

// РІвЂќР‚РІвЂќР‚РІвЂќР‚ Weapons list РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚
static const char* WepName(const WepDef& w) {
    return w.en;
}

static uint32_t ParseHashInput(const char* str) {
    if (!str || !*str) return 0;
    while (*str == ' ' || *str == '\t') str++;
    if (!*str) return 0;

    // Hex with prefix 0x or 0X
    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) {
        return (uint32_t)strtoul(str, nullptr, 16);
    }

    // Signed decimal (e.g. -2084633992)
    if (str[0] == '-') {
        int64_t val = _strtoi64(str, nullptr, 10);
        return (uint32_t)(int32_t)val;
    }

    // Contains hex letters A-F / a-f
    bool hasHexAlpha = false;
    for (const char* p = str; *p; p++) {
        if ((*p >= 'a' && *p <= 'f') || (*p >= 'A' && *p <= 'F')) {
            hasHexAlpha = true;
            break;
        }
    }
    if (hasHexAlpha) {
        return (uint32_t)strtoul(str, nullptr, 16);
    }

    // Unsigned decimal or plain number
    unsigned long long decVal = _strtoui64(str, nullptr, 10);
    return (uint32_t)decVal;
}

static void PushMenuPopupStyle() {
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.02f, 0.02f, 0.03f, 0.98f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.15f, 0.15f, 0.18f, 0.90f));
    ImGui::PushStyleColor(ImGuiCol_Text, colors::text);
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.18f, 0.18f, 0.22f, 0.85f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.25f, 0.25f, 0.30f, 0.90f));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.32f, 0.32f, 0.38f, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.08f, 0.08f, 0.10f, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.14f, 0.14f, 0.18f, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.20f, 0.20f, 0.25f, 0.95f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ImVec4(0.3f, 0.3f, 0.35f, 0.6f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, ui_scale::s(8.f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, ui_scale::s(5.f));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, ui_scale::s(8.f));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { 14.f, 12.f });
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, { 8.f, 6.f });
}

static void PopMenuPopupStyle() {
    ImGui::PopStyleVar(6);
    ImGui::PopStyleColor(12);
}

static void DrawWeaponColorPopup(const char* popup_id, std::map<uint32_t, ImVec4>& store,
    ImColor* defaultCol, const char* title, bool& drag) {
    PushMenuPopupStyle();
    if (!ImGui::BeginPopup(popup_id)) {
        PopMenuPopupStyle();
        return;
    }
    drag = true;
    ImGui::TextUnformatted(title);
    ImGui::Separator();
    static std::map<std::string, std::string> searches;
    std::string& search = searches[popup_id];
    if (search.capacity() < 64) search.reserve(64);
    char buf[64];
    ImFormatString(buf, IM_ARRAYSIZE(buf), "%s", search.c_str());
    char search_id[64];
    ImFormatString(search_id, IM_ARRAYSIZE(search_id), "##search_%s", popup_id);
    ImGui::SetNextItemWidth(ui_scale::s(260.f));
    if (ImGui::InputTextWithHint(search_id, "Search weapon...", buf, sizeof(buf)))
        search = buf;
    if (defaultCol) {
        ImGui::Spacing();
        ImGui::ColorEdit4("Default", (float*)&defaultCol->Value,
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
        ImGui::Separator();
    }
    ImGui::BeginChild("##wep_scroll", ImVec2(ui_scale::s(280.f), ui_scale::s(340.f)), true);
    for (int w = 0; w < k_all_weps_count; w++) {
        const char* n = WepName(k_all_weps[w]);
        if (!search.empty()) {
            bool match = false;
            const char* s = search.c_str();
            for (int i = 0; n[i]; ++i) {
                int j = 0;
                for (; s[j]; ++j) {
                    char a = n[i + j], b = s[j];
                    if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
                    if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
                    if (!a || a != b) break;
                }
                if (!s[j]) { match = true; break; }
            }
            if (!match) continue;
        }
        ImVec4 col = { 1.f, 1.f, 1.f, 1.f };
        auto it = store.find(k_all_weps[w].hash);
        if (it != store.end()) col = it->second;
        char id[64];
        ImFormatString(id, IM_ARRAYSIZE(id), "##c_%s_%u", popup_id, k_all_weps[w].hash);
        if (ImGui::ColorEdit4(id, (float*)&col,
            ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar))
            store[k_all_weps[w].hash] = col;
        ImGui::SameLine();
        ImGui::TextUnformatted(n);
    }
    ImGui::EndChild();
    ImGui::EndPopup();
    PopMenuPopupStyle();
}

static void DrawESPBox(ImDrawList* dl, float x, float y, float w, float h, ImU32 col, int style) {
    const float t = 1.15f;
    if (style == 1) {
        dl->AddRect({ x, y }, { x + w, y + h }, col, 0.f, 0, t);
    }
    else {
        const float cl = ImClamp(w * 0.28f, 5.f, 14.f);
        auto corner = [&](float cx, float cy, float sx, float sy) {
            dl->AddLine({ cx, cy }, { cx + sx * cl, cy }, col, t);
            dl->AddLine({ cx, cy }, { cx, cy + sy * cl }, col, t);
            };
        corner(x, y, 1.f, 1.f);
        corner(x + w, y, -1.f, 1.f);
        corner(x, y + h, 1.f, -1.f);
        corner(x + w, y + h, -1.f, -1.f);
    }
}

static void DrawSidebar(ImDrawList* dl, const ImRect& sb, bool& blocksDrag) {
    // Sidebar background with rounded left corners
    dl->AddRectFilled(sb.Min, sb.Max, ImGui::GetColorU32(colors::sidebar),
        ui_scale::s(layout::shell_round), ImDrawFlags_RoundCornersLeft);

    // --- Logo + Brand Name at top ---
    const float padX = ui_scale::s(12.f);
    const float logoY = sb.Min.y + ui_scale::s(16.f);
    const float logoSz = ui_scale::s(layout::sidebar_logo_size);
    const ImRect logoArea({ sb.Min.x + padX, logoY }, { sb.Min.x + padX + logoSz, logoY + logoSz });
    DrawLogo(dl, logoArea);

    // Brand name "RAGE" next to logo
    ImFont* brandFont = fonts::inter(14.f, true);
    if (!brandFont) brandFont = ImGui::GetFont();
    float brandFs = fonts::size(brandFont);
    const char* brandText = "RAGE";
    ImVec2 brandTs = brandFont->CalcTextSizeA(brandFs, FLT_MAX, 0.f, brandText);
    float brandX = logoArea.Max.x + ui_scale::s(6.f);
    float brandY = logoArea.GetCenter().y - brandTs.y * 0.5f;
    // Purple glow text for brand
    dl->AddText(brandFont, brandFs, { brandX + 1.f, brandY + 1.f },
        ImGui::GetColorU32(ImVec4(colors::accent.x, colors::accent.y, colors::accent.z, 0.3f)), brandText);
    dl->AddText(brandFont, brandFs, { brandX, brandY },
        ImGui::GetColorU32(colors::accent), brandText);

    // Separator line
    const float sepY = logoY + logoSz + ui_scale::s(12.f);
    dl->AddLine({ sb.Min.x + padX, sepY }, { sb.Max.x - padX, sepY },
        ImGui::GetColorU32(colors::sidebar_sep));

    // --- Navigation tabs with icon + text ---
    const int N = 5;
    const float tabH = ui_scale::s(layout::sidebar_tab_h);
    const float tabGap = ui_scale::s(layout::sidebar_tabs_gap);
    const float tabStartY = sepY + ui_scale::s(12.f);
    const float tabL = sb.Min.x + ui_scale::s(8.f);
    const float tabR = sb.Max.x - ui_scale::s(8.f);
    const float tabW = tabR - tabL;

    static float selAnim[5] = {};
    static float hoverAnim[5] = {};

    for (int i = 0; i < N; i++) {
        float y = tabStartY + i * (tabH + tabGap);
        const ImRect tbb({ tabL, y }, { tabR, y + tabH });

        ImGuiID id = ImGui::GetID((void*)(intptr_t)(i + 1000));
        ImGui::ItemAdd(tbb, id);

        bool hov = false, held = false;
        bool pressed = ImGui::ButtonBehavior(tbb, id, &hov, &held);
        if (hov || held) blocksDrag = true;
        if (pressed) g_Tab = i;

        const float dt = ImGui::GetIO().DeltaTime;
        selAnim[i] = ImLerp(selAnim[i], g_Tab == i ? 1.f : 0.f, ImMin(1.f, dt * 18.f));
        hoverAnim[i] = ImLerp(hoverAnim[i], (hov && g_Tab != i) ? 1.f : 0.f, ImMin(1.f, dt * 20.f));

        // Active tab: accent highlight bg
        if (selAnim[i] > 0.01f) {
            dl->AddRectFilled(tbb.Min, tbb.Max,
                ImGui::GetColorU32(ImVec4(colors::accent.x, colors::accent.y, colors::accent.z, 0.15f * selAnim[i])),
                ui_scale::s(layout::sidebar_tab_round));
            // Left accent bar
            dl->AddRectFilled(
                { tbb.Min.x, tbb.Min.y + ui_scale::s(4.f) },
                { tbb.Min.x + ui_scale::s(3.f), tbb.Max.y - ui_scale::s(4.f) },
                ImGui::GetColorU32(ImVec4(colors::accent.x, colors::accent.y, colors::accent.z, selAnim[i])),
                ui_scale::s(2.f));
        }

        // Hover highlight
        if (hoverAnim[i] > 0.01f)
            dl->AddRectFilled(tbb.Min, tbb.Max,
                ImGui::GetColorU32(ImVec4(1.f, 1.f, 1.f, 0.04f * hoverAnim[i])),
                ui_scale::s(layout::sidebar_tab_round));

        // Icon + Text color
        const ImVec4 ic = ImLerp(
            ImLerp(colors::text_muted, colors::text, hoverAnim[i] * 0.5f),
            colors::accent, selAnim[i]);
        ImU32 icCol = ImGui::GetColorU32(ic);

        // Draw icon on the left side of tab
        float iconCx = tbb.Min.x + ui_scale::s(20.f);
        float iconCy = tbb.GetCenter().y;
        DrawTabIcon(dl, i, { iconCx, iconCy }, ui_scale::s(16.f), icCol);

        // Draw label text
        ImFont* tabFont = fonts::inter(12.f);
        if (!tabFont) tabFont = ImGui::GetFont();
        float tabFs = fonts::size(tabFont);
        float textX = tbb.Min.x + ui_scale::s(36.f);
        float textY = tbb.GetCenter().y - tabFs * 0.5f;
        dl->AddText(tabFont, tabFs, { textX, textY }, icCol, k_tabs[i].label);
    }
}

// РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚
// PAGE DRAWING
// РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚
static ImU32 GetHealthBarColor(float hpFrac, ImU32 baseColor, bool dynamicEnabled) {
    if (!dynamicEnabled) return baseColor;
    hpFrac = ImClamp(hpFrac, 0.0f, 1.0f);
    int r, g, b;
    if (hpFrac > 0.5f) {
        float t = (hpFrac - 0.5f) * 2.0f;
        ImVec4 baseVec = ImGui::ColorConvertU32ToFloat4(baseColor);
        r = (int)(255.0f * (1.0f - t) + baseVec.x * 255.0f * t);
        g = (int)(220.0f * (1.0f - t) + baseVec.y * 255.0f * t);
        b = (int)(baseVec.z * 255.0f * t);
    } else {
        float t = hpFrac * 2.0f;
        r = 255;
        g = (int)(220.0f * t);
        b = 0;
    }
    ImVec4 baseVec = ImGui::ColorConvertU32ToFloat4(baseColor);
    return IM_COL32(r, g, b, (int)(baseVec.w * 255.0f));
}

static void DrawDetectWarning(ImDrawList* dl, ImVec2 pos, bool& bd, const char* text = "Detect") {
    float triSize = 6.f;
    ImVec2 p1(pos.x, pos.y - triSize * 0.7f);
    ImVec2 p2(pos.x - triSize * 0.8f, pos.y + triSize * 0.7f);
    ImVec2 p3(pos.x + triSize * 0.8f, pos.y + triSize * 0.7f);
    ImU32 redCol = IM_COL32(235, 55, 55, 255);
    dl->AddTriangleFilled(p1, p2, p3, redCol);
    dl->AddLine(ImVec2(pos.x, pos.y - triSize * 0.2f), ImVec2(pos.x, pos.y + triSize * 0.2f), IM_COL32(18, 16, 20, 255), 1.5f);
    dl->AddCircleFilled(ImVec2(pos.x, pos.y + triSize * 0.45f), 0.8f, IM_COL32(18, 16, 20, 255));

    ImRect iconBounds(ImVec2(pos.x - triSize - 2.f, pos.y - triSize - 2.f), ImVec2(pos.x + triSize + 2.f, pos.y + triSize + 2.f));
    if (ImGui::IsMouseHoveringRect(iconBounds.Min, iconBounds.Max)) {
        bd = true;
        ImGui::BeginTooltip();
        ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), "%s", text);
        ImGui::EndTooltip();
    }
}

template<typename Build>
static void DrawPanel(ImDrawList* dl, const ImVec2& pos, float w,
    const char* hdr, int rows, bool& drag, Build build) {
    settings_panel::draw_header(dl, pos, hdr);
    const ImVec2 bpos = { pos.x, pos.y + settings_panel::header_block_h(hdr) };
    const ImRect box = settings_panel::draw_box(dl, bpos, w, rows);
    build(dl, box, drag, rows);
}

static bool FeatureRow(ImDrawList* dl, const char* id, const char* label, bool* val,
    ImVec4* color, const ImRect& row, bool& drag, bool has_gear = false) {
    const float sw = color ? ui_scale::s(18.f) : 0.f;
    const float gear_w = has_gear ? ui_scale::s(22.f) : 0.f;
    const float right = sw + gear_w + ui_scale::s(10.f);
    ImRect check = row;
    check.Max.x -= right;
    widgets::checkbox_row(id, label, val, check, drag);
    bool gear_clicked = false;
    float cursor_x = row.Max.x - ui_scale::s(4.f);
    if (color) {
        const float sz = ui_scale::s(14.f);
        cursor_x -= sw;
        const ImRect swatch(
            { cursor_x, row.GetCenter().y - sz * 0.5f },
            { cursor_x + sz, row.GetCenter().y + sz * 0.5f });
        dl->AddRectFilled(swatch.Min, swatch.Max, ImGui::GetColorU32(*color), ui_scale::s(3.f));
        dl->AddRect(swatch.Min, swatch.Max, IM_COL32(255, 255, 255, 40), ui_scale::s(3.f));
        char btn_id[64], pop_id[64];
        ImFormatString(btn_id, IM_ARRAYSIZE(btn_id), "##sw_%s", id);
        ImFormatString(pop_id, IM_ARRAYSIZE(pop_id), "##popcol_%s", id);
        ImGui::SetCursorScreenPos(swatch.Min);
        ImGui::InvisibleButton(btn_id, swatch.GetSize());
        if (ImGui::IsItemHovered() || ImGui::IsItemActive()) drag = true;
        if (ImGui::IsItemClicked()) ImGui::OpenPopup(pop_id);
        PushMenuPopupStyle();
        if (ImGui::BeginPopup(pop_id)) {
            ImGui::ColorPicker4("##cp", (float*)color,
                ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoSmallPreview | ImGuiColorEditFlags_AlphaBar);
            ImGui::EndPopup();
            drag = true;
        }
        PopMenuPopupStyle();
        cursor_x -= ui_scale::s(6.f);
    }
    if (has_gear) {
        const float sz = ui_scale::s(16.f);
        cursor_x -= sz;
        const ImRect gear(
            { cursor_x, row.GetCenter().y - sz * 0.5f },
            { cursor_x + sz, row.GetCenter().y + sz * 0.5f });
        char gid[64];
        ImFormatString(gid, IM_ARRAYSIZE(gid), "##gear_%s", id);
        ImGui::SetCursorScreenPos(gear.Min);
        ImGui::InvisibleButton(gid, gear.GetSize());
        if (ImGui::IsItemHovered() || ImGui::IsItemActive()) drag = true;
        gear_clicked = ImGui::IsItemClicked();
        ImFont* f = fonts::inter(13.f, true);
        if (!f) f = ImGui::GetFont();
        const float fs = fonts::size(f);
        const char* gtxt = "\xE2\x9A\x99";
        ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, gtxt);
        if (ts.x < 2.f) { gtxt = "G"; ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, gtxt); }
        ImU32 gcol = ImGui::GetColorU32(ImGui::IsItemHovered() ? colors::accent : colors::text_muted);
        dl->AddText(f, fs,
            { gear.GetCenter().x - ts.x * 0.5f, gear.GetCenter().y - ts.y * 0.5f },
            gcol, gtxt);
    }
    return gear_clicked;
}

// РІвЂќР‚РІвЂќР‚РІвЂќР‚ Draw ESP Preview (Р Р€Р вЂ™Р вЂўР вЂєР ВР В§Р вЂўР СњР СњР В«Р в„ў Р СљР С’Р РЋР РЃР СћР С’Р вЂ) РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚
static void DrawESPPreview(ImDrawList* dl, const ImRect& area, bool& drag) {
    // Subtle background grid pattern for visual flair
    const ImU32 gridCol = IM_COL32(255, 255, 255, 6);
    const float step = ui_scale::s(20.f);
    for (float gx = area.Min.x + step; gx < area.Max.x; gx += step) {
        dl->AddLine({ gx, area.Min.y }, { gx, area.Max.y }, gridCol);
    }
    for (float gy = area.Min.y + step; gy < area.Max.y; gy += step) {
        dl->AddLine({ area.Min.x, gy }, { area.Max.x, gy }, gridCol);
    }

    const ImVec2 c = area.GetCenter();
    const float pad = ui_scale::s(20.f);
    const float h = area.GetHeight() - pad * 2.f;
    const float figH = h * 0.85f; // Р Р€Р вЂ™Р вЂўР вЂєР ВР В§Р вЂўР СњР С› РЎРѓ 0.72 Р Т‘Р С• 0.85
    const float headR = figH * 0.055f;
    ImVec2 head = { c.x, c.y - figH * 0.36f };
    ImVec2 neck = { c.x, head.y + headR + figH * 0.015f };
    ImVec2 chest = { c.x, c.y - figH * 0.10f };
    ImVec2 hip = { c.x, c.y + figH * 0.06f };
    ImVec2 lSh = { c.x - figH * 0.10f, neck.y + figH * 0.03f };
    ImVec2 rSh = { c.x + figH * 0.10f, neck.y + figH * 0.03f };
    ImVec2 lElb = { c.x - figH * 0.14f, chest.y };
    ImVec2 rElb = { c.x + figH * 0.14f, chest.y };
    ImVec2 lHand = { c.x - figH * 0.15f, hip.y - figH * 0.02f };
    ImVec2 rHand = { c.x + figH * 0.15f, hip.y - figH * 0.02f };
    ImVec2 lKnee = { c.x - figH * 0.07f, hip.y + figH * 0.16f };
    ImVec2 rKnee = { c.x + figH * 0.07f, hip.y + figH * 0.16f };
    ImVec2 lFoot = { c.x - figH * 0.08f, hip.y + figH * 0.32f };
    ImVec2 rFoot = { c.x + figH * 0.08f, hip.y + figH * 0.32f };
    float minX = ImMin(ImMin(lHand.x, lFoot.x), ImMin(lSh.x, lElb.x));
    float maxX = ImMax(ImMax(rHand.x, rFoot.x), ImMax(rSh.x, rElb.x));
    float minY = head.y - headR;
    float maxY = ImMax(lFoot.y, rFoot.y);
    const float boxPad = ui_scale::s(8.f);
    const float boxL = minX - boxPad;
    const float boxR = maxX + boxPad;
    const float boxTop = minY - boxPad;
    const float boxBot = maxY + boxPad;
    const float boxH = boxBot - boxTop;
    const float boxW = boxR - boxL;
    if (!g.ESP_Skeleton2) {
        const ImU32 base = IM_COL32(180, 180, 190, 50);
        const float t = 1.4f;
        dl->AddLine(neck, hip, base, t);
        dl->AddLine(neck, lSh, base, t); dl->AddLine(lSh, lElb, base, t); dl->AddLine(lElb, lHand, base, t);
        dl->AddLine(neck, rSh, base, t); dl->AddLine(rSh, rElb, base, t); dl->AddLine(rElb, rHand, base, t);
        dl->AddLine(hip, lKnee, base, t); dl->AddLine(lKnee, lFoot, base, t);
        dl->AddLine(hip, rKnee, base, t); dl->AddLine(rKnee, rFoot, base, t);
    }
    if (g.ESP_Box) {
        ImU32 bCol = (ImU32)g.ESP_BoxColor;
        DrawESPBox(dl, boxL, boxTop, boxR - boxL, boxBot - boxTop, bCol, g.ESP_BoxStyle);
    }
    if (g.ESP_Skeleton2) {
        const ImU32 sk = (ImU32)g.ESP_SkeletonColor;
        const float t = 1.7f;
        dl->AddLine(neck, hip, sk, t);
        dl->AddLine(neck, lSh, sk, t); dl->AddLine(lSh, lElb, sk, t); dl->AddLine(lElb, lHand, sk, t);
        dl->AddLine(neck, rSh, sk, t); dl->AddLine(rSh, rElb, sk, t); dl->AddLine(rElb, rHand, sk, t);
        dl->AddLine(hip, lKnee, sk, t); dl->AddLine(lKnee, lFoot, sk, t);
        dl->AddLine(hip, rKnee, sk, t); dl->AddLine(rKnee, rFoot, sk, t);
    }
    auto drawBar = [&](int pos, float frac, ImU32 col, float slot) -> ImRect {
        const float bw = 3.f;
        const float gap = 2.f;
        switch (pos) {
        case 0: {
            float bx = boxL - 6.f - slot * (bw + gap + 1.f);
            dl->AddRectFilled({ bx, boxTop }, { bx + bw, boxBot }, IM_COL32(0, 0, 0, 240));
            dl->AddRect({ bx - 1.f, boxTop - 1.f }, { bx + bw + 1.f, boxBot + 1.f }, IM_COL32(0, 0, 0, 255));
            float fh = boxH * ImClamp(frac, 0.f, 1.f);
            if (fh > 0.f) {
                dl->AddRectFilled({ bx, boxBot - fh }, { bx + bw, boxBot }, col);
            }
            return { { bx - 4.f, boxTop }, { bx + bw + 4.f, boxBot } };
        }
        case 1: {
            float bx = boxR + 4.f + slot * (bw + gap + 1.f);
            dl->AddRectFilled({ bx, boxTop }, { bx + bw, boxBot }, IM_COL32(0, 0, 0, 240));
            dl->AddRect({ bx - 1.f, boxTop - 1.f }, { bx + bw + 1.f, boxBot + 1.f }, IM_COL32(0, 0, 0, 255));
            float fh = boxH * ImClamp(frac, 0.f, 1.f);
            if (fh > 0.f) {
                dl->AddRectFilled({ bx, boxBot - fh }, { bx + bw, boxBot }, col);
            }
            return { { bx - 4.f, boxTop }, { bx + bw + 4.f, boxBot } };
        }
        case 3: {
            float bh = 3.f, by = boxTop - 8.f - slot * (bh + gap + 1.f), bw = boxW, bx = boxL;
            dl->AddRectFilled({ bx, by }, { bx + bw, by + bh }, IM_COL32(0, 0, 0, 240));
            dl->AddRect({ bx - 1.f, by - 1.f }, { bx + bw + 1.f, by + bh + 1.f }, IM_COL32(0, 0, 0, 255));
            float fw = bw * ImClamp(frac, 0.f, 1.f);
            if (fw > 0.f) {
                dl->AddRectFilled({ bx, by }, { bx + fw, by + bh }, col);
            }
            return { { bx, by - 6.f }, { bx + bw, by + bh + 6.f } };
        }
        default: {
            float bh = 3.f, by = boxBot + 5.f + slot * (bh + gap + 1.f), bw = boxW, bx = boxL;
            dl->AddRectFilled({ bx, by }, { bx + bw, by + bh }, IM_COL32(0, 0, 0, 240));
            dl->AddRect({ bx - 1.f, by - 1.f }, { bx + bw + 1.f, by + bh + 1.f }, IM_COL32(0, 0, 0, 255));
            float fw = bw * ImClamp(frac, 0.f, 1.f);
            if (fw > 0.f) {
                dl->AddRectFilled({ bx, by }, { bx + fw, by + bh }, col);
            }
            return { { bx, by - 6.f }, { bx + bw, by + bh + 6.f } };
        }
        }
        };
    auto smoothSetPos = [&](int& posVar) {
        if (!ImGui::IsMouseDragging(0, 10.f)) return;
        ImVec2 mp = ImGui::GetIO().MousePos;
        float dx = mp.x - c.x, dy = mp.y - (boxTop + boxBot) * 0.5f;
        const float dead = 28.f;
        if (fabsf(dx) < dead && fabsf(dy) < dead) return;
        if (fabsf(dx) > fabsf(dy) * 1.25f)
            posVar = (dx < 0.f) ? 0 : 1;
        else
            posVar = (dy < 0.f) ? 3 : 2;
        };
    if (g.ESP_HealthBar) {
        float slot = 0.f;
        if (g.ESP_ArmorBar && g.ESP_ArmorBarPos == g.ESP_HealthBarPos)
            slot = 0.f;
        ImU32 hpCol = GetHealthBarColor(0.72f, (ImU32)g.ESP_HealthColor, g.ESP_HealthDynamicColor);
        ImRect hpHit = drawBar(g.ESP_HealthBarPos, 0.72f, hpCol, slot);
        ImGui::SetCursorScreenPos(hpHit.Min);
        ImGui::InvisibleButton("##prev_hp_drag", hpHit.GetSize());
        if (ImGui::IsItemActive() || ImGui::IsItemHovered()) drag = true;
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 4.f))
            smoothSetPos(g.ESP_HealthBarPos);
    }
    if (g.ESP_ArmorBar) {
        float slot = (g.ESP_HealthBar && g.ESP_ArmorBarPos == g.ESP_HealthBarPos) ? 1.f : 0.f;
        ImRect arHit = drawBar(g.ESP_ArmorBarPos, 0.45f, (ImU32)g.ESP_ArmorColor, slot);
        ImGui::SetCursorScreenPos(arHit.Min);
        ImGui::InvisibleButton("##prev_ar_drag", arHit.GetSize());
        if (ImGui::IsItemActive() || ImGui::IsItemHovered()) drag = true;
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 4.f))
            smoothSetPos(g.ESP_ArmorBarPos);
    }
    float bottomExtra = 8.f;
    float topExtra = 8.f;
    float leftExtra = 6.f;
    float rightExtra = 6.f;
    if (g.ESP_HealthBar && g.ESP_HealthBarPos == 2) bottomExtra += 14.f;
    if (g.ESP_ArmorBar && g.ESP_ArmorBarPos == 2) bottomExtra += 10.f;
    if (g.ESP_HealthBar && g.ESP_HealthBarPos == 3) topExtra += 14.f;
    if (g.ESP_ArmorBar && g.ESP_ArmorBarPos == 3) topExtra += 10.f;
    if (g.ESP_HealthBar && g.ESP_HealthBarPos == 0) leftExtra += 8.f;
    if (g.ESP_ArmorBar && g.ESP_ArmorBarPos == 0) leftExtra += 8.f;
    if (g.ESP_HealthBar && g.ESP_HealthBarPos == 1) rightExtra += 8.f;
    if (g.ESP_ArmorBar && g.ESP_ArmorBarPos == 1) rightExtra += 8.f;

    auto renderPreviewText = [&](int pos, const char* txt, ImU32 col) {
        if (!txt || !txt[0]) return;
        ImFont* f = ImGui::GetFont();
        float fs = ImGui::GetFontSize();
        ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, txt);
        float tx = 0.f, ty = 0.f;
        switch (pos) {
        case 0:
            tx = boxL - leftExtra - ts.x;
            ty = c.y - ts.y * 0.5f;
            leftExtra += ts.x + 4.f;
            break;
        case 1:
            tx = boxR + rightExtra;
            ty = c.y - ts.y * 0.5f;
            rightExtra += ts.x + 4.f;
            break;
        case 3:
            tx = c.x - ts.x * 0.5f;
            ty = boxTop - topExtra - ts.y;
            topExtra += ts.y + 4.f;
            break;
        default:
            tx = c.x - ts.x * 0.5f;
            ty = boxBot + bottomExtra;
            bottomExtra += ts.y + 4.f;
            break;
        }
        dl->AddText(f, fs, { tx + 1.f, ty + 1.f }, IM_COL32(0, 0, 0, 180), txt);
        dl->AddText(f, fs, { tx, ty }, col, txt);
    };

    auto renderPreviewDistance = [&]() {
        if (!g.ESP_Distance) return;
        const char* txt = "42m";
        ImFont* f = ImGui::GetFont();
        float fs = ImGui::GetFontSize();
        ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, txt);
        int dpos = g.ESP_DistancePos;
        float tx = 0.f, ty = 0.f;
        switch (dpos) {
        case 0: // Left
            tx = boxL - leftExtra - ts.x;
            ty = c.y - ts.y * 0.5f;
            leftExtra += ts.x + 4.f;
            break;
        case 1: // Right
            tx = boxR + rightExtra;
            ty = c.y - ts.y * 0.5f;
            rightExtra += ts.x + 4.f;
            break;
        case 3: // Top
            tx = c.x - ts.x * 0.5f;
            ty = boxTop - topExtra - ts.y;
            topExtra += ts.y + 4.f;
            break;
        default: // 2 = Bottom
            tx = c.x - ts.x * 0.5f;
            ty = boxBot + bottomExtra;
            bottomExtra += ts.y + 4.f;
            break;
        }
        dl->AddText(f, fs, { tx + 1.f, ty + 1.f }, IM_COL32(0, 0, 0, 180), txt);
        dl->AddText(f, fs, { tx, ty }, (ImU32)g.ESP_DistanceColor, txt);
    };

    auto renderPreviewWeapon = [&]() {
        if (!g.ESP_Weapon) return;
        const char* txt = "Heavy Sniper";
        ImFont* f = ImGui::GetFont();
        float fs = ImGui::GetFontSize();
        ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, txt);
        int wpos = g.ESP_WeaponPos;
        float tx = 0.f, ty = 0.f;
        switch (wpos) {
        case 0: // Left
            tx = boxL - leftExtra - ts.x;
            ty = c.y - ts.y * 0.5f;
            leftExtra += ts.x + 4.f;
            break;
        case 1: // Right
            tx = boxR + rightExtra;
            ty = c.y - ts.y * 0.5f;
            rightExtra += ts.x + 4.f;
            break;
        case 3: // Top
            tx = c.x - ts.x * 0.5f;
            ty = boxTop - topExtra - ts.y;
            topExtra += ts.y + 4.f;
            break;
        default: // 2 = Bottom
            tx = c.x - ts.x * 0.5f;
            ty = boxBot + bottomExtra;
            bottomExtra += ts.y + 4.f;
            break;
        }
        ImU32 wepCol = GetWeaponDrawColor(0xC472FE2, g.ESP_WeaponColor);
        dl->AddText(f, fs, { tx + 1.f, ty + 1.f }, IM_COL32(0, 0, 0, 180), txt);
        dl->AddText(f, fs, { tx, ty }, wepCol, txt);
    };

    auto renderPreviewWeaponIcon = [&]() {
        if (!g.ESP_WeaponIcon) return;
        uint32_t sampleHash = 0xC472FE2; // Heavy Sniper
        int iw = 0, ih = 0;
        ID3D11ShaderResourceView* iconSrv = weapon_icons::get(sampleHash, &iw, &ih);
        if (!iconSrv) return;
        float dispH = ImClamp(g.ESP_WeaponIconSize, 10.f, 45.f);
        float aspect = (ih > 0) ? ((float)iw / (float)ih) : 2.5f;
        float dispW = dispH * aspect;
        int wpos = g.ESP_WeaponIconPos;
        float tx = 0.f, ty = 0.f;
        switch (wpos) {
        case 0: // Left
            tx = boxL - leftExtra - dispW;
            ty = c.y - dispH * 0.5f;
            leftExtra += dispW + 4.f;
            break;
        case 1: // Right
            tx = boxR + rightExtra;
            ty = c.y - dispH * 0.5f;
            rightExtra += dispW + 4.f;
            break;
        case 3: // Top
            tx = c.x - dispW * 0.5f;
            ty = boxTop - topExtra - dispH;
            topExtra += dispH + 4.f;
            break;
        default: // 2 = Bottom
            tx = c.x - dispW * 0.5f;
            ty = boxBot + bottomExtra;
            bottomExtra += dispH + 4.f;
            break;
        }
        ImU32 finalIcoCol = GetWeaponIconDrawColor(sampleHash, g.ESP_WeaponIconColor);
        dl->AddImage((ImTextureID)iconSrv, { tx + 1.f, ty + 1.f }, { tx + dispW + 1.f, ty + dispH + 1.f }, { 0, 0 }, { 1, 1 }, IM_COL32(0, 0, 0, 180));
        dl->AddImage((ImTextureID)iconSrv, { tx, ty }, { tx + dispW, ty + dispH }, { 0, 0 }, { 1, 1 }, finalIcoCol);
    };

    if (g.ESP_TextOrder == 0) {
        renderPreviewDistance();
        renderPreviewWeapon();
        renderPreviewWeaponIcon();
    } else {
        renderPreviewWeapon();
        renderPreviewDistance();
        renderPreviewWeaponIcon();
    }
}


// РІвЂќР‚РІвЂќР‚РІвЂќР‚ Draw Friend Preview (Р Р€Р вЂ™Р вЂўР вЂєР ВР В§Р вЂўР СњР СњР В«Р в„ў Р СљР С’Р РЋР РЃР СћР С’Р вЂ) РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚
static void DrawFriendPreview(ImDrawList* dl, const ImRect& prevBox, bool& drag) {
    ImVec2 c = prevBox.GetCenter();
    float pad = ui_scale::s(20.f);
    float h = prevBox.GetHeight() - pad * 2.f;
    float figH = h * 0.85f; // Р Р€Р вЂ™Р вЂўР вЂєР ВР В§Р вЂўР СњР С› РЎРѓ 0.72 Р Т‘Р С• 0.85
    float headR = figH * 0.055f;
    ImVec2 head = { c.x, c.y - figH * 0.36f };
    ImVec2 neck = { c.x, head.y + headR + figH * 0.015f };
    ImVec2 chest = { c.x, c.y - figH * 0.10f };
    ImVec2 hip = { c.x, c.y + figH * 0.06f };
    ImVec2 lSh = { c.x - figH * 0.10f, neck.y + figH * 0.03f };
    ImVec2 rSh = { c.x + figH * 0.10f, neck.y + figH * 0.03f };
    ImVec2 lElb = { c.x - figH * 0.14f, chest.y };
    ImVec2 rElb = { c.x + figH * 0.14f, chest.y };
    ImVec2 lHand = { c.x - figH * 0.15f, hip.y - figH * 0.02f };
    ImVec2 rHand = { c.x + figH * 0.15f, hip.y - figH * 0.02f };
    ImVec2 lKnee = { c.x - figH * 0.07f, hip.y + figH * 0.16f };
    ImVec2 rKnee = { c.x + figH * 0.07f, hip.y + figH * 0.16f };
    ImVec2 lFoot = { c.x - figH * 0.08f, hip.y + figH * 0.32f };
    ImVec2 rFoot = { c.x + figH * 0.08f, hip.y + figH * 0.32f };

    float minX = ImMin(ImMin(lHand.x, lFoot.x), ImMin(lSh.x, lElb.x));
    float maxX = ImMax(ImMax(rHand.x, rFoot.x), ImMax(rSh.x, rElb.x));
    float minY = head.y - headR;
    float maxY = ImMax(lFoot.y, rFoot.y);
    const float boxPadF = ui_scale::s(8.f);
    const float boxL = minX - boxPadF;
    const float boxR = maxX + boxPadF;
    const float boxTop = minY - boxPadF;
    const float boxBot = maxY + boxPadF;
    const float boxH = boxBot - boxTop;
    const float boxW = boxR - boxL;

    if (g.FriendESP_Skeleton) {
        ImU32 skelCol = (ImU32)g.FriendESP_SkeletonColor;
        float t = 1.7f;
        dl->AddLine(neck, hip, skelCol, t);
        dl->AddLine(neck, lSh, skelCol, t); dl->AddLine(lSh, lElb, skelCol, t); dl->AddLine(lElb, lHand, skelCol, t);
        dl->AddLine(neck, rSh, skelCol, t); dl->AddLine(rSh, rElb, skelCol, t); dl->AddLine(rElb, rHand, skelCol, t);
        dl->AddLine(hip, lKnee, skelCol, t); dl->AddLine(lKnee, lFoot, skelCol, t);
        dl->AddLine(hip, rKnee, skelCol, t); dl->AddLine(rKnee, rFoot, skelCol, t);
    }

    if (g.FriendESP_Box) {
        ImU32 boxCol = (ImU32)g.FriendESP_BoxColor;
        DrawESPBox(dl, boxL, boxTop, boxR - boxL, boxBot - boxTop, boxCol, g.FriendESP_BoxStyle);
    }

    auto drawFriendBar = [&](int pos, float frac, ImU32 col, float slot) -> ImRect {
        const float bw = 3.f;
        const float gap = 2.f;
        switch (pos) {
        case 0: {
            float bx = boxL - 6.f - slot * (bw + gap + 1.f);
            dl->AddRectFilled({ bx, boxTop }, { bx + bw, boxBot }, IM_COL32(0, 0, 0, 240));
            dl->AddRect({ bx - 1.f, boxTop - 1.f }, { bx + bw + 1.f, boxBot + 1.f }, IM_COL32(0, 0, 0, 255));
            float fh = boxH * ImClamp(frac, 0.f, 1.f);
            if (fh > 0.f) {
                dl->AddRectFilled({ bx, boxBot - fh }, { bx + bw, boxBot }, col);
            }
            return { { bx - 4.f, boxTop }, { bx + bw + 4.f, boxBot } };
        }
        case 1: {
            float bx = boxR + 4.f + slot * (bw + gap + 1.f);
            dl->AddRectFilled({ bx, boxTop }, { bx + bw, boxBot }, IM_COL32(0, 0, 0, 240));
            dl->AddRect({ bx - 1.f, boxTop - 1.f }, { bx + bw + 1.f, boxBot + 1.f }, IM_COL32(0, 0, 0, 255));
            float fh = boxH * ImClamp(frac, 0.f, 1.f);
            if (fh > 0.f) {
                dl->AddRectFilled({ bx, boxBot - fh }, { bx + bw, boxBot }, col);
            }
            return { { bx - 4.f, boxTop }, { bx + bw + 4.f, boxBot } };
        }
        case 3: {
            float bh = 3.f, by = boxTop - 8.f - slot * (bh + gap + 1.f);
            dl->AddRectFilled({ boxL, by }, { boxR, by + bh }, IM_COL32(0, 0, 0, 240));
            dl->AddRect({ boxL - 1.f, by - 1.f }, { boxR + 1.f, by + bh + 1.f }, IM_COL32(0, 0, 0, 255));
            float fw = boxW * ImClamp(frac, 0.f, 1.f);
            if (fw > 0.f) {
                dl->AddRectFilled({ boxL, by }, { boxL + fw, by + bh }, col);
            }
            return { { boxL, by - 6.f }, { boxR, by + bh + 6.f } };
        }
        default: {
            float bh = 3.f, by = boxBot + 5.f + slot * (bh + gap + 1.f);
            dl->AddRectFilled({ boxL, by }, { boxR, by + bh }, IM_COL32(0, 0, 0, 240));
            dl->AddRect({ boxL - 1.f, by - 1.f }, { boxR + 1.f, by + bh + 1.f }, IM_COL32(0, 0, 0, 255));
            float fw = boxW * ImClamp(frac, 0.f, 1.f);
            if (fw > 0.f) {
                dl->AddRectFilled({ boxL, by }, { boxL + fw, by + bh }, col);
            }
            return { { boxL, by - 6.f }, { boxR, by + bh + 6.f } };
        }
        }
        };

    auto smoothSetFriendPos = [&](int& posVar) {
        if (!ImGui::IsMouseDragging(0, 10.f)) return;
        ImVec2 mp = ImGui::GetIO().MousePos;
        float dx = mp.x - c.x, dy = mp.y - (boxTop + boxBot) * 0.5f;
        const float dead = 28.f;
        if (fabsf(dx) < dead && fabsf(dy) < dead) return;
        if (fabsf(dx) > fabsf(dy) * 1.25f)
            posVar = (dx < 0.f) ? 0 : 1;
        else
            posVar = (dy < 0.f) ? 3 : 2;
        };

    if (g.FriendESP_HealthBar) {
        float slot = 0.f;
        if (g.FriendESP_ArmorBar && g.FriendESP_ArmorBarPos == g.FriendESP_HealthBarPos)
            slot = 0.f;
        ImU32 hpCol = GetHealthBarColor(0.72f, (ImU32)g.FriendESP_HealthColor, g.FriendESP_HealthDynamicColor);
        ImRect hpHit = drawFriendBar(g.FriendESP_HealthBarPos, 0.72f, hpCol, slot);
        ImGui::SetCursorScreenPos(hpHit.Min);
        ImGui::InvisibleButton("##fprev_hp_drag", hpHit.GetSize());
        if (ImGui::IsItemActive() || ImGui::IsItemHovered()) drag = true;
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 4.f))
            smoothSetFriendPos(g.FriendESP_HealthBarPos);
    }

    if (g.FriendESP_ArmorBar) {
        float slot = (g.FriendESP_HealthBar && g.FriendESP_ArmorBarPos == g.FriendESP_HealthBarPos) ? 1.f : 0.f;
        ImU32 armorCol = (ImU32)g.FriendESP_ArmorColor;
        ImRect arHit = drawFriendBar(g.FriendESP_ArmorBarPos, 0.45f, armorCol, slot);
        ImGui::SetCursorScreenPos(arHit.Min);
        ImGui::InvisibleButton("##fprev_ar_drag", arHit.GetSize());
        if (ImGui::IsItemActive() || ImGui::IsItemHovered()) drag = true;
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 4.f))
            smoothSetFriendPos(g.FriendESP_ArmorBarPos);
    }

    float bottomExtra = 8.f;
    float topExtra = 8.f;
    float leftExtra = 6.f;
    float rightExtra = 6.f;
    if (g.FriendESP_HealthBar && g.FriendESP_HealthBarPos == 2) bottomExtra += 14.f;
    if (g.FriendESP_ArmorBar && g.FriendESP_ArmorBarPos == 2) bottomExtra += 10.f;
    if (g.FriendESP_HealthBar && g.FriendESP_HealthBarPos == 3) topExtra += 14.f;
    if (g.FriendESP_ArmorBar && g.FriendESP_ArmorBarPos == 3) topExtra += 10.f;
    if (g.FriendESP_HealthBar && g.FriendESP_HealthBarPos == 0) leftExtra += 8.f;
    if (g.FriendESP_ArmorBar && g.FriendESP_ArmorBarPos == 0) leftExtra += 8.f;
    if (g.FriendESP_HealthBar && g.FriendESP_HealthBarPos == 1) rightExtra += 8.f;
    if (g.FriendESP_ArmorBar && g.FriendESP_ArmorBarPos == 1) rightExtra += 8.f;

    float textFs = 13.f;
    ImFont* tFont = fonts::inter(13.f);
    if (!tFont) tFont = ImGui::GetFont();

    auto renderFriendPreviewText = [&](int pos, const char* txt, ImU32 col) {
        if (!txt || !txt[0]) return;
        ImVec2 ts = tFont->CalcTextSizeA(textFs, FLT_MAX, 0.f, txt);
        float tx = 0.f, ty = 0.f;
        switch (pos) {
        case 0:
            tx = boxL - leftExtra - ts.x;
            ty = c.y - ts.y * 0.5f;
            leftExtra += ts.x + 4.f;
            break;
        case 1:
            tx = boxR + rightExtra;
            ty = c.y - ts.y * 0.5f;
            rightExtra += ts.x + 4.f;
            break;
        case 3:
            tx = c.x - ts.x * 0.5f;
            ty = boxTop - topExtra - ts.y;
            topExtra += ts.y + 4.f;
            break;
        default:
            tx = c.x - ts.x * 0.5f;
            ty = boxBot + bottomExtra;
            bottomExtra += ts.y + 4.f;
            break;
        }
        dl->AddText(tFont, textFs, { tx + 1.f, ty + 1.f }, IM_COL32(0, 0, 0, 180), txt);
        dl->AddText(tFont, textFs, { tx, ty }, col, txt);
    };



    if (g.FriendESP_Weapon) {
        const char* wepText = "Heavy Sniper";
        ImVec2 ts = tFont->CalcTextSizeA(textFs, FLT_MAX, 0.f, wepText);
        int wpos = g.FriendESP_WeaponPos;
        float tx = 0.f, ty = 0.f;
        switch (wpos) {
        case 0: // Left
            tx = boxL - leftExtra - ts.x;
            ty = c.y - ts.y * 0.5f;
            leftExtra += ts.x + 4.f;
            break;
        case 1: // Right
            tx = boxR + rightExtra;
            ty = c.y - ts.y * 0.5f;
            rightExtra += ts.x + 4.f;
            break;
        case 3: // Top
            tx = c.x - ts.x * 0.5f;
            ty = boxTop - topExtra - ts.y;
            topExtra += ts.y + 4.f;
            break;
        default: // 2 = Bottom
            tx = c.x - ts.x * 0.5f;
            ty = boxBot + bottomExtra;
            bottomExtra += ts.y + 4.f;
            break;
        }
        ImU32 wepCol = (ImU32)g.FriendESP_WeaponColor;
        dl->AddText(tFont, textFs, { tx + 1.f, ty + 1.f }, IM_COL32(0, 0, 0, 180), wepText);
        dl->AddText(tFont, textFs, { tx, ty }, wepCol, wepText);
    }

    if (g.FriendESP_Distance) {
        const char* distText = "42m";
        ImVec2 ts = tFont->CalcTextSizeA(textFs, FLT_MAX, 0.f, distText);
        int dpos = g.FriendESP_DistancePos;
        float tx = 0.f, ty = 0.f;
        switch (dpos) {
        case 0: // Left
            tx = boxL - leftExtra - ts.x;
            ty = c.y - ts.y * 0.5f;
            leftExtra += ts.x + 4.f;
            break;
        case 1: // Right
            tx = boxR + rightExtra;
            ty = c.y - ts.y * 0.5f;
            rightExtra += ts.x + 4.f;
            break;
        case 3: // Top
            tx = c.x - ts.x * 0.5f;
            ty = boxTop - topExtra - ts.y;
            topExtra += ts.y + 4.f;
            break;
        default: // 2 = Bottom
            tx = c.x - ts.x * 0.5f;
            ty = boxBot + bottomExtra;
            bottomExtra += ts.y + 4.f;
            break;
        }
        ImU32 distCol = (ImU32)g.FriendESP_DistanceColor;
        dl->AddText(tFont, textFs, { tx + 1.f, ty + 1.f }, IM_COL32(0, 0, 0, 180), distText);
        dl->AddText(tFont, textFs, { tx, ty }, distCol, distText);
    }

    if (g.FriendESP_WeaponIcon) {
        uint32_t sampleHash = 0xC472FE2; // Heavy Sniper
        int iw = 0, ih = 0;
        ID3D11ShaderResourceView* iconSrv = weapon_icons::get(sampleHash, &iw, &ih);
        if (iconSrv) {
            float dispH = 18.f;
            float aspect = (ih > 0) ? ((float)iw / (float)ih) : 2.5f;
            float dispW = dispH * aspect;
            int wpos = g.FriendESP_WeaponIconPos;
            float tx = 0.f, ty = 0.f;
            switch (wpos) {
            case 0: // Left
                tx = boxL - leftExtra - dispW;
                ty = c.y - dispH * 0.5f;
                leftExtra += dispW + 4.f;
                break;
            case 1: // Right
                tx = boxR + rightExtra;
                ty = c.y - dispH * 0.5f;
                rightExtra += dispW + 4.f;
                break;
            case 3: // Top
                tx = c.x - dispW * 0.5f;
                ty = boxTop - topExtra - dispH;
                topExtra += dispH + 4.f;
                break;
            default: // 2 = Bottom
                tx = c.x - dispW * 0.5f;
                ty = boxBot + bottomExtra;
                bottomExtra += dispH + 4.f;
                break;
            }
            dl->AddImage((ImTextureID)iconSrv, { tx + 1.f, ty + 1.f }, { tx + dispW + 1.f, ty + dispH + 1.f }, { 0, 0 }, { 1, 1 }, IM_COL32(0, 0, 0, 180));
            dl->AddImage((ImTextureID)iconSrv, { tx, ty }, { tx + dispW, ty + dispH }, { 0, 0 }, { 1, 1 }, (ImU32)g.FriendESP_WeaponIconColor);
        }
    }

    if (g.FriendESP_Line) {
        float footY = maxY;
        ImVec2 center(prevBox.GetCenter().x, prevBox.Max.y);
        ImU32 lineCol = (ImU32)g.FriendESP_LineColor;
        dl->AddLine(center, ImVec2(c.x, footY), lineCol, 1.0f);
    }
}

static void DrawPageVisuals(bool& drag) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 cp = settings_panel::content_origin();
    const float lw = settings_panel::column_left_width();
    const float rw = settings_panel::column_right_width();
    const float fullW = lw + rw + ui_scale::s(layout::column_gap);

    static const char* k_visuals_subtabs[] = { "Players", "Arrows", "Friends" };

    // Sub-tabs
    const float tabBarY = cp.y;
    const float tabBarX = cp.x;
    const float tabBarW = fullW;
    const float tabHeight = ui_scale::s(28.f);
    const float tabSpacing = ui_scale::s(4.f);
    const float tabWidth = (tabBarW - tabSpacing * 4.f) / 3.f;

    ImRect tabBg(tabBarX, tabBarY, tabBarX + tabBarW, tabBarY + tabHeight + ui_scale::s(6.f));
    dl->AddRectFilled(tabBg.Min, tabBg.Max, ImGui::GetColorU32(colors::box), ui_scale::s(6.f));

    for (int i = 0; i < 3; i++) {
        float x = tabBarX + tabSpacing + i * (tabWidth + tabSpacing);
        ImRect tabRect(x, tabBarY + ui_scale::s(3.f), x + tabWidth, tabBarY + tabHeight + ui_scale::s(3.f));

        ImGuiID id = ImGui::GetID((void*)(intptr_t)(i + 10000));
        ImGui::ItemAdd(tabRect, id);

        bool hovered = false, held = false;
        bool pressed = ImGui::ButtonBehavior(tabRect, id, &hovered, &held);
        if (pressed) g_VisualsTab = i;
        if (hovered || held) drag = true;

        bool isActive = (g_VisualsTab == i);

        ImU32 bgCol;
        if (isActive) {
            bgCol = ImGui::GetColorU32(ImVec4(colors::accent.x, colors::accent.y, colors::accent.z, 0.15f));
        }
        else if (hovered) {
            bgCol = ImGui::GetColorU32(ImVec4(1.f, 1.f, 1.f, 0.05f));
        }
        else {
            bgCol = IM_COL32(0, 0, 0, 0);
        }
        dl->AddRectFilled(tabRect.Min, tabRect.Max, bgCol, ui_scale::s(4.f));

        if (isActive) {
            dl->AddRectFilled(
                { tabRect.Min.x + ui_scale::s(8.f), tabRect.Max.y - ui_scale::s(2.f) },
                { tabRect.Max.x - ui_scale::s(8.f), tabRect.Max.y },
                ImGui::GetColorU32(colors::accent),
                ui_scale::s(2.f)
            );
        }

        ImFont* f = fonts::inter(12.f, true);
        if (!f) f = ImGui::GetFont();
        float fs = fonts::size(f);
        ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, k_visuals_subtabs[i]);
        ImVec2 textPos = {
            tabRect.Min.x + (tabRect.GetWidth() - ts.x) * 0.5f,
            tabRect.Min.y + (tabRect.GetHeight() - ts.y) * 0.5f
        };
        ImU32 textCol = isActive ? ImGui::GetColorU32(colors::text) : ImGui::GetColorU32(colors::text_muted);
        dl->AddText(f, fs, textPos, textCol, k_visuals_subtabs[i]);
    }

    float contentY = tabBarY + tabHeight + ui_scale::s(10.f);
    const ImVec2 contentPos = { cp.x, contentY };

    switch (g_VisualsTab) {
    case 0: { // PLAYERS ESP
        static const char* positions[] = { "Left", "Right", "Bottom", "Top" };
        const int esp_rows = 16;
        DrawPanel(dl, contentPos, lw, "ESP", esp_rows, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int rows) {
            int i = 0;
            auto nxt = [&]() {
                auto r = settings_panel::row_rect(box, i);
                if (i + 1 < rows) settings_panel::draw_separator(d, r);
                ++i;
                return r;
                };
            widgets::checkbox_row("vis_esp", "Enable ESP", &g.ESP, nxt(), bd);
            widgets::checkbox_row("vis_ignore_dead", "Ignore dead", &g.IgnoreDead, nxt(), bd);
            FeatureRow(d, "vis_target_col", "Target ESP Color", &g.ESP_TargetColorEnable, &g.ESP_TargetColor.Value, nxt(), bd);
            {
                ImRect r = nxt();
                if (FeatureRow(d, "vis_box", "Box", &g.ESP_Box, &g.ESP_BoxColor.Value, r, bd, true))
                    ImGui::OpenPopup("##settings_box");
                PushMenuPopupStyle();
                if (ImGui::BeginPopup("##settings_box")) {
                    ImFont* fTitle = fonts::inter(13.f, true); if (!fTitle) fTitle = ImGui::GetFont();
                    ImGui::TextEx("Box Settings", nullptr, ImGuiTextFlags_NoWidthForLargeClippedText);
                    ImGui::Spacing();
                    if (ImGui::Selectable("Corner", g.ESP_BoxStyle == 0))
                        g.ESP_BoxStyle = 0;
                    if (ImGui::Selectable("Default", g.ESP_BoxStyle == 1))
                        g.ESP_BoxStyle = 1;
                    ImGui::Separator();
                    ImGui::ColorEdit4("Box Color", (float*)&g.ESP_BoxColor.Value, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_NoInputs);
                    ImGui::Separator();
                    ImGui::Checkbox("Fill Box", &g.ESP_BoxFill);
                    if (g.ESP_BoxFill) {
                        ImGui::ColorEdit4("Fill Color", (float*)&g.ESP_BoxFillColor.Value, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_NoInputs);
                    }
                    ImGui::EndPopup();
                    bd = true;
                }
                PopMenuPopupStyle();
            }
            {
                ImRect r = nxt();
                if (FeatureRow(d, "vis_skel", "Skeleton", &g.ESP_Skeleton2, &g.ESP_SkeletonColor.Value, r, bd, true))
                    ImGui::OpenPopup("##settings_skel");
                PushMenuPopupStyle();
                if (ImGui::BeginPopup("##settings_skel")) {
                    ImGui::TextUnformatted("Skeleton Settings");
                    ImGui::Spacing();
                    ImGui::ColorEdit4("Skeleton Color", (float*)&g.ESP_SkeletonColor.Value, ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_NoInputs);
                    ImGui::Separator();
                    ImGui::Text("Line Width / Thickness");
                    ImGui::SetNextItemWidth(150.f);
                    ImGui::SliderFloat("##skel_thick", &g.ESP_SkeletonThickness, 0.5f, 4.0f, "%.1f px");
                    ImGui::Separator();
                    ImGui::Checkbox("LOD Optimization (200m+)", &g.ESP_SkeletonLOD);
                    ImGui::EndPopup();
                    bd = true;
                }
                PopMenuPopupStyle();
            }
            {
                ImRect r = nxt();
                if (FeatureRow(d, "vis_hp", "Health bar", &g.ESP_HealthBar, &g.ESP_HealthColor.Value, r, bd, true))
                    ImGui::OpenPopup("##settings_hp");
                PushMenuPopupStyle();
                if (ImGui::BeginPopup("##settings_hp")) {
                    ImGui::TextUnformatted("Health Bar Settings");
                    ImGui::Spacing();
                    ImGui::Checkbox("Dynamic Low HP Color", &g.ESP_HealthDynamicColor);
                    ImGui::EndPopup();
                    bd = true;
                }
                PopMenuPopupStyle();
            }
            widgets::combo_row("pos_hp", "Position", &g.ESP_HealthBarPos, positions, 4, nxt(), bd);
            FeatureRow(d, "vis_armor", "Armor bar", &g.ESP_ArmorBar, &g.ESP_ArmorColor.Value, nxt(), bd);
            widgets::combo_row("pos_armor", "Position", &g.ESP_ArmorBarPos, positions, 4, nxt(), bd);
            {
                ImRect r = nxt();
                if (FeatureRow(d, "vis_wep", "Weapon", &g.ESP_Weapon, &g.ESP_WeaponColor.Value, r, bd, true))
                    ImGui::OpenPopup("##settings_wep");
                DrawWeaponColorPopup("##settings_wep", g_wepCustomColors, &g.ESP_WeaponColor, "Weapon Colors", bd);
            }
            widgets::combo_row("pos_wep", "Position", &g.ESP_WeaponPos, positions, 4, nxt(), bd);
            {
                ImRect r = nxt();
                if (FeatureRow(d, "vis_wep_ico", "Weapon Ico", &g.ESP_WeaponIcon, &g.ESP_WeaponIconColor.Value, r, bd, true))
                    ImGui::OpenPopup("##settings_wep_ico");
                DrawWeaponColorPopup("##settings_wep_ico", g_wepIconCustomColors, &g.ESP_WeaponIconColor, "Weapon Icon Colors", bd);
            }
            widgets::combo_row("pos_wep_ico", "Position", &g.ESP_WeaponIconPos, positions, 4, nxt(), bd);
            widgets::slider_row("vis_wep_ico_sz", "Icon size", &g.ESP_WeaponIconSize, 10.f, 45.f, nxt(), bd);
            {
                ImRect r = nxt();
                if (FeatureRow(d, "vis_dist", "Distance", &g.ESP_Distance, &g.ESP_DistanceColor.Value, r, bd, true))
                    ImGui::OpenPopup("##settings_dist");
                PushMenuPopupStyle();
                if (ImGui::BeginPopup("##settings_dist")) {
                    ImGui::TextUnformatted("Distance Order");
                    ImGui::Spacing();
                    if (ImGui::Selectable("Distance above Weapon", g.ESP_TextOrder == 0)) g.ESP_TextOrder = 0;
                    if (ImGui::Selectable("Weapon above Distance", g.ESP_TextOrder == 1)) g.ESP_TextOrder = 1;
                    ImGui::EndPopup();
                    bd = true;
                }
                PopMenuPopupStyle();
            }
            widgets::combo_row("pos_dist", "Position", &g.ESP_DistancePos, positions, 4, nxt(), bd);
            });

        const ImVec2 rp = { contentPos.x + lw + ui_scale::s(layout::column_gap), contentPos.y };
        settings_panel::draw_header(dl, rp, "Preview");
        const float hdrH = settings_panel::header_block_h("Preview");
        const float leftBottom = contentPos.y + settings_panel::panel_block_h("ESP", esp_rows);
        const float prevH = ui_scale::s(240.f);
        const ImRect prevBox({ rp.x, rp.y + hdrH }, { rp.x + rw, rp.y + hdrH + prevH });
        dl->AddRectFilled(prevBox.Min, prevBox.Max, ImGui::GetColorU32(colors::box), ui_scale::s(layout::box_round));
        DrawESPPreview(dl, prevBox, drag);

        float distY = prevBox.Max.y + ui_scale::s(8.f);
        DrawPanel(dl, { rp.x, distY }, rw, "Render distance", 1, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int rows) {
            int i = 0;
            auto nxt = [&]() { return settings_panel::row_rect(box, i++); };
            widgets::slider_row("vis_render_dist", "Render distance", &g.ESP_RenderDistance, 10.f, 1000.f, nxt(), bd);
            });

        float totalRightBot = distY + settings_panel::panel_block_h("Render distance", 1);
        settings_panel::finalize_scroll(ImMax(leftBottom, totalRightBot));
        break;
    }

    case 1: { // ARROWS ESP TAB
        const int arr_rows = 5;
        DrawPanel(dl, contentPos, fullW, "Arrows", arr_rows, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int rows) {
            int i = 0;
            auto nxt = [&]() {
                auto r = settings_panel::row_rect(box, i);
                if (i + 1 < rows) settings_panel::draw_separator(d, r);
                ++i;
                return r;
                };
            {
                ImRect r = nxt();
                if (FeatureRow(d, "vis_arr", "Enable Arrows", &g.ESP_Arrows, &g.ESP_ArrowColor.Value, r, bd, true))
                    ImGui::OpenPopup("##settings_arr");
                DrawWeaponColorPopup("##settings_arr", g_arrowCustomColors, &g.ESP_ArrowColor, "Arrow colors", bd);
            }
            widgets::checkbox_row("arr_wep_ico", "Weapon Icon", &g.ESP_ArrowWeaponIcon, nxt(), bd);
            widgets::slider_row("arr_wep_ico_sz", "Icon size", &g.ESP_ArrowWeaponIconSize, 10.f, 30.f, nxt(), bd);
            widgets::slider_row("arr_fov", "Arrow FOV", &g.ESP_ArrowFOV, 50.f, 500.f, nxt(), bd);
            widgets::slider_row("arr_sz", "Arrow size", &g.ESP_ArrowSize, 5.f, 30.f, nxt(), bd);
            });

        float leftBottom = contentPos.y + settings_panel::panel_block_h("Arrows", arr_rows);
        settings_panel::finalize_scroll(leftBottom);
        break;
    }

    case 2: { // FRIENDS ESP
        static const char* positions[] = { "Left", "Right", "Bottom", "Top" };
        const int friend_rows = 14;
        DrawPanel(dl, contentPos, lw, "Friends ESP", friend_rows, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int rows) {
            int i = 0;
            auto nxt = [&]() {
                auto r = settings_panel::row_rect(box, i);
                if (i + 1 < rows) settings_panel::draw_separator(d, r);
                ++i;
                return r;
                };
            widgets::checkbox_row("fesp_enable", "Enable Friends ESP", &g.FriendESP_Enabled, nxt(), bd);
            {
                ImRect r = nxt();
                if (FeatureRow(d, "fesp_box", "Box", &g.FriendESP_Box, &g.FriendESP_BoxColor.Value, r, bd, true))
                    ImGui::OpenPopup("##fsettings_box");
                PushMenuPopupStyle();
                if (ImGui::BeginPopup("##fsettings_box")) {
                    ImGui::TextUnformatted("Box type");
                    ImGui::Spacing();
                    if (ImGui::Selectable("Corner", g.FriendESP_BoxStyle == 0))
                        g.FriendESP_BoxStyle = 0;
                    if (ImGui::Selectable("Default", g.FriendESP_BoxStyle == 1))
                        g.FriendESP_BoxStyle = 1;
                    ImGui::EndPopup();
                    bd = true;
                }
                PopMenuPopupStyle();
            }
            FeatureRow(d, "fesp_skel", "Skeleton", &g.FriendESP_Skeleton, &g.FriendESP_SkeletonColor.Value, nxt(), bd);
            {
                ImRect r = nxt();
                if (FeatureRow(d, "fesp_hp", "Health bar", &g.FriendESP_HealthBar, &g.FriendESP_HealthColor.Value, r, bd, true))
                    ImGui::OpenPopup("##fsettings_hp");
                PushMenuPopupStyle();
                if (ImGui::BeginPopup("##fsettings_hp")) {
                    ImGui::TextUnformatted("Health Bar Settings");
                    ImGui::Spacing();
                    ImGui::Checkbox("Low HP Color Change", &g.FriendESP_HealthDynamicColor);
                    ImGui::EndPopup();
                    bd = true;
                }
                PopMenuPopupStyle();
            }
            widgets::combo_row("pos_fhp", "Position", &g.FriendESP_HealthBarPos, positions, 4, nxt(), bd);
            FeatureRow(d, "fesp_armor", "Armor bar", &g.FriendESP_ArmorBar, &g.FriendESP_ArmorColor.Value, nxt(), bd);
            widgets::combo_row("pos_farmor", "Position", &g.FriendESP_ArmorBarPos, positions, 4, nxt(), bd);
            FeatureRow(d, "fesp_wep", "Weapon", &g.FriendESP_Weapon, &g.FriendESP_WeaponColor.Value, nxt(), bd);
            widgets::combo_row("pos_fwep", "Position", &g.FriendESP_WeaponPos, positions, 4, nxt(), bd);
            FeatureRow(d, "fesp_wep_ico", "Weapon Ico", &g.FriendESP_WeaponIcon, &g.FriendESP_WeaponIconColor.Value, nxt(), bd);
            widgets::combo_row("pos_fwep_ico", "Position", &g.FriendESP_WeaponIconPos, positions, 4, nxt(), bd);
            FeatureRow(d, "fesp_dist", "Distance", &g.FriendESP_Distance, &g.FriendESP_DistanceColor.Value, nxt(), bd);
            widgets::combo_row("pos_fdist", "Position", &g.FriendESP_DistancePos, positions, 4, nxt(), bd);
            FeatureRow(d, "fesp_line", "Line", &g.FriendESP_Line, &g.FriendESP_LineColor.Value, nxt(), bd);
            });

        const ImVec2 rp = { contentPos.x + lw + ui_scale::s(layout::column_gap), contentPos.y };
        settings_panel::draw_header(dl, rp, "Preview");
        const float hdrH = settings_panel::header_block_h("Preview");
        const float leftBottom = contentPos.y + settings_panel::panel_block_h("Friends ESP", friend_rows);
        const float prevH = ImMax(ui_scale::s(280.f), leftBottom - contentPos.y - hdrH);
        const ImRect prevBox({ rp.x, rp.y + hdrH }, { rp.x + rw, rp.y + hdrH + prevH });
        dl->AddRectFilled(prevBox.Min, prevBox.Max, ImGui::GetColorU32(colors::box), ui_scale::s(layout::box_round));
        DrawFriendPreview(dl, prevBox, drag);
        settings_panel::finalize_scroll(ImMax(leftBottom, prevBox.Max.y));
        break;
    }
    }
}

// РІвЂќР‚РІвЂќР‚РІвЂќР‚ PAGE: TRIGGER РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚
// в”Ђв”Ђв”Ђ PAGE: COMBAT (VECTOR AIM, SILENT AIM & TRIGGERBOT) в”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђ
static void DrawPageTrigger(bool& drag) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 cp = settings_panel::content_origin();
    const float lw = settings_panel::column_left_width();
    const float rw = settings_panel::column_right_width();
    static const char* key_modes[] = { "Hold", "Toggle" };
    static const char* aim_bones[] = { "Nearest", "Head", "Neck", "Chest", "Pelvis", "Left Hand", "Right Hand", "Left Ankle", "Right Ankle", "Left Foot", "Right Foot" };

    // 1. Vector Aim Panel (Left Column)
    DrawPanel(dl, cp, lw, "Vector Aim", 10, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int nrows) {
        int i = 0;
        auto nxt = [&]() {
            auto r = settings_panel::row_rect(box, i);
            if (i + 1 < nrows) settings_panel::draw_separator(d, r);
            ++i; return r;
        };
        widgets::checkbox_row("vaim_enable", "Enable Vector Aim", &g.VectorAim, nxt(), bd);
        widgets::keybind_row("vaim_key", "Vector key", &g.VectorKey, nxt(), bd);
        widgets::combo_row("vaim_mode", "Key mode", &g.VectorKeyMode, key_modes, 2, nxt(), bd);
        widgets::combo_row("vaim_bone", "Target bone", &g.VectorBone, aim_bones, 11, nxt(), bd);
        widgets::slider_row("vaim_fov", "FOV Radius", &g.VectorFOV, 10.f, 400.f, nxt(), bd);
        widgets::slider_row("vaim_smooth", "Smoothing", &g.VectorSmooth, 1.f, 6.f, nxt(), bd);
        FeatureRow(d, "vaim_draw_fov", "Draw FOV Circle", &g.VectorDrawFOV, &g.VectorFOVColor.Value, nxt(), bd);
        widgets::slider_row("vaim_dist", "Max distance", &g.VectorMaxDist, 10.f, 500.f, nxt(), bd);
        widgets::checkbox_row("vaim_vis", "Visible Only", &g.VectorVisibleOnly, nxt(), bd);
        widgets::checkbox_row("vaim_dead", "Ignore Dead", &g.VectorIgnoreDead, nxt(), bd);
    });

    // 2. Right Column (Silent Aim + Triggerbot)
    const ImVec2 rp = { cp.x + lw + ui_scale::s(layout::column_gap), cp.y };

    // Silent Aim Panel
    float sAimH = settings_panel::panel_block_h("Silent Aim", 10);
    DrawPanel(dl, rp, rw, "Silent Aim", 10, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int nrows) {
        int i = 0;
        auto nxt = [&]() {
            auto r = settings_panel::row_rect(box, i);
            if (i + 1 < nrows) settings_panel::draw_separator(d, r);
            ++i; return r;
        };
        {
            ImRect r = nxt();
            widgets::checkbox_row("saim_enable", "Enable Silent Aim", &g.SilentAim, r, bd);
            ImFont* font = fonts::inter(13.f); if (!font) font = ImGui::GetFont();
            float fs = fonts::size(font);
            ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.f, "Enable Silent Aim");
            float iconX = r.Min.x + ui_scale::s(layout::box_pad_x) + ts.x + ui_scale::s(12.f);
            DrawDetectWarning(d, { iconX, r.GetCenter().y }, bd, "don't work");
        }
        widgets::keybind_row("saim_key", "Silent key", &g.SilentKey, nxt(), bd);
        widgets::combo_row("saim_mode", "Key mode", &g.SilentKeyMode, key_modes, 2, nxt(), bd);
        widgets::combo_row("saim_bone", "Target bone", &g.SilentBone, aim_bones, 11, nxt(), bd);
        widgets::slider_row("saim_fov", "FOV Radius", &g.SilentFOV, 10.f, 400.f, nxt(), bd);
        FeatureRow(d, "saim_draw_fov", "Draw FOV Circle", &g.SilentDrawFOV, &g.SilentFOVColor.Value, nxt(), bd);
        widgets::slider_row("saim_dist", "Max distance", &g.SilentMaxDist, 10.f, 500.f, nxt(), bd);
        widgets::checkbox_row("saim_wallshot", "Enable Wallshot (No Collision)", &g.SilentWallshot, nxt(), bd);
        widgets::checkbox_row("saim_vis", "Visible Only", &g.SilentVisibleOnly, nxt(), bd);
        widgets::checkbox_row("saim_dead", "Ignore Dead", &g.SilentIgnoreDead, nxt(), bd);
    });

    // Triggerbot Panel below Silent Aim
    const ImVec2 trgPos = { rp.x, rp.y + sAimH + ui_scale::s(15.f) };
    DrawPanel(dl, trgPos, rw, "Triggerbot", 5, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int nrows) {
        int i = 0;
        auto nxt = [&]() {
            auto r = settings_panel::row_rect(box, i);
            if (i + 1 < nrows) settings_panel::draw_separator(d, r);
            ++i; return r;
        };
        widgets::checkbox_row("trg_enable", "Enable Triggerbot", &g.Triggerbot, nxt(), bd);
        widgets::keybind_row("trg_key", "Trigger key", &g.TriggerKey, nxt(), bd);
        widgets::combo_row("trg_mode", "Key mode", &g.TriggerKeyMode, key_modes, 2, nxt(), bd);
        widgets::slider_row("trg_delay", "Shot delay", &g.TriggerDelay, 10.f, 500.f, nxt(), bd);
        widgets::checkbox_row("trg_ignore_npc", "Ignore NPC", &g.TriggerIgnoreNPC, nxt(), bd);
    });

    float leftH = settings_panel::panel_block_h("Vector Aim", 10);
    float rightH = sAimH + ui_scale::s(15.f) + settings_panel::panel_block_h("Triggerbot", 5);
    settings_panel::finalize_scroll(cp.y + ImMax(leftH, rightH));
}

// в”Ђв”Ђв”Ђ PAGE: FRIENDS в”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђ
static void DrawPageFriends(bool& drag) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 cp = settings_panel::content_origin();
    const float lw = settings_panel::column_left_width();
    const float rw = settings_panel::column_right_width();
    DrawPanel(dl, cp, lw, "Manage", 6, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int nrows) {
        int i = 0;
        auto nxt = [&]() {
            auto r = settings_panel::row_rect(box, i);
            if (i + 1 < nrows) settings_panel::draw_separator(d, r);
            ++i; return r;
            };
        widgets::slider_row("fr_radius", "Radius", &g.FriendRadius, 1.f, 200.f, nxt(), bd);
        widgets::slider_row("fr_maxd", "Max distance", &g.FriendMaxDist, 5.f, 500.f, nxt(), bd);
        auto action = [&](const char* id, const char* lab, auto fn, bool danger = false) {
            ImRect r = nxt();
            ImGuiID iid = ImGui::GetID(id);
            ImGui::ItemAdd(r, iid);
            bool hov = false, held = false;
            bool pressed = ImGui::ButtonBehavior(r, iid, &hov, &held);
            if (hov || held) bd = true;
            ImVec4 ac = danger ? colors::danger : colors::accent;
            if (hov)
                d->AddRectFilled(r.Min, r.Max, ImGui::GetColorU32(ImVec4(ac.x, ac.y, ac.z, 0.18f)), ui_scale::s(6.f));
            ImFont* f = fonts::inter(13.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, lab);
            d->AddText(f, fs, { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - ts.y * 0.5f },
                ImGui::GetColorU32(hov ? ac : colors::text), lab);
            if (pressed && five) fn();
            };
        action("##fr_addall", "Add All in Radius", [] { five->AddNearbyFriends(); });
        action("##fr_addnear", "Add Nearest", [] { five->AddNearestFriend(); });
        action("##fr_rmall", "Remove All", [] { five->ClearFriends(); }, true);
        {
            ImRect r = nxt();
            ImFont* f = fonts::inter(12.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            char buf[64];
            snprintf(buf, sizeof(buf), "Friends: %d", (int)g.Friends.size());
            d->AddText(f, fs, { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - fs * 0.5f },
                ImGui::GetColorU32(colors::text_muted), buf);
        }
        });
    const ImVec2 rp = { cp.x + lw + ui_scale::s(layout::column_gap), cp.y };
    char hdr[64];
    snprintf(hdr, sizeof(hdr), "Friend List (%d)", (int)g.Friends.size());
    settings_panel::draw_header(dl, rp, hdr);
    const float listH = ui_scale::s(280.f);
    const ImVec2 boxPos = { rp.x, rp.y + settings_panel::header_block_h(hdr) };
    const ImRect listBox = settings_panel::draw_box(dl, boxPos, rw, 1);
    dl->AddRectFilled(boxPos, { boxPos.x + rw, boxPos.y + listH }, ImGui::GetColorU32(colors::box), ui_scale::s(layout::box_round));
    ImGui::SetCursorScreenPos({ boxPos.x + ui_scale::s(6.f), boxPos.y + ui_scale::s(6.f) });
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::BeginChild("##fr_list", { rw - ui_scale::s(12.f), listH - ui_scale::s(12.f) }, false, ImGuiWindowFlags_NoBackground);
    if (g.Friends.empty()) {
        ImFont* f = fonts::inter(13.f); if (!f) f = ImGui::GetFont();
        const char* empty = "List is empty";
        ImVec2 ts = f->CalcTextSizeA(fonts::size(f), FLT_MAX, 0.f, empty);
        ImGui::SetCursorPosX((ImGui::GetWindowWidth() - ts.x) * 0.5f);
        ImGui::SetCursorPosY(ui_scale::s(20.f));
        ImGui::TextColored(colors::text_muted, "%s", empty);
    }
    else {
        std::vector<uintptr_t> ids(g.Friends.begin(), g.Friends.end());
        for (uintptr_t id : ids) {
            char lab[48];
            snprintf(lab, sizeof(lab), "0x%llX", (unsigned long long)id);
            ImGui::PushID((void*)id);
            ImGui::TextUnformatted(lab);
            ImGui::SameLine(ImGui::GetWindowWidth() - ui_scale::s(70.f));
            if (ImGui::SmallButton("Remove")) {
                if (five) five->RemoveFriend(id);
            }
            ImGui::PopID();
            ImGui::Separator();
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
    float leftH = settings_panel::panel_block_h("Manage", 6);
    float rightH = settings_panel::header_block_h(hdr) + listH;
    settings_panel::finalize_scroll(cp.y + ImMax(leftH, rightH));
}

// PAGE: MISC
static void DrawPageMisc(bool& drag) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 cp = settings_panel::content_origin();
    const float fullW = settings_panel::column_left_width() + settings_panel::column_right_width() + ui_scale::s(layout::column_gap);
    DrawPanel(dl, cp, fullW, "Misc", 13, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int nrows) {
        int i = 0;
        auto nxt = [&]() {
            auto r = settings_panel::row_rect(box, i);
            if (i + 1 < nrows) settings_panel::draw_separator(d, r);
            ++i; return r;
            };
        {
            ImRect r = nxt();
            widgets::checkbox_row("misc_godmode", "Godmode", &g.Godmode, r, bd);
            ImFont* font = fonts::inter(13.f); if (!font) font = ImGui::GetFont();
            float fs = fonts::size(font);
            ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.f, "Godmode");
            float iconX = r.Min.x + ui_scale::s(layout::box_pad_x) + ts.x + ui_scale::s(12.f);
            DrawDetectWarning(d, { iconX, r.GetCenter().y }, bd, "Detect");
        }
        {
            ImRect r = nxt();
            widgets::slider_row("misc_give_hp_val", "Give hp", &g.GiveHealthAmount, 1.f, 100.f, r, bd);
            ImFont* font = fonts::inter(13.f); if (!font) font = ImGui::GetFont();
            float fs = fonts::size(font);
            ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.f, "Give hp");
            float iconX = r.Min.x + ui_scale::s(layout::box_pad_x) + ts.x + ui_scale::s(12.f);
            DrawDetectWarning(d, { iconX, r.GetCenter().y }, bd, "Detect");
        }

        {
            ImRect r = nxt();
            ImGuiID iid = ImGui::GetID("##give_hp_btn");
            ImGui::ItemAdd(r, iid);
            bool hov = false, held = false;
            bool pressed = ImGui::ButtonBehavior(r, iid, &hov, &held);
            if (hov || held) bd = true;
            if (hov) d->AddRectFilled(r.Min, r.Max, ImGui::GetColorU32(ImVec4(colors::accent.x, colors::accent.y, colors::accent.z, 0.15f)), ui_scale::s(6.f));
            ImFont* f = fonts::inter(13.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* lab = "Give";
            ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, lab);
            d->AddText(f, fs, { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - ts.y * 0.5f },
                ImGui::GetColorU32(hov ? colors::accent : colors::text), lab);
            float iconX = r.Min.x + ui_scale::s(layout::box_pad_x) + ts.x + ui_scale::s(12.f);
            DrawDetectWarning(d, { iconX, r.GetCenter().y }, bd, "Detect");
            if (pressed && five) five->GiveHealth(g.GiveHealthAmount);
        }

        {
            ImRect r = nxt();
            widgets::checkbox_row("misc_noclip", "Noclip (Fly)", &g.Noclip, r, bd);
            ImFont* font = fonts::inter(13.f); if (!font) font = ImGui::GetFont();
            float fs = fonts::size(font);
            ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.f, "Noclip (Fly)");
            float iconX = r.Min.x + ui_scale::s(layout::box_pad_x) + ts.x + ui_scale::s(12.f);
            DrawDetectWarning(d, { iconX, r.GetCenter().y }, bd, "Detect");
        }
        widgets::keybind_row("misc_noclip_key", "Noclip Key", &g.NoclipKey, nxt(), bd);
        widgets::slider_row("misc_noclip_speed", "Noclip Speed", &g.NoclipSpeed, 0.1f, 1.0f, nxt(), bd);

        widgets::checkbox_row("misc_antiafk", "Anti-AFK", &g.AntiAFK, nxt(), bd);
        FeatureRow(d, "misc_players", "Players nearby", &g.PlayerCount, &g.PlayerCountColor.Value, nxt(), bd);
        widgets::checkbox_row("misc_keybinds", "Keybinds list", &g.ShowKeybinds, nxt(), bd);

        // No Recoil with red triangle warning
        {
            ImRect r = nxt();
            widgets::checkbox_row("nr_enable", "No Recoil", &g.NoRecoil, r, bd);
            ImFont* font = fonts::inter(13.f); if (!font) font = ImGui::GetFont();
            float fs = fonts::size(font);
            ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.f, "No Recoil");
            float iconX = r.Min.x + ui_scale::s(layout::box_pad_x) + ts.x + ui_scale::s(12.f);
            DrawDetectWarning(d, { iconX, r.GetCenter().y }, bd);
        }

        // No Spread with red triangle warning
        {
            ImRect r = nxt();
            widgets::checkbox_row("ns_enable", "No Spread", &g.NoSpread, r, bd);
            ImFont* font = fonts::inter(13.f); if (!font) font = ImGui::GetFont();
            float fs = fonts::size(font);
            ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.f, "No Spread");
            float iconX = r.Min.x + ui_scale::s(layout::box_pad_x) + ts.x + ui_scale::s(12.f);
            DrawDetectWarning(d, { iconX, r.GetCenter().y }, bd);
        }

        // No Reload (Instant Reload Speed)
        {
            ImRect r = nxt();
            widgets::checkbox_row("nrld_enable", "No Reload", &g.NoReload, r, bd);
            ImFont* font = fonts::inter(13.f); if (!font) font = ImGui::GetFont();
            float fs = fonts::size(font);
            ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.f, "No Reload");
            float iconX = r.Min.x + ui_scale::s(layout::box_pad_x) + ts.x + ui_scale::s(12.f);
            DrawDetectWarning(d, { iconX, r.GetCenter().y }, bd);
        }

        // Damager (Full-Auto Rapid Fire)
        {
            ImRect r = nxt();
            widgets::checkbox_row("damager_enable", "Damager", &g.Damager, r, bd);
            ImFont* font = fonts::inter(13.f); if (!font) font = ImGui::GetFont();
            float fs = fonts::size(font);
            ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.f, "Damager");
            float iconX = r.Min.x + ui_scale::s(layout::box_pad_x) + ts.x + ui_scale::s(12.f);
            DrawDetectWarning(d, { iconX, r.GetCenter().y }, bd);
        }
        if (g.Damager) {
            widgets::slider_row("damager_delay", "Shot Delay", &g.DamagerDelay, 15.f, 100.f, nxt(), bd);
        }

        {
            ImRect r = nxt();
            ImGuiID iid = ImGui::GetID("##suicide_btn");
            ImGui::ItemAdd(r, iid);
            bool hov = false, held = false;
            bool pressed = ImGui::ButtonBehavior(r, iid, &hov, &held);
            if (hov || held) bd = true;
            if (hov) d->AddRectFilled(r.Min, r.Max, ImGui::GetColorU32(ImVec4(colors::danger.x, colors::danger.y, colors::danger.z, 0.15f)), ui_scale::s(6.f));
            ImFont* f = fonts::inter(13.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* lab = "Suicide";
            ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, lab);
            d->AddText(f, fs, { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - ts.y * 0.5f },
                ImGui::GetColorU32(hov ? colors::danger : colors::text), lab);
            float iconX = r.Min.x + ui_scale::s(layout::box_pad_x) + ts.x + ui_scale::s(12.f);
            DrawDetectWarning(d, { iconX, r.GetCenter().y }, bd);
            if (pressed && five) five->Suicide();
        }
        widgets::keybind_row("misc_suicide_key", "Suicide key", &g.SuicideKey, nxt(), bd);
        });
    settings_panel::finalize_scroll(cp.y + settings_panel::panel_block_h("Misc", 13));
}

// РІвЂќР‚РІвЂќР‚РІвЂќР‚ PAGE: SETTINGS РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚
static void DrawPageSettings(bool& drag) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 cp = settings_panel::content_origin();
    const float fullW = settings_panel::column_left_width() + settings_panel::column_right_width() + ui_scale::s(layout::column_gap);

    DrawPanel(dl, cp, fullW, "Settings", 5, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int nrows) {
        int i = 0;
        auto nxt = [&]() {
            auto r = settings_panel::row_rect(box, i);
            if (i + 1 < nrows) settings_panel::draw_separator(d, r);
            ++i; return r;
            };
        widgets::keybind_row("set_menu", "Menu key", &g.MenuKey, nxt(), bd);
        widgets::keybind_row("set_unload", "Unload key", &g.UnloadKey, nxt(), bd);
        widgets::checkbox_row("set_stream", "StreamProof", &g.StreamProof, nxt(), bd);
        {
            ImRect r = nxt();
            ImGuiID iid = ImGui::GetID("##unload_btn_set");
            ImGui::ItemAdd(r, iid);
            bool hov = false, held = false;
            bool pressed = ImGui::ButtonBehavior(r, iid, &hov, &held);
            if (hov || held) bd = true;
            if (hov) d->AddRectFilled(r.Min, r.Max, ImGui::GetColorU32(ImVec4(colors::accent.x, colors::accent.y, colors::accent.z, 0.18f)), ui_scale::s(6.f));
            ImFont* f = fonts::inter(13.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* lab = "Unload cheat";
            ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, lab);
            d->AddText(f, fs, { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - ts.y * 0.5f },
                ImGui::GetColorU32(hov ? colors::accent : colors::text), lab);
            if (pressed) {
                g.ShowMenu = false;
                g.Run = false;
            }
        }
        {
            ImRect r = nxt();
            ImGuiID iid = ImGui::GetID("##clean_set");
            ImGui::ItemAdd(r, iid);
            bool hov = false, held = false;
            bool pressed = ImGui::ButtonBehavior(r, iid, &hov, &held);
            if (hov || held) bd = true;
            if (hov) d->AddRectFilled(r.Min, r.Max, ImGui::GetColorU32(ImVec4(colors::danger.x, colors::danger.y, colors::danger.z, 0.18f)), ui_scale::s(6.f));
            ImFont* f = fonts::inter(13.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* lab = "Clean cheat";
            ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, lab);
            d->AddText(f, fs, { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - ts.y * 0.5f },
                ImGui::GetColorU32(hov ? colors::danger : colors::text), lab);
            if (pressed && five) five->CleanAndExit();
        }
        });

    float y = cp.y + settings_panel::panel_block_h("Settings", 6) + ui_scale::s(8.f);

    static std::vector<std::string> cfg_list;
    static int current_cfg = -1;
    static char new_cfg_name[64] = "";
    static std::string selected_cfg = "";

    auto refreshConfigs = [&]() {
        cfg_list = configs->list();
        if (current_cfg >= (int)cfg_list.size()) {
            current_cfg = -1;
            selected_cfg = "";
        }
        };

    refreshConfigs();

    DrawPanel(dl, { cp.x, y }, fullW, "Configs", 5, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int nrows) {
        int i = 0;
        auto nxt = [&]() {
            auto r = settings_panel::row_rect(box, i);
            if (i + 1 < nrows) settings_panel::draw_separator(d, r);
            ++i; return r;
            };

        {
            ImRect r = nxt();
            float labelW = ui_scale::s(90.f);
            ImVec2 textPos = { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - ImGui::GetFontSize() * 0.5f };
            ImFont* f = fonts::inter(13.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* label = "New config:";
            ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, label);
            d->AddText(f, fs, textPos, ImGui::GetColorU32(colors::text), label);

            float inputX = r.Min.x + labelW + ui_scale::s(12.f);
            float inputW = r.Max.x - inputX - ui_scale::s(100.f);
            ImGui::SetCursorScreenPos({ inputX, r.Min.y + ui_scale::s(2.f) });
            ImGui::PushItemWidth(inputW);
            ImGui::InputText("##new_cfg_name", new_cfg_name, sizeof(new_cfg_name));
            ImGui::PopItemWidth();

            float btnX = r.Max.x - ui_scale::s(90.f);
            ImGui::SetCursorScreenPos({ btnX, r.Min.y + ui_scale::s(1.f) });
            if (ImGui::Button("Create", { ui_scale::s(80.f), ui_scale::s(24.f) })) {
                if (strlen(new_cfg_name) > 0) {
                    configs->savecfg(new_cfg_name);
                    refreshConfigs();
                    selected_cfg = new_cfg_name;
                    for (int idx = 0; idx < (int)cfg_list.size(); idx++) {
                        if (cfg_list[idx] == selected_cfg) {
                            current_cfg = idx;
                            break;
                        }
                    }
                    memset(new_cfg_name, 0, sizeof(new_cfg_name));
                }
            }
            bd = true;
        }

        {
            ImRect r = nxt();
            float labelW = ui_scale::s(90.f);
            ImVec2 textPos = { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - ImGui::GetFontSize() * 0.5f };
            ImFont* f = fonts::inter(13.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* label = "Load config:";
            ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, label);
            d->AddText(f, fs, textPos, ImGui::GetColorU32(colors::text), label);

            float comboX = r.Min.x + labelW + ui_scale::s(12.f);
            float comboW = r.Max.x - comboX - ui_scale::s(190.f);
            ImGui::SetCursorScreenPos({ comboX, r.Min.y + ui_scale::s(1.f) });
            ImGui::PushItemWidth(comboW);

            if (cfg_list.empty()) refreshConfigs();

            if (ImGui::BeginCombo("##cfg_list", current_cfg >= 0 ? cfg_list[current_cfg].c_str() : "Select...")) {
                for (int n = 0; n < (int)cfg_list.size(); n++) {
                    bool is_selected = (current_cfg == n);
                    if (ImGui::Selectable(cfg_list[n].c_str(), is_selected)) {
                        current_cfg = n;
                        selected_cfg = cfg_list[n];
                    }
                    if (is_selected) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
                bd = true;
            }
            ImGui::PopItemWidth();

            float btnY = r.Min.y + ui_scale::s(1.f);
            float btnW = ui_scale::s(55.f);
            float btnH = ui_scale::s(24.f);
            float x = r.Max.x - btnW * 3 - ui_scale::s(12.f);

            ImGui::SetCursorScreenPos({ x, btnY });
            if (ImGui::Button("Load", { btnW, btnH })) {
                if (!selected_cfg.empty()) {
                    configs->loadcfg(selected_cfg.c_str());
                }
            }
            bd = true;

            x += btnW + ui_scale::s(4.f);
            ImGui::SetCursorScreenPos({ x, btnY });
            if (ImGui::Button("Save", { btnW, btnH })) {
                if (!selected_cfg.empty()) {
                    configs->savecfg(selected_cfg.c_str());
                }
            }
            bd = true;

            x += btnW + ui_scale::s(4.f);
            ImGui::SetCursorScreenPos({ x, btnY });
            if (ImGui::Button("Del", { btnW, btnH })) {
                if (!selected_cfg.empty()) {
                    configs->deletecfg(selected_cfg.c_str());
                    refreshConfigs();
                    selected_cfg = "";
                    current_cfg = -1;
                }
            }
            bd = true;
        }

        {
            ImRect r = nxt();
            ImGuiID iid = ImGui::GetID("##refresh_cfg");
            ImGui::ItemAdd(r, iid);
            bool hov = false, held = false;
            bool pressed = ImGui::ButtonBehavior(r, iid, &hov, &held);
            if (hov || held) bd = true;
            if (hov) d->AddRectFilled(r.Min, r.Max, ImGui::GetColorU32(ImVec4(colors::accent.x, colors::accent.y, colors::accent.z, 0.15f)), ui_scale::s(6.f));
            ImFont* f = fonts::inter(13.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* lab = "Refresh config list";
            ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, lab);
            d->AddText(f, fs, { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - ts.y * 0.5f },
                ImGui::GetColorU32(hov ? colors::accent : colors::text), lab);
            if (pressed) refreshConfigs();
        }

        {
            ImRect r = nxt();
            ImFont* f = fonts::inter(12.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            char buf[128];
            if (!selected_cfg.empty()) {
                snprintf(buf, sizeof(buf), "Current config: %s", selected_cfg.c_str());
            }
            else {
                snprintf(buf, sizeof(buf), "Current config: none");
            }
            d->AddText(f, fs, { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - fs * 0.5f },
                ImGui::GetColorU32(colors::text_muted), buf);
        }
        });

    y += settings_panel::panel_block_h("Configs", 5);
    settings_panel::finalize_scroll(y);
}

static const char* KeyNameSafe(int vk) {
    if (vk <= 0) return "None";
    if (vk == VK_LBUTTON) return "M1";
    if (vk == VK_RBUTTON) return "M2";
    if (vk == VK_MBUTTON) return "M3";
    if (vk == VK_XBUTTON1) return "M4";
    if (vk == VK_XBUTTON2) return "M5";
    if (vk > 0 && vk < 256 && KeyNames[vk] && KeyNames[vk][0])
        return KeyNames[vk];
    return "?";
}

static void DrawKeybindList() {
    RustMenu::DrawKeybindsHUD();
}

static void DrawPlayerCountHUD() {
    if (!g.PlayerCount) return;
    const char* prefix = "Players around you: ";
    char buf[96];
    snprintf(buf, sizeof(buf), "%s%d", prefix, five ? five->countpeds : 0);
    ImFont* f = fonts::inter(14.f); if (!f) f = ImGui::GetFont();
    float fs = fonts::size(f);
    ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, buf);
    ImVec2 disp = ImGui::GetIO().DisplaySize;
    if (g.PlayerCountPosX < 0.f) {
        g.PlayerCountPosX = ui_scale::s(20.f);
        g.PlayerCountPosY = ui_scale::s(20.f);
    }
    static bool pcDrag = false;
    if (!pcDrag)
        ImGui::SetNextWindowPos({ g.PlayerCountPosX, g.PlayerCountPosY }, ImGuiCond_Always);
    ImGui::SetNextWindowSize({ ts.x + 12.f, ts.y + 8.f }, ImGuiCond_Always);
    ImGuiWindowFlags fl = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoSavedSettings;
    ImGui::Begin("##pc_hud", nullptr, fl);
    ImVec2 wp = ImGui::GetWindowPos();
    ImVec2 ws = ImGui::GetWindowSize();
    ImGui::SetCursorScreenPos(wp);
    ImGui::InvisibleButton("##pc_drag", ws);
    bool hovered = ImGui::IsItemHovered();
    if (hovered && ImGui::IsMouseClicked(0)) {
        pcDrag = true;
        g_KeybindDragging = true;
    }
    if (pcDrag) {
        if (ImGui::IsMouseDown(0)) {
            g.PlayerCountPosX += ImGui::GetIO().MouseDelta.x;
            g.PlayerCountPosY += ImGui::GetIO().MouseDelta.y;
            g.PlayerCountPosX = ImClamp(g.PlayerCountPosX, 0.f, disp.x - ts.x);
            g.PlayerCountPosY = ImClamp(g.PlayerCountPosY, 0.f, disp.y - ts.y);
        }
        else {
            pcDrag = false;
            g_KeybindDragging = false;
        }
    }
    ImGui::GetWindowDrawList()->AddText(f, fs, { g.PlayerCountPosX, g.PlayerCountPosY },
        (ImU32)g.PlayerCountColor, buf);
    ImGui::End();
}



// РІвЂќР‚РІвЂќР‚РІвЂќР‚ PAGE: SCRIPT РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚
static void DrawPageScript(bool& drag) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 cp = settings_panel::content_origin();
    const float lw = settings_panel::column_left_width();
    const float rw = settings_panel::column_right_width();

    // Left Column: Heavy Detect
    DrawPanel(dl, cp, lw, "Heavy Detect (Sniper Alert)", 3, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int nrows) {
        int i = 0;
        auto nxt = [&]() {
            auto r = settings_panel::row_rect(box, i);
            if (i + 1 < nrows) settings_panel::draw_separator(d, r);
            ++i; return r;
        };

        widgets::checkbox_row("hd_enable", "Heavy Detect", &g.HeavyDetect, nxt(), bd);

        // Button Load
        {
            ImRect r = nxt();
            ImGuiID iid = ImGui::GetID("hd_load_btn");
            ImGui::ItemAdd(r, iid);
            bool hov = false, held = false;
            bool pressed = ImGui::ButtonBehavior(r, iid, &hov, &held);
            if (hov || held) bd = true;
            if (pressed) {
                g.HeavyDetect = true;
                g.HeavyDetectLoaded = true;
                g.HeavyDetectLoadTime = ImGui::GetTime();
            }
            ImU32 btnBg = hov ? IM_COL32(230, 201, 218, 240) : IM_COL32(215, 185, 202, 200);
            d->AddRectFilled(r.Min, r.Max, btnBg, ui_scale::s(6.f));
            ImFont* f = fonts::inter(13.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* label = g.HeavyDetectLoaded ? "Reload Script" : "Load";
            ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, label);
            d->AddText(f, fs, { r.GetCenter().x - ts.x * 0.5f, r.GetCenter().y - ts.y * 0.5f }, IM_COL32(18, 14, 20, 255), label);
        }

        // Status row
        {
            ImRect r = nxt();
            ImFont* f = fonts::inter(12.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* st = g.HeavyDetectLoaded ? "Status: Loaded & Active" : "Status: Not Loaded";
            ImU32 stCol = g.HeavyDetectLoaded ? IM_COL32(60, 220, 110, 255) : IM_COL32(170, 170, 180, 200);
            d->AddText(f, fs, { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - fs * 0.5f }, stCol, st);
        }
    });

    // Right Column: C++ Script Executor / Custom Script Manager
    const ImVec2 rp = { cp.x + lw + ui_scale::s(layout::column_gap), cp.y };
    const int scriptRows = ImMax(4, (int)g.UserScripts.size() + 1);

    DrawPanel(dl, rp, rw, "C++ Script Executor", scriptRows, drag, [&](ImDrawList* d, const ImRect& box, bool& bd, int nrows) {
        int i = 0;
        auto nxt = [&]() {
            auto r = settings_panel::row_rect(box, i);
            if (i + 1 < nrows) settings_panel::draw_separator(d, r);
            ++i; return r;
        };

        // Header Row: + Add Script Button
        {
            ImRect r = nxt();
            ImFont* f = fonts::inter(13.f, true); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* label = "Custom C++ Scripts";
            d->AddText(f, fs, { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - fs * 0.5f }, ImGui::GetColorU32(colors::text), label);

            // "+" Button
            float btnW = ui_scale::s(26.f);
            float btnH = ui_scale::s(22.f);
            ImVec2 btnPos = { r.Max.x - btnW - ui_scale::s(8.f), r.GetCenter().y - btnH * 0.5f };
            ImRect btnRect(btnPos, { btnPos.x + btnW, btnPos.y + btnH });

            ImGuiID addId = ImGui::GetID("##add_cpp_script_btn");
            ImGui::ItemAdd(btnRect, addId);
            bool hov = false, held = false;
            bool clicked = ImGui::ButtonBehavior(btnRect, addId, &hov, &held);
            if (hov || held) bd = true;
            ImU32 addBg = hov ? ImGui::GetColorU32(colors::accent) : IM_COL32(40, 45, 55, 220);
            d->AddRectFilled(btnRect.Min, btnRect.Max, addBg, ui_scale::s(4.f));
            d->AddText(f, fs, { btnRect.GetCenter().x - f->CalcTextSizeA(fs, FLT_MAX, 0.f, "+").x * 0.5f, btnRect.GetCenter().y - fs * 0.5f }, IM_COL32(255, 255, 255, 255), "+");

            if (clicked) {
                ImGui::OpenPopup("##create_cpp_script_popup");
            }
        }

        // Popup Modal to Create New C++ Script
        PushMenuPopupStyle();
        if (ImGui::BeginPopup("##create_cpp_script_popup")) {
            ImGui::TextUnformatted("Create Custom C++ Script");
            ImGui::Separator();
            ImGui::Spacing();

            static char s_name[64] = "";
            static char s_code[512] = "// C++ memory snippet / custom action\n";
            static int s_key = 0;

            ImGui::Text("Script Name:");
            ImGui::PushItemWidth(240.f);
            ImGui::InputText("##s_name_input", s_name, sizeof(s_name));
            ImGui::PopItemWidth();

            ImGui::Text("C++ Code / Action:");
            ImGui::InputTextMultiline("##s_code_input", s_code, sizeof(s_code), ImVec2(280.f, 90.f));

            ImGui::Spacing();
            if (ImGui::Button("Add Script", ImVec2(130.f, 26.f))) {
                if (strlen(s_name) > 0) {
                    g.UserScripts.push_back({ s_name, s_code, true, s_key });
                    s_name[0] = '\0';
                    s_code[0] = '\0';
                }
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(100.f, 26.f))) {
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
            bd = true;
        }
        PopMenuPopupStyle();

        // Render User Scripts List
        if (g.UserScripts.empty()) {
            ImRect r = nxt();
            ImFont* f = fonts::inter(12.f); if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* emptyMsg = "No scripts. Click [+] to add C++ script!";
            d->AddText(f, fs, { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - fs * 0.5f }, ImGui::GetColorU32(colors::text_muted), emptyMsg);
        }
        else {
            for (size_t idx = 0; idx < g.UserScripts.size(); ++idx) {
                ImRect r = nxt();
                auto& script = g.UserScripts[idx];
                
                // Reserve space on the right for Gear icon and Delete button
                const float gearW = ui_scale::s(22.f);
                const float delBtnW = ui_scale::s(52.f);
                const float rightReserved = gearW + delBtnW + ui_scale::s(16.f);

                ImRect checkRect = r;
                checkRect.Max.x -= rightReserved;
                
                char cid[32];
                snprintf(cid, sizeof(cid), "uscript_%d", (int)idx);
                widgets::checkbox_row(cid, script.name.c_str(), &script.enabled, checkRect, bd);

                float currX = r.Max.x - ui_scale::s(6.f);

                // Delete button [Delete]
                currX -= delBtnW;
                ImVec2 delPos = { currX, r.GetCenter().y - ui_scale::s(11.f) };
                ImRect delRect(delPos, { delPos.x + delBtnW, delPos.y + ui_scale::s(22.f) });
                ImGuiID delId = ImGui::GetID((void*)(intptr_t)(idx + 30000));
                ImGui::ItemAdd(delRect, delId);
                bool delHov = false, delHeld = false;
                bool delPressed = ImGui::ButtonBehavior(delRect, delId, &delHov, &delHeld);
                if (delHov || delHeld) bd = true;

                ImU32 delBg = delHov ? ImGui::GetColorU32(ImVec4(colors::danger.x, colors::danger.y, colors::danger.z, 0.35f)) : IM_COL32(32, 24, 28, 200);
                ImU32 delTextCol = delHov ? IM_COL32(255, 255, 255, 255) : ImGui::GetColorU32(colors::danger);

                d->AddRectFilled(delRect.Min, delRect.Max, delBg, ui_scale::s(4.f));
                ImFont* fDel = fonts::inter(11.f, true); if (!fDel) fDel = ImGui::GetFont();
                float fsDel = fonts::size(fDel);
                ImVec2 tsDel = fDel->CalcTextSizeA(fsDel, FLT_MAX, 0.f, "Delete");
                d->AddText(fDel, fsDel, { delRect.GetCenter().x - tsDel.x * 0.5f, delRect.GetCenter().y - tsDel.y * 0.5f }, delTextCol, "Delete");

                if (delPressed) {
                    g.UserScripts.erase(g.UserScripts.begin() + idx);
                    break;
                }

                // Gear Settings Button (gear icon for script code/info)
                currX -= (gearW + ui_scale::s(4.f));
                ImVec2 gearPos = { currX, r.GetCenter().y - ui_scale::s(11.f) };
                ImRect gearRect(gearPos, { gearPos.x + gearW, gearPos.y + ui_scale::s(22.f) });
                ImGuiID gearId = ImGui::GetID((void*)(intptr_t)(idx + 40000));
                ImGui::ItemAdd(gearRect, gearId);
                bool gHov = false, gHeld = false;
                bool gPressed = ImGui::ButtonBehavior(gearRect, gearId, &gHov, &gHeld);
                if (gHov || gHeld) bd = true;

                char popupGearId[64];
                snprintf(popupGearId, sizeof(popupGearId), "##script_code_pop_%d", (int)idx);
                if (gPressed) {
                    ImGui::OpenPopup(popupGearId);
                }

                ImU32 gBg = gHov ? IM_COL32(50, 55, 65, 220) : IM_COL32(28, 30, 36, 180);
                ImU32 gIconCol = gHov ? ImGui::GetColorU32(colors::accent) : ImGui::GetColorU32(colors::text_muted);
                d->AddRectFilled(gearRect.Min, gearRect.Max, gBg, ui_scale::s(4.f));

                ImFont* fGear = fonts::inter(12.f, true); if (!fGear) fGear = ImGui::GetFont();
                float fsGear = fonts::size(fGear);
                const char* gearSymbol = "\xE2\x9A\x99"; // Unicode gear вљ™
                ImVec2 tsGear = fGear->CalcTextSizeA(fsGear, FLT_MAX, 0.f, gearSymbol);
                if (tsGear.x < 2.f) { gearSymbol = "*"; tsGear = fGear->CalcTextSizeA(fsGear, FLT_MAX, 0.f, gearSymbol); }
                d->AddText(fGear, fsGear, { gearRect.GetCenter().x - tsGear.x * 0.5f, gearRect.GetCenter().y - tsGear.y * 0.5f }, gIconCol, gearSymbol);

                // Code Popup
                PushMenuPopupStyle();
                if (ImGui::BeginPopup(popupGearId)) {
                    ImGui::Text("Script: %s", script.name.c_str());
                    ImGui::Separator();
                    ImGui::Spacing();
                    ImGui::TextUnformatted("Code Snippet:");
                    ImGui::TextColored(ImVec4(0.7f, 0.85f, 1.0f, 1.0f), "%s", script.code.empty() ? "(No code)" : script.code.c_str());
                    ImGui::EndPopup();
                    bd = true;
                }
                PopMenuPopupStyle();
            }
        }
    });

    float leftH = settings_panel::panel_block_h("Heavy Detect (Sniper Alert)", 3);
    float rightH = settings_panel::panel_block_h("C++ Script Executor", scriptRows);
    settings_panel::finalize_scroll(cp.y + ImMax(leftH, rightH));
}

// РІвЂќР‚РІвЂќР‚РІвЂќР‚ Heavy Detect Loaded Mini Toast Notification РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚
static void DrawHeavyDetectToast() {
    if (!g.HeavyDetectLoaded) return;
    double elapsed = ImGui::GetTime() - g.HeavyDetectLoadTime;
    if (elapsed > 3.2) return;

    float alpha = 1.0f;
    if (elapsed > 2.5) {
        alpha = (float)(3.2 - elapsed) / 0.7f;
    }
    alpha = ImClamp(alpha, 0.f, 1.f);

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImFont* font = fonts::Poppins ? fonts::Poppins : ImGui::GetFont();
    const char* text = "Heavy Detect Loaded..";
    ImVec2 ts = font->CalcTextSizeA(13.f, FLT_MAX, 0.f, text);

    float padX = 14.f, padY = 8.f;
    ImVec2 boxMin(24.f, 24.f);
    ImVec2 boxMax(boxMin.x + ts.x + padX * 2.f, boxMin.y + ts.y + padY * 2.f);

    ImU32 bgCol = IM_COL32(22, 18, 25, (int)(230 * alpha));
    ImU32 borderCol = IM_COL32(180, 110, 200, (int)(220 * alpha));
    ImU32 textCol = IM_COL32(245, 235, 250, (int)(255 * alpha));

    dl->AddRectFilled(boxMin, boxMax, bgCol, 8.f);
    dl->AddRect(boxMin, boxMax, borderCol, 8.f, 0, 1.2f);
    dl->AddText(font, 13.f, ImVec2(boxMin.x + padX, boxMin.y + padY), textCol, text);
}

// РІвЂќР‚РІвЂќР‚РІвЂќР‚ Heavy Weapon Detected Banner (Matching Photo 1) РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚РІвЂќР‚
static void DrawHeavyWeaponDetectedBanner() {
    if (!g.HeavyDetect || !g.HeavyDetectedActive) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImGuiIO& io = ImGui::GetIO();
    ImFont* font = fonts::semibold ? fonts::semibold : ImGui::GetFont();

    const char* titleText = "HEAVY WEAPON DETECTED";
    float fontSize = 15.f;
    ImVec2 ts = font->CalcTextSizeA(fontSize, FLT_MAX, 0.f, titleText);

    float iconWidth = 20.f;
    float totalW = ts.x + iconWidth + 40.f;
    float totalH = 34.f;

    ImVec2 center(io.DisplaySize.x * 0.5f, 34.f);
    ImVec2 minPos(center.x - totalW * 0.5f, center.y - totalH * 0.5f);
    ImVec2 maxPos(center.x + totalW * 0.5f, center.y + totalH * 0.5f);

    // Dark translucent pill matching Photo 1
    dl->AddRectFilled(minPos, maxPos, IM_COL32(18, 16, 20, 235), 8.f);
    dl->AddRect(minPos, maxPos, IM_COL32(50, 35, 40, 255), 8.f, 0, 1.2f);

    // Draw Red Warning Triangle Icon on the left
    ImVec2 iconCenter(minPos.x + 22.f, center.y);
    float triSize = 10.f;
    ImVec2 p1(iconCenter.x, iconCenter.y - triSize);
    ImVec2 p2(iconCenter.x - triSize * 0.9f, iconCenter.y + triSize * 0.7f);
    ImVec2 p3(iconCenter.x + triSize * 0.9f, iconCenter.y + triSize * 0.7f);

    ImU32 warnColor = IM_COL32(235, 65, 50, 255);
    dl->AddTriangleFilled(p1, p2, p3, warnColor);

    // Exclamation mark '!' inside triangle
    dl->AddLine(ImVec2(iconCenter.x, iconCenter.y - triSize * 0.35f), ImVec2(iconCenter.x, iconCenter.y + triSize * 0.15f), IM_COL32(18, 16, 20, 255), 2.0f);
    dl->AddCircleFilled(ImVec2(iconCenter.x, iconCenter.y + triSize * 0.45f), 1.0f, IM_COL32(18, 16, 20, 255));

    // Red Warning Text
    ImVec2 textPos(minPos.x + 40.f, center.y - ts.y * 0.5f);
    dl->AddText(font, fontSize, textPos, warnColor, titleText);
}

// в”Ђв”Ђв”Ђ Pink Mascot Logo for Driver Mapping Screen в”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђ
static void DrawPinkMascot(ImDrawList* dl, ImVec2 center, float scale) {
    const float s = scale;
    auto P = [&](float x, float y) { return ImVec2(center.x + x * s, center.y + y * s); };

    ImU32 pinkBody = IM_COL32(245, 125, 165, 255);
    ImU32 pinkLight = IM_COL32(255, 155, 190, 255);
    ImU32 pinkDark = IM_COL32(215, 95, 135, 255);
    ImU32 pinkNose = IM_COL32(230, 60, 110, 255);
    ImU32 eyeColor = IM_COL32(30, 20, 25, 255);
    ImU32 whiteCol = IM_COL32(255, 255, 255, 255);

    // Left Ear
    ImVec2 earL[4] = { P(-10, -14), P(-18, -28), P(-5, -22), P(-3, -12) };
    dl->AddConvexPolyFilled(earL, 4, pinkBody);
    ImVec2 earLInner[3] = { P(-11, -16), P(-16, -25), P(-6, -20) };
    dl->AddConvexPolyFilled(earLInner, 3, pinkLight);

    // Right Ear
    ImVec2 earR[4] = { P(10, -14), P(18, -28), P(5, -22), P(3, -12) };
    dl->AddConvexPolyFilled(earR, 4, pinkBody);
    ImVec2 earRInner[3] = { P(11, -16), P(16, -25), P(6, -20) };
    dl->AddConvexPolyFilled(earRInner, 3, pinkLight);

    // Head/Body Oval
    dl->AddCircleFilled(P(0, 0), 18.f * s, pinkBody, 48);

    // Eyelids / Brows
    dl->AddLine(P(-11, -8), P(-3, -5), pinkDark, 2.f * s);
    dl->AddLine(P(11, -8), P(3, -5), pinkDark, 2.f * s);

    // Eyes
    dl->AddCircleFilled(P(-7, -3), 3.5f * s, eyeColor, 24);
    dl->AddCircleFilled(P(7, -3), 3.5f * s, eyeColor, 24);
    dl->AddCircleFilled(P(-8, -4), 1.2f * s, whiteCol, 12);
    dl->AddCircleFilled(P(6, -4), 1.2f * s, whiteCol, 12);

    // Heart Nose
    dl->AddCircleFilled(P(0, 3), 3.f * s, pinkNose, 24);

    // Paws under chin
    dl->AddCircleFilled(P(-5, 13), 4.5f * s, pinkLight, 24);
    dl->AddCircleFilled(P(5, 13), 4.5f * s, pinkLight, 24);
}

enum class DriverLoadState {
    IDLE,
    LOADING,
    SUCCESS,
    ERROR_STATE
};

static DriverLoadState g_DriverLoadState = DriverLoadState::IDLE;
static double g_DriverStateStartTime = 0.0;
static bool g_DriverThreadStarted = false;

static char g_KeyInputBuf[64] = "";
static std::string g_KeyStatusMsg = "";
static bool g_LicenseCheckDone = false;
static bool g_HasActiveLicense = false;
static int64_t g_LicenseRemainingSec = 0;
static std::string g_LicenseStatusStr = "";

static std::vector<ID3D11ShaderResourceView*> g_ProcessLoadingSRVs;
static std::vector<ID3D11ShaderResourceView*> g_DriverLoadedSRVs;
static std::vector<ID3D11ShaderResourceView*> g_ErrorSRVs;
static bool g_AnimTexturesLoaded = false;

static ID3D11ShaderResourceView* CreateSRVFromMemory(const unsigned char* data, size_t size) {
    if (!g_pd3dDevice || !data || size == 0) return nullptr;
    int w = 0, h = 0, ch = 0;
    stbi_uc* rgba = stbi_load_from_memory(data, (int)size, &w, &h, &ch, 4);
    if (!rgba) return nullptr;

    int pixels = w * h;
    std::vector<unsigned char> bgra(pixels * 4);
    for (int i = 0; i < pixels; ++i) {
        bgra[i * 4 + 0] = rgba[i * 4 + 2];
        bgra[i * 4 + 1] = rgba[i * 4 + 1];
        bgra[i * 4 + 2] = rgba[i * 4 + 0];
        bgra[i * 4 + 3] = rgba[i * 4 + 3];
    }
    stbi_image_free(rgba);

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = (UINT)w;
    desc.Height = (UINT)h;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = bgra.data();
    initData.SysMemPitch = (UINT)(w * 4);

    ID3D11Texture2D* tex = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;
    if (SUCCEEDED(g_pd3dDevice->CreateTexture2D(&desc, &initData, &tex))) {
        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = 1;
        srvDesc.Texture2D.MostDetailedMip = 0;
        g_pd3dDevice->CreateShaderResourceView(tex, &srvDesc, &srv);
        tex->Release();
    }
    return srv;
}

static void EnsureAnimTexturesLoaded() {
    if (g_AnimTexturesLoaded || !g_pd3dDevice) return;

    for (size_t i = 0; i < loader_anims::process_loading_count; i++) {
        auto srv = CreateSRVFromMemory(loader_anims::process_loading_frames[i].data, loader_anims::process_loading_frames[i].size);
        if (srv) g_ProcessLoadingSRVs.push_back(srv);
    }
    for (size_t i = 0; i < loader_anims::driver_loaded_count; i++) {
        auto srv = CreateSRVFromMemory(loader_anims::driver_loaded_frames[i].data, loader_anims::driver_loaded_frames[i].size);
        if (srv) g_DriverLoadedSRVs.push_back(srv);
    }
    for (size_t i = 0; i < loader_anims::error_count; i++) {
        auto srv = CreateSRVFromMemory(loader_anims::error_frames[i].data, loader_anims::error_frames[i].size);
        if (srv) g_ErrorSRVs.push_back(srv);
    }

    g_AnimTexturesLoaded = true;
}

static ID3D11ShaderResourceView* g_pRageLogoSRV = nullptr;
static ID3D11ShaderResourceView* g_pAltVLogoSRV = nullptr;

static ID3D11ShaderResourceView* GetRageLogoSRV() {
    if (g_pRageLogoSRV) return g_pRageLogoSRV;
    g_pRageLogoSRV = CreateSRVFromMemory(rage_image::data, rage_image::size);
    return g_pRageLogoSRV;
}

static ID3D11ShaderResourceView* GetAltVLogoSRV() {
    if (g_pAltVLogoSRV) return g_pAltVLogoSRV;
    g_pAltVLogoSRV = CreateSRVFromMemory(altv_image::data, altv_image::size);
    return g_pAltVLogoSRV;
}

// в”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђ
// PUBLIC FUNCTIONS
// в”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђ

void Cheat::RenderInfo() {
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (g.Crosshair) {
        ImVec2 cc = { g.GameRect.right / 2.f, (float)g.GameRect.bottom / 2.f };
        dl->AddCircleFilled(cc, g.CrosshairSize, (ImU32)g.CrosshairColor);
    }
    if (g.VectorAim && g.VectorDrawFOV) {
        ImVec2 cc = { ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f };
        dl->AddCircle(cc, g.VectorFOV, (ImU32)g.VectorFOVColor, 64, 1.5f);
    }
    if (g.SilentAim && g.SilentDrawFOV) {
        ImVec2 cc = { ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f };
        dl->AddCircle(cc, g.SilentFOV, (ImU32)g.SilentFOVColor, 64, 1.5f);
    }
    DrawPlayerCountHUD();
    DrawKeybindList();
    DrawHeavyDetectToast();
    DrawHeavyWeaponDetectedBanner();
}



// RenderESP implementation moved to Cheat/ESP.cpp

// в”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђв”Ђ


// ──────────────────────────────────────────────────────────────────────────────────────────────────
// GAMESENSE LOADER UI (Replaced from C:\Users\SystemX\Desktop\main\имгуи\loader)
// ──────────────────────────────────────────────────────────────────────────────────────────────────

#include "../Menu/data/inject_line.h"
#include "../Menu/data/login_line.h"
#include "../Menu/data/gtav_icon.h"

extern Cheat* five;

static bool g_WaitingForGame = false;
static ID3D11ShaderResourceView* g_pInjectLineSRV = nullptr;
static ID3D11ShaderResourceView* g_pLoginLineSRV = nullptr;
static ID3D11ShaderResourceView* g_pGameIconSRV = nullptr;

static void EnsureGamesenseTextures()
{
    if (!g_pInjectLineSRV && g_pd3dDevice) {
        g_pInjectLineSRV = CreateSRVFromMemory(m_inject_line, sizeof(m_inject_line));
    }
    if (!g_pLoginLineSRV && g_pd3dDevice) {
        g_pLoginLineSRV = CreateSRVFromMemory(m_login_line, sizeof(m_login_line));
    }
    if (!g_pGameIconSRV && g_pd3dDevice) {
        g_pGameIconSRV = CreateSRVFromMemory(m_gtav_icon, sizeof(m_gtav_icon));
    }
}

void Cheat::RenderMenu() {
    RustMenu::Init(g_pd3dDevice);
    RustMenu::Render(this);
}

static void gs_draw_rect(ImDrawList* dl, float x, float y, float w, float h, ImU32 col, float thickness = 1.0f)
{
    dl->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), col, 0.0f, 0, thickness);
}

static void gs_draw_filled_rect(ImDrawList* dl, float x, float y, float w, float h, ImU32 col)
{
    dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), col, 0.0f, 0);
}

static void gs_draw_text_shadow(ImDrawList* dl, ImFont* font, float size, float x, float y, ImU32 col, const char* str)
{
    dl->AddText(font, size, ImVec2(x, y - 1), IM_COL32(0, 0, 0, 255), str);
    dl->AddText(font, size, ImVec2(x, y + 1), IM_COL32(0, 0, 0, 255), str);
    dl->AddText(font, size, ImVec2(x - 1, y), IM_COL32(0, 0, 0, 255), str);
    dl->AddText(font, size, ImVec2(x + 1, y), IM_COL32(0, 0, 0, 255), str);
    dl->AddText(font, size, ImVec2(x, y), col, str);
}

static void StartCheatThreads()
{
    static bool started = false;
    if (started) return;
    started = true;
    std::thread([] { five->UpdateList(); }).detach();
    std::thread([] { five->TriggerBot(); }).detach();
    std::thread([] { five->VectorAimThread(); }).detach();
    std::thread([] { five->SilentAimThread(); }).detach();
    std::thread([] { five->NoclipThread(); }).detach();
    std::thread([] { five->AntiAFK(); }).detach();
    std::thread([] { five->Misc(); }).detach();
}

// Authentic 1:1 Skeet Button (matching media_1789291144461.png)
// 1px black outer border, 1px RGB(50,50,50) inner border, vertical gradient (35,35,35 -> 25,25,25),
// centered bold text with 1px black drop shadow at (x, y+1)
static bool SkeetButton(const char* label, const ImVec2& size_arg, ImU32 customTextColor = 0)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems)
        return false;

    ImGuiContext& g_ctx = *GImGui;
    const ImGuiStyle& style = g_ctx.Style;
    const ImGuiID id = window->GetID(label);
    const ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);

    ImVec2 pos = window->DC.CursorPos;
    ImVec2 size = ImGui::CalcItemSize(size_arg, label_size.x + style.FramePadding.x * 2.0f, label_size.y + style.FramePadding.y * 2.0f);

    const ImRect bb(pos, ImVec2(pos.x + size.x, pos.y + size.y));
    ImGui::ItemSize(size, style.FramePadding.y);
    if (!ImGui::ItemAdd(bb, id))
        return false;

    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);

    ImDrawList* dl = window->DrawList;

    // 1. Outer 1px black border (RGB 0, 0, 0)
    dl->AddRect(bb.Min, bb.Max, IM_COL32(0, 0, 0, 255), 0.0f, 0, 1.0f);

    // 2. Inner 1px border (RGB 50, 50, 50)
    dl->AddRect(ImVec2(bb.Min.x + 1.0f, bb.Min.y + 1.0f), ImVec2(bb.Max.x - 1.0f, bb.Max.y - 1.0f), IM_COL32(50, 50, 50, 255), 0.0f, 0, 1.0f);

    // 3. Vertical gradient fill
    ImU32 col_top, col_bot;
    if (held) {
        col_top = IM_COL32(27, 27, 27, 255);
        col_bot = IM_COL32(20, 20, 20, 255);
    } else if (hovered) {
        col_top = IM_COL32(44, 44, 44, 255);
        col_bot = IM_COL32(34, 34, 34, 255);
    } else {
        col_top = IM_COL32(35, 35, 35, 255);
        col_bot = IM_COL32(25, 25, 25, 255);
    }

    dl->AddRectFilledMultiColor(
        ImVec2(bb.Min.x + 2.0f, bb.Min.y + 2.0f),
        ImVec2(bb.Max.x - 2.0f, bb.Max.y - 2.0f),
        col_top, col_top, col_bot, col_bot
    );

    // 4. Centered text with black drop shadow
    ImVec2 text_pos = ImVec2(
        bb.Min.x + (size.x - label_size.x) * 0.5f,
        bb.Min.y + (size.y - label_size.y) * 0.5f
    );

    // Drop shadow at y + 1.0f
    dl->AddText(ImVec2(text_pos.x, text_pos.y + 1.0f), IM_COL32(10, 10, 10, 255), label);

    // Main text color
    ImU32 text_col = customTextColor;
    if (text_col == 0) {
        text_col = hovered ? IM_COL32(235, 235, 235, 255) : IM_COL32(195, 195, 195, 255);
    }
    dl->AddText(text_pos, text_col, label);

    return pressed;
}

void Cheat::RenderLoaderUI()
{
    EnsureGamesenseTextures();

    static bool form_jump[] = { false, false, false };
    static int wait_delay = 0;
    static float anim_alpha = 1.0f;
    static float anim_speed = 0.013f;
    static bool anim_decrease = false;
    static bool game_selected = true;
    static int selected_log_idx = 0;

    if (!g_LicenseCheckDone) {
        g_HasActiveLicense = LicenseManager::CheckActiveLicense(g_LicenseRemainingSec, g_LicenseStatusStr);
        g.HasActiveLicense = g_HasActiveLicense;
        g_LicenseCheckDone = true;
        if (g_HasActiveLicense) {
            form_jump[0] = true;
            form_jump[1] = true; // Auto skip to main inject form when key/license is valid
        }
    }

    // Live subscription timer countdown & auto-expiration detection
    static auto lastLicCheck = std::chrono::steady_clock::now();
    auto nowClock = std::chrono::steady_clock::now();
    if (std::chrono::duration_cast<std::chrono::milliseconds>(nowClock - lastLicCheck).count() >= 500) {
        lastLicCheck = nowClock;
        if (g_HasActiveLicense) {
            g_HasActiveLicense = LicenseManager::CheckActiveLicense(g_LicenseRemainingSec, g_LicenseStatusStr);
            g.HasActiveLicense = g_HasActiveLicense;
            if (!g_HasActiveLicense) {
                form_jump[0] = false;
                form_jump[1] = false;
                g_KeyStatusMsg = "Subscription expired";
            }
        }
    }

    ImGuiIO& io = ImGui::GetIO();
    ImFont* vFont = fonts::verdana ? fonts::verdana : (io.FontDefault ? io.FontDefault : ImGui::GetFont());
    ImFont* vBold = fonts::verdanabold ? fonts::verdanabold : vFont;

    const ImU32 background_color = IM_COL32(19, 19, 19, 255);
    const ImU32 black = IM_COL32(0, 0, 0, 255);
    const ImU32 grey = IM_COL32(47, 47, 47, 255);
    const ImU32 dark_grey = IM_COL32(35, 35, 35, 255);
    const ImU32 normal_grey = IM_COL32(23, 23, 23, 255);
    const ImU32 normal_grey2 = IM_COL32(21, 21, 21, 255);
    const ImU32 outline_window = IM_COL32(60, 61, 60, 255);
    const ImU32 outline_window_next = IM_COL32(40, 40, 40, 255);

    // Global layout styles
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

    // Theme colors: default button styling matching Image 3 (dark grey, dark border, light text)
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.85f, 0.85f, 0.85f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.11f, 0.11f, 0.11f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_BorderShadow, ImVec4(0, 0, 0, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.14f, 0.15f, 0.16f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.18f, 0.19f, 0.20f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.11f, 0.12f, 0.13f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.11f, 0.11f, 0.11f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.16f, 0.17f, 0.18f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.11f, 0.11f, 0.11f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, ImVec4(0, 0, 0, 0));

    // Button style from Image 3
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(36.f / 255.f, 39.f / 255.f, 41.f / 255.f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(50.f / 255.f, 54.f / 255.f, 57.f / 255.f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(27.f / 255.f, 29.f / 255.f, 31.f / 255.f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);

    switch (form_jump[1])
    {
    case true:
    {
        // =========================================================================
        // MAIN INJECT FORM (Size 520x400 - authentic gamesense loader design)
        // =========================================================================
        const int inject_form_width = 520;
        const int inject_form_height = 400;

        ImGui::SetNextWindowSize(ImVec2((float)inject_form_width, (float)inject_form_height), ImGuiCond_Always);
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0f);

        if (ImGui::Begin("##MainForm", nullptr,
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoScrollbar))
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 wPos = ImGui::GetWindowPos();

            // Background & Top Gradient Line
            gs_draw_filled_rect(dl, wPos.x + 0, wPos.y + 0, (float)inject_form_width, (float)inject_form_height, background_color);

            ImGui::SetCursorPos(ImVec2(7, 7));
            if (g_pInjectLineSRV) {
                ImGui::Image((ImTextureID)g_pInjectLineSRV, ImVec2(506, 2));
            } else {
                gs_draw_filled_rect(dl, wPos.x + 7, wPos.y + 7, 506, 2, IM_COL32(166, 222, 89, 255));
            }

            // Gamesense Multi-layer Borders
            gs_draw_rect(dl, wPos.x + 0, wPos.y + 0, (float)inject_form_width, (float)inject_form_height, black, 1.0f);
            gs_draw_rect(dl, wPos.x + 2, wPos.y + 2, (float)(inject_form_width - 4), (float)(inject_form_height - 4), outline_window_next, 6.0f);
            gs_draw_rect(dl, wPos.x + 1, wPos.y + 1, (float)(inject_form_width - 2), (float)(inject_form_height - 2), outline_window, 1.0f);
            gs_draw_rect(dl, wPos.x + 5, wPos.y + 5, (float)(inject_form_width - 10), (float)(inject_form_height - 10), outline_window, 1.0f);

            // Left Box: Game Selection & Driver Info Panel
            gs_draw_rect(dl, wPos.x + 26, wPos.y + 35, 275, 128, black, 1.0f);
            gs_draw_rect(dl, wPos.x + 27, wPos.y + 36, 273, 126, grey, 1.0f);
            gs_draw_filled_rect(dl, wPos.x + 28, wPos.y + 37, 271, 124, dark_grey);

            // Right Box: Options Panel
            gs_draw_rect(dl, wPos.x + 314, wPos.y + 35, 180, 128, black, 1.0f);
            gs_draw_rect(dl, wPos.x + 315, wPos.y + 36, 178, 126, grey, 1.0f);
            gs_draw_filled_rect(dl, wPos.x + 316, wPos.y + 37, 176, 124, dark_grey);

            // Bottom Box: Status Console Log Panel
            gs_draw_rect(dl, wPos.x + 26, wPos.y + 175, 468, 200, black, 1.0f);
            gs_draw_rect(dl, wPos.x + 27, wPos.y + 176, 466, 198, grey, 1.0f);
            gs_draw_filled_rect(dl, wPos.x + 28, wPos.y + 177, 464, 196, normal_grey);

            // Inner Status Box
            gs_draw_rect(dl, wPos.x + 46, wPos.y + 195, 428, 160, black, 1.0f);
            gs_draw_rect(dl, wPos.x + 47, wPos.y + 196, 426, 158, grey, 1.0f);
            gs_draw_filled_rect(dl, wPos.x + 48, wPos.y + 197, 424, 156, dark_grey);

            // Decorative title tabs
            gs_draw_filled_rect(dl, wPos.x + 322, wPos.y + 34, 44, 6, normal_grey2);
            gs_draw_filled_rect(dl, wPos.x + 37, wPos.y + 173, 39, 6, normal_grey2);

            // Game Selectable Button
            ImGui::SetCursorPos(ImVec2(33, 40));
            ImGui::Selectable("##GameSel", &game_selected, 0, ImVec2(261, 40));

            // GTA V Logo Icon (Replacing CS:GO icon)
            ImGui::SetCursorPos(ImVec2(38, 42));
            if (g_pGameIconSRV) {
                ImGui::Image((ImTextureID)g_pGameIconSRV, ImVec2(34, 34));
            } else {
                gs_draw_filled_rect(dl, wPos.x + 38, wPos.y + 42, 34, 34, IM_COL32(166, 222, 89, 180));
            }

            // Game Name
            ImGui::SetCursorPos(ImVec2(80, 44));
            if (game_selected) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.65f, 0.87f, 0.35f, 1.00f));
                ImGui::PushFont(vBold);
            } else {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.9f, 0.9f, 1.00f));
                ImGui::PushFont(vFont);
            }
            ImGui::Text("RAGE:MP / GTA V");
            ImGui::PopFont();
            ImGui::PopStyleColor();

            // Game Subtitle
            ImGui::SetCursorPos(ImVec2(80, 58));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.60f, 0.60f, 0.60f, 1.00f));
            ImGui::PushFont(vFont);
            ImGui::Text("Build 3258 | Undetected");
            ImGui::PopFont();
            ImGui::PopStyleColor();

            // Subscription Details in Game Box
            ImGui::SetCursorPos(ImVec2(38, 88));
            ImGui::PushFont(vFont);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.70f, 0.70f, 0.70f, 1.0f));
            std::string subDaysStr = "Subscription: ";
            if (g_LicenseRemainingSec > 0) {
                int64_t days = g_LicenseRemainingSec / 86400;
                int64_t hours = (g_LicenseRemainingSec % 86400) / 3600;
                int64_t mins = (g_LicenseRemainingSec % 3600) / 60;
                int64_t secs = g_LicenseRemainingSec % 60;
                if (days > 365)
                    subDaysStr += "Lifetime";
                else if (days > 0)
                    subDaysStr += std::to_string(days) + "d " + std::to_string(hours) + "h remaining";
                else if (hours > 0)
                    subDaysStr += std::to_string(hours) + "h " + std::to_string(mins) + "m remaining";
                else if (mins > 0)
                    subDaysStr += std::to_string(mins) + "m " + std::to_string(secs) + "s remaining";
                else
                    subDaysStr += std::to_string(secs) + "s remaining";
            } else {
                subDaysStr += "Active Lifetime";
            }
            ImGui::Text("%s", subDaysStr.c_str());

            // Process Detection Line
            ImGui::SetCursorPos(ImVec2(38, 107));
            if (m.IsGameRunning()) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.40f, 0.88f, 0.40f, 1.00f));
                ImGui::Text("Target: GTA5.exe running");
                ImGui::PopStyleColor();
            } else {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.85f, 0.65f, 0.25f, 1.00f));
                ImGui::Text("Target: GTA5.exe not detected");
                ImGui::PopStyleColor();
            }

            // Driver Status Line with clean text
            bool isDriverActive = m.IsDriverLoaded();
            ImGui::SetCursorPos(ImVec2(38, 126));
            if (isDriverActive) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.35f, 0.95f, 0.35f, 1.00f));
                ImGui::Text("Driver Loaded");
                ImGui::PopStyleColor();
            } else {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.35f, 0.35f, 1.00f));
                ImGui::Text("Driver not loaded");
                ImGui::PopStyleColor();
            }
            ImGui::PopStyleColor();
            ImGui::PopFont();

            // Panel Title Shadows
            gs_draw_text_shadow(dl, vFont, 11.f, wPos.x + 324, wPos.y + 28, IM_COL32(200, 200, 200, 255), "Options");
            gs_draw_text_shadow(dl, vFont, 11.f, wPos.x + 40, wPos.y + 168, IM_COL32(200, 200, 200, 255), "Status");

            // -------------------------------------------------------------
            // Options Panel Buttons (1:1 Skeet Buttons matching image)
            // -------------------------------------------------------------
            ImGui::PushFont(vBold);

            const float btnWidth = 146.0f;
            const float btnHeight = 26.0f;
            const float btnX = 331.0f;

            // 1. "Load" / "Waiting..." Button
            ImGui::SetCursorPos(ImVec2(btnX, 40));
            std::string loadBtnText = g_WaitingForGame ? "Waiting..." : "Load";
            ImU32 loadCol = g_WaitingForGame ? IM_COL32(245, 195, 65, 255) : 0;
            if (SkeetButton(loadBtnText.c_str(), ImVec2(btnWidth, btnHeight), loadCol))
            {
                if (!g_WaitingForGame)
                {
                    g_WaitingForGame = true;
                    std::thread([this]() {
                        Cleaner::CleanAllTraces();
                        g.LoaderStatusLog = "Loading kernel driver...";
                        if (!m.IsDriverLoaded()) {
                            m.LoadDriver();
                        }

                        g.LoaderStatusLog = "Driver ready. Waiting for GTA5.exe...";
                        while (g.Run && !m.IsGameRunning()) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(300));
                        }

                        if (!g.Run) return;

                        g.LoaderStatusLog = "GTA5.exe detected! Attaching...";
                        if (m.AttachToGame()) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(200));
                            StartCheatThreads();
                            g.InLoaderMode = false;
                            g.ShowMenu = true;
                            g.LoaderStatusLog = "Attached successfully! Menu opened.";
                        } else {
                            g.LoaderStatusLog = "Failed to attach to GTA5.exe.";
                            g_WaitingForGame = false;
                        }
                    }).detach();
                }
            }

            // 2. OBS Bypass Toggle Button
            ImGui::SetCursorPos(ImVec2(btnX, 68));
            std::string obsText = g.StreamProof ? "OBS Bypass: ON" : "OBS Bypass: OFF";
            ImU32 obsCol = g.StreamProof ? IM_COL32(100, 225, 100, 255) : 0;
            if (SkeetButton(obsText.c_str(), ImVec2(btnWidth, btnHeight), obsCol))
            {
                g.StreamProof = !g.StreamProof;
            }

            // 3. Logout Button ("выйти из аккаунта")
            ImGui::SetCursorPos(ImVec2(btnX, 96));
            if (SkeetButton("Logout", ImVec2(btnWidth, btnHeight)))
            {
                LicenseManager::RemoveLicenseFile();
                g_HasActiveLicense = false;
                g.HasActiveLicense = false;
                g_LicenseCheckDone = false;
                g_LicenseRemainingSec = 0;
                g_LicenseStatusStr = "";
                g_KeyInputBuf[0] = '\0';
                g_KeyStatusMsg = ""; // Clean: no status message
                form_jump[0] = false;
                form_jump[1] = false;
            }

            // 4. Exit Button
            ImGui::SetCursorPos(ImVec2(btnX, 124));
            if (SkeetButton("Exit", ImVec2(btnWidth, btnHeight)))
            {
                g.Run = false;
                ExitProcess(0);
            }

            ImGui::PopFont(); // vBold

            // -------------------------------------------------------------
            // Status Log Console Entries (Gamesense style selectables)
            // -------------------------------------------------------------
            ImGui::PushFont(vFont);

            static bool log_selected[7] = { false };

            ImGui::SetCursorPos(ImVec2(52, 202));
            if (ImGui::Selectable("Connected to authentication server", &log_selected[0], 0, ImVec2(416, 0))) {
                selected_log_idx = 0;
            }

            ImGui::SetCursorPos(ImVec2(52, 220));
            std::string logUserStr = "Welcome back! " + (g_LicenseStatusStr.empty() ? std::string("License verified") : g_LicenseStatusStr);
            if (ImGui::Selectable(logUserStr.c_str(), &log_selected[1], 0, ImVec2(416, 0))) {
                selected_log_idx = 1;
            }

            // Driver Status item in console - clickable to re-check
            ImGui::SetCursorPos(ImVec2(52, 238));
            bool drvActive = m.IsDriverLoaded();
            std::string logDrvStr = drvActive ? "Driver Loaded" : "Driver not loaded";
            if (ImGui::Selectable(logDrvStr.c_str(), &log_selected[2], 0, ImVec2(416, 0))) {
                selected_log_idx = 2;
                bool ok = m.IsDriverLoaded();
                g.LoaderStatusLog = ok ? "Driver Loaded" : "Driver not loaded";
            }

            ImGui::SetCursorPos(ImVec2(52, 256));
            std::string logObsStr = std::string("OBS capture bypass: ") + (g.StreamProof ? "Enabled" : "Disabled");
            if (ImGui::Selectable(logObsStr.c_str(), &log_selected[3], 0, ImVec2(416, 0))) {
                selected_log_idx = 3;
            }

            ImGui::SetCursorPos(ImVec2(52, 274));
            std::string logStatusStr;
            if (g_WaitingForGame) {
                logStatusStr = "Status: Waiting for GTA5.exe... Menu will launch immediately!";
            } else if (m.IsGameRunning()) {
                logStatusStr = "Status: GTA5.exe detected! Press Load to inject.";
            } else if (!g.LoaderStatusLog.empty()) {
                logStatusStr = "Status: " + g.LoaderStatusLog;
            } else {
                logStatusStr = "Status: Ready to inject.";
            }
            if (ImGui::Selectable(logStatusStr.c_str(), &log_selected[4], 0, ImVec2(416, 0))) {
                selected_log_idx = 4;
            }

            ImGui::SetCursorPos(ImVec2(52, 292));
            if (ImGui::Selectable("Fullscreen overlay: UIAccess + CreateWindowInBand active", &log_selected[5], 0, ImVec2(416, 0))) {
                selected_log_idx = 5;
            }

            ImGui::SetCursorPos(ImVec2(52, 310));
            std::string checkDrvStr = std::string("Click here to check driver: ") + (m.IsDriverLoaded() ? "Loaded" : "Not loaded");
            if (ImGui::Selectable(checkDrvStr.c_str(), &log_selected[6], 0, ImVec2(416, 0))) {
                selected_log_idx = 6;
                bool ok = m.IsDriverLoaded();
                g.LoaderStatusLog = ok ? "Driver Loaded" : "Driver not loaded";
            }

            ImGui::PopFont(); // vFont

            ImGui::End();
        }

        ImGui::PopStyleVar(); // Window Alpha
        break;
    }

    case false:
    {
        // =========================================================================
        // LOGIN FORM (Clean Skeet.cc / Gamesense Key Authorization Screen - Size 300x210)
        // =========================================================================
        const int login_form_width = 300;
        const int login_form_height = 210;

        ImGui::SetNextWindowSize(ImVec2((float)login_form_width, (float)login_form_height), ImGuiCond_Always);
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0f);

        if (ImGui::Begin("##LoginForm", nullptr,
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoScrollbar))
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 wPos = ImGui::GetWindowPos();

            // Background & Top Gradient Line
            gs_draw_filled_rect(dl, wPos.x + 0, wPos.y + 0, (float)login_form_width, (float)login_form_height, background_color);

            ImGui::SetCursorPos(ImVec2(7, 7));
            if (g_pLoginLineSRV) {
                ImGui::Image((ImTextureID)g_pLoginLineSRV, ImVec2(286, 2));
            } else if (g_pInjectLineSRV) {
                ImGui::Image((ImTextureID)g_pInjectLineSRV, ImVec2(286, 2));
            } else {
                gs_draw_filled_rect(dl, wPos.x + 7, wPos.y + 7, 286, 2, IM_COL32(166, 222, 89, 255));
            }

            // Gamesense Multi-layer Borders
            gs_draw_rect(dl, wPos.x + 0, wPos.y + 0, (float)login_form_width, (float)login_form_height, black, 1.0f);
            gs_draw_rect(dl, wPos.x + 2, wPos.y + 2, (float)(login_form_width - 4), (float)(login_form_height - 4), outline_window_next, 6.0f);
            gs_draw_rect(dl, wPos.x + 1, wPos.y + 1, (float)(login_form_width - 2), (float)(login_form_height - 2), outline_window, 1.0f);
            gs_draw_rect(dl, wPos.x + 5, wPos.y + 5, (float)(login_form_width - 10), (float)(login_form_height - 10), outline_window, 1.0f);

            if (form_jump[0] == false)
            {
                const float formBtnW = 160.0f;
                const float formBtnX = 70.0f;

                // Skeet label shadow above key input
                gs_draw_text_shadow(dl, vFont, 11.f, wPos.x + formBtnX, wPos.y + 30, IM_COL32(200, 200, 200, 255), "Key");

                // Key Input Box - styled in skeet dark palette
                ImGui::PushFont(vFont);
                ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(23.f / 255.f, 23.f / 255.f, 23.f / 255.f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(30.f / 255.f, 30.f / 255.f, 30.f / 255.f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(20.f / 255.f, 20.f / 255.f, 20.f / 255.f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(47.f / 255.f, 47.f / 255.f, 47.f / 255.f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.88f, 0.88f, 0.88f, 1.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 4));

                ImGui::SetCursorPos(ImVec2(formBtnX, 46));
                ImGui::PushItemWidth(formBtnW);
                ImGui::InputTextWithHint("##KeyInput", "Enter key...", g_KeyInputBuf, IM_ARRAYSIZE(g_KeyInputBuf));
                ImGui::PopItemWidth();

                ImGui::PopStyleVar(2);
                ImGui::PopStyleColor(5);
                ImGui::PopFont();

                // Buttons matching 1:1 with user image
                ImGui::PushFont(vBold);

                const float formBtnH = 27.0f;

                // Login Button
                ImGui::SetCursorPos(ImVec2(formBtnX, 80));
                if (SkeetButton("Login", ImVec2(formBtnW, formBtnH)))
                {
                    if (strlen(g_KeyInputBuf) > 0)
                    {
                        if (LicenseManager::ActivateKey(g_KeyInputBuf, g_KeyStatusMsg)) {
                            g_HasActiveLicense = LicenseManager::CheckActiveLicense(g_LicenseRemainingSec, g_LicenseStatusStr);
                            g.HasActiveLicense = g_HasActiveLicense;
                            g_KeyStatusMsg = "";
                            form_jump[0] = true;
                        } else {
                            if (g_KeyStatusMsg.empty()) g_KeyStatusMsg = "Invalid key";
                        }
                    }
                    else
                    {
                        g_KeyStatusMsg = "Enter key";
                    }
                }

                // OBS Bypass Toggle Button on Login Screen
                ImGui::SetCursorPos(ImVec2(formBtnX, 113));
                std::string obsText = g.StreamProof ? "OBS Bypass: ON" : "OBS Bypass: OFF";
                ImU32 obsCol = g.StreamProof ? IM_COL32(100, 225, 100, 255) : 0;
                if (SkeetButton(obsText.c_str(), ImVec2(formBtnW, formBtnH), obsCol))
                {
                    g.StreamProof = !g.StreamProof;
                }

                // Exit Button
                ImGui::SetCursorPos(ImVec2(formBtnX, 146));
                if (SkeetButton("Exit", ImVec2(formBtnW, formBtnH)))
                {
                    g.Run = false;
                    ExitProcess(0);
                }

                ImGui::PopFont(); // vBold

                // Error text only if invalid key was entered
                if (!g_KeyStatusMsg.empty() && !g_HasActiveLicense) {
                    ImGui::PushFont(vFont);
                    ImVec2 errSize = ImGui::CalcTextSize(g_KeyStatusMsg.c_str());
                    ImGui::SetCursorPos(ImVec2((login_form_width - errSize.x) * 0.5f, 178));
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.92f, 0.35f, 0.35f, 1.00f));
                    ImGui::Text("%s", g_KeyStatusMsg.c_str());
                    ImGui::PopStyleColor();
                    ImGui::PopFont();
                }
            }
            else if (form_jump[1] == false)
            {
                // Pulsating "Connecting..." transition animation from gamesense loader
                ImGui::PushFont(vFont);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.77f, 0.77f, 0.77f, anim_alpha));

                std::string connText = "Connecting...";
                ImVec2 ts = ImGui::CalcTextSize(connText.c_str());
                ImGui::SetCursorPos(ImVec2((login_form_width - ts.x) * 0.5f, 85.0f));
                ImGui::Text("%s", connText.c_str());

                ImGui::PopStyleColor();
                ImGui::PopFont();

                if (anim_decrease) {
                    anim_alpha -= anim_speed;
                    if (anim_alpha < 0.0f) anim_alpha = 0.0f;
                    anim_decrease = anim_alpha > 0.17f;
                } else {
                    anim_alpha += anim_speed;
                    if (anim_alpha > 1.0f) anim_alpha = 1.0f;
                    anim_decrease = anim_alpha >= 1.0f;
                }

                ImGui::PushFont(vBold);
                ImGui::SetCursorPos(ImVec2(70, 144));
                if (ImGui::Button("Exit", ImVec2(160, 26)))
                {
                    g.Run = false;
                    ExitProcess(0);
                }
                ImGui::PopFont();

                wait_delay++;
                if (wait_delay >= 50) {
                    form_jump[1] = true;
                }
            }

            ImGui::End();
        }

        ImGui::PopStyleVar(); // Window Alpha
        break;
    }
    }

    ImGui::PopStyleVar(1); // FrameBorderSize
    ImGui::PopStyleColor(3); // Button colors
    ImGui::PopStyleColor(10); // Window colors
    ImGui::PopStyleVar(3); // Window styles
}
