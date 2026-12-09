#pragma once
#include <Windows.h>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <cstdint>
#include <algorithm>

namespace LicenseManager
{
    static const std::string MASTER_SECRET = "KAROKOZAN_MASTER_SECRET_KEY_2026_V1";

    // Simple Hash for HMAC-like signatures
    inline uint32_t Fnv1aHash(const std::string& str)
    {
        uint32_t hash = 2166136261u;
        for (char c : str)
        {
            hash ^= (uint8_t)c;
            hash *= 16777619u;
        }
        return hash;
    }

    inline std::string ToHex32(uint32_t val)
    {
        std::stringstream ss;
        ss << std::uppercase << std::setfill('0') << std::setw(8) << std::hex << val;
        return ss.str();
    }

    inline std::string GetHWID()
    {
        DWORD volSerial = 0;
        GetVolumeInformationA("C:\\", nullptr, 0, &volSerial, nullptr, nullptr, nullptr, 0);

        char compName[MAX_COMPUTERNAME_LENGTH + 1] = {};
        DWORD compSize = sizeof(compName);
        GetComputerNameA(compName, &compSize);

        std::string raw = std::string(compName) + "_" + std::to_string(volSerial);
        uint32_t h = Fnv1aHash(raw + MASTER_SECRET);
        return ToHex32(h);
    }

    // Generate valid signed key string for N duration (days or 1H)
    inline std::string GenerateKeyString(int durationUnits, bool isHours, const std::string& saltHex)
    {
        std::string unitStr = isHours ? (std::to_string(durationUnits) + "H") : (std::to_string(durationUnits) + "D");
        std::string payload = "RAGE_" + unitStr + "_" + saltHex;
        uint32_t sig = Fnv1aHash(payload + MASTER_SECRET);
        return "RAGE-" + unitStr + "-" + saltHex + "-" + ToHex32(sig).substr(0, 6);
    }

    // Parse and validate key string
    // Supports prefixes: RAGE-, KARO-, ALKD-
    // Supports durations: 1H, 1D, 3D, 7D, 30D, 9999D, LIFE
    inline bool ValidateKeyString(const std::string& key, int& outSeconds)
    {
        outSeconds = 0;
        if (key.length() < 12) return false;

        bool isRage = (key.substr(0, 5) == "RAGE-");
        bool isKaro = (key.substr(0, 5) == "KARO-");
        bool isAlkd = (key.substr(0, 5) == "ALKD-");
        if (!isRage && !isKaro && !isAlkd) return false;

        size_t dash1 = 4;
        size_t dash2 = key.find('-', dash1 + 1);
        if (dash2 == std::string::npos) return false;

        size_t dash3 = key.find('-', dash2 + 1);
        if (dash3 == std::string::npos) return false;

        std::string unitPart = key.substr(dash1 + 1, dash2 - dash1 - 1);
        if (unitPart.empty()) return false;

        // Handle LIFE (Lifetime) duration from Alkada panel
        if (unitPart == "LIFE")
        {
            outSeconds = (int)(86400LL * 365 * 10); // ~10 years = lifetime
        }
        else
        {
            char typeChar = unitPart.back();
            if (typeChar != 'H' && typeChar != 'D') return false;

            int num = 0;
            try {
                num = std::stoi(unitPart.substr(0, unitPart.length() - 1));
            }
            catch (...) { return false; }

            if (typeChar == 'H') outSeconds = num * 3600;
            else if (typeChar == 'D') outSeconds = (num >= 9999) ? (int)(86400LL * 365 * 10) : (num * 86400);
        }

        std::string saltHex = key.substr(dash2 + 1, dash3 - dash2 - 1);
        std::string sigHex  = key.substr(dash3 + 1);

        // Choose correct payload prefix per brand
        std::string prefix;
        if      (isRage) prefix = "RAGE_";
        else if (isKaro) prefix = "KARO_";
        else             prefix = "ALKD_";

        std::string payload = prefix + unitPart + "_" + saltHex;
        uint32_t expectedSig = Fnv1aHash(payload + MASTER_SECRET);
        std::string expectedSigHex = ToHex32(expectedSig).substr(0, 6);

        return (sigHex == expectedSigHex);
    }

    inline bool IsHWIDBanned(const std::string& hwid)
    {
        // Zero file footprint - no .txt files created
        HKEY hKey = NULL;
        if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\RageClient\\Banned", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
        {
            DWORD type = REG_NONE;
            LONG res = RegQueryValueExA(hKey, hwid.c_str(), nullptr, &type, nullptr, nullptr);
            RegCloseKey(hKey);
            if (res == ERROR_SUCCESS) return true;
        }
        return false;
    }

    inline std::string GetLicenseFilePath()
    {
        char appData[MAX_PATH] = {};
        if (GetEnvironmentVariableA("APPDATA", appData, MAX_PATH) > 0)
        {
            std::string dir = std::string(appData) + "\\rage";
            CreateDirectoryA(dir.c_str(), nullptr);
            return dir + "\\license.dat";
        }
        return "license.dat";
    }

    inline void RemoveLicenseFile()
    {
        std::string path = GetLicenseFilePath();
        DeleteFileA(path.c_str());
    }

    // License Data Struct saved on disk
    struct LicenseData
    {
        char hwid[16];
        int64_t activationTime;
        int64_t expirationTime;
        int64_t lastCheckTime;
        uint32_t signature;
    };

    inline uint32_t SignLicense(const LicenseData& lic)
    {
        std::string raw = std::string(lic.hwid) + "_"
            + std::to_string(lic.activationTime) + "_"
            + std::to_string(lic.expirationTime) + "_"
            + MASTER_SECRET;
        return Fnv1aHash(raw);
    }

    inline bool ReadLicenseFile(LicenseData& outLic)
    {
        std::string path = GetLicenseFilePath();
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) return false;

        file.read(reinterpret_cast<char*>(&outLic), sizeof(LicenseData));
        if (file.gcount() != sizeof(LicenseData)) return false;

        file.close();

        // Check HWID match
        std::string currentHWID = GetHWID();
        if (std::string(outLic.hwid) != currentHWID) return false;

        // Check signature
        if (outLic.signature != SignLicense(outLic)) return false;

        return true;
    }

    inline bool WriteLicenseFile(LicenseData& lic)
    {
        std::string path = GetLicenseFilePath();
        lic.signature = SignLicense(lic);

        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (!file.is_open()) return false;

        file.write(reinterpret_cast<const char*>(&lic), sizeof(LicenseData));
        file.close();
        return true;
    }

    // Returns true if current machine has active license
    inline bool CheckActiveLicense(int64_t& outRemainingSec, std::string& outStatusStr)
    {
        outRemainingSec = 0;

        std::string hwid = GetHWID();
        if (IsHWIDBanned(hwid))
        {
            outStatusStr = "BANNED: Your HWID has been permanently banned!";
            return false;
        }

        LicenseData lic{};
        if (!ReadLicenseFile(lic))
        {
            outStatusStr = "No active license found.";
            return false;
        }

        auto now = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        // Clock rollback detection
        if (now < lic.lastCheckTime - 60)
        {
            outStatusStr = "Clock rollback detected! License invalidated.";
            return false;
        }

        // Update last check timestamp
        lic.lastCheckTime = now;
        WriteLicenseFile(lic);

        if (now >= lic.expirationTime)
        {
            outStatusStr = "License expired. Please enter a new key.";
            return false;
        }

        outRemainingSec = lic.expirationTime - now;

        int days = (int)(outRemainingSec / 86400);
        int hours = (int)((outRemainingSec % 86400) / 3600);
        int mins = (int)((outRemainingSec % 3600) / 60);

        if (days > 365)
        {
            outStatusStr = "Lifetime Sub Active";
        }
        else if (days > 0)
        {
            outStatusStr = "Sub Active: " + std::to_string(days) + "d " + std::to_string(hours) + "h";
        }
        else if (hours > 0)
        {
            outStatusStr = "Sub Active: " + std::to_string(hours) + "h " + std::to_string(mins) + "m";
        }
        else
        {
            outStatusStr = "Sub Active: " + std::to_string(mins) + "m remaining";
        }

        return true;
    }

    // License Key Activation History Ledger
    // Prevents key reuse exploit (e.g. logging out and re-entering key to reset 1-hour countdown)
    struct KeyRecord
    {
        uint32_t keyHash;
        int64_t firstActivated;
        int64_t expirationTime;
        uint32_t signature;
    };

    inline uint32_t SignRecord(const KeyRecord& rec)
    {
        std::string raw = std::to_string(rec.keyHash) + "_"
            + std::to_string(rec.firstActivated) + "_"
            + std::to_string(rec.expirationTime) + "_"
            + MASTER_SECRET;
        return Fnv1aHash(raw);
    }

    inline std::string GetHistoryFilePath()
    {
        char appData[MAX_PATH] = {};
        if (GetEnvironmentVariableA("APPDATA", appData, MAX_PATH) > 0)
        {
            std::string dir = std::string(appData) + "\\rage";
            CreateDirectoryA(dir.c_str(), nullptr);
            return dir + "\\key_history.dat";
        }
        return "key_history.dat";
    }

    inline bool LookupKeyHistoryFile(uint32_t keyHash, KeyRecord& outRec)
    {
        std::string path = GetHistoryFilePath();
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) return false;

        KeyRecord rec{};
        while (file.read(reinterpret_cast<char*>(&rec), sizeof(KeyRecord)))
        {
            if (rec.keyHash == keyHash && rec.signature == SignRecord(rec))
            {
                outRec = rec;
                file.close();
                return true;
            }
        }
        file.close();
        return false;
    }

    inline void AppendKeyHistoryFile(const KeyRecord& rec)
    {
        std::string path = GetHistoryFilePath();
        std::ofstream file(path, std::ios::binary | std::ios::app);
        if (file.is_open())
        {
            file.write(reinterpret_cast<const char*>(&rec), sizeof(KeyRecord));
            file.close();
        }
    }

    inline bool LookupKeyHistoryRegistry(uint32_t keyHash, KeyRecord& outRec)
    {
        HKEY hKey = NULL;
        if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\RageClient\\Keys", 0, KEY_READ, &hKey) != ERROR_SUCCESS)
            return false;

        std::string valName = ToHex32(keyHash);
        KeyRecord rec{};
        DWORD dataSize = sizeof(KeyRecord);
        DWORD type = REG_BINARY;
        LONG res = RegQueryValueExA(hKey, valName.c_str(), nullptr, &type, reinterpret_cast<LPBYTE>(&rec), &dataSize);
        RegCloseKey(hKey);

        if (res == ERROR_SUCCESS && dataSize == sizeof(KeyRecord))
        {
            if (rec.signature == SignRecord(rec) && rec.keyHash == keyHash)
            {
                outRec = rec;
                return true;
            }
        }
        return false;
    }

    inline void SaveKeyHistoryRegistry(const KeyRecord& rec)
    {
        HKEY hKey = NULL;
        if (RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\RageClient\\Keys", 0, nullptr,
            REG_OPTION_NON_VOLATILE, KEY_WRITE, nullptr, &hKey, nullptr) == ERROR_SUCCESS)
        {
            std::string valName = ToHex32(rec.keyHash);
            RegSetValueExA(hKey, valName.c_str(), 0, REG_BINARY,
                reinterpret_cast<const BYTE*>(&rec), sizeof(KeyRecord));
            RegCloseKey(hKey);
        }
    }

    inline bool LookupKeyHistory(uint32_t keyHash, KeyRecord& outRec)
    {
        KeyRecord fileRec{}, regRec{};
        bool hasFile = LookupKeyHistoryFile(keyHash, fileRec);
        bool hasReg = LookupKeyHistoryRegistry(keyHash, regRec);

        if (hasFile && hasReg)
        {
            outRec = (fileRec.expirationTime >= regRec.expirationTime) ? fileRec : regRec;
            return true;
        }
        if (hasFile)
        {
            outRec = fileRec;
            SaveKeyHistoryRegistry(fileRec);
            return true;
        }
        if (hasReg)
        {
            outRec = regRec;
            AppendKeyHistoryFile(regRec);
            return true;
        }
        return false;
    }

    inline void SaveKeyHistory(KeyRecord rec)
    {
        rec.signature = SignRecord(rec);
        AppendKeyHistoryFile(rec);
        SaveKeyHistoryRegistry(rec);
    }

    // Activate a key and extend/set license duration
    inline bool ActivateKey(const std::string& keyStr, std::string& outMsg)
    {
        std::string hwid = GetHWID();
        if (IsHWIDBanned(hwid))
        {
            outMsg = "BANNED: Your HWID is banned!";
            return false;
        }

        int addSeconds = 0;
        if (!ValidateKeyString(keyStr, addSeconds))
        {
            outMsg = "Invalid key format or signature!";
            return false;
        }

        auto now = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        uint32_t keyHash = Fnv1aHash(keyStr);

        KeyRecord hist{};
        bool inHistory = LookupKeyHistory(keyHash, hist);

        LicenseData lic{};
        bool existingLic = ReadLicenseFile(lic);

        strncpy_s(lic.hwid, sizeof(lic.hwid), hwid.c_str(), _TRUNCATE);

        if (inHistory)
        {
            // Key was already activated previously!
            if (now >= hist.expirationTime)
            {
                outMsg = "Key has expired!";
                return false;
            }

            // Key is still within its original validity period.
            // Restore license with the original expiration timestamp - NO timer reset, NO extra hours!
            lic.activationTime = hist.firstActivated;
            lic.expirationTime = hist.expirationTime;
            lic.lastCheckTime = now;

            if (!WriteLicenseFile(lic))
            {
                outMsg = "Error writing license file!";
                return false;
            }

            outMsg = "Logged in successfully!";
            return true;
        }
        else
        {
            // Brand-new key!
            if (existingLic && lic.expirationTime > now)
            {
                // User has an active subscription and is redeeming another new key to extend it
                lic.expirationTime += addSeconds;
                lic.lastCheckTime = now;
            }
            else
            {
                // First activation for this key & session
                lic.activationTime = now;
                lic.expirationTime = now + addSeconds;
                lic.lastCheckTime = now;
            }

            if (!WriteLicenseFile(lic))
            {
                outMsg = "Error writing license file!";
                return false;
            }

            // Record this key in persistent history ledger so it cannot be reused to reset timer
            KeyRecord newRec{};
            newRec.keyHash = keyHash;
            newRec.firstActivated = lic.activationTime;
            newRec.expirationTime = lic.expirationTime;
            SaveKeyHistory(newRec);

            outMsg = "Key activated successfully!";
            return true;
        }
    }
}
