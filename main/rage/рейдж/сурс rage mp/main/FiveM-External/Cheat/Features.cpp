#include "Cheat.h"
#include <float.h>
#include <Windows.h>
#include <cstdlib>
#include <cmath>
#include <string>
#include <vector>
#include <cstdio>
#include "../Menu/SquidUI/Notify.hpp"

static void mouse_event_send(DWORD dwFlags, DWORD dx, DWORD dy, DWORD dwData, ULONG_PTR dwExtraInfo)
{
    INPUT input = {};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = dwFlags;
    input.mi.dx = dx;
    input.mi.dy = dy;
    input.mi.mouseData = dwData;
    input.mi.dwExtraInfo = dwExtraInfo;
    SendInput(1, &input, sizeof(INPUT));
}

static void SendKeyVK(WORD vk, bool down)
{
    INPUT in = {};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.wScan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    in.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
    SendInput(1, &in, sizeof(INPUT));
}

static bool IsFriend(uintptr_t ptr)
{
    if (!ptr) return false;
    return g.Friends.count(ptr) > 0;
}

// ─── TRIGGERBOT (БЕЗ ПРОВЕРОК) ──────────────────────────────────────────────
void Cheat::TriggerBot()
{
    TriggerAddress = m.BaseAddress + offset::TriggerState;
    static bool isHoldingMouse = false;
    static DWORD lastShot = 0;
    static bool trgToggle = false;
    static bool lastKeyState = false;

    while (g.Run)
    {
        if (!g.GameHwnd || GetForegroundWindow() != g.GameHwnd) {
            if (isHoldingMouse) {
                mouse_event_send(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
                isHoldingMouse = false;
            }
            Sleep(10);
            continue;
        }

        // ─── ПРОВЕРКА КЛАВИШИ ──────────────────────────────────────────────
        bool keyPressed = false;

        if (g.TriggerKey > 0) {
            bool currentDown = IsKeyDown(g.TriggerKey);

            if (g.TriggerKeyMode == 0) { // Hold
                keyPressed = currentDown;
            }
            else { // Toggle
                if (currentDown && !lastKeyState) {
                    trgToggle = !trgToggle;
                }
                keyPressed = trgToggle;
                lastKeyState = currentDown;
            }
            g.TriggerbotActive = keyPressed;
        }
        else {
            keyPressed = true;
            g.TriggerbotActive = true;
        }

        // Если триггер выключен или клавиша не нажата - отпускаем мышь
        if (!g.Triggerbot || !keyPressed) {
            if (isHoldingMouse) {
                mouse_event_send(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
                isHoldingMouse = false;
            }
            Sleep(5);
            continue;
        }

        // ─── ЧТЕНИЕ СОСТОЯНИЯ ТРИГГЕРА ──────────────────────────────────
        int st = m.Read<int>(TriggerAddress);

        if (st == 1 || st == 2) // 1 = цель найдена, 2 = цель в прицеле
        {
            // ─── СТРЕЛЬБА С ЗАДЕРЖКОЙ ────────────────────────────────
            DWORD now = GetTickCount();
            DWORD delay = (DWORD)((g.TriggerDelay < 10.f) ? 10.f : g.TriggerDelay);

            if (now - lastShot >= delay)
            {
                if (!isHoldingMouse)
                {
                    mouse_event_send(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
                    isHoldingMouse = true;
                }
                lastShot = now;
            }
        }
        else if (isHoldingMouse)
        {
            // Цель потеряна - отпускаем мышь
            mouse_event_send(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
            isHoldingMouse = false;
        }

        Sleep(5);
    }

    // Очистка при выходе
    if (isHoldingMouse) {
        mouse_event_send(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
        isHoldingMouse = false;
    }
}

// Helper to select bone from BoneList array (or Nearest bone to crosshair if boneIdx == 0)
static Vector3 GetTargetBonePos(CPed& ped, const Matrix& viewMatrix, const ImVec2& screenCenter, int boneIdx, Vector2* outScreenPos = nullptr) {
    Vector3 neck = ped.BoneList[NECK];
    Vector3 hip  = ped.BoneList[HIP];
    Vector3 chest = (neck.x != 0.f || neck.y != 0.f) && (hip.x != 0.f || hip.y != 0.f)
        ? (neck + hip) * 0.5f
        : (neck.x != 0.f ? neck : ped.BoneList[HEAD]);

    if (boneIdx == 0) { // 0 = Nearest Bone to Crosshair
        const Vector3 candidates[] = {
            ped.BoneList[HEAD],
            ped.BoneList[NECK],
            chest,
            ped.BoneList[HIP],
            ped.BoneList[LEFTHAND],
            ped.BoneList[RIGHTHAND],
            ped.BoneList[LEFTANKLE],
            ped.BoneList[RIGHTANKLE],
            ped.BoneList[LEFTFOOT],
            ped.BoneList[RIGHTFOOT]
        };

        Vector3 bestBone3D = ped.BoneList[HEAD];
        Vector2 bestScreenPos{ 0.f, 0.f };
        float bestDist = FLT_MAX;
        bool found = false;

        for (const auto& b3d : candidates) {
            if (b3d.x == 0.f && b3d.y == 0.f && b3d.z == 0.f) continue;

            Vector2 sPos;
            if (WorldToScreen(viewMatrix, b3d, sPos)) {
                float dx = sPos.x - screenCenter.x;
                float dy = sPos.y - screenCenter.y;
                float dist = sqrtf(dx * dx + dy * dy);
                if (dist < bestDist) {
                    bestDist = dist;
                    bestBone3D = b3d;
                    bestScreenPos = sPos;
                    found = true;
                }
            }
        }

        if (!found) {
            WorldToScreen(viewMatrix, bestBone3D, bestScreenPos);
        }

        if (outScreenPos) *outScreenPos = bestScreenPos;
        return bestBone3D;
    }

    // Specific bone selection:
    // 1 = Head, 2 = Neck, 3 = Chest, 4 = Pelvis, 5 = Left Hand, 6 = Right Hand,
    // 7 = Left Ankle, 8 = Right Ankle, 9 = Left Foot, 10 = Right Foot
    Vector3 target3D = ped.BoneList[HEAD];
    switch (boneIdx) {
    case 1: target3D = ped.BoneList[HEAD]; break;
    case 2: target3D = ped.BoneList[NECK]; break;
    case 3: target3D = chest; break;
    case 4: target3D = ped.BoneList[HIP]; break;
    case 5: target3D = ped.BoneList[LEFTHAND]; break;
    case 6: target3D = ped.BoneList[RIGHTHAND]; break;
    case 7: target3D = ped.BoneList[LEFTANKLE]; break;
    case 8: target3D = ped.BoneList[RIGHTANKLE]; break;
    case 9: target3D = ped.BoneList[LEFTFOOT]; break;
    case 10: target3D = ped.BoneList[RIGHTFOOT]; break;
    default: target3D = ped.BoneList[HEAD]; break;
    }

    if (outScreenPos) {
        WorldToScreen(viewMatrix, target3D, *outScreenPos);
    }
    return target3D;
}

// ─── VECTOR AIMBOT ─────────────────────────────────────────────────────────
void Cheat::VectorAimThread()
{
    static bool vectorToggle = false;
    static bool lastKeyState = false;

    while (g.Run)
    {
        if (!g.GameHwnd || GetForegroundWindow() != g.GameHwnd) {
            Sleep(10);
            continue;
        }

        if (!g.VectorAim) {
            g.VectorKeyActive = false;
            Sleep(10);
            continue;
        }

        bool keyPressed = false;
        if (g.VectorKey > 0) {
            bool currentDown = IsKeyDown(g.VectorKey);
            if (g.VectorKeyMode == 0) { // Hold mode
                keyPressed = currentDown;
            } else { // Toggle mode
                if (currentDown && !lastKeyState) {
                    vectorToggle = !vectorToggle;
                }
                keyPressed = vectorToggle;
                lastKeyState = currentDown;
            }
            g.VectorKeyActive = keyPressed;
        } else {
            keyPressed = true;
            g.VectorKeyActive = true;
        }

        if (!keyPressed) {
            this->currentTargetPtr = 0;
            Sleep(5);
            continue;
        }

        if (!local.Update() || !local.ptr) {
            this->currentTargetPtr = 0;
            Sleep(5);
            continue;
        }

        CPed* bestTarget = nullptr;
        float bestDistToCrosshair = FLT_MAX;
        ImVec2 screenCenter(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f);
        if (screenCenter.x <= 0.f || screenCenter.y <= 0.f) {
            screenCenter = ImVec2((float)GetSystemMetrics(SM_CXSCREEN) * 0.5f, (float)GetSystemMetrics(SM_CYSCREEN) * 0.5f);
        }

        uintptr_t viewPort = ViewPort ? ViewPort : m.Read<uintptr_t>(m.BaseAddress + offset::ViewPort);
        if (!viewPort) { this->currentTargetPtr = 0; Sleep(5); continue; }
        Matrix viewMatrix = m.Read<Matrix>(viewPort + 0x24C);

        Vector2 bestScreenPos{};
        Vector3 bestTargetBone{};

        for (auto& ped : EntityList) {
            if (!ped.ptr || ped.ptr == local.ptr) continue;
            if (!ped.Update()) continue;
            if (g.VectorIgnoreDead && ped.isDead()) continue;
            if (g.VectorIgnoreFriends && g.Friends.count(ped.ptr) > 0) continue;
            if (g.VectorVisibleOnly && !ped.IsVisible()) continue;

            float distToLocal = GetDistance(ped.m_pVecPosition, local.m_pVecPosition);
            if (distToLocal > g.VectorMaxDist) continue;

            Vector2 screenPos{};
            Vector3 bonePos = GetTargetBonePos(ped, viewMatrix, screenCenter, g.VectorBone, &screenPos);

            float dx = screenPos.x - screenCenter.x;
            float dy = screenPos.y - screenCenter.y;
            float distToCrosshair = sqrtf(dx * dx + dy * dy);

            if (distToCrosshair <= g.VectorFOV && distToCrosshair < bestDistToCrosshair) {
                bestDistToCrosshair = distToCrosshair;
                bestTarget = &ped;
                bestScreenPos = screenPos;
                bestTargetBone = bonePos;
            }
        }

        if (bestTarget) {
            this->currentTargetPtr = bestTarget->ptr;
            Vector3 targetBone = bestTargetBone;

            Vector3 camPos = local.m_pVecPosition + Vector3(0.f, 0.f, 0.75f);
            uintptr_t camManager = m.Read<uintptr_t>(m.BaseAddress + 0x20025B8);
            if (!camManager) {
                camManager = m.Read<uintptr_t>(m.BaseAddress + offset::Camera);
            }

            if (camManager) {
                Vector3 readCamPos = m.Read<Vector3>(camManager + 0x60);
                if (readCamPos.x != 0.f || readCamPos.y != 0.f) {
                    camPos = readCamPos;
                }

                Vector3 dir = targetBone - camPos;
                float len = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
                if (len > 0.001f) {
                    dir.x /= len;
                    dir.y /= len;
                    dir.z /= len;

                    // Write vector to camera & weapon
                    m.Write<Vector3>(camManager + 0x3D0, dir);

                    uintptr_t weaponMgr = m.Read<uintptr_t>(local.ptr + offset::m_pWeaponManager);
                    if (!weaponMgr) weaponMgr = m.Read<uintptr_t>(local.ptr + 0x10D8);
                    if (weaponMgr) {
                        uintptr_t currWep = m.Read<uintptr_t>(weaponMgr + 0x20);
                        if (currWep) {
                            m.Write<Vector3>(currWep + 0x1A0, dir);
                            m.Write<Vector3>(currWep + 0x114, dir * 1000.f);
                        }
                    }
                }
            }

            // Smooth Mouse Movement Flick
            float factor = (g.VectorSmooth > 0.1f) ? (1.0f / g.VectorSmooth) : 1.0f;
            float moveX = (bestScreenPos.x - screenCenter.x) * factor;
            float moveY = (bestScreenPos.y - screenCenter.y) * factor;
            if (fabsf(moveX) > 0.2f || fabsf(moveY) > 0.2f) {
                mouse_event_send(MOUSEEVENTF_MOVE, (DWORD)moveX, (DWORD)moveY, 0, 0);
            }
        } else {
            this->currentTargetPtr = 0;
        }

        Sleep(5);
    }
}

// ─── SILENT AIM (PURE MEMORY SILENT AIM) ───────────────────────────────────
void Cheat::SilentAimThread()
{
    static bool silentToggle = false;
    static bool lastKeyState = false;

    while (g.Run)
    {
        if (!g.GameHwnd || GetForegroundWindow() != g.GameHwnd) {
            Sleep(10);
            continue;
        }

        if (!g.SilentAim) {
            g.SilentKeyActive = false;
            Sleep(10);
            continue;
        }

        bool keyPressed = false;
        if (g.SilentKey > 0) {
            bool currentDown = IsKeyDown(g.SilentKey);
            if (g.SilentKeyMode == 0) { // Hold mode
                keyPressed = currentDown;
            } else { // Toggle mode
                if (currentDown && !lastKeyState) {
                    silentToggle = !silentToggle;
                }
                keyPressed = silentToggle;
                lastKeyState = currentDown;
            }
            g.SilentKeyActive = keyPressed;
        } else {
            keyPressed = true;
            g.SilentKeyActive = true;
        }

        if (!keyPressed) {
            Sleep(5);
            continue;
        }

        if (!local.Update() || !local.ptr) {
            Sleep(5);
            continue;
        }

        CPed* bestTarget = nullptr;
        float bestDistToCrosshair = FLT_MAX;
        ImVec2 screenCenter(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f);
        if (screenCenter.x <= 0.f || screenCenter.y <= 0.f) {
            screenCenter = ImVec2((float)GetSystemMetrics(SM_CXSCREEN) * 0.5f, (float)GetSystemMetrics(SM_CYSCREEN) * 0.5f);
        }

        uintptr_t viewPort = ViewPort ? ViewPort : m.Read<uintptr_t>(m.BaseAddress + offset::ViewPort);
        if (!viewPort) { Sleep(5); continue; }
        Matrix viewMatrix = m.Read<Matrix>(viewPort + 0x24C);

        Vector3 bestTargetBone{};

        for (auto& ped : EntityList) {
            if (!ped.ptr || ped.ptr == local.ptr) continue;
            if (!ped.Update()) continue;
            if (g.SilentIgnoreDead && ped.isDead()) continue;
            if (g.SilentIgnoreFriends && g.Friends.count(ped.ptr) > 0) continue;
            if (g.SilentVisibleOnly && !g.SilentWallshot && !ped.IsVisible()) continue;

            float distToLocal = GetDistance(ped.m_pVecPosition, local.m_pVecPosition);
            if (distToLocal > g.SilentMaxDist) continue;

            Vector2 screenPos{};
            Vector3 bonePos = GetTargetBonePos(ped, viewMatrix, screenCenter, g.SilentBone, &screenPos);

            float dx = screenPos.x - screenCenter.x;
            float dy = screenPos.y - screenCenter.y;
            float distToCrosshair = sqrtf(dx * dx + dy * dy);

            if (distToCrosshair <= g.SilentFOV && distToCrosshair < bestDistToCrosshair) {
                bestDistToCrosshair = distToCrosshair;
                bestTarget = &ped;
                bestTargetBone = bonePos;
            }
        }

        if (bestTarget) {
            Vector3 targetBone = bestTargetBone;
            Vector3 camPos = local.m_pVecPosition + Vector3(0.f, 0.f, 0.75f);

            uintptr_t camManager = m.Read<uintptr_t>(m.BaseAddress + 0x20025B8);
            if (!camManager) camManager = m.Read<uintptr_t>(m.BaseAddress + offset::Camera);

            if (camManager) {
                Vector3 readCamPos = m.Read<Vector3>(camManager + 0x60);
                if (readCamPos.x != 0.f || readCamPos.y != 0.f) camPos = readCamPos;

                Vector3 dir = targetBone - camPos;
                float len = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
                if (len > 0.001f) {
                    dir.x /= len;
                    dir.y /= len;
                    dir.z /= len;

                    // Silent Aim: Write directly to weapon bullet direction vector ONLY (no camera movement!)
                    uintptr_t weaponMgr = m.Read<uintptr_t>(local.ptr + offset::m_pWeaponManager);
                    if (!weaponMgr) weaponMgr = m.Read<uintptr_t>(local.ptr + 0x10D8);
                    if (weaponMgr) {
                        uintptr_t currWep = m.Read<uintptr_t>(weaponMgr + 0x20);
                        if (currWep) {
                            m.Write<Vector3>(currWep + 0x1A0, dir);
                            m.Write<Vector3>(currWep + 0x114, dir * 1000.f);

                            if (g.SilentWallshot) {
                                // Wallshot: bypass bullet collision and redirect bullet origin directly to target
                                Vector3 spawnOrigin = targetBone - (dir * 0.15f);
                                m.Write<Vector3>(currWep + 0x180, spawnOrigin);
                                m.Write<Vector3>(currWep + 0x160, spawnOrigin);

                                uintptr_t wepInfo = m.Read<uintptr_t>(currWep + 0x20);
                                if (wepInfo) {
                                    m.Write<float>(wepInfo + 0x54, 9999.0f); // Bullet penetration
                                    m.Write<float>(wepInfo + 0x58, 9999.0f); // Penetration distance
                                    m.Write<float>(wepInfo + 0x78, 9999.0f); // Max range
                                }
                            }
                        }
                    }
                }
            }
        }

        Sleep(5);
    }
}

// ─── NOCLIP THREAD (WALL CLIP / NO COLLISION - REVAMP ADAPTATION) ─────────────
void Cheat::NoclipThread()
{
    static bool lastKeyState    = false;
    static Vector3 flyPos(0.f, 0.f, 0.f);
    static bool wasNoclipActive = false;

    while (g.Run)
    {
        // Keybind toggle
        if (g.NoclipKey > 0) {
            bool currentDown = IsKeyDown(g.NoclipKey) || ((GetAsyncKeyState(g.NoclipKey) & 0x8000) != 0);
            if (currentDown && !lastKeyState)
                g.Noclip = !g.Noclip;
            lastKeyState = currentDown;
        }

        if (!g.Noclip) {
            if (wasNoclipActive) {
                if (local.Update() && local.ptr) {
                    // FreezePed(false) - restore model speed multiplier
                    uintptr_t modelInfo = m.Read<uintptr_t>(local.ptr + 0x20);
                    if (modelInfo && modelInfo > 0x10000 && modelInfo < 0x7FFFFFFFFFFF) {
                        m.Write<float>(modelInfo + 0x2C, 1.0f);
                    }

                    // Zero velocity in navigation
                    uintptr_t nav = m.Read<uintptr_t>(local.ptr + 0x30);
                    if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
                        m.Write<Vector3>(nav + 0x20, Vector3(0.f, 0.f, 0.f));
                        m.Write<Vector3>(nav + 0x30, Vector3(0.f, 0.f, 0.f));
                    }

                    // Restore godmode
                    m.Write<bool>(local.ptr + offset::m_pGodMode, g.Godmode);
                }
                wasNoclipActive = false;
            }
            Sleep(10);
            continue;
        }

        if (!local.Update() || !local.ptr || local.isDead() || local.m_fHealth <= 0.f) {
            wasNoclipActive = false;
            Sleep(10);
            continue;
        }

        if (!wasNoclipActive) {
            flyPos = local.m_pVecPosition;
            wasNoclipActive = true;
        }

        // FreezePed(true) - freeze model collision & movement (revamp implementation: ModelInfo + 0x2C = 0.0f)
        uintptr_t modelInfo = m.Read<uintptr_t>(local.ptr + 0x20);
        if (modelInfo && modelInfo > 0x10000 && modelInfo < 0x7FFFFFFFFFFF) {
            m.Write<float>(modelInfo + 0x2C, 0.0f);
        }

        // GodMode while noclip active to prevent fall/collision damage
        m.Write<bool>(local.ptr + offset::m_pGodMode, true);

        // Reset velocity in navigation
        uintptr_t nav = m.Read<uintptr_t>(local.ptr + 0x30);
        if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
            m.Write<Vector3>(nav + 0x20, Vector3(0.f, 0.f, 0.f));
            m.Write<Vector3>(nav + 0x30, Vector3(0.f, 0.f, 0.f));
        }

        // ── Read Camera Angles from CamGameplayDirector (revamp way) ─────────
        Vector3 TPSAngles(0.f, 0.f, 0.f);
        uintptr_t camDirector = m.Read<uintptr_t>(m.BaseAddress + offset::Camera);
        if (camDirector && camDirector > 0x10000 && camDirector < 0x7FFFFFFFFFFF) {
            uintptr_t camFollowPed = m.Read<uintptr_t>(camDirector + 0x2C0);
            if (camFollowPed && camFollowPed > 0x10000 && camFollowPed < 0x7FFFFFFFFFFF) {
                TPSAngles = m.Read<Vector3>(camFollowPed + 0x3D0);
                if (TPSAngles.x == 0.f && TPSAngles.y == 0.f && TPSAngles.z == 0.f) {
                    TPSAngles = m.Read<Vector3>(camFollowPed + 0x40);
                }
            }
        }

        // Fallback to ViewPort ViewMatrix if camera director did not supply angles
        if (TPSAngles.x == 0.f && TPSAngles.y == 0.f && TPSAngles.z == 0.f) {
            uintptr_t vp = ViewPort ? ViewPort : m.Read<uintptr_t>(m.BaseAddress + offset::ViewPort);
            if (vp && vp > 0x10000) {
                Matrix vm = m.Read<Matrix>(vp + 0x24C);
                TPSAngles = Vector3(vm._21, vm._22, vm._23);
            }
        }

        float fLen = sqrtf(TPSAngles.x * TPSAngles.x + TPSAngles.y * TPSAngles.y + TPSAngles.z * TPSAngles.z);
        if (fLen > 0.001f) {
            TPSAngles.x /= fLen;
            TPSAngles.y /= fLen;
            TPSAngles.z /= fLen;
        } else {
            TPSAngles = Vector3(0.f, 1.f, 0.f);
        }

        // Right / Strafe vector perpendicular to TPSAngles in horizontal plane
        Vector3 strafeRight(TPSAngles.y, -TPSAngles.x, 0.f);
        float sLen = sqrtf(strafeRight.x * strafeRight.x + strafeRight.y * strafeRight.y);
        if (sLen > 0.001f) {
            strafeRight.x /= sLen;
            strafeRight.y /= sLen;
        } else {
            strafeRight = Vector3(1.f, 0.f, 0.f);
        }

        // ── Input Processing ─────────────────────────────────────────────────
        Vector3 moveDir(0.f, 0.f, 0.f);
        bool hasInput = false;

        if (IsKeyDown('W') || ((GetAsyncKeyState('W') & 0x8000) != 0)) { moveDir = moveDir + TPSAngles;   hasInput = true; }
        if (IsKeyDown('S') || ((GetAsyncKeyState('S') & 0x8000) != 0)) { moveDir = moveDir - TPSAngles;   hasInput = true; }
        if (IsKeyDown('D') || ((GetAsyncKeyState('D') & 0x8000) != 0)) { moveDir = moveDir + strafeRight; hasInput = true; }
        if (IsKeyDown('A') || ((GetAsyncKeyState('A') & 0x8000) != 0)) { moveDir = moveDir - strafeRight; hasInput = true; }
        if (IsKeyDown(VK_SPACE) || ((GetAsyncKeyState(VK_SPACE) & 0x8000) != 0))   { moveDir.z += 1.f; hasInput = true; }
        if (IsKeyDown(VK_CONTROL) || ((GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0)) { moveDir.z -= 1.f; hasInput = true; }

        float mlen = sqrtf(moveDir.x * moveDir.x + moveDir.y * moveDir.y + moveDir.z * moveDir.z);
        if (mlen > 0.001f) {
            moveDir.x /= mlen;
            moveDir.y /= mlen;
            moveDir.z /= mlen;
        }

        float currentSpeed = g.NoclipSpeed;
        if (currentSpeed < 0.05f) currentSpeed = 0.5f;
        if (IsKeyDown(VK_SHIFT) || ((GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0)) {
            currentSpeed *= 2.5f;
        }

        if (hasInput) {
            flyPos = flyPos + (moveDir * currentSpeed);
        }

        // ── Write position to CPed (0x90) and Navigation (0x50) ──────────────
        m.Write<Vector3>(local.ptr + offset::m_pLocation, flyPos);
        if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
            m.Write<Vector3>(nav + 0x50, flyPos);
        }

        Sleep(2);
    }
}






// ─── SUICIDE ─────────────────────────────────────────────────────────────────
void Cheat::Suicide()
{
    if (!local.Update() || !local.ptr) return;
    m.Write<float>(local.ptr + 0x280, 0.f);
    m.Write<float>(local.ptr + 0x150C, 0.f);
}

// ─── FRIENDS ─────────────────────────────────────────────────────────────────
void Cheat::AddNearbyFriends()
{
    if (!local.Update()) return;
    for (auto& ped : EntityList)
    {
        if (!ped.ptr || ped.ptr == local.ptr) continue;
        float d = GetDistance(ped.m_pVecPosition, local.m_pVecPosition);
        if (d <= g.FriendRadius) {
            if (g.Friends.count(ped.ptr)) {
                g.Friends.erase(ped.ptr);
            } else {
                g.Friends.insert(ped.ptr);
            }
        }
    }
}

void Cheat::ClearFriends()
{
    g.Friends.clear();
}

void Cheat::AddNearestFriend()
{
    if (!local.Update()) return;
    uintptr_t best = 0;
    float bestD = 1e9f;
    for (auto& ped : EntityList)
    {
        if (!ped.ptr || ped.ptr == local.ptr) continue;
        float d = GetDistance(ped.m_pVecPosition, local.m_pVecPosition);
        if (d < bestD && d <= g.FriendMaxDist) {
            bestD = d;
            best = ped.ptr;
        }
    }
    if (best) g.Friends.insert(best);
}

void Cheat::RemoveFriend(uintptr_t ptr)
{
    g.Friends.erase(ptr);
}

// ─── ANTI-AFK ────────────────────────────────────────────────────────────────
void Cheat::AntiAFK()
{
    static const WORD moveKeys[] = { 'W', 'A', 'S', 'D' };
    static bool keyHeld = false;
    static WORD currentKey = 0;
    static DWORD lastActionTime = 0;

    auto releaseAll = [&]() {
        if (keyHeld) {
            SendKeyVK(currentKey, false);
            keyHeld = false;
        }
    };

    while (g.Run)
    {
        if (!g.AntiAFK) {
            releaseAll();
            Sleep(150);
            continue;
        }

        DWORD currentTime = GetTickCount();

        // Perform a movement step every 3 seconds (3000ms)
        if (currentTime - lastActionTime >= 3000)
        {
            releaseAll();
            currentKey = moveKeys[rand() % 4];
            SendKeyVK(currentKey, true);
            keyHeld = true;
            Sleep(300); // Walk step duration
            SendKeyVK(currentKey, false);
            keyHeld = false;
            lastActionTime = currentTime;
        }

        Sleep(50);
    }

    releaseAll();
}

// ─── SELF DELETE ────────────────────────────────────────────────────────────
static void SelfDeleteAndExit()
{
    char path[MAX_PATH] = {};
    if (!GetModuleFileNameA(nullptr, path, MAX_PATH)) {
        g.ShowMenu = false;
        g.Run = false;
        return;
    }

    MoveFileExA(path, nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);

    char tmp[MAX_PATH] = {};
    GetTempPathA(MAX_PATH, tmp);
    char bat[MAX_PATH] = {};
    sprintf_s(bat, "%s%x%x.cmd", tmp, GetCurrentProcessId(), GetTickCount());

    HANDLE hFile = CreateFileA(bat, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
        FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM, nullptr);
    if (hFile != INVALID_HANDLE_VALUE) {
        char script[1024];
        int n = sprintf_s(script,
            "@echo off\r\n"
            "ping -n 3 127.0.0.1 >nul 2>&1\r\n"
            "del /f /q \"%s\" >nul 2>&1\r\n"
            "if exist \"%s\" del /f /q \"%s\" >nul 2>&1\r\n"
            "del /f /q \"%%~f0\" >nul 2>&1\r\n",
            path, path, path);
        DWORD written = 0;
        WriteFile(hFile, script, (DWORD)n, &written, nullptr);
        CloseHandle(hFile);

        STARTUPINFOA si = {};
        PROCESS_INFORMATION pi = {};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
        char cmdLine[MAX_PATH + 32];
        sprintf_s(cmdLine, "cmd.exe /c \"%s\"", bat);
        CreateProcessA(nullptr, cmdLine, nullptr, nullptr, FALSE,
            CREATE_NO_WINDOW | DETACHED_PROCESS, nullptr, nullptr, &si, &pi);
        if (pi.hProcess) CloseHandle(pi.hProcess);
        if (pi.hThread) CloseHandle(pi.hThread);
    }

    g.ShowMenu = false;
    g.Run = false;
    TerminateProcess(GetCurrentProcess(), 0);
}

// ─── MISC ────────────────────────────────────────────────────────────────────
// ─── MISC ────────────────────────────────────────────────────────────────────
void Cheat::Misc()
{
    static bool unloadWas = false;
    static bool suicideWas = false;
    static int lastUnloadKey = 0;
    static DWORD unloadArmAt = 0;
    static int lastSuicideKey = 0;
    static DWORD suicideCooldown = 0;

    static bool noclipKeyWas = false;

    while (g.Run)
    {
        // Unload key logic
        if (g.UnloadKey != lastUnloadKey) {
            lastUnloadKey = g.UnloadKey;
            unloadArmAt = GetTickCount() + 400;
            unloadWas = true;
        }

        if (g.UnloadKey > 0 && GetTickCount() >= unloadArmAt) {
            bool down = IsKeyDown(g.UnloadKey);
            if (down && !unloadWas) {
                g.ShowMenu = false;
                g.Run = false;
                break;
            }
            unloadWas = down;
        }

        // Suicide key
        if (g.SuicideKey > 0) {
            if (g.SuicideKey != lastSuicideKey) {
                lastSuicideKey = g.SuicideKey;
                suicideWas = true;
                suicideCooldown = GetTickCount() + 500;
            }

            if (GetTickCount() >= suicideCooldown) {
                bool down = IsKeyDown(g.SuicideKey);
                if (down && !suicideWas) {
                    Suicide();
                    suicideWas = true;
                }
                if (!down) {
                    suicideWas = false;
                }
            }
        }
        else {
            lastSuicideKey = 0;
            suicideWas = false;
            suicideCooldown = 0;
        }

        // ─── Player Exploits (Fast Run, Infinite Stamina from Revamp) ───────
        if (local.ptr) {
            uintptr_t playerInfo = m.Read<uintptr_t>(local.ptr + offset::m_pInfo);
            if (playerInfo && playerInfo > 0x10000 && playerInfo < 0x7FFFFFFFFFFF) {
                static bool runWasModified = false;
                if (g.FastRun) {
                    float targetSpeed = ImClamp(g.FastRunSpeed, 1.0f, 10.0f);
                    m.Write<float>(playerInfo + offset::m_pSpeed, targetSpeed);
                    runWasModified = true;
                } else if (runWasModified) {
                    m.Write<float>(playerInfo + offset::m_pSpeed, 1.0f);
                    runWasModified = false;
                }

                if (g.InfiniteStamina) {
                    m.Write<float>(playerInfo + offset::m_pStamina, 100.0f);
                    m.Write<float>(playerInfo + 0xD0, 100.0f);
                }
            }
        }

        // ─── Teleport to Waypoint Hotkey & Toggle ────────────────────────────
        static bool tpKeyWas = false;
        if (g.TpWaypointKey > 0) {
            bool down = IsKeyDown(g.TpWaypointKey);
            if (down && !tpKeyWas) {
                TeleportToWaypoint(g.TpWaypointGlide);
            }
            tpKeyWas = down;
        }
        if (g.TpWaypoint) {
            g.TpWaypoint = false;
            TeleportToWaypoint(g.TpWaypointGlide);
        }

        // ─── Skip Animation Hotkey ──────────────────────────────────────────────
        static bool skipAnimKeyWas = false;
        if (g.SkipAnimKey > 0) {
            bool down = IsKeyDown(g.SkipAnimKey);
            if (down && !skipAnimKeyWas) {
                SkipAnimation();
            }
            skipAnimKeyWas = down;
        }
        if (g.SkipAnimEnabled) {
            g.SkipAnimEnabled = false;
            SkipAnimation();
        }

        // ─── Add Nearby Friends Hotkey ──────────────────────────────────────────
        static bool friendKeyWas = false;
        if (g.FriendAddNearbyKey > 0) {
            bool down = IsKeyDown(g.FriendAddNearbyKey);
            if (down && !friendKeyWas) {
                AddNearbyFriends();
            }
            friendKeyWas = down;
        }

        // ─── Weapon Modifications (No Recoil, No Spread, Wallshot, No Reload, Damager) ───
        if ((g.NoRecoil || g.NoSpread || g.NoReload || g.Damager || g.SilentWallshot) && local.ptr) {
            static const uintptr_t wepMgrOffsets[] = { 0x10B8, 0x10D8, 0x10C8, 0x10E8, 0x10D0, 0x10B0, 0x10A8 };
            uintptr_t wepManager = 0;

            for (uintptr_t off : wepMgrOffsets) {
                uintptr_t testMgr = m.Read<uintptr_t>(local.ptr + off);
                if (testMgr && testMgr > 0x10000 && testMgr < 0x7FFFFFFFFFFF) {
                    uintptr_t testWep = m.Read<uintptr_t>(testMgr + 0x20);
                    if (testWep && testWep > 0x10000 && testWep < 0x7FFFFFFFFFFF) {
                        wepManager = testMgr;
                        break;
                    }
                }
            }

            if (wepManager) {
                uintptr_t curWep = m.Read<uintptr_t>(wepManager + 0x20);
                if (curWep && curWep > 0x10000 && curWep < 0x7FFFFFFFFFFF) {
                    if (g.NoRecoil) {
                        m.Write<float>(curWep + offset::m_WepRecoil, 0.0f);   // 0x2E4
                        m.Write<float>(curWep + offset::m_WepRecoil1, 0.0f);  // 0x2E8
                        m.Write<float>(curWep + offset::m_WepRecoil2, 0.0f);  // 0x84
                        m.Write<float>(curWep + 0x2EC, 0.0f);
                        m.Write<float>(curWep + 0x2F0, 0.0f);
                        m.Write<float>(curWep + 0x2F4, 0.0f);
                    }
                    if (g.NoSpread) {
                        m.Write<float>(curWep + offset::m_WepSpread, 0.0f);       // 0x74
                        m.Write<float>(curWep + offset::m_WepBatchSpread, 0.0f);  // 0x70
                        m.Write<float>(curWep + 0x78, 0.0f);
                        m.Write<float>(curWep + 0x7C, 0.0f);
                        m.Write<float>(curWep + 0x80, 0.0f);
                    }
                    if (g.NoReload || g.Damager) {
                        m.Write<float>(curWep + 0x134, 100.0f); // AnimReloadRate (max speed multiplier)
                        m.Write<float>(curWep + 0x12C, 100.0f);
                    }
                    if (g.SilentWallshot) {
                        uintptr_t ammoInfo = m.Read<uintptr_t>(curWep + 0x60);
                        if (ammoInfo && ammoInfo > 0x10000) {
                            m.Write<float>(ammoInfo + 0x28, 1000.0f);
                        }
                    }

                    // Check sub-pointer if CWeaponInfo is nested inside CWeapon
                    uintptr_t subInfo = m.Read<uintptr_t>(curWep + 0x20);
                    if (subInfo && subInfo > 0x10000 && subInfo < 0x7FFFFFFFFFFF && subInfo != curWep) {
                        if (g.NoRecoil) {
                            m.Write<float>(subInfo + 0x2E4, 0.0f);
                            m.Write<float>(subInfo + 0x2E8, 0.0f);
                            m.Write<float>(subInfo + 0x84,  0.0f);
                            m.Write<float>(subInfo + 0x2EC, 0.0f);
                            m.Write<float>(subInfo + 0x2F0, 0.0f);
                            m.Write<float>(subInfo + 0x2F4, 0.0f);
                        }
                        if (g.NoSpread) {
                            m.Write<float>(subInfo + 0x74, 0.0f);
                            m.Write<float>(subInfo + 0x70, 0.0f);
                            m.Write<float>(subInfo + 0x78, 0.0f);
                            m.Write<float>(subInfo + 0x7C, 0.0f);
                            m.Write<float>(subInfo + 0x80, 0.0f);
                        }
                        if (g.NoReload || g.Damager) {
                            m.Write<float>(subInfo + 0x134, 100.0f); // AnimReloadRate on CWeaponInfo
                            m.Write<float>(subInfo + 0x12C, 100.0f);
                        }
                        if (g.Damager) {
                            m.Write<float>(subInfo + 0x13C, 0.0f); // TimeToShoot = 0.0f on CWeaponInfo (no delay between shots)
                        }
                    }

                    // Refill reserve ammo so weapon never runs dry when spraying endlessly
                    if (g.Damager) {
                        uintptr_t aInfo = m.Read<uintptr_t>(curWep + 0x60);
                        if (!aInfo || aInfo < 0x10000 || aInfo > 0x7FFFFFFFFFFF) {
                            if (subInfo && subInfo > 0x10000 && subInfo < 0x7FFFFFFFFFFF) {
                                aInfo = m.Read<uintptr_t>(subInfo + 0x60);
                            }
                        }
                        if (aInfo && aInfo > 0x10000 && aInfo < 0x7FFFFFFFFFFF) {
                            uintptr_t aCount = m.Read<uintptr_t>(aInfo + 0x8);
                            if (aCount && aCount > 0x10000 && aCount < 0x7FFFFFFFFFFF) {
                                uintptr_t primAmmo = m.Read<uintptr_t>(aCount + 0x0);
                                if (primAmmo && primAmmo > 0x10000 && primAmmo < 0x7FFFFFFFFFFF) {
                                    int count = m.Read<int>(primAmmo + 0x18);
                                    if (count < 50) {
                                        m.Write<int>(primAmmo + 0x18, 999);
                                    }
                                }
                            }
                        }
                    }

                    static bool lastDamager = false;
                    if (!g.Damager && lastDamager) {
                        if (subInfo && subInfo > 0x10000 && subInfo < 0x7FFFFFFFFFFF && subInfo != curWep) {
                            m.Write<float>(subInfo + 0x13C, 0.12f);
                        }
                        if (!g.NoReload) {
                            m.Write<float>(curWep + 0x134, 1.0f);
                            m.Write<float>(curWep + 0x12C, 1.0f);
                            if (subInfo && subInfo > 0x10000 && subInfo < 0x7FFFFFFFFFFF && subInfo != curWep) {
                                m.Write<float>(subInfo + 0x134, 1.0f);
                                m.Write<float>(subInfo + 0x12C, 1.0f);
                            }
                        }
                    }
                    lastDamager = g.Damager;

                    static bool lastNoReload = false;
                    if (!g.NoReload && !g.Damager && lastNoReload) {
                        m.Write<float>(curWep + 0x134, 1.0f);
                        m.Write<float>(curWep + 0x12C, 1.0f);
                        if (subInfo && subInfo > 0x10000 && subInfo < 0x7FFFFFFFFFFF && subInfo != curWep) {
                            m.Write<float>(subInfo + 0x134, 1.0f);
                            m.Write<float>(subInfo + 0x12C, 1.0f);
                        }
                    }
                    lastNoReload = g.NoReload;
                }
            }
        }

        // ─── Damager Continuous Full-Auto Rapid Fire (Зажать ЛКМ и стрелять бесконечно) ───
        if (g.Damager && g.GameHwnd && GetForegroundWindow() == g.GameHwnd && !g.ShowMenu) {
            static DWORD lastDamagerClick = 0;
            DWORD now = GetTickCount();
            DWORD delay = (DWORD)(g.DamagerDelay < 15.f ? 15.f : g.DamagerDelay);
            if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0) {
                if (now - lastDamagerClick >= delay) {
                    mouse_event_send(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
                    mouse_event_send(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
                    lastDamagerClick = now;
                }
            }
        }

        Sleep(10);
    }
}

// ─── SKIP ANIMATION / CLEAR TASKS ───────────────────────────────────────────
void Cheat::SkipAnimation()
{
    if (!local.Update() || !local.ptr) return;

    // Clear task tree root slots (raw memory)
    static const uintptr_t taskTreeOffsets[] = { 0xC88, 0xC90, 0xC98, 0xCA0, 0xCA8, 0xCB0 };
    for (uintptr_t off : taskTreeOffsets) {
        uintptr_t taskPtr = m.Read<uintptr_t>(local.ptr + off);
        if (taskPtr && taskPtr > 0x10000 && taskPtr < 0x7FFFFFFFFFFF) {
            m.Write<uintptr_t>(local.ptr + off, 0ULL);
        }
    }

    // Zero velocity/momentum to snap out of animations
    uintptr_t nav = m.Read<uintptr_t>(local.ptr + 0x30);
    if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
        m.Write<Vector3>(nav + 0x30, Vector3(0.f, 0.f, 0.f));
        m.Write<Vector3>(nav + 0x20, Vector3(0.f, 0.f, 0.f));
    }

    // If in vehicle: nudge out
    uint8_t inVehFlag = m.Read<uint8_t>(local.ptr + 0x146B);
    bool isInVehicle = (inVehFlag & 0x10) == 0;
    if (isInVehicle) {
        Vector3 pos = m.Read<Vector3>(local.ptr + offset::m_pLocation);
        pos.z += 0.5f;
        m.Write<Vector3>(local.ptr + offset::m_pLocation, pos);
        if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
            m.Write<Vector3>(nav + 0x50, pos);
        }
    }
}

// ─── CLEAN AND EXIT ─────────────────────────────────────────────────────────
void Cheat::CleanAndExit()
{
    SelfDeleteAndExit();
}

// ─── GIVE HEALTH ─────────────────────────────────────────────────────────────
void Cheat::GiveHealth(float amount)
{
    if (!local.ptr) return;
    float curHp = m.Read<float>(local.ptr + offset::m_pHealth);
    float maxHp = m.Read<float>(local.ptr + offset::m_pMaxHealth);
    if (maxHp <= 0.f) maxHp = 200.f;
    float newHp = ImMin(curHp + amount, maxHp);
    m.Write<float>(local.ptr + offset::m_pHealth, newHp);
}

// ─── TELEPORT TO WAYPOINT (GROUND & SURFACE SNAP) ───────────────────────────
void Cheat::TeleportToWaypoint(bool smoothGlide)
{
    if (!m.BaseAddress || !local.Update() || !local.ptr) return;

    // Search blip list for waypoint icon (icon ID 8)
    uintptr_t blipListAddr = m.BaseAddress + offset::BlipList;
    uintptr_t waypointBlip = 0;
    Vector3 blipPos(0.f, 0.f, 0.f);

    for (int i = 0; i < 2000; i++) {
        uintptr_t blip = m.Read<uintptr_t>(blipListAddr + (8ULL * i));
        if (!blip || blip < 0x10000 || blip > 0x7FFFFFFFFFFF) continue;

        int blipIcon = m.Read<int>(blip + 0x40);
        if (blipIcon == 8) { // Waypoint blip icon ID
            blipPos = m.Read<Vector3>(blip + 0x10);
            waypointBlip = blip;
            break;
        }
    }

    if (!waypointBlip) {
        NotifyManager::NotifyClass notif(NotifyManager::Warning, 3000);
        notif.SetTitle("Waypoint");
        notif.SetDescription("No waypoint marker placed on map!");
        NotifyManager::NotifyList.push_back(notif);
        return;
    }

    NotifyManager::NotifyClass notif(NotifyManager::Info, 3000);
    notif.SetTitle("Teleport");
    notif.SetDescription(smoothGlide ? "Gliding smoothly to waypoint..." : "Teleported to ground surface!");
    NotifyManager::NotifyList.push_back(notif);

    Vector3 startPos = local.m_pVecPosition;
    float targetZ = 0.f;

    // 1. Determine best ground / surface Z
    if (blipPos.z > 1.0f && blipPos.z < 850.0f) {
        // Height already resolved by game engine for this waypoint blip
        targetZ = blipPos.z + 0.8f;
    }
    else {
        // Sample nearby entities (peds) to find real surface level at target
        float sampledZ = -999.f;
        float bestDist = 300.f;
        uintptr_t ReplayInterface = m.Read<uintptr_t>(m.BaseAddress + offset::ReplayInterface);
        if (ReplayInterface && ReplayInterface > 0x10000) {
            uintptr_t EntityListPtr = m.Read<uintptr_t>(ReplayInterface + 0x18);
            if (EntityListPtr && EntityListPtr > 0x10000) {
                uintptr_t pedList = m.Read<uintptr_t>(EntityListPtr + 0x100);
                int pedCount = m.Read<int>(EntityListPtr + 0x110);
                if (pedCount > 0 && pedCount <= 256 && pedList) {
                    for (int p = 0; p < pedCount; p++) {
                        uintptr_t pedPtr = m.Read<uintptr_t>(pedList + (p * 0x10));
                        if (!pedPtr || pedPtr == local.ptr) continue;
                        Vector3 pedPos = m.Read<Vector3>(pedPtr + offset::m_pLocation);
                        float dx = pedPos.x - blipPos.x;
                        float dy = pedPos.y - blipPos.y;
                        float d = sqrtf(dx * dx + dy * dy);
                        if (d < bestDist && pedPos.z > -10.f && pedPos.z < 850.f) {
                            bestDist = d;
                            sampledZ = pedPos.z;
                        }
                    }
                }
            }
        }

        if (sampledZ > -999.f) {
            targetZ = sampledZ + 0.8f;
        }
        else {
            // Regional topographic estimate for GTA V map
            if (blipPos.y > 4500.f && blipPos.x > -500.f && blipPos.x < 1500.f) {
                targetZ = 220.0f; // High northern mountains (Chiliad range)
            }
            else if (blipPos.y > 1500.f && (blipPos.x < -1500.f || blipPos.x > 1500.f)) {
                targetZ = 110.0f; // Vinewood hills / mountain ridges
            }
            else if (blipPos.y > 1000.f && blipPos.y < 4500.f) {
                targetZ = 45.0f;  // Sandy Shores / Grand Senora / Alamo Sea
            }
            else {
                targetZ = 28.0f;  // Los Santos city / airport / docks / coast
            }
        }
    }

    Vector3 targetPos(blipPos.x, blipPos.y, targetZ);

    // Save previous Godmode to protect player from any fall/impact damage during teleport
    bool originalGodmode = g.Godmode;
    m.Write<bool>(local.ptr + offset::m_pGodMode, true);

    if (!smoothGlide) {
        // Instant teleport to calculated surface height
        m.Write<Vector3>(local.ptr + offset::m_pLocation, targetPos);
        uintptr_t nav = m.Read<uintptr_t>(local.ptr + 0x30);
        if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
            m.Write<Vector3>(nav + 0x30, Vector3(0.f, 0.f, 0.f));
            m.Write<Vector3>(nav + 0x20, Vector3(0.f, 0.f, 0.f));
            m.Write<Vector3>(nav + 0x50, targetPos);
        }

        // Active ground & surface settling thread
        std::thread([this, originalGodmode, targetPos]() {
            Sleep(40); // Wait for chunk collision to initialize
            Vector3 lastPos = targetPos;
            int stableTicks = 0;

            for (int i = 0; i < 40; i++) {
                if (!g.Run || !local.Update() || !local.ptr) break;

                Vector3 curPos = m.Read<Vector3>(local.ptr + offset::m_pLocation);
                uintptr_t nav = m.Read<uintptr_t>(local.ptr + 0x30);
                Vector3 vel(0.f, 0.f, 0.f);
                if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
                    vel = m.Read<Vector3>(nav + 0x30);
                }

                float dz = fabsf(curPos.z - lastPos.z);
                if (dz < 0.04f && fabsf(vel.z) < 0.15f) {
                    stableTicks++;
                    if (stableTicks >= 2) {
                        // Firmly touching ground or surface!
                        if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
                            m.Write<Vector3>(nav + 0x30, Vector3(0.f, 0.f, 0.f));
                            m.Write<Vector3>(nav + 0x20, Vector3(0.f, 0.f, 0.f));
                        }
                        break;
                    }
                }
                else {
                    stableTicks = 0;
                    // If hanging high in the air, gently guide down towards the surface
                    if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
                        if (vel.z > -1.0f) {
                            m.Write<Vector3>(nav + 0x30, Vector3(0.f, 0.f, -7.0f));
                        }
                    }
                }
                lastPos = curPos;
                Sleep(20);
            }

            // Restore original GodMode state safely
            if (local.Update() && local.ptr) {
                m.Write<bool>(local.ptr + offset::m_pGodMode, originalGodmode);
            }
        }).detach();
    }
    else {
        // Smooth anti-cheat bypass glide with arc and automatic ground touchdown
        std::thread([this, startPos, targetPos, originalGodmode]() {
            const int totalSteps = 60;
            // Mid-flight arc height to fly over terrain obstacles
            float dist = sqrtf(powf(targetPos.x - startPos.x, 2) + powf(targetPos.y - startPos.y, 2));
            float arcHeight = (dist > 500.f) ? 60.f : ((dist > 200.f) ? 30.f : 10.f);

            for (int step = 1; step <= totalSteps; step++) {
                if (!g.Run || !local.Update() || !local.ptr) break;
                float t = (float)step / (float)totalSteps;
                // Ease out quadratic interpolation
                float easeT = t * (2.0f - t);
                Vector3 curPos = startPos + (targetPos - startPos) * easeT;
                // Parabolic vertical arc: 4 * t * (1 - t) peaks at t = 0.5 and returns to 0 at landing
                curPos.z += arcHeight * 4.0f * t * (1.0f - t);

                m.Write<Vector3>(local.ptr + offset::m_pLocation, curPos);
                uintptr_t nav = m.Read<uintptr_t>(local.ptr + 0x30);
                if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
                    m.Write<Vector3>(nav + 0x30, Vector3(0.f, 0.f, 0.f));
                    m.Write<Vector3>(nav + 0x50, curPos);
                }
                Sleep(16); // ~60fps smooth glide
            }

            // End of glide: ensure solid surface touchdown
            Sleep(40);
            Vector3 lastPos = targetPos;
            int stableTicks = 0;
            for (int i = 0; i < 35; i++) {
                if (!g.Run || !local.Update() || !local.ptr) break;
                Vector3 curPos = m.Read<Vector3>(local.ptr + offset::m_pLocation);
                uintptr_t nav = m.Read<uintptr_t>(local.ptr + 0x30);
                Vector3 vel(0.f, 0.f, 0.f);
                if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
                    vel = m.Read<Vector3>(nav + 0x30);
                }

                float dz = fabsf(curPos.z - lastPos.z);
                if (dz < 0.04f && fabsf(vel.z) < 0.15f) {
                    stableTicks++;
                    if (stableTicks >= 2) {
                        if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
                            m.Write<Vector3>(nav + 0x30, Vector3(0.f, 0.f, 0.f));
                            m.Write<Vector3>(nav + 0x20, Vector3(0.f, 0.f, 0.f));
                        }
                        break;
                    }
                }
                else {
                    stableTicks = 0;
                    if (nav && nav > 0x10000 && (nav & 0x7) == 0 && nav < 0x7FFFFFFFFFFF) {
                        if (vel.z > -1.0f) {
                            m.Write<Vector3>(nav + 0x30, Vector3(0.f, 0.f, -6.0f));
                        }
                    }
                }
                lastPos = curPos;
                Sleep(20);
            }

            if (local.Update() && local.ptr) {
                m.Write<bool>(local.ptr + offset::m_pGodMode, originalGodmode);
            }
        }).detach();
    }
}

// ─── UPDATE LIST ────────────────────────────────────────────────────────────
void Cheat::UpdateList()
{
    while (g.Run)
    {
        std::vector<CPed> list;
        GWorld = m.Read<uintptr_t>(m.BaseAddress + offset::GameWorld);
        local.ptr = m.Read<uintptr_t>(GWorld + 0x8);
        ViewPort = m.Read<uintptr_t>(m.BaseAddress + offset::ViewPort);
        uintptr_t ReplayInterface = m.Read<uintptr_t>(m.BaseAddress + offset::ReplayInterface);
        uintptr_t EntityListPtr = m.Read<uintptr_t>(ReplayInterface + 0x18);
        int MaxPedList = m.Read<int>(EntityListPtr + 0x110);
        countpeds = MaxPedList;
        uintptr_t EntityListAddr = m.Read<uintptr_t>(EntityListPtr + 0x100);
        int adminsCount = 0;
        for (int i = 0; i < 256; i++)
        {
            CPed ped{};
            uintptr_t player = m.Read<uintptr_t>(EntityListAddr + (i * 0x10));
            if (player == local.ptr) continue;
            if (!ped.get_player(player)) continue;
            if (!ped.Update()) continue;
            if (ped.IsAdmin() || (g.Admins.count(ped.ptr) > 0)) adminsCount++;
            list.push_back(ped);
        }
        countadmins = adminsCount;
        {
            std::lock_guard<std::mutex> lock(this->entityListMutex);
            this->EntityList = list;
        }
        Sleep(20);
    }
}