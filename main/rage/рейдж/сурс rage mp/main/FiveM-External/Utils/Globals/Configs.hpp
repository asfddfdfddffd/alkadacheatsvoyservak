#pragma once
#include <Windows.h>
#include <string>
#include <map>
#include <fstream>
#include <filesystem>
#include <random>
#include <vector>
#include "Globals.h"

namespace cfg
{
    class helper
    {
    public:
        __forceinline BOOL WritePrivateProfileInt(LPCSTR app, LPCSTR key, int v, LPCSTR file) {
            char s[64]; sprintf_s(s, "%d", v);
            return WritePrivateProfileStringA(app, key, s, file);
        }
        __forceinline BOOL WritePrivateProfileFloat(LPCSTR app, LPCSTR key, float v, LPCSTR file) {
            char s[64]; sprintf_s(s, "%f", v);
            return WritePrivateProfileStringA(app, key, s, file);
        }
        __forceinline float GetPrivateProfileFloat(LPCSTR app, LPCSTR key, float def, LPCSTR file) {
            char s[64];
            GetPrivateProfileStringA(app, key, std::to_string(def).c_str(), s, 64, file);
            return (float)atof(s);
        }
        __forceinline void WritePrivateProfileColor(LPCSTR app, LPCSTR key, ImColor* col, LPCSTR file) {
            char s[128];
            sprintf_s(s, "%f,%f,%f,%f", col->Value.x, col->Value.y, col->Value.z, col->Value.w);
            WritePrivateProfileStringA(app, key, s, file);
        }
        __forceinline ImColor GetPrivateProfileColor(LPCSTR app, LPCSTR key, ImColor def, LPCSTR file) {
            char s[128];
            GetPrivateProfileStringA(app, key, "", s, 128, file);
            if (strlen(s) == 0) return def;
            float r, g, b, a;
            sscanf_s(s, "%f,%f,%f,%f", &r, &g, &b, &a);
            return ImColor(r, g, b, a);
        }
    };
    static helper* help = new helper();
    static std::map<std::string, std::string> g_cfg_map;
    static std::string g_map_index_path;

    static std::string TempDir() {
        char buf[MAX_PATH]{};
        GetTempPathA(MAX_PATH, buf);
        return std::string(buf);
    }
    static std::string RandomName() {
        static std::mt19937 rng{ std::random_device{}() };
        static const char* chars = "0123456789ABCDEF";
        std::string s = "tmp";
        for (int i = 0; i < 7; i++) s += chars[rng() % 16];
        return s + ".js";
    }
    static void LoadIndex() {
        g_map_index_path = TempDir() + "tmp_idx.dat";
        g_cfg_map.clear();
        std::ifstream in(g_map_index_path);
        std::string name, file;
        while (in >> name >> file)
            g_cfg_map[name] = TempDir() + file;
    }
    static void SaveIndex() {
        std::ofstream out(g_map_index_path, std::ios::trunc);
        for (auto& kv : g_cfg_map) {
            auto pos = kv.second.find_last_of("\\/");
            std::string fname = (pos == std::string::npos) ? kv.second : kv.second.substr(pos + 1);
            out << kv.first << " " << fname << "\n";
        }
    }

    class config
    {
    public:
        void savecfg(LPCSTR displayName)
        {
            LoadIndex();
            std::string name = displayName;
            if (name.empty()) return;
            if (!g_cfg_map.count(name))
                g_cfg_map[name] = TempDir() + RandomName();
            SaveIndex();
            const char* path = g_cfg_map[name].c_str();

            auto saveColor = [&](const char* group, ImColor* col) {
                help->WritePrivateProfileFloat(group, "R", col->Value.x, path);
                help->WritePrivateProfileFloat(group, "G", col->Value.y, path);
                help->WritePrivateProfileFloat(group, "B", col->Value.z, path);
                help->WritePrivateProfileFloat(group, "A", col->Value.w, path);
            };

            // Vector Aim
            help->WritePrivateProfileInt("VectorAim", "Enabled", g.VectorAim, path);
            help->WritePrivateProfileInt("VectorAim", "Key", g.VectorKey, path);
            help->WritePrivateProfileInt("VectorAim", "KeyMode", g.VectorKeyMode, path);
            help->WritePrivateProfileInt("VectorAim", "Bone", g.VectorBone, path);
            help->WritePrivateProfileFloat("VectorAim", "FOV", g.VectorFOV, path);
            help->WritePrivateProfileFloat("VectorAim", "Smooth", g.VectorSmooth, path);
            help->WritePrivateProfileInt("VectorAim", "DrawFOV", g.VectorDrawFOV, path);
            help->WritePrivateProfileFloat("VectorAim", "MaxDist", g.VectorMaxDist, path);
            help->WritePrivateProfileInt("VectorAim", "VisibleOnly", g.VectorVisibleOnly, path);
            help->WritePrivateProfileInt("VectorAim", "IgnoreDead", g.VectorIgnoreDead, path);

            // Silent Aim
            help->WritePrivateProfileInt("SilentAim", "Enabled", g.SilentAim, path);
            help->WritePrivateProfileInt("SilentAim", "Key", g.SilentKey, path);
            help->WritePrivateProfileInt("SilentAim", "KeyMode", g.SilentKeyMode, path);
            help->WritePrivateProfileInt("SilentAim", "Bone", g.SilentBone, path);
            help->WritePrivateProfileFloat("SilentAim", "FOV", g.SilentFOV, path);
            help->WritePrivateProfileInt("SilentAim", "DrawFOV", g.SilentDrawFOV, path);
            help->WritePrivateProfileFloat("SilentAim", "MaxDist", g.SilentMaxDist, path);
            help->WritePrivateProfileInt("SilentAim", "VisibleOnly", g.SilentVisibleOnly, path);
            help->WritePrivateProfileInt("SilentAim", "IgnoreDead", g.SilentIgnoreDead, path);
            help->WritePrivateProfileInt("SilentAim", "Wallshot", g.SilentWallshot, path);

            // Trigger
            help->WritePrivateProfileInt("Trigger", "Enabled", g.Triggerbot, path);
            help->WritePrivateProfileInt("Trigger", "Key", g.TriggerKey, path);
            help->WritePrivateProfileInt("Trigger", "KeyMode", g.TriggerKeyMode, path);
            help->WritePrivateProfileFloat("Trigger", "Delay", g.TriggerDelay, path);
            help->WritePrivateProfileInt("Trigger", "IgnoreFriends", g.TriggerIgnoreFriends, path);
            help->WritePrivateProfileInt("Trigger", "IgnoreNPC", g.TriggerIgnoreNPC, path);
            help->WritePrivateProfileInt("Trigger", "VisibleOnly", g.TriggerVisibleOnly, path);

            // Visuals - Players ESP
            help->WritePrivateProfileInt("Visuals", "toggle", g.ESP, path);
            help->WritePrivateProfileInt("Visuals", "box", g.ESP_Box, path);
            help->WritePrivateProfileInt("Visuals", "box_style", g.ESP_BoxStyle, path);
            help->WritePrivateProfileInt("Visuals", "distance", g.ESP_Distance, path);
            help->WritePrivateProfileInt("Visuals", "healthbar", g.ESP_HealthBar, path);
            help->WritePrivateProfileInt("Visuals", "health_dynamic_color", g.ESP_HealthDynamicColor, path);
            help->WritePrivateProfileInt("Visuals", "armorbar", g.ESP_ArmorBar, path);
            help->WritePrivateProfileInt("Visuals", "skeleton2", g.ESP_Skeleton2, path);
            help->WritePrivateProfileInt("Visuals", "weapon", g.ESP_Weapon, path);
            help->WritePrivateProfileInt("Visuals", "weapon_icon", g.ESP_WeaponIcon, path);
            help->WritePrivateProfileInt("Visuals", "weapon_icon_pos", g.ESP_WeaponIconPos, path);
            help->WritePrivateProfileFloat("Visuals", "weapon_icon_size", g.ESP_WeaponIconSize, path);
            help->WritePrivateProfileInt("Visuals", "ESP_Arrows", g.ESP_Arrows, path);
            help->WritePrivateProfileInt("Visuals", "arrow_weapon_icon", g.ESP_ArrowWeaponIcon, path);
            help->WritePrivateProfileFloat("Visuals", "arrow_weapon_icon_size", g.ESP_ArrowWeaponIconSize, path);
            help->WritePrivateProfileFloat("Visuals", "ESP_ArrowFOV", g.ESP_ArrowFOV, path);
            help->WritePrivateProfileFloat("Visuals", "ESP_ArrowSize", g.ESP_ArrowSize, path);
            help->WritePrivateProfileFloat("Visuals", "ESP_RenderDistance", g.ESP_RenderDistance, path);
            help->WritePrivateProfileInt("Visuals", "ESP_BoxFill", g.ESP_BoxFill, path);
            help->WritePrivateProfileFloat("Visuals", "KeybindPosX", g.KeybindPosX, path);
            help->WritePrivateProfileFloat("Visuals", "KeybindPosY", g.KeybindPosY, path);
            help->WritePrivateProfileFloat("Visuals", "PlayerCountPosX", g.PlayerCountPosX, path);
            help->WritePrivateProfileFloat("Visuals", "PlayerCountPosY", g.PlayerCountPosY, path);
            help->WritePrivateProfileInt("Visuals", "ESP_HealthBarPos", g.ESP_HealthBarPos, path);
            help->WritePrivateProfileInt("Visuals", "ESP_ArmorBarPos", g.ESP_ArmorBarPos, path);
            help->WritePrivateProfileInt("Visuals", "ESP_Armor", g.ESP_Armor, path);
            help->WritePrivateProfileInt("Visuals", "ESP_ArmorPos", g.ESP_ArmorPos, path);
            help->WritePrivateProfileInt("Visuals", "ESP_Line", g.ESP_Line, path);
            help->WritePrivateProfileInt("Visuals", "ESP_LineOrigin", g.ESP_LineOrigin, path);
            help->WritePrivateProfileInt("Visuals", "ESP_DistancePos", g.ESP_DistancePos, path);
            help->WritePrivateProfileInt("Visuals", "ESP_WeaponPos", g.ESP_WeaponPos, path);
            help->WritePrivateProfileInt("Visuals", "ESP_TextOrder", g.ESP_TextOrder, path);
            help->WritePrivateProfileInt("Visuals", "IgnoreDead", g.IgnoreDead, path);
            help->WritePrivateProfileFloat("Visuals", "ESP_SkeletonThickness", g.ESP_SkeletonThickness, path);
            help->WritePrivateProfileInt("Visuals", "ESP_SkeletonLOD", g.ESP_SkeletonLOD, path);

            // Friend ESP
            help->WritePrivateProfileInt("FriendESP", "Enabled", g.FriendESP_Enabled, path);
            help->WritePrivateProfileInt("FriendESP", "Box", g.FriendESP_Box, path);
            help->WritePrivateProfileInt("FriendESP", "BoxStyle", g.FriendESP_BoxStyle, path);
            help->WritePrivateProfileInt("FriendESP", "Skeleton", g.FriendESP_Skeleton, path);
            help->WritePrivateProfileInt("FriendESP", "HealthBar", g.FriendESP_HealthBar, path);
            help->WritePrivateProfileInt("FriendESP", "HealthDynamicColor", g.FriendESP_HealthDynamicColor, path);
            help->WritePrivateProfileInt("FriendESP", "HealthBarPos", g.FriendESP_HealthBarPos, path);
            help->WritePrivateProfileInt("FriendESP", "ArmorBar", g.FriendESP_ArmorBar, path);
            help->WritePrivateProfileInt("FriendESP", "ArmorBarPos", g.FriendESP_ArmorBarPos, path);
            help->WritePrivateProfileInt("FriendESP", "Weapon", g.FriendESP_Weapon, path);
            help->WritePrivateProfileInt("FriendESP", "WeaponPos", g.FriendESP_WeaponPos, path);
            help->WritePrivateProfileInt("FriendESP", "WeaponIcon", g.FriendESP_WeaponIcon, path);
            help->WritePrivateProfileInt("FriendESP", "WeaponIconPos", g.FriendESP_WeaponIconPos, path);
            help->WritePrivateProfileInt("FriendESP", "Distance", g.FriendESP_Distance, path);
            help->WritePrivateProfileInt("FriendESP", "DistancePos", g.FriendESP_DistancePos, path);
            help->WritePrivateProfileInt("FriendESP", "Line", g.FriendESP_Line, path);
            help->WritePrivateProfileInt("FriendESP", "LineOrigin", g.FriendESP_LineOrigin, path);
            help->WritePrivateProfileInt("FriendESP", "Armor", g.FriendESP_Armor, path);
            help->WritePrivateProfileInt("FriendESP", "ArmorPos", g.FriendESP_ArmorPos, path);
            help->WritePrivateProfileInt("FriendESP", "AddNearbyKey", g.FriendAddNearbyKey, path);

            // Misc
            help->WritePrivateProfileInt("Misc", "menu_key", g.MenuKey, path);
            help->WritePrivateProfileInt("Misc", "UnloadKey", g.UnloadKey, path);
            help->WritePrivateProfileInt("Misc", "SuicideKey", g.SuicideKey, path);
            help->WritePrivateProfileInt("Misc", "StreamProof", g.StreamProof, path);
            help->WritePrivateProfileInt("Misc", "AntiAFK", g.AntiAFK, path);
            help->WritePrivateProfileInt("Misc", "NoclipKey", g.NoclipKey, path);
            help->WritePrivateProfileFloat("Misc", "NoclipSpeed", g.NoclipSpeed, path);
            help->WritePrivateProfileInt("Misc", "PlayerCount", g.PlayerCount, path);
            help->WritePrivateProfileInt("Misc", "ShowKeybinds", g.ShowKeybinds, path);

            // Friends
            help->WritePrivateProfileFloat("Friends", "Radius", g.FriendRadius, path);
            help->WritePrivateProfileFloat("Friends", "MaxDist", g.FriendMaxDist, path);

            // Colors - Players ESP
            saveColor("Colors.npc", &g.col_NPC);
            saveColor("Colors.Box", &g.ESP_BoxColor);
            saveColor("Colors.Skeleton", &g.ESP_SkeletonColor);
            saveColor("Colors.Health", &g.ESP_HealthColor);
            saveColor("Colors.Armor", &g.ESP_ArmorColor);
            saveColor("Colors.Distance", &g.ESP_DistanceColor);
            saveColor("Colors.Weapon", &g.ESP_WeaponColor);
            saveColor("Colors.WeaponIcon", &g.ESP_WeaponIconColor);
            saveColor("Colors.Arrow", &g.ESP_ArrowColor);
            saveColor("Colors.Crosshair", &g.CrosshairColor);
            saveColor("Colors.VectorFOV", &g.VectorFOVColor);
            saveColor("Colors.SilentFOV", &g.SilentFOVColor);
            saveColor("Colors.PlayerCount", &g.PlayerCountColor);

            // Colors - Friend ESP
            saveColor("FriendColors.Box", &g.FriendESP_BoxColor);
            saveColor("FriendColors.Skeleton", &g.FriendESP_SkeletonColor);
            saveColor("FriendColors.Health", &g.FriendESP_HealthColor);
            saveColor("FriendColors.Armor", &g.FriendESP_ArmorColor);
            saveColor("FriendColors.Weapon", &g.FriendESP_WeaponColor);
            saveColor("FriendColors.WeaponIcon", &g.FriendESP_WeaponIconColor);
            saveColor("FriendColors.Distance", &g.FriendESP_DistanceColor);
            saveColor("FriendColors.Line", &g.FriendESP_LineColor);

            // Weapon colors (ESP оружия на игроках)
            for (auto& [hash, color] : g_wepCustomColors) {
                char section[64];
                sprintf_s(section, "WeaponColors.%08X", hash);
                help->WritePrivateProfileFloat(section, "R", color.x, path);
                help->WritePrivateProfileFloat(section, "G", color.y, path);
                help->WritePrivateProfileFloat(section, "B", color.z, path);
                help->WritePrivateProfileFloat(section, "A", color.w, path);
            }

            // Arrow colors
            for (auto& [hash, color] : g_arrowCustomColors) {
                char section[64];
                sprintf_s(section, "ArrowColors.%08X", hash);
                help->WritePrivateProfileFloat(section, "R", color.x, path);
                help->WritePrivateProfileFloat(section, "G", color.y, path);
                help->WritePrivateProfileFloat(section, "B", color.z, path);
                help->WritePrivateProfileFloat(section, "A", color.w, path);
            }

            // Weapon Icon colors
            for (auto& [hash, color] : g_wepIconCustomColors) {
                char section[64];
                sprintf_s(section, "WeaponIconColors.%08X", hash);
                help->WritePrivateProfileFloat(section, "R", color.x, path);
                help->WritePrivateProfileFloat(section, "G", color.y, path);
                help->WritePrivateProfileFloat(section, "B", color.z, path);
                help->WritePrivateProfileFloat(section, "A", color.w, path);
            }
        }

        void loadcfg(LPCSTR displayName)
        {
            LoadIndex();
            std::string name = displayName;
            if (!g_cfg_map.count(name)) return;
            const char* path = g_cfg_map[name].c_str();

            auto loadColor = [&](const char* group, ImColor* col) {
                col->Value.x = help->GetPrivateProfileFloat(group, "R", col->Value.x, path);
                col->Value.y = help->GetPrivateProfileFloat(group, "G", col->Value.y, path);
                col->Value.z = help->GetPrivateProfileFloat(group, "B", col->Value.z, path);
                col->Value.w = help->GetPrivateProfileFloat(group, "A", col->Value.w, path);
            };

            // Vector Aim
            g.VectorAim = GetPrivateProfileIntA("VectorAim", "Enabled", g.VectorAim, path);
            g.VectorKey = GetPrivateProfileIntA("VectorAim", "Key", g.VectorKey, path);
            g.VectorKeyMode = GetPrivateProfileIntA("VectorAim", "KeyMode", g.VectorKeyMode, path);
            g.VectorBone = GetPrivateProfileIntA("VectorAim", "Bone", g.VectorBone, path);
            g.VectorFOV = help->GetPrivateProfileFloat("VectorAim", "FOV", g.VectorFOV, path);
            g.VectorSmooth = help->GetPrivateProfileFloat("VectorAim", "Smooth", g.VectorSmooth, path);
            g.VectorDrawFOV = GetPrivateProfileIntA("VectorAim", "DrawFOV", g.VectorDrawFOV, path);
            g.VectorMaxDist = help->GetPrivateProfileFloat("VectorAim", "MaxDist", g.VectorMaxDist, path);
            g.VectorVisibleOnly = GetPrivateProfileIntA("VectorAim", "VisibleOnly", g.VectorVisibleOnly, path);
            g.VectorIgnoreDead = GetPrivateProfileIntA("VectorAim", "IgnoreDead", g.VectorIgnoreDead, path);

            // Silent Aim
            g.SilentAim = GetPrivateProfileIntA("SilentAim", "Enabled", g.SilentAim, path);
            g.SilentKey = GetPrivateProfileIntA("SilentAim", "Key", g.SilentKey, path);
            g.SilentKeyMode = GetPrivateProfileIntA("SilentAim", "KeyMode", g.SilentKeyMode, path);
            g.SilentBone = GetPrivateProfileIntA("SilentAim", "Bone", g.SilentBone, path);
            g.SilentFOV = help->GetPrivateProfileFloat("SilentAim", "FOV", g.SilentFOV, path);
            g.SilentDrawFOV = GetPrivateProfileIntA("SilentAim", "DrawFOV", g.SilentDrawFOV, path);
            g.SilentMaxDist = help->GetPrivateProfileFloat("SilentAim", "MaxDist", g.SilentMaxDist, path);
            g.SilentVisibleOnly = GetPrivateProfileIntA("SilentAim", "VisibleOnly", g.SilentVisibleOnly, path);
            g.SilentIgnoreDead = GetPrivateProfileIntA("SilentAim", "IgnoreDead", g.SilentIgnoreDead, path);
            g.SilentWallshot = GetPrivateProfileIntA("SilentAim", "Wallshot", g.SilentWallshot, path);

            // Trigger
            g.Triggerbot = GetPrivateProfileIntA("Trigger", "Enabled", g.Triggerbot, path);
            g.TriggerKey = GetPrivateProfileIntA("Trigger", "Key", g.TriggerKey, path);
            g.TriggerKeyMode = GetPrivateProfileIntA("Trigger", "KeyMode", g.TriggerKeyMode, path);
            g.TriggerDelay = help->GetPrivateProfileFloat("Trigger", "Delay", g.TriggerDelay, path);
            g.TriggerIgnoreFriends = GetPrivateProfileIntA("Trigger", "IgnoreFriends", g.TriggerIgnoreFriends, path);
            g.TriggerIgnoreNPC = GetPrivateProfileIntA("Trigger", "IgnoreNPC", g.TriggerIgnoreNPC, path);
            g.TriggerVisibleOnly = GetPrivateProfileIntA("Trigger", "VisibleOnly", g.TriggerVisibleOnly, path);

            // Visuals - Players ESP
            g.ESP = GetPrivateProfileIntA("Visuals", "toggle", g.ESP, path);
            g.ESP_Box = GetPrivateProfileIntA("Visuals", "box", g.ESP_Box, path);
            g.ESP_BoxStyle = GetPrivateProfileIntA("Visuals", "box_style", g.ESP_BoxStyle, path);
            g.ESP_Distance = GetPrivateProfileIntA("Visuals", "distance", g.ESP_Distance, path);
            g.ESP_HealthBar = GetPrivateProfileIntA("Visuals", "healthbar", g.ESP_HealthBar, path);
            g.ESP_HealthDynamicColor = GetPrivateProfileIntA("Visuals", "health_dynamic_color", g.ESP_HealthDynamicColor, path);
            g.ESP_ArmorBar = GetPrivateProfileIntA("Visuals", "armorbar", g.ESP_ArmorBar, path);
            g.ESP_Skeleton2 = GetPrivateProfileIntA("Visuals", "skeleton2", g.ESP_Skeleton2, path);
            g.ESP_Weapon = GetPrivateProfileIntA("Visuals", "weapon", g.ESP_Weapon, path);
            g.ESP_WeaponIcon = GetPrivateProfileIntA("Visuals", "weapon_icon", g.ESP_WeaponIcon, path);
            g.ESP_WeaponIconPos = GetPrivateProfileIntA("Visuals", "weapon_icon_pos", g.ESP_WeaponIconPos, path);
            g.ESP_WeaponIconSize = help->GetPrivateProfileFloat("Visuals", "weapon_icon_size", g.ESP_WeaponIconSize, path);
            g.ESP_Arrows = GetPrivateProfileIntA("Visuals", "ESP_Arrows", g.ESP_Arrows, path);
            g.ESP_ArrowWeaponIcon = GetPrivateProfileIntA("Visuals", "arrow_weapon_icon", g.ESP_ArrowWeaponIcon, path);
            g.ESP_ArrowWeaponIconSize = help->GetPrivateProfileFloat("Visuals", "arrow_weapon_icon_size", g.ESP_ArrowWeaponIconSize, path);
            g.ESP_ArrowSize = help->GetPrivateProfileFloat("Visuals", "ESP_ArrowSize", g.ESP_ArrowSize, path);
            g.ESP_ArrowFOV = help->GetPrivateProfileFloat("Visuals", "ESP_ArrowFOV", g.ESP_ArrowFOV, path);
            g.KeybindPosX = help->GetPrivateProfileFloat("Visuals", "KeybindPosX", g.KeybindPosX, path);
            g.KeybindPosY = help->GetPrivateProfileFloat("Visuals", "KeybindPosY", g.KeybindPosY, path);
            g.PlayerCountPosX = help->GetPrivateProfileFloat("Visuals", "PlayerCountPosX", g.PlayerCountPosX, path);
            g.PlayerCountPosY = help->GetPrivateProfileFloat("Visuals", "PlayerCountPosY", g.PlayerCountPosY, path);
            g.ESP_HealthBarPos = GetPrivateProfileIntA("Visuals", "ESP_HealthBarPos", g.ESP_HealthBarPos, path);
            g.ESP_ArmorBarPos = GetPrivateProfileIntA("Visuals", "ESP_ArmorBarPos", g.ESP_ArmorBarPos, path);
            g.ESP_Armor = GetPrivateProfileIntA("Visuals", "ESP_Armor", g.ESP_Armor, path);
            g.ESP_ArmorPos = GetPrivateProfileIntA("Visuals", "ESP_ArmorPos", g.ESP_ArmorPos, path);
            g.ESP_Line = GetPrivateProfileIntA("Visuals", "ESP_Line", g.ESP_Line, path);
            g.ESP_LineOrigin = GetPrivateProfileIntA("Visuals", "ESP_LineOrigin", g.ESP_LineOrigin, path);
            g.ESP_DistancePos = GetPrivateProfileIntA("Visuals", "ESP_DistancePos", g.ESP_DistancePos, path);
            g.ESP_WeaponPos = GetPrivateProfileIntA("Visuals", "ESP_WeaponPos", g.ESP_WeaponPos, path);
            g.ESP_TextOrder = GetPrivateProfileIntA("Visuals", "ESP_TextOrder", g.ESP_TextOrder, path);
            g.IgnoreDead = GetPrivateProfileIntA("Visuals", "IgnoreDead", g.IgnoreDead, path);
            g.ESP_SkeletonThickness = help->GetPrivateProfileFloat("Visuals", "ESP_SkeletonThickness", g.ESP_SkeletonThickness, path);
            g.ESP_SkeletonLOD = GetPrivateProfileIntA("Visuals", "ESP_SkeletonLOD", g.ESP_SkeletonLOD, path);

            // Friend ESP
            g.FriendESP_Enabled = GetPrivateProfileIntA("FriendESP", "Enabled", g.FriendESP_Enabled, path);
            g.FriendESP_Box = GetPrivateProfileIntA("FriendESP", "Box", g.FriendESP_Box, path);
            g.FriendESP_BoxStyle = GetPrivateProfileIntA("FriendESP", "BoxStyle", g.FriendESP_BoxStyle, path);
            g.FriendESP_Skeleton = GetPrivateProfileIntA("FriendESP", "Skeleton", g.FriendESP_Skeleton, path);
            g.FriendESP_HealthBar = GetPrivateProfileIntA("FriendESP", "HealthBar", g.FriendESP_HealthBar, path);
            g.FriendESP_HealthDynamicColor = GetPrivateProfileIntA("FriendESP", "HealthDynamicColor", g.FriendESP_HealthDynamicColor, path);
            g.FriendESP_HealthBarPos = GetPrivateProfileIntA("FriendESP", "HealthBarPos", g.FriendESP_HealthBarPos, path);
            g.FriendESP_ArmorBar = GetPrivateProfileIntA("FriendESP", "ArmorBar", g.FriendESP_ArmorBar, path);
            g.FriendESP_ArmorBarPos = GetPrivateProfileIntA("FriendESP", "ArmorBarPos", g.FriendESP_ArmorBarPos, path);
            g.FriendESP_Armor = GetPrivateProfileIntA("FriendESP", "Armor", g.FriendESP_Armor, path);
            g.FriendESP_ArmorPos = GetPrivateProfileIntA("FriendESP", "ArmorPos", g.FriendESP_ArmorPos, path);
            g.FriendESP_Weapon = GetPrivateProfileIntA("FriendESP", "Weapon", g.FriendESP_Weapon, path);
            g.FriendESP_WeaponPos = GetPrivateProfileIntA("FriendESP", "WeaponPos", g.FriendESP_WeaponPos, path);
            g.FriendESP_WeaponIcon = GetPrivateProfileIntA("FriendESP", "WeaponIcon", g.FriendESP_WeaponIcon, path);
            g.FriendESP_WeaponIconPos = GetPrivateProfileIntA("FriendESP", "WeaponIconPos", g.FriendESP_WeaponIconPos, path);
            g.FriendESP_Distance = GetPrivateProfileIntA("FriendESP", "Distance", g.FriendESP_Distance, path);
            g.FriendESP_DistancePos = GetPrivateProfileIntA("FriendESP", "DistancePos", g.FriendESP_DistancePos, path);
            g.FriendESP_Line = GetPrivateProfileIntA("FriendESP", "Line", g.FriendESP_Line, path);
            g.FriendESP_LineOrigin = GetPrivateProfileIntA("FriendESP", "LineOrigin", g.FriendESP_LineOrigin, path);
            g.FriendAddNearbyKey = GetPrivateProfileIntA("FriendESP", "AddNearbyKey", g.FriendAddNearbyKey, path);

            // Misc
            g.MenuKey = GetPrivateProfileIntA("Misc", "menu_key", g.MenuKey, path);
            g.UnloadKey = GetPrivateProfileIntA("Misc", "UnloadKey", g.UnloadKey, path);
            g.SuicideKey = GetPrivateProfileIntA("Misc", "SuicideKey", g.SuicideKey, path);
            g.StreamProof = GetPrivateProfileIntA("Misc", "StreamProof", g.StreamProof, path);
            g.AntiAFK = GetPrivateProfileIntA("Misc", "AntiAFK", g.AntiAFK, path);
            g.NoclipKey = GetPrivateProfileIntA("Misc", "NoclipKey", g.NoclipKey, path);
            g.NoclipSpeed = help->GetPrivateProfileFloat("Misc", "NoclipSpeed", g.NoclipSpeed, path);
            g.PlayerCount = GetPrivateProfileIntA("Misc", "PlayerCount", g.PlayerCount, path);
            g.ShowKeybinds = GetPrivateProfileIntA("Misc", "ShowKeybinds", g.ShowKeybinds, path);

            // Friends
            g.FriendRadius = help->GetPrivateProfileFloat("Friends", "Radius", g.FriendRadius, path);
            g.FriendMaxDist = help->GetPrivateProfileFloat("Friends", "MaxDist", g.FriendMaxDist, path);

            // Colors - Players ESP
            loadColor("Colors.npc", &g.col_NPC);
            loadColor("Colors.Box", &g.ESP_BoxColor);
            loadColor("Colors.Skeleton", &g.ESP_SkeletonColor);
            loadColor("Colors.Health", &g.ESP_HealthColor);
            loadColor("Colors.Armor", &g.ESP_ArmorColor);
            loadColor("Colors.Distance", &g.ESP_DistanceColor);
            loadColor("Colors.Weapon", &g.ESP_WeaponColor);
            loadColor("Colors.WeaponIcon", &g.ESP_WeaponIconColor);
            loadColor("Colors.Arrow", &g.ESP_ArrowColor);
            loadColor("Colors.Crosshair", &g.CrosshairColor);
            loadColor("Colors.VectorFOV", &g.VectorFOVColor);
            loadColor("Colors.SilentFOV", &g.SilentFOVColor);
            loadColor("Colors.PlayerCount", &g.PlayerCountColor);

            // Colors - Friend ESP
            loadColor("FriendColors.Box", &g.FriendESP_BoxColor);
            loadColor("FriendColors.Skeleton", &g.FriendESP_SkeletonColor);
            loadColor("FriendColors.Health", &g.FriendESP_HealthColor);
            loadColor("FriendColors.Armor", &g.FriendESP_ArmorColor);
            loadColor("FriendColors.Weapon", &g.FriendESP_WeaponColor);
            loadColor("FriendColors.WeaponIcon", &g.FriendESP_WeaponIconColor);
            loadColor("FriendColors.Distance", &g.FriendESP_DistanceColor);
            loadColor("FriendColors.Line", &g.FriendESP_LineColor);

            // Weapon colors (ESP оружия на игроках)
            g_wepCustomColors.clear();
            for (int i = 0; i < k_all_weps_count; i++) {
                const WepDef& wep = k_all_weps[i];
                char section[64];
                sprintf_s(section, "WeaponColors.%08X", wep.hash);
                char s[128];
                GetPrivateProfileStringA(section, "R", "", s, 128, path);
                if (strlen(s) > 0) {
                    ImVec4 color;
                    color.x = help->GetPrivateProfileFloat(section, "R", 1.f, path);
                    color.y = help->GetPrivateProfileFloat(section, "G", 1.f, path);
                    color.z = help->GetPrivateProfileFloat(section, "B", 1.f, path);
                    color.w = help->GetPrivateProfileFloat(section, "A", 1.f, path);
                    g_wepCustomColors[wep.hash] = color;
                }
            }

            // Arrow colors
            g_arrowCustomColors.clear();
            for (int i = 0; i < k_all_weps_count; i++) {
                const WepDef& wep = k_all_weps[i];
                char section[64];
                sprintf_s(section, "ArrowColors.%08X", wep.hash);
                char s[128];
                GetPrivateProfileStringA(section, "R", "", s, 128, path);
                if (strlen(s) > 0) {
                    ImVec4 color;
                    color.x = help->GetPrivateProfileFloat(section, "R", 1.f, path);
                    color.y = help->GetPrivateProfileFloat(section, "G", 1.f, path);
                    color.z = help->GetPrivateProfileFloat(section, "B", 1.f, path);
                    color.w = help->GetPrivateProfileFloat(section, "A", 1.f, path);
                    g_arrowCustomColors[wep.hash] = color;
                }
            }

            // Weapon Icon colors
            g_wepIconCustomColors.clear();
            for (int i = 0; i < k_all_weps_count; i++) {
                const WepDef& wep = k_all_weps[i];
                char section[64];
                sprintf_s(section, "WeaponIconColors.%08X", wep.hash);
                char s[128];
                GetPrivateProfileStringA(section, "R", "", s, 128, path);
                if (strlen(s) > 0) {
                    ImVec4 color;
                    color.x = help->GetPrivateProfileFloat(section, "R", 1.f, path);
                    color.y = help->GetPrivateProfileFloat(section, "G", 1.f, path);
                    color.z = help->GetPrivateProfileFloat(section, "B", 1.f, path);
                    color.w = help->GetPrivateProfileFloat(section, "A", 1.f, path);
                    g_wepIconCustomColors[wep.hash] = color;
                }
            }
        }

        void deletecfg(LPCSTR displayName)
        {
            LoadIndex();
            auto it = g_cfg_map.find(displayName);
            if (it != g_cfg_map.end()) {
                std::error_code ec;
                std::filesystem::remove(it->second, ec);
                g_cfg_map.erase(it);
                SaveIndex();
            }
        }
        std::vector<std::string> list()
        {
            LoadIndex();
            std::vector<std::string> out;
            for (auto& kv : g_cfg_map) out.push_back(kv.first);
            return out;
        }
    };
}
static cfg::config* configs = new cfg::config();