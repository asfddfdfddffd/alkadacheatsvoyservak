// config_page.cpp
#include "config_page.h"
#include "settings_panel.h"
#include "widgets.h"
#include "layout.h"
#include "../Utils/Globals/Configs.hpp"
#include "../Utils/Globals/Globals.h"
#include "../Menu/theme/colors.h"
#include "../Menu/theme/ui_scale.h"
#include "../Menu/helpers/fonts.h"

namespace config_page
{
    static std::vector<std::string> cfg_list;
    static int current_cfg = -1;
    static char new_cfg_name[64] = "";
    static std::string selected_cfg = "";

    static void refreshConfigs() {
        cfg_list = configs->list();
        if (current_cfg >= (int)cfg_list.size()) {
            current_cfg = -1;
            selected_cfg = "";
        }
    }

    void draw(bool& blocks_window_drag)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 cp = settings_panel::content_origin();
        const float fullW = settings_panel::column_left_width() + settings_panel::column_right_width() + ui_scale::s(layout::column_gap);

        refreshConfigs();

        settings_panel::draw_header(dl, cp, "Configs");
        const ImVec2 bpos = { cp.x, cp.y + settings_panel::header_block_h("Configs") };
        const ImRect box = settings_panel::draw_box(dl, bpos, fullW, 5);

        int i = 0;
        auto nxt = [&]() {
            auto r = settings_panel::row_rect(box, i);
            if (i + 1 < 5) settings_panel::draw_separator(dl, r);
            ++i; return r;
            };

        // Создание нового конфига
        {
            ImRect r = nxt();
            float labelW = ui_scale::s(90.f);
            ImVec2 textPos = { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - ImGui::GetFontSize() * 0.5f };
            ImFont* f = fonts::inter(13.f);
            if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* label = "New config:";
            ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, label);
            dl->AddText(f, fs, textPos, ImGui::GetColorU32(colors::text), label);

            float inputX = r.Min.x + labelW + ui_scale::s(12.f);
            float inputW = r.Max.x - inputX - ui_scale::s(100.f);
            ImGui::SetCursorScreenPos(ImVec2(inputX, r.Min.y + ui_scale::s(2.f)));
            ImGui::PushItemWidth(inputW);
            ImGui::InputText("##new_cfg_name", new_cfg_name, sizeof(new_cfg_name));
            ImGui::PopItemWidth();

            float btnX = r.Max.x - ui_scale::s(90.f);
            ImGui::SetCursorScreenPos(ImVec2(btnX, r.Min.y + ui_scale::s(1.f)));
            if (ImGui::Button("Create", ImVec2(ui_scale::s(80.f), ui_scale::s(24.f)))) {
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
            if (ImGui::IsItemActive() || ImGui::IsItemHovered()) blocks_window_drag = true;
        }

        // Загрузка конфига
        {
            ImRect r = nxt();
            float labelW = ui_scale::s(90.f);
            ImVec2 textPos = { r.Min.x + ui_scale::s(12.f), r.GetCenter().y - ImGui::GetFontSize() * 0.5f };
            ImFont* f = fonts::inter(13.f);
            if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* label = "Load config:";
            ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, label);
            dl->AddText(f, fs, textPos, ImGui::GetColorU32(colors::text), label);

            float comboX = r.Min.x + labelW + ui_scale::s(12.f);
            float comboW = r.Max.x - comboX - ui_scale::s(190.f);
            ImGui::SetCursorScreenPos(ImVec2(comboX, r.Min.y + ui_scale::s(1.f)));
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
            }
            ImGui::PopItemWidth();

            float btnY = r.Min.y + ui_scale::s(1.f);
            float btnW = ui_scale::s(55.f);
            float btnH = ui_scale::s(24.f);
            float x = r.Max.x - btnW * 3 - ui_scale::s(12.f);

            ImGui::SetCursorScreenPos(ImVec2(x, btnY));
            if (ImGui::Button("Load", ImVec2(btnW, btnH))) {
                if (!selected_cfg.empty()) {
                    configs->loadcfg(selected_cfg.c_str());
                }
            }
            if (ImGui::IsItemActive() || ImGui::IsItemHovered()) blocks_window_drag = true;

            x += btnW + ui_scale::s(4.f);
            ImGui::SetCursorScreenPos(ImVec2(x, btnY));
            if (ImGui::Button("Save", ImVec2(btnW, btnH))) {
                if (!selected_cfg.empty()) {
                    configs->savecfg(selected_cfg.c_str());
                }
            }
            if (ImGui::IsItemActive() || ImGui::IsItemHovered()) blocks_window_drag = true;

            x += btnW + ui_scale::s(4.f);
            ImGui::SetCursorScreenPos(ImVec2(x, btnY));
            if (ImGui::Button("Del", ImVec2(btnW, btnH))) {
                if (!selected_cfg.empty()) {
                    configs->deletecfg(selected_cfg.c_str());
                    refreshConfigs();
                    selected_cfg = "";
                    current_cfg = -1;
                }
            }
            if (ImGui::IsItemActive() || ImGui::IsItemHovered()) blocks_window_drag = true;
        }

        // Обновить список
        {
            ImRect r = nxt();
            ImGuiID iid = ImGui::GetID("##refresh_cfg");
            ImGui::ItemAdd(r, iid);
            bool hov = false, held = false;
            bool pressed = ImGui::ButtonBehavior(r, iid, &hov, &held);
            if (hov || held) blocks_window_drag = true;
            if (hov) dl->AddRectFilled(r.Min, r.Max, ImGui::GetColorU32(ImVec4(colors::accent.x, colors::accent.y, colors::accent.z, 0.15f)), ui_scale::s(6.f));
            ImFont* f = fonts::inter(13.f);
            if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            const char* lab = "Refresh config list";
            ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.f, lab);
            dl->AddText(f, fs, ImVec2(r.Min.x + ui_scale::s(12.f), r.GetCenter().y - ts.y * 0.5f),
                ImGui::GetColorU32(hov ? colors::accent : colors::text), lab);
            if (pressed) refreshConfigs();
        }

        // Текущий конфиг
        {
            ImRect r = nxt();
            ImFont* f = fonts::inter(12.f);
            if (!f) f = ImGui::GetFont();
            float fs = fonts::size(f);
            char buf[128];
            if (!selected_cfg.empty()) {
                snprintf(buf, sizeof(buf), "Current config: %s", selected_cfg.c_str());
            }
            else {
                snprintf(buf, sizeof(buf), "Current config: none");
            }
            dl->AddText(f, fs, ImVec2(r.Min.x + ui_scale::s(12.f), r.GetCenter().y - fs * 0.5f),
                ImGui::GetColorU32(colors::text_muted), buf);
        }

        settings_panel::finalize_scroll(cp.y + settings_panel::panel_block_h("Configs", 5));
    }
}