#pragma once
// fonts.h
#pragma once

#include "ImGui/imgui.h"

namespace fonts
{
    // Инициализация/завершение
    void init();
    void shutdown();

    // Синхронизация масштаба
    void sync_ui_scale(float scale);

    // Преобразование дизайн-размера в пиксели
    float design_to_pixel(float d);

    // Получение размера шрифта (БЕЗ FontSize!)
    float size(ImFont* font);

    // Получение шрифтов по размеру
    ImFont* inter(float design_size = 13.f, bool bold = false);

    // Иконки
    ImFont* icon(float design_size = 13.f);

    // Логотип
    ImFont* logo(float design_size = 13.f);
}