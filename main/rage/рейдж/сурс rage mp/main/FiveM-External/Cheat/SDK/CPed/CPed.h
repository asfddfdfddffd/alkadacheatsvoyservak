#pragma once
#include "../../../Utils/Memory/Memory.h"
#include "../Game/GameSDK.h"
#include "../offset.h"
#include "../../../ImGui/imgui.h"
#include "../../../ImGui/imgui_internal.h"

#include <unordered_map>

class CPed
{
public:
    uintptr_t ptr;
    uintptr_t player_info;
    uintptr_t weaponmanager;
    uintptr_t weaponinfo;
    bool IsValid() const { return ptr != 0; }
    float m_fArmor;
    float m_fHealth;
    float m_fMaxHealth;
    Vector3 m_pVecPosition;
    Matrix m_pBoneMatrix;
    Vector3 BoneList[9]{};

    // Bone Caching per Ped update
    std::unordered_map<uint16_t, Vector3> boneCache;
    Vector3 get_cached_bonePosition(uint16_t mask);

    // Arena & Standard Real Health Calculation
    float GetRealHealthValue() const {
        if (m_fHealth <= 0.f) return 0.f;
        if (m_fHealth > 100.f) return m_fHealth - 100.f; // GTA V / Rage MP 100..200 HP scale
        return m_fHealth;
    }

    float GetRealMaxHealthValue() const {
        if (m_fMaxHealth > 100.f) return m_fMaxHealth - 100.f;
        return (m_fMaxHealth > 0.f) ? m_fMaxHealth : 100.f;
    }

    float GetRealHealthFraction() const {
        float realHp = GetRealHealthValue();
        float realMax = GetRealMaxHealthValue();
        if (realMax <= 0.f) return 0.f;
        return ImClamp(realHp / realMax, 0.f, 1.f);
    }

    bool get_player(uintptr_t& address);
    uintptr_t get_weaponmanager();
    uintptr_t get_weaponinfo();
    uint32_t get_weaponhash();
    bool isPlayer();
    bool isDead();
    std::string GetPlayerName();
    int GetPlayerId();
    std::string GetPlayerFraction();
    bool IsAdmin();

    bool Update();
    void UpdateBones();
    bool IsVisible();
    bool IsGameInvisible();

    void draw_skeleton(ImColor pizda, const Matrix& viewMatrix, float thickness = 1.5f, bool lodOptimize = false, float pDist = 0.f);
};