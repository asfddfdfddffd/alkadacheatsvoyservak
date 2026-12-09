#pragma once
#include "Cheat.h"

// ESP Drawing Helpers
void DrawESPBox(ImDrawList* dl, float x, float y, float w, float h, ImU32 color, int style);
ImU32 GetHealthBarColor(float frac, ImU32 defaultColor, bool dynamicColor);
ImU32 GetWeaponDrawColor(uint32_t hash, ImColor defaultCol);
ImU32 GetArrowDrawColor(uint32_t hash, ImColor defaultCol);
ImU32 GetWeaponIconDrawColor(uint32_t hash, ImColor defaultCol);
ImU32 GetDropWeaponDrawColor(uint32_t hash, ImColor defaultCol);
void RenderDropWeapons(CPed* pLocal, Matrix& ViewMatrix);
