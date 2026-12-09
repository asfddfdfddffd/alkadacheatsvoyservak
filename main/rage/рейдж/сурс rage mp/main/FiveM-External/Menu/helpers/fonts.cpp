// fonts.cpp
#include "fonts.h"
#include "../../Utils/Globals/namespace.h"

namespace fonts
{
    void init() {}
    void shutdown() {}
    void sync_ui_scale(float) {}
    float design_to_pixel(float d) { return d; }

    // ИСПРАВЛЕНО: используем ImGui::GetFontSize() вместо FontSize
    float size(ImFont* font)
    {
        if (font)
            return ImGui::GetFontSize();  // <-- Вместо font->FontSize
        return 13.f;
    }

    // map design sizes -> our loaded fonts
    ImFont* inter(float design_size, bool bold)
    {
        if (bold)
            return ::fonts::semibold ? ::fonts::semibold : ImGui::GetFont();
        if (design_size <= 11.f)
            return ::fonts::medium ? ::fonts::medium : ImGui::GetFont();
        return ::fonts::MontSerrat ? ::fonts::MontSerrat : ImGui::GetFont();
    }

    // icon font - return default
    ImFont* icon(float)
    {
        return ImGui::GetFont();
    }

    ImFont* logo(float)
    {
        return ::fonts::semibold ? ::fonts::semibold : ImGui::GetFont();
    }
}