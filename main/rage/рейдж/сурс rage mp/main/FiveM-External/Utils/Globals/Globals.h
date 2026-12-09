#pragma once

#include <string>

#include <Windows.h>

#include <vector>

#include <unordered_set>

#include <map>

#include "../../ImGui/imgui.h"



// Структура для определения оружия

struct WepDef { uint32_t hash; const char* en; const char* ru; };



// Структура для Hash ESP кастомных предметов

struct CustomHashEntry {

    std::string name;

    uint32_t hash = 0;

    bool line = true;

    ImColor nameColor = { 0.2f, 1.0f, 0.2f, 1.0f }; // Green by default

    ImColor lineColor = { 1.0f, 0.2f, 0.2f, 1.0f }; // Red by default

};



// Объявляем внешние переменные

extern std::map<uint32_t, ImVec4> g_wepCustomColors;

extern std::map<uint32_t, ImVec4> g_arrowCustomColors;

extern std::map<uint32_t, ImVec4> g_dropWeaponColors;

extern std::map<uint32_t, ImVec4> g_wepIconCustomColors;

extern const WepDef k_all_weps[];

extern const int k_all_weps_count;



struct Globals

{

    std::string username;

    bool Run = false;

    bool ShowMenu = false;

    bool InLoaderMode = true;

    bool ShowLoader = false;

    bool HasActiveLicense = false;

    int LoaderLang = 0;

    std::string LoaderStatusLog = "";



    HWND GameHwnd = NULL;

    RECT GameRect{};

    POINT GamePoint{};

    std::string ProcName;



    // Vector Aim

    bool VectorAim = false;

    int VectorKey = VK_RBUTTON;

    int VectorKeyMode = 0; // 0 = Hold, 1 = Toggle

    bool VectorKeyActive = false;

    int VectorBone = 0; // 0 = Nearest, 1 = Head, 2 = Neck, 3 = Chest, 4 = Pelvis, 5 = Left Hand, 6 = Right Hand, 7 = Left Ankle, 8 = Right Ankle, 9 = Left Foot, 10 = Right Foot

    float VectorFOV = 150.f;

    float VectorSmooth = 5.f; // 1.0 = Instant, 10.0 = Smooth

    bool VectorDrawFOV = true;

    ImColor VectorFOVColor = { 1.f, 1.f, 1.f, 0.4f };

    float VectorMaxDist = 300.f;

    bool VectorIgnoreFriends = true;

    bool VectorIgnoreDead = true;

    bool VectorVisibleOnly = true;



    // Silent Aim (Separate Feature)

    bool SilentAim = false;

    int SilentKey = VK_RBUTTON;

    int SilentKeyMode = 0; // 0 = Hold, 1 = Toggle

    bool SilentKeyActive = false;

    int SilentBone = 0; // 0 = Nearest, 1 = Head, 2 = Neck, 3 = Chest, 4 = Pelvis, 5 = Left Hand, 6 = Right Hand, 7 = Left Ankle, 8 = Right Ankle, 9 = Left Foot, 10 = Right Foot

    float SilentFOV = 120.f;

    bool SilentDrawFOV = true;

    ImColor SilentFOVColor = { 1.f, 0.2f, 0.2f, 0.4f };

    float SilentMaxDist = 300.f;

    bool SilentIgnoreFriends = true;

    bool SilentIgnoreDead = true;

    bool SilentVisibleOnly = true;

    bool SilentWallshot = false;



    // Triggerbot

    bool Triggerbot = false;

    int TriggerKey = 0;

    float TriggerDelay = 0.f;

    float TriggerMaxDist = 150.f;

    int TriggerKeyMode = 0;

    bool TriggerIgnoreFriends = false;

    bool TriggerIgnoreNPC = false;

    bool TriggerWallshot = false;

    bool TriggerbotActive = false;

    bool TriggerVisibleOnly = true;

    bool TriggerKeyToggled = false;



    // Visual / ESP - Players

    bool ESP = false;

    bool ESP_Box = false;

    int ESP_BoxStyle = 0;

    bool ESP_Line = false;
    int ESP_LineOrigin = 0; // 0: Bottom, 1: Center, 2: Top

    bool ESP_Name = false;

    int ESP_NamePos = 3; // 0: Left, 1: Right, 2: Bottom, 3: Top

    bool ESP_PlayerId = false;

    int ESP_PlayerIdPos = 3; // 0: Left, 1: Right, 2: Bottom, 3: Top

    ImColor ESP_PlayerIdColor = { 0.85f, 0.85f, 0.85f, 0.95f };

    bool ESP_PlayerFraction = false;

    int ESP_PlayerFractionPos = 3; // 0: Left, 1: Right, 2: Bottom, 3: Top

    ImColor ESP_PlayerFractionColor = { 0.35f, 0.75f, 1.f, 1.f };

    bool ESP_Distance = false;

    int ESP_DistancePos = 2; // 0: Left, 1: Right, 2: Bottom, 3: Top

    bool ESP_HealthBar = false;

    int ESP_HealthBarPos = 0; // 0: Left, 1: Right, 2: Bottom, 3: Top

    bool ESP_HealthDynamicColor = false;

    bool ESP_ArmorBar = false;

    int ESP_ArmorBarPos = 0; // 0: Left, 1: Right, 2: Bottom, 3: Top
    bool ESP_Armor = false;
    int ESP_ArmorPos = 2; // 0: Left, 1: Right, 2: Bottom, 3: Top

    bool ESP_Skeleton = false;

    bool ESP_Skeleton2 = false;

    bool ESP_Weapon = false;

    int ESP_WeaponPos = 2; // 0: Left, 1: Right, 2: Bottom, 3: Top

    int ESP_TextOrder = 0; // 0: Distance first/above, 1: Weapon first/above

    bool ESP_WeaponIcon = false;

    int ESP_WeaponIconPos = 2; // 0: Left, 1: Right, 2: Bottom, 3: Top

    ImColor ESP_WeaponIconColor = { 1.f, 1.f, 1.f, 1.f };

    float ESP_WeaponIconSize = 20.f;

    bool ESP_Arrows = false;

    bool ESP_ArrowWeaponIcon = false;

    float ESP_ArrowWeaponIconSize = 14.f;

    float ESP_ArrowFOV = 150.f;

    float ESP_ArrowSize = 10.f;

    float ESP_MaxDistance = 1000.f;

    bool ESP_HoldKey = false;

    int ESP_HoldKeyCode = 0;

    bool PlayerCount = false;

    float PlayerCountPosX = -1.f;

    float PlayerCountPosY = -1.f;

    ImColor PlayerCountColor = { 1.f, 1.f, 1.f, 1.f };



    bool ESP_TargetColorEnable = true;

    ImColor ESP_TargetColor = { 1.f, 0.f, 0.f, 1.f }; // Red target highlight color



    // Drop ESP (оружие на земле)

    bool ESP_DropWeapons = false;

    bool ESP_DropWeaponName = true;

    bool ESP_DropWeaponLine = false;

    bool ESP_DropWeaponDistance = true;

    float ESP_DropWeaponMaxDist = 150.f;

    ImColor ESP_DropWeaponColor = { 1.f, 1.f, 0.f, 1.f };

    ImColor ESP_DropWeaponLineColor = { 1.f, 1.f, 0.f, 0.5f };

    ImColor ESP_DropWeaponDistanceColor = { 1.f, 1.f, 1.f, 0.85f };



    // Hash ESP (Custom Item/Weapon Names, Hashes, Snaplines & Colors)

    bool HashESP_Enabled = false;

    bool HashESP_ShowAll = true;

    bool HashESP_DropLine = false;

    float HashESP_MaxDist = 200.f;

    ImColor HashESP_DefaultNameColor = { 0.2f, 1.0f, 0.2f, 1.0f }; // Green by default

    ImColor HashESP_DefaultLineColor = { 1.0f, 0.2f, 0.2f, 1.0f }; // Red by default

    std::vector<CustomHashEntry> CustomHashes;



    // Friend ESP - полный набор со своими цветами

    bool FriendESP_Enabled = true;



    // Box

    bool FriendESP_Box = true;

    int FriendESP_BoxStyle = 0;

    ImColor FriendESP_BoxColor = { 0.15f, 0.95f, 0.25f, 1.f };



    // Skeleton

    bool FriendESP_Skeleton = true;

    ImColor FriendESP_SkeletonColor = { 0.15f, 0.95f, 0.25f, 1.f };



    // Health bar

    bool FriendESP_HealthBar = false;

    int FriendESP_HealthBarPos = 0;

    bool FriendESP_HealthDynamicColor = false;

    ImColor FriendESP_HealthColor = { 0.2f, 0.72f, 1.f, 1.f };



    // Armor bar

    bool FriendESP_ArmorBar = false;

    int FriendESP_ArmorBarPos = 0;
    bool FriendESP_Armor = false;
    int FriendESP_ArmorPos = 2;

    ImColor FriendESP_ArmorColor = { 0.95f, 0.85f, 0.2f, 1.f };



    // Weapon

    bool FriendESP_Weapon = false;

    int FriendESP_WeaponPos = 2;

    ImColor FriendESP_WeaponColor = { 0.94f, 0.94f, 0.94f, 0.86f };

    bool FriendESP_WeaponIcon = false;

    int FriendESP_WeaponIconPos = 2;
    int FriendAddNearbyKey = 0;

    ImColor FriendESP_WeaponIconColor = { 1.f, 1.f, 1.f, 1.f };



    // Distance

    bool FriendESP_Distance = false;

    int FriendESP_DistancePos = 2;

    ImColor FriendESP_DistanceColor = { 1.f, 1.f, 1.f, 0.85f };



    // Name

    bool FriendESP_Name = false;

    int FriendESP_NamePos = 3;

    ImColor FriendESP_NameColor = { 0.15f, 0.95f, 0.25f, 1.f };

    bool FriendESP_PlayerId = false;

    int FriendESP_PlayerIdPos = 3;

    ImColor FriendESP_PlayerIdColor = { 0.85f, 0.85f, 0.85f, 0.95f };

    bool FriendESP_PlayerFraction = false;

    int FriendESP_PlayerFractionPos = 3;

    ImColor FriendESP_PlayerFractionColor = { 0.35f, 0.75f, 1.f, 1.f };



    // Line

    bool FriendESP_Line = false;
    int FriendESP_LineOrigin = 0; // 0: Bottom, 1: Center, 2: Top

    ImColor FriendESP_LineColor = { 0.15f, 0.95f, 0.25f, 0.5f };



    // Friends

    float FriendRadius = 50.f;

    float FriendMaxDist = 150.f;

    std::unordered_set<uintptr_t> Friends;



    // Admins ESP - полный набор со своими цветами (по дефолту КРАСНЫЕ)

    bool AdminESP_Enabled = true;



    // Line (отрисовать линию до Admins)

    bool AdminESP_Line = true;

    ImColor AdminESP_LineColor = { 1.f, 0.15f, 0.15f, 0.85f };



    // Box

    bool AdminESP_Box = true;

    int AdminESP_BoxStyle = 0;

    ImColor AdminESP_BoxColor = { 1.f, 0.2f, 0.2f, 1.f };



    // Skeleton

    bool AdminESP_Skeleton = true;

    ImColor AdminESP_SkeletonColor = { 1.f, 0.2f, 0.2f, 1.f };



    // Health bar

    bool AdminESP_HealthBar = false;

    int AdminESP_HealthBarPos = 0;

    bool AdminESP_HealthDynamicColor = false;

    ImColor AdminESP_HealthColor = { 1.f, 0.25f, 0.25f, 1.f };



    // Armor bar

    bool AdminESP_ArmorBar = false;

    int AdminESP_ArmorBarPos = 0;

    ImColor AdminESP_ArmorColor = { 1.f, 0.4f, 0.4f, 1.f };



    // Weapon

    bool AdminESP_Weapon = false;

    int AdminESP_WeaponPos = 2;

    ImColor AdminESP_WeaponColor = { 1.f, 0.35f, 0.35f, 0.95f };

    bool AdminESP_WeaponIcon = false;

    int AdminESP_WeaponIconPos = 2;

    ImColor AdminESP_WeaponIconColor = { 1.f, 0.2f, 0.2f, 1.f };



    // Distance

    bool AdminESP_Distance = false;

    int AdminESP_DistancePos = 2;

    ImColor AdminESP_DistanceColor = { 1.f, 0.4f, 0.4f, 0.95f };



    // Name, ID, Fraction

    bool AdminESP_Name = false;

    int AdminESP_NamePos = 3;

    ImColor AdminESP_NameColor = { 1.f, 0.2f, 0.2f, 1.f };



    bool AdminESP_PlayerId = false;

    int AdminESP_PlayerIdPos = 3;

    ImColor AdminESP_PlayerIdColor = { 1.f, 0.45f, 0.45f, 1.f };



    bool AdminESP_PlayerFraction = false;

    int AdminESP_PlayerFractionPos = 3;

    ImColor AdminESP_PlayerFractionColor = { 1.f, 0.3f, 0.3f, 1.f };



    // Admins around you HUD

    bool AdminCount = false;

    float AdminCountPosX = -1.f;

    float AdminCountPosY = -1.f;

    ImColor AdminCountColor = { 1.f, 0.2f, 0.2f, 1.f };



    // Admins set

    std::unordered_set<uintptr_t> Admins;



    // Keybinds HUD

    bool ShowKeybinds = false;

    float KeybindPosX = -1.f;

    float KeybindPosY = -1.f;



    // Misc

    bool Godmode = false;

    float GiveHealthAmount = 50.f;

    bool NoRecoil = false;
    bool SkipAnimEnabled = false;
    int SkipAnimKey = 0;

    bool NoSpread = false;
    bool NoReload = false;
    bool Damager = false;
    float DamagerDelay = 35.0f;

    bool AntiAFK = false;

    int SuicideKey = 0;

    // StreamProof (OBS Bypass) - off by default to allow normal screenshots / Snipping Tool

    bool StreamProof = false;

    bool Txyrone = false;



    // Player Exploits (from Revamp)

    bool FastRun = false;

    float FastRunSpeed = 2.5f; // 1.0f - 10.0f

    bool InfiniteStamina = false;

    bool TpWaypoint = false;

    bool TpWaypointGlide = true; // smooth glide vs instant TP

    int TpWaypointKey = 0;



    // Script Features

    bool HeavyDetect = false;

    bool HeavyDetectLoaded = false;

    double HeavyDetectLoadTime = 0.0;

    bool HeavyDetectedActive = false;



    bool Noclip = false;

    float NoclipSpeed = 0.2f;

    int NoclipKey = 0;



    // FreeCam

    bool Freecam = false;

    float FreecamSpeed = 0.3f;

    float FreecamSensitivity = 0.003f;

    int FreecamKey = 0;



    // Crosshair

    bool Crosshair = false;

    enum CrosshairType { DOT, CROSS, CIRCLE };

    CrosshairType CrosshairStyle = DOT;

    float CrosshairSize = 5.0f;

    float CrosshairThickness = 1.0f;

    float CrosshairGap = 2.0f;

    float CrosshairOutline = 0.0f;

    float CrosshairRotation = 0.0f;

    ImColor CrosshairColor = { 1.f, 1.f, 1.f, 1.f };

    ImFont* CurrentFont = nullptr;



    // Keys

    int MenuKey = VK_INSERT;

    int UnloadKey = 0;



    // Colors for Players ESP

    ImColor col_NPC = { 1.f, 0.f, 0.f, 1.f };

    ImColor col_Visible = { 0.f, 1.f, 0.f, 1.f };

    ImColor col_NonVisible = { 1.f, 1.f, 1.f, 1.f };

        bool ESP_VisibleCheck = false;
    ImColor ESP_BoxColor_Visible = { 0.2f, 1.f, 0.2f, 1.f };
    ImColor ESP_BoxColor_Invisible = { 1.f, 0.2f, 0.2f, 1.f };
    ImColor ESP_SkeletonColor_Visible = { 0.2f, 1.f, 0.2f, 1.f };
    ImColor ESP_SkeletonColor_Invisible = { 1.f, 0.2f, 0.2f, 1.f };
    ImColor ESP_BoxColor = { 1.f, 1.f, 1.f, 1.f };

    ImColor ESP_NameColor = { 1.f, 1.f, 1.f, 1.f };

    ImColor ESP_SkeletonColor = { 1.f, 1.f, 1.f, 1.f };

    ImColor ESP_HealthColor = { 0.2f, 0.72f, 1.f, 1.f };

    ImColor ESP_ArmorColor = { 0.95f, 0.85f, 0.2f, 1.f };

    ImColor ESP_DistanceColor = { 1.f, 1.f, 1.f, 0.85f };

    ImColor ESP_WeaponColor = { 0.94f, 0.94f, 0.94f, 0.86f };

    ImColor ESP_ArrowColor = { 1.f, 1.f, 1.f, 1.f };

    ImColor ESP_ArrowColor_HS = { 1.f, 0.2f, 0.2f, 1.f };

    // ESP Customizations

    float ESP_RenderDistance = 300.f;

    bool ESP_BoxFill = true;

    ImColor ESP_BoxFillColor = { 0.1f, 0.1f, 0.1f, 0.25f };

    bool SkeletonDots = true;

    bool TorsoMesh = true;

    bool IgnoreDead = true;

    float ESP_SkeletonThickness = 1.5f;

    bool ESP_SkeletonLOD = true;



    // Custom C++ User Scripts

    struct UserScript {

        std::string name;

        std::string code;

        bool enabled = false;

        int keybind = 0;

    };

    std::vector<UserScript> UserScripts;



    // Chams (Fill ESP)

    bool Chams = false;

    ImColor ChamsColor = { 0.8f, 0.2f, 1.f, 0.45f };

    ImColor ChamsVisibleColor = { 0.2f, 1.f, 0.4f, 0.55f };

};



struct Color { float r, g, b, a; };



extern Globals g;

extern bool IsKeyDown(int VK);

extern const char* KeyNames[];