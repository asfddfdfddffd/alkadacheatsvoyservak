#include "ESP.h"
#include "SDK/weapon.hpp"
#include "SDK/weapon_icons.h"
#include "../Menu/helpers/fonts.h"
#include <string>
#include <cmath>

void DrawESPBox(ImDrawList* dl, float x, float y, float w, float h, ImU32 color, int style) {
    if (!dl) return;
    if (style == 0) {
        // Corner Box Style
        float cx = w * 0.25f;
        float cy = h * 0.25f;
        ImU32 shadow = IM_COL32(0, 0, 0, 180);
        float t = 1.5f;

        auto L = [&](ImVec2 a, ImVec2 b, ImU32 c, float th) { dl->AddLine(a, b, c, th); };
        // Outlines / Shadows
        L({ x - 1, y - 1 }, { x + cx, y - 1 }, shadow, t + 1.f);
        L({ x - 1, y - 1 }, { x - 1, y + cy }, shadow, t + 1.f);
        L({ x + w + 1, y - 1 }, { x + w - cx, y - 1 }, shadow, t + 1.f);
        L({ x + w + 1, y - 1 }, { x + w + 1, y + cy }, shadow, t + 1.f);
        L({ x - 1, y + h + 1 }, { x + cx, y + h + 1 }, shadow, t + 1.f);
        L({ x - 1, y + h + 1 }, { x - 1, y + h - cy }, shadow, t + 1.f);
        L({ x + w + 1, y + h + 1 }, { x + w - cx, y + h + 1 }, shadow, t + 1.f);
        L({ x + w + 1, y + h + 1 }, { x + w + 1, y + h - cy }, shadow, t + 1.f);

        // Main Box Lines
        L({ x, y }, { x + cx, y }, color, t);
        L({ x, y }, { x, y + cy }, color, t);
        L({ x + w, y }, { x + w - cx, y }, color, t);
        L({ x + w, y }, { x + w, y + cy }, color, t);
        L({ x, y + h }, { x + cx, y + h }, color, t);
        L({ x, y + h }, { x, y + h - cy }, color, t);
        L({ x + w, y + h }, { x + w - cx, y + h }, color, t);
        L({ x + w, y + h }, { x + w, y + h - cy }, color, t);
    } else {
        // Standard Full Rect Box
        dl->AddRect({ x - 1.f, y - 1.f }, { x + w + 1.f, y + h + 1.f }, IM_COL32(0, 0, 0, 180), 0.f, 0, 1.5f);
        dl->AddRect({ x, y }, { x + w, y + h }, color, 0.f, 0, 1.5f);
        dl->AddRect({ x + 1.f, y + 1.f }, { x + w - 1.f, y + h - 1.f }, IM_COL32(0, 0, 0, 180), 0.f, 0, 1.5f);
    }
}

ImU32 GetHealthBarColor(float frac, ImU32 defaultColor, bool dynamicColor) {
    if (!dynamicColor) return defaultColor;
    if (frac > 0.65f) return IM_COL32(50, 205, 50, 255);
    if (frac > 0.35f) return IM_COL32(255, 165, 0, 255);
    return IM_COL32(235, 45, 60, 255);
}

ImU32 GetWeaponDrawColor(uint32_t hash, ImColor defaultCol) {
    auto it = g_wepCustomColors.find(hash);
    if (it != g_wepCustomColors.end()) {
        return (ImU32)ImColor(it->second);
    }
    return (ImU32)defaultCol;
}

ImU32 GetArrowDrawColor(uint32_t hash, ImColor defaultCol) {
    auto it = g_arrowCustomColors.find(hash);
    if (it != g_arrowCustomColors.end()) {
        return (ImU32)ImColor(it->second);
    }
    return (ImU32)defaultCol;
}

ImU32 GetWeaponIconDrawColor(uint32_t hash, ImColor defaultCol) {
    auto it = g_wepIconCustomColors.find(hash);
    if (it != g_wepIconCustomColors.end()) {
        return (ImU32)ImColor(it->second);
    }
    return (ImU32)defaultCol;
}

ImU32 GetDropWeaponDrawColor(uint32_t hash, ImColor defaultCol) {
    auto it = g_dropWeaponColors.find(hash);
    if (it != g_dropWeaponColors.end()) {
        return (ImU32)ImColor(it->second);
    }
    return (ImU32)defaultCol;
}

void Cheat::RenderESP() {
    if (g.ESP_HoldKey && !IsKeyDown(g.ESP_HoldKeyCode)) return;
    if (!ViewPort) {
        ViewPort = m.Read<uintptr_t>(m.BaseAddress + offset::ViewPort);
    }
    if (!m.MultiplayerBase) {
        m.MultiplayerBase = m.GetModuleBase("multiplayer.dll");
    }
    CPed* pLocal = &local;
    uintptr_t curGWorld = m.Read<uintptr_t>(m.BaseAddress + offset::GameWorld);
    uintptr_t curLocal = curGWorld ? m.Read<uintptr_t>(curGWorld + 0x8) : 0;
    if (curLocal) local.ptr = curLocal;
    Matrix ViewMatrix = m.Read<Matrix>(ViewPort + 0x24C);
    if (!pLocal->Update()) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    // Cache camera angle once before entity loop
    uintptr_t cam = m.Read<uintptr_t>(m.BaseAddress + offset::Camera);
    Vector3 ang = m.Read<Vector3>(cam + 0x3D0);
    float rot = acosf(ang.x) * 180.f / IM_PI;
    if (asinf(ang.y) * 180.f / IM_PI < 0.f) rot *= -1.f;
    float fwd = DirectX::XMConvertToRadians(rot);
    float cx = cosf(fwd), sx = sinf(fwd);
    ImVec2 cen(ImGui::GetIO().DisplaySize.x * .5f, ImGui::GetIO().DisplaySize.y * .5f);

    std::vector<CPed> localEntityList;
    {
        std::lock_guard<std::mutex> lock(this->entityListMutex);
        localEntityList = this->EntityList;
    }

    bool heavyDetectedThisFrame = false;
    int adminsNearby = 0;
    for (auto& ped : localEntityList) {
        CPed* pEntity = &ped;
        if (pEntity == pLocal || pEntity->ptr == pLocal->ptr || (curLocal && pEntity->ptr == curLocal)) continue;
        if (g.IgnoreDead && pEntity->isDead()) continue;

        float pDist = GetDistance(pEntity->m_pVecPosition, pLocal->m_pVecPosition);
        if (pDist < 1.5f || pDist >= 1000.f) continue;

        bool isAdmin = pEntity->IsAdmin() || (g.Admins.count(pEntity->ptr) > 0);
        if (isAdmin) adminsNearby++;

        uint32_t wepHash = pEntity->get_weaponhash();
        if (wepHash == 0xC472FE2 || wepHash == 0xA914799 || wepHash == 0xA7F58E0C) {
            heavyDetectedThisFrame = true;
        }
        std::string wepName = weapons::get_weapon_name(wepHash);

        ImU32 wepTextCol = GetWeaponDrawColor(wepHash, g.ESP_WeaponColor);
        ImU32 arrowCol = isAdmin ? (ImU32)g.AdminESP_BoxColor : GetArrowDrawColor(wepHash, g.ESP_ArrowColor);

        // Arrows Indicator
        if (g.ESP_Arrows) {
            float dx = pEntity->m_pVecPosition.x - pLocal->m_pVecPosition.x;
            float dy = pEntity->m_pVecPosition.y - pLocal->m_pVecPosition.y;
            float rx = dy * cx - dx * sx, ry = dx * cx + dy * sx;
            ImVec2 dir(-rx, -ry);
            float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
            if (len > 0.001f) { dir.x /= len; dir.y /= len; }
            float ang2 = atan2f(dir.y, dir.x);
            ImVec2 apos(cen.x + dir.x * g.ESP_ArrowFOV, cen.y + dir.y * g.ESP_ArrowFOV);
            float ARROW_SIZE = g.ESP_ArrowSize;

            if ((arrowCol >> 24) > 0 && g.ESP_ArrowColor.Value.w > 0.001f) {
                float tip_x = apos.x + cosf(ang2) * ARROW_SIZE;
                float tip_y = apos.y + sinf(ang2) * ARROW_SIZE;
                float left_x = apos.x + cosf(ang2 + 2.3f) * ARROW_SIZE * 1.5f;
                float left_y = apos.y + sinf(ang2 + 2.3f) * ARROW_SIZE * 1.5f;
                float right_x = apos.x + cosf(ang2 - 2.3f) * ARROW_SIZE * 1.5f;
                float right_y = apos.y + sinf(ang2 - 2.3f) * ARROW_SIZE * 1.5f;
                dl->AddTriangleFilled(
                    ImVec2(tip_x, tip_y),
                    ImVec2(left_x, left_y),
                    ImVec2(right_x, right_y),
                    arrowCol
                );
            }

            if (g.ESP_ArrowWeaponIcon && wepHash != 0 && wepHash != 0xA2719263) {
                int aiw = 0, aih = 0;
                ID3D11ShaderResourceView* aIconSrv = weapon_icons::get(wepHash, &aiw, &aih);
                if (aIconSrv) {
                    float aDispH = g.ESP_ArrowWeaponIconSize;
                    float aAspect = (aih > 0) ? ((float)aiw / (float)aih) : 2.5f;
                    float aDispW = aDispH * aAspect;
                    float distFromTip = ARROW_SIZE * 1.5f + aDispW * 0.5f + 4.f;
                    ImVec2 icoCenter(apos.x + dir.x * distFromTip, apos.y + dir.y * distFromTip);
                    ImVec2 pMin(icoCenter.x - aDispW * 0.5f, icoCenter.y - aDispH * 0.5f);
                    ImVec2 pMax(icoCenter.x + aDispW * 0.5f, icoCenter.y + aDispH * 0.5f);
                    ImU32 aIcoCol = isAdmin ? (ImU32)g.AdminESP_WeaponIconColor : GetWeaponIconDrawColor(wepHash, g.ESP_WeaponIconColor);
                    dl->AddImage((ImTextureID)aIconSrv, { pMin.x + 1.f, pMin.y + 1.f }, { pMax.x + 1.f, pMax.y + 1.f }, { 0, 0 }, { 1, 1 }, IM_COL32(0, 0, 0, 180));
                    dl->AddImage((ImTextureID)aIconSrv, pMin, pMax, { 0, 0 }, { 1, 1 }, aIcoCol);
                }
            }
        }

        Vector2 pBase{}, pHead{}, pNeck{}, pLF{}, pRF{};
        if (!WorldToScreen(ViewMatrix, pEntity->m_pVecPosition, pBase) ||
            !WorldToScreen(ViewMatrix, pEntity->BoneList[HEAD], pHead) ||
            !WorldToScreen(ViewMatrix, pEntity->BoneList[NECK], pNeck) ||
            !WorldToScreen(ViewMatrix, pEntity->BoneList[LEFTFOOT], pLF) ||
            !WorldToScreen(ViewMatrix, pEntity->BoneList[RIGHTFOOT], pRF)) continue;

        float hn = pNeck.y - pHead.y;
        float pTop = pHead.y - hn * 2.5f;
        float pBottom = (pLF.y > pRF.y ? pLF.y : pRF.y) * 1.001f;
        float pHeight = pBottom - pTop;
        float pWidth = ImMax(pHeight / 4.f, 6.f);

        bool isFriend = !isAdmin && (g.Friends.count(pEntity->ptr) > 0);
        if (isAdmin && !g.AdminESP_Enabled) continue;
        if (isFriend && !g.FriendESP_Enabled) continue;
        if (!isAdmin && !isFriend && !g.ESP) continue;
        if (pDist > g.ESP_RenderDistance) continue;

        bool isTargeted = (g.ESP_TargetColorEnable && this->currentTargetPtr != 0 && pEntity->ptr == this->currentTargetPtr);

        bool isVis = g.ESP_VisibleCheck ? pEntity->IsVisible() : false;

        ImU32 boxCol = isTargeted ? (ImU32)g.ESP_TargetColor :
                       (isAdmin ? (ImU32)g.AdminESP_BoxColor :
                       (isFriend ? (ImU32)g.FriendESP_BoxColor :
                       (g.ESP_VisibleCheck ? (isVis ? (ImU32)g.ESP_BoxColor_Visible : (ImU32)g.ESP_BoxColor_Invisible) : (ImU32)g.ESP_BoxColor)));

        ImU32 skelCol = isTargeted ? (ImU32)g.ESP_TargetColor :
                        (isAdmin ? (ImU32)g.AdminESP_SkeletonColor :
                        (isFriend ? (ImU32)g.FriendESP_SkeletonColor :
                        (g.ESP_VisibleCheck ? (isVis ? (ImU32)g.ESP_SkeletonColor_Visible : (ImU32)g.ESP_SkeletonColor_Invisible) : (ImU32)g.ESP_SkeletonColor)));

        // 1. Box
        bool showBox = isAdmin ? g.AdminESP_Box : (isFriend ? g.FriendESP_Box : g.ESP_Box);
        if (showBox) {
            if (!isAdmin && !isFriend && g.ESP_BoxFill) {
                dl->AddRectFilled(ImVec2(pBase.x - pWidth, pTop), ImVec2(pBase.x + pWidth, pTop + pHeight), (ImU32)g.ESP_BoxFillColor);
            }
            int boxStyle = isAdmin ? g.AdminESP_BoxStyle : (isFriend ? g.FriendESP_BoxStyle : g.ESP_BoxStyle);
            DrawESPBox(dl, pBase.x - pWidth, pTop, pWidth * 2.f, pHeight, boxCol, boxStyle);
        }

        // 2. Skeleton
        bool showSkel = isAdmin ? g.AdminESP_Skeleton : (isFriend ? g.FriendESP_Skeleton : g.ESP_Skeleton2);
        if (showSkel) {
            pEntity->draw_skeleton(skelCol, ViewMatrix, g.ESP_SkeletonThickness, g.ESP_SkeletonLOD, pDist);
        }

        // 3. Dynamic 4-side Layout Engine for Bars & Text
        float leftOff = 4.f;
        float rightOff = 4.f;
        float topOff = 4.f;
        float bottomOff = 4.f;
        const float barThick = 3.f;

        float hpFrac = pEntity->GetRealHealthFraction();
        float armorFrac = ImClamp(pEntity->m_fArmor / 100.f, 0.f, 1.f);

        auto drawBarAtPos = [&](int pos, float frac, ImU32 col) {
            switch (pos) {
            case 0: { // Left
                float bx = pBase.x - pWidth - leftOff - barThick;
                float by = pTop;
                float bh = pHeight;
                dl->AddRectFilled({ bx, by }, { bx + barThick, by + bh }, IM_COL32(0, 0, 0, 240));
                float fillH = bh * frac;
                if (fillH > 0.f) {
                    dl->AddRectFilled({ bx, by + bh - fillH }, { bx + barThick, by + bh }, col);
                }
                leftOff += barThick + 4.f;
                break;
            }
            case 1: { // Right
                float bx = pBase.x + pWidth + rightOff;
                float by = pTop;
                float bh = pHeight;
                dl->AddRectFilled({ bx, by }, { bx + barThick, by + bh }, IM_COL32(0, 0, 0, 240));
                float fillH = bh * frac;
                if (fillH > 0.f) {
                    dl->AddRectFilled({ bx, by + bh - fillH }, { bx + barThick, by + bh }, col);
                }
                rightOff += barThick + 4.f;
                break;
            }
            case 2: { // Bottom
                float bx = pBase.x - pWidth;
                float bw = pWidth * 2.f;
                float by = pBottom + bottomOff;
                dl->AddRectFilled({ bx, by }, { bx + bw, by + barThick }, IM_COL32(0, 0, 0, 240));
                float fillW = bw * frac;
                if (fillW > 0.f) {
                    dl->AddRectFilled({ bx, by }, { bx + fillW, by + barThick }, col);
                }
                bottomOff += barThick + 3.f;
                break;
            }
            case 3: { // Top
                float bx = pBase.x - pWidth;
                float bw = pWidth * 2.f;
                float by = pTop - topOff - barThick;
                dl->AddRectFilled({ bx, by }, { bx + bw, by + barThick }, IM_COL32(0, 0, 0, 240));
                float fillW = bw * frac;
                if (fillW > 0.f) {
                    dl->AddRectFilled({ bx, by }, { bx + fillW, by + barThick }, col);
                }
                topOff += barThick + 3.f;
                break;
            }
            }
        };

        // Render Health Bar
        bool showHP = isAdmin ? g.AdminESP_HealthBar : (isFriend ? g.FriendESP_HealthBar : g.ESP_HealthBar);
        if (showHP) {
            int hpPos = isAdmin ? g.AdminESP_HealthBarPos : (isFriend ? g.FriendESP_HealthBarPos : g.ESP_HealthBarPos);
            bool dynCol = isAdmin ? g.AdminESP_HealthDynamicColor : (isFriend ? g.FriendESP_HealthDynamicColor : g.ESP_HealthDynamicColor);
            ImColor defCol = isAdmin ? g.AdminESP_HealthColor : (isFriend ? g.FriendESP_HealthColor : g.ESP_HealthColor);
            ImU32 hpCol = GetHealthBarColor(hpFrac, (ImU32)defCol, dynCol);
            drawBarAtPos(hpPos, hpFrac, hpCol);
        }

        // Render Armor Bar
        bool showArmor = (isAdmin ? g.AdminESP_ArmorBar : (isFriend ? g.FriendESP_ArmorBar : g.ESP_ArmorBar)) && pEntity->m_fArmor > 0;
        if (showArmor) {
            int arPos = isAdmin ? g.AdminESP_ArmorBarPos : (isFriend ? g.FriendESP_ArmorBarPos : g.ESP_ArmorBarPos);
            ImU32 arCol = isAdmin ? (ImU32)g.AdminESP_ArmorColor : (isFriend ? (ImU32)g.FriendESP_ArmorColor : (ImU32)g.ESP_ArmorColor);
            drawBarAtPos(arPos, armorFrac, arCol);
        }

        // Text Elements Setup
        ImFont* tFont = fonts::inter(13.f);
        if (!tFont) tFont = ImGui::GetFont();
        float textFs = ImClamp(pHeight * 0.11f, 10.f, 14.f);

        auto drawTextAtPos = [&](int pos, const char* txt, ImU32 col) {
            if (!txt || !txt[0]) return;
            ImVec2 ts = tFont->CalcTextSizeA(textFs, FLT_MAX, 0.f, txt);
            switch (pos) {
            case 0: { // Left
                float tx = pBase.x - pWidth - leftOff - ts.x;
                float ty = pTop + (pHeight - ts.y) * 0.5f;
                dl->AddText(tFont, textFs, { tx + 1.f, ty + 1.f }, IM_COL32(0, 0, 0, 200), txt);
                dl->AddText(tFont, textFs, { tx, ty }, col, txt);
                leftOff += ts.x + 4.f;
                break;
            }
            case 1: { // Right
                float tx = pBase.x + pWidth + rightOff;
                float ty = pTop + (pHeight - ts.y) * 0.5f;
                dl->AddText(tFont, textFs, { tx + 1.f, ty + 1.f }, IM_COL32(0, 0, 0, 200), txt);
                dl->AddText(tFont, textFs, { tx, ty }, col, txt);
                rightOff += ts.x + 4.f;
                break;
            }
            case 2: { // Bottom
                float tx = pBase.x - ts.x * 0.5f;
                float ty = pBottom + bottomOff;
                dl->AddText(tFont, textFs, { tx + 1.f, ty + 1.f }, IM_COL32(0, 0, 0, 200), txt);
                dl->AddText(tFont, textFs, { tx, ty }, col, txt);
                bottomOff += ts.y + 2.f;
                break;
            }
            case 3: { // Top
                float tx = pBase.x - ts.x * 0.5f;
                float ty = pTop - topOff - ts.y;
                dl->AddText(tFont, textFs, { tx + 1.f, ty + 1.f }, IM_COL32(0, 0, 0, 200), txt);
                dl->AddText(tFont, textFs, { tx, ty }, col, txt);
                topOff += ts.y + 2.f;
                break;
            }
            }
        };

        auto drawImageAtPos = [&](int pos, ID3D11ShaderResourceView* srv, float iw, float ih, ImU32 col) {
            if (!srv || iw <= 0.f || ih <= 0.f) return;
            switch (pos) {
            case 0: { // Left
                float tx = pBase.x - pWidth - leftOff - iw;
                float ty = pTop + (pHeight - ih) * 0.5f;
                dl->AddImage((ImTextureID)srv, { tx + 1.f, ty + 1.f }, { tx + iw + 1.f, ty + ih + 1.f }, { 0, 0 }, { 1, 1 }, IM_COL32(0, 0, 0, 180));
                dl->AddImage((ImTextureID)srv, { tx, ty }, { tx + iw, ty + ih }, { 0, 0 }, { 1, 1 }, col);
                leftOff += iw + 4.f;
                break;
            }
            case 1: { // Right
                float tx = pBase.x + pWidth + rightOff;
                float ty = pTop + (pHeight - ih) * 0.5f;
                dl->AddImage((ImTextureID)srv, { tx + 1.f, ty + 1.f }, { tx + iw + 1.f, ty + ih + 1.f }, { 0, 0 }, { 1, 1 }, IM_COL32(0, 0, 0, 180));
                dl->AddImage((ImTextureID)srv, { tx, ty }, { tx + iw, ty + ih }, { 0, 0 }, { 1, 1 }, col);
                rightOff += iw + 4.f;
                break;
            }
            case 2: { // Bottom (under player)
                float tx = pBase.x - iw * 0.5f;
                float ty = pBottom + bottomOff;
                dl->AddImage((ImTextureID)srv, { tx + 1.f, ty + 1.f }, { tx + iw + 1.f, ty + ih + 1.f }, { 0, 0 }, { 1, 1 }, IM_COL32(0, 0, 0, 180));
                dl->AddImage((ImTextureID)srv, { tx, ty }, { tx + iw, ty + ih }, { 0, 0 }, { 1, 1 }, col);
                bottomOff += ih + 3.f;
                break;
            }
            case 3: { // Top
                float tx = pBase.x - iw * 0.5f;
                float ty = pTop - topOff - ih;
                dl->AddImage((ImTextureID)srv, { tx + 1.f, ty + 1.f }, { tx + iw + 1.f, ty + ih + 1.f }, { 0, 0 }, { 1, 1 }, IM_COL32(0, 0, 0, 180));
                dl->AddImage((ImTextureID)srv, { tx, ty }, { tx + iw, ty + ih }, { 0, 0 }, { 1, 1 }, col);
                topOff += ih + 3.f;
                break;
            }
            }
        };

        
        auto renderDistance = [&]() {
            bool showDist = isAdmin ? g.AdminESP_Distance : (isFriend ? g.FriendESP_Distance : g.ESP_Distance);
            if (showDist) {
                std::string dStr = std::to_string((int)pDist) + "m";
                int distPos = isAdmin ? g.AdminESP_DistancePos : (isFriend ? g.FriendESP_DistancePos : g.ESP_DistancePos);
                ImU32 distCol = isAdmin ? (ImU32)g.AdminESP_DistanceColor : (isFriend ? (ImU32)g.FriendESP_DistanceColor : (ImU32)g.ESP_DistanceColor);
                drawTextAtPos(distPos, dStr.c_str(), distCol);
            }
        };

        auto renderWeapon = [&]() {
            bool showWeapon = (isAdmin ? g.AdminESP_Weapon : (isFriend ? g.FriendESP_Weapon : g.ESP_Weapon)) && !wepName.empty();
            if (showWeapon) {
                int wepPos = isAdmin ? g.AdminESP_WeaponPos : (isFriend ? g.FriendESP_WeaponPos : g.ESP_WeaponPos);
                ImU32 finalWepCol = isAdmin ? (ImU32)g.AdminESP_WeaponColor : (isFriend ? (ImU32)g.FriendESP_WeaponColor : wepTextCol);
                drawTextAtPos(wepPos, wepName.c_str(), finalWepCol);
            }
        };

        auto renderWeaponIcon = [&]() {
            bool showWepIcon = isAdmin ? g.AdminESP_WeaponIcon : (isFriend ? g.FriendESP_WeaponIcon : g.ESP_WeaponIcon);
            if (!showWepIcon || wepHash == 0 || wepHash == 0xA2719263) return;
            int iw = 0, ih = 0;
            ID3D11ShaderResourceView* iconSrv = weapon_icons::get(wepHash, &iw, &ih);
            if (!iconSrv) return;
            float iconBase = g.ESP_WeaponIconSize;
            float dispH = ImClamp(pHeight * 0.16f * (iconBase / 20.f), 10.f, iconBase * 1.5f);
            float aspect = (ih > 0) ? ((float)iw / (float)ih) : 2.5f;
            float dispW = dispH * aspect;
            int icoPos = isAdmin ? g.AdminESP_WeaponIconPos : (isFriend ? g.FriendESP_WeaponIconPos : g.ESP_WeaponIconPos);
            ImU32 finalIcoCol = isAdmin ? (ImU32)g.AdminESP_WeaponIconColor : (isFriend ? (ImU32)g.FriendESP_WeaponIconColor : GetWeaponIconDrawColor(wepHash, g.ESP_WeaponIconColor));
            drawImageAtPos(icoPos, iconSrv, dispW, dispH, finalIcoCol);
        };

        if (g.ESP_TextOrder == 0) {
            renderDistance();
            renderWeapon();
            renderWeaponIcon();
        } else {
            renderWeapon();
            renderDistance();
            renderWeaponIcon();
        }

        auto getSnaplineOrigin = [](int origin) -> ImVec2 {
            ImGuiIO& io = ImGui::GetIO();
            if (origin == 1) return ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f); // Center
            if (origin == 2) return ImVec2(io.DisplaySize.x * 0.5f, 0.f); // Top
            return ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y); // Bottom (default)
        };

        // Render Snapline
        if (isAdmin && g.AdminESP_Line) {
            dl->AddLine(getSnaplineOrigin(0), { pBase.x, pBottom }, (ImU32)g.AdminESP_LineColor, 1.5f);
        } else if (isFriend && g.FriendESP_Line) {
            dl->AddLine(getSnaplineOrigin(g.FriendESP_LineOrigin), { pBase.x, pBottom }, (ImU32)g.FriendESP_LineColor, 1.5f);
        } else if (g.ESP_Line) {
            dl->AddLine(getSnaplineOrigin(g.ESP_LineOrigin), { pBase.x, pBottom }, (ImU32)boxCol, 1.5f);
        }
    }

    this->countadmins = adminsNearby;
    g.HeavyDetectedActive = heavyDetectedThisFrame;

    RenderDropWeapons(pLocal, ViewMatrix);
}

struct CachedDropItem {
    Vector3 pos;
    uint32_t effectiveHash;
    uint32_t weaponHash;
    uint32_t modelHash;
    bool isWeapon;
    bool isCustom;
    std::string customName;
    bool customLine;
    ImU32 customNameColor;
    ImU32 customLineColor;
};

static std::vector<CachedDropItem> s_dropCache;
static ULONGLONG s_lastDropScan = 0;

void RenderDropWeapons(CPed* pLocal, Matrix& ViewMatrix) {
    if (!g.ESP_DropWeapons && !g.HashESP_Enabled) return;
    if (!pLocal) return;

    ULONGLONG now = GetTickCount64();
    if (now - s_lastDropScan >= 250) {
        s_lastDropScan = now;
        s_dropCache.clear();

        uintptr_t GWorld = m.Read<uintptr_t>(m.BaseAddress + offset::GameWorld);
        if (GWorld) {
            uintptr_t ObjectListPtr = m.Read<uintptr_t>(GWorld + 0x8);
            if (ObjectListPtr) {
                int maxObjects = m.Read<int>(ObjectListPtr + 0x110);
                uintptr_t ObjectListAddr = m.Read<uintptr_t>(ObjectListPtr + 0x100);
                if (ObjectListAddr) {
                    float maxDist = g.HashESP_Enabled ? g.HashESP_MaxDist : g.ESP_DropWeaponMaxDist;
                    if (g.HashESP_Enabled && g.ESP_DropWeapons) {
                        maxDist = max(g.HashESP_MaxDist, g.ESP_DropWeaponMaxDist);
                    }
                    for (int i = 0; i < maxObjects && i < 1024; i++) {
                        uintptr_t obj = m.Read<uintptr_t>(ObjectListAddr + (i * 0x10));
                        if (!obj) continue;

                        uint32_t modelHash = m.Read<uint32_t>(obj + 0x30);
                        if (modelHash == 0) continue;

                        uint32_t weaponHash = 0;
                        bool isWeapon = false;

                        for (int w = 0; w < k_all_weps_count; w++) {
                            if (modelHash == k_all_weps[w].hash) {
                                isWeapon = true;
                                weaponHash = k_all_weps[w].hash;
                                break;
                            }
                        }

                        if (!isWeapon) {
                            uintptr_t weaponPtr = m.Read<uintptr_t>(obj + 0x40);
                            if (weaponPtr) {
                                uint32_t hash = m.Read<uint32_t>(weaponPtr + 0x20);
                                for (int w = 0; w < k_all_weps_count; w++) {
                                    if (k_all_weps[w].hash == hash) {
                                        isWeapon = true;
                                        weaponHash = hash;
                                        break;
                                    }
                                }
                                if (!isWeapon && hash != 0) {
                                    weaponHash = hash;
                                }
                            }
                        }

                        Vector3 pos = m.Read<Vector3>(obj + 0x50);
                        float dist = GetDistance(pos, pLocal->m_pVecPosition);
                        if (dist > maxDist || dist < 0.5f) continue;

                        uint32_t effectiveHash = (weaponHash != 0) ? weaponHash : modelHash;

                        const CustomHashEntry* matchedCustom = nullptr;
                        if (g.HashESP_Enabled) {
                            for (const auto& entry : g.CustomHashes) {
                                if (entry.hash == 0) continue;
                                if (entry.hash == modelHash || (weaponHash != 0 && entry.hash == weaponHash)) {
                                    matchedCustom = &entry;
                                    break;
                                }
                            }
                        }

                        if (!matchedCustom) {
                            bool shouldRender = false;
                            if (g.HashESP_Enabled && g.HashESP_ShowAll) {
                                shouldRender = true;
                            } else if (g.ESP_DropWeapons && isWeapon) {
                                shouldRender = true;
                            }
                            if (!shouldRender) continue;
                        }

                        CachedDropItem item{};
                        item.pos = pos;
                        item.effectiveHash = effectiveHash;
                        item.weaponHash = weaponHash;
                        item.modelHash = modelHash;
                        item.isWeapon = isWeapon;
                        if (matchedCustom) {
                            item.isCustom = true;
                            item.customName = matchedCustom->name;
                            item.customLine = matchedCustom->line;
                            item.customNameColor = (ImU32)matchedCustom->nameColor;
                            item.customLineColor = (ImU32)matchedCustom->lineColor;
                        }
                        s_dropCache.push_back(item);
                    }
                }
            }
        }
    }

    auto* dl = ImGui::GetBackgroundDrawList();
    ImFont* font = fonts::inter(13.f);
    if (!font) font = ImGui::GetFont();
    float fontSize = fonts::size(font);

    float maxDist = g.HashESP_Enabled ? g.HashESP_MaxDist : g.ESP_DropWeaponMaxDist;
    if (g.HashESP_Enabled && g.ESP_DropWeapons) {
        maxDist = max(g.HashESP_MaxDist, g.ESP_DropWeaponMaxDist);
    }

    for (const auto& item : s_dropCache) {
        float dist = GetDistance(item.pos, pLocal->m_pVecPosition);
        if (dist > maxDist || dist < 0.5f) continue;

        Vector2 screenPos;
        if (!WorldToScreen(ViewMatrix, item.pos, screenPos)) continue;

        std::string displayName = "";
        ImU32 textCol = 0;
        bool drawLine = false;
        ImU32 lineCol = 0;

        if (item.isCustom) {
            displayName = item.customName;
            if (g.HashESP_ShowAll) {
                char hbuf[32];
                sprintf_s(hbuf, " [0x%08X]", item.effectiveHash);
                displayName += hbuf;
            }
            displayName += " | " + std::to_string((int)dist) + "m";
            textCol = item.customNameColor;
            drawLine = item.customLine;
            lineCol = item.customLineColor;
        } else if (g.HashESP_Enabled && g.HashESP_ShowAll) {
            std::string baseName = "";
            for (int w = 0; w < k_all_weps_count; w++) {
                if (k_all_weps[w].hash == item.effectiveHash) {
                    baseName = k_all_weps[w].en;
                    break;
                }
            }
            if (baseName.empty()) {
                baseName = item.isWeapon ? "Weapon" : "Object";
            }
            char hbuf[64];
            sprintf_s(hbuf, "%s [0x%08X] | %dm", baseName.c_str(), item.effectiveHash, (int)dist);
            displayName = hbuf;
            textCol = (ImU32)g.HashESP_DefaultNameColor;
            drawLine = g.HashESP_DropLine;
            lineCol = (ImU32)g.HashESP_DefaultLineColor;
        } else if (g.ESP_DropWeapons && item.isWeapon) {
            std::string wepName = "";
            for (int w = 0; w < k_all_weps_count; w++) {
                if (k_all_weps[w].hash == item.weaponHash) {
                    wepName = k_all_weps[w].en;
                    break;
                }
            }
            if (wepName.empty()) continue;

            if (g.ESP_DropWeaponName) displayName += wepName;
            if (g.ESP_DropWeaponDistance) {
                if (!displayName.empty()) displayName += " | ";
                displayName += std::to_string((int)dist) + "m";
            }
            textCol = GetDropWeaponDrawColor(item.weaponHash, g.ESP_DropWeaponColor);
            drawLine = g.ESP_DropWeaponLine;
            lineCol = (ImU32)g.ESP_DropWeaponLineColor;
        }

        if (displayName.empty()) continue;

        if (drawLine) {
            ImVec2 botCenter(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y);
            dl->AddLine(botCenter, ImVec2(screenPos.x, screenPos.y), lineCol, 1.2f);
        }

        ImVec2 ts = font->CalcTextSizeA(fontSize, FLT_MAX, 0.f, displayName.c_str());
        float tx = screenPos.x - ts.x * 0.5f;
        float ty = screenPos.y - ts.y * 0.5f;

        dl->AddText(font, fontSize, { tx + 1.f, ty + 1.f }, IM_COL32(0, 0, 0, 180), displayName.c_str());
        dl->AddText(font, fontSize, { tx, ty }, textCol, displayName.c_str());
    }
}
