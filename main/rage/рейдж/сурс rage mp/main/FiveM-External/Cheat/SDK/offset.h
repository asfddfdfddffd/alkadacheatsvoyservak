#pragma once

namespace offset
{
    // Base (GTA V Build 3258)
    constexpr auto GameWorld = 0x25B14B0;
    constexpr auto ReplayInterface = 0x1FBD4F0;
    constexpr auto ViewPort = 0x201DBA0;
    constexpr auto Camera = 0x201ED50; // CamGameplayDirector (build 3258 from revamp)
    constexpr auto CameraFallback = 0x20D2780;
    constexpr auto BlipList = 0x2023400; // BlipList (build 3258 from revamp)
    constexpr auto TriggerState = 0x202C8E0;

    // Pedv
    constexpr auto m_bMatrix = 0x60; 
    constexpr auto m_pLocation = 0x90; 
    constexpr auto m_pGodMode = 0x189; 
    constexpr auto m_pHealth = 0x280; 
    constexpr auto m_pMaxHealth = 0x284;
    constexpr auto m_pBoneList = 0x410;
    constexpr auto m_pArmor = 0x150C; 
    constexpr auto m_VisibleCheck = 0x145C;

    // Pointer
    constexpr auto m_pInfo = 0x10A8;
    constexpr auto m_pWeaponManager = 0x10B8;
    constexpr auto m_pSpeed = 0xCF0;
    constexpr auto m_pStamina = 0xCF4;

    // CurrentWeapon (WeaponManager + 0x20)
    constexpr auto m_WepSpread = 0x74; 
    constexpr auto m_WepRecoil = 0x2E4;
    constexpr auto m_WepRecoil1 = 0x2E8;
    constexpr auto m_WepRecoil2 = 0x84;
    constexpr auto m_WepRecoilShake = 0x2F4;
    constexpr auto m_WepBatchSpread = 0x70;
    constexpr auto m_WepRange = 0x28C; 

    constexpr auto freecam = 0x27C17F;
    constexpr auto silent = 0x1044482;

    constexpr auto FragInst = 0x1430;
}
