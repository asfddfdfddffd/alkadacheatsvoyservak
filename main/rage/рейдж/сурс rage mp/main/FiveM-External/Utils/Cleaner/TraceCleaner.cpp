#include "TraceCleaner.hpp"
#include <fstream>
#include <filesystem>

namespace Cleaner
{
    static std::string GetCurrentExeBaseName()
    {
        char path[MAX_PATH] = { 0 };
        GetModuleFileNameA(NULL, path, MAX_PATH);
        std::string pStr = path;
        size_t pos = pStr.find_last_of("\\/");
        if (pos != std::string::npos) pStr = pStr.substr(pos + 1);
        for (auto& c : pStr) c = (char)tolower((unsigned char)c);
        return pStr;
    }

    static std::string GetCurrentExeNameWithoutExt()
    {
        std::string name = GetCurrentExeBaseName();
        size_t pos = name.find_last_of('.');
        if (pos != std::string::npos) return name.substr(0, pos);
        return name;
    }

    static std::string Rot13(const std::string& input)
    {
        std::string res = input;
        for (char& c : res) {
            if (c >= 'a' && c <= 'z') c = 'a' + (c - 'a' + 13) % 26;
            else if (c >= 'A' && c <= 'Z') c = 'A' + (c - 'A' + 13) % 26;
        }
        return res;
    }

    static bool AcquirePrivilege(LPCSTR privilegeName)
    {
        HANDLE hToken;
        if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hToken))
            return false;

        TOKEN_PRIVILEGES tp;
        LUID luid;
        if (!LookupPrivilegeValueA(NULL, privilegeName, &luid)) {
            CloseHandle(hToken);
            return false;
        }

        tp.PrivilegeCount = 1;
        tp.Privileges[0].Luid = luid;
        tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;

        bool res = (AdjustTokenPrivileges(hToken, FALSE, &tp, sizeof(TOKEN_PRIVILEGES), NULL, NULL) && GetLastError() == ERROR_SUCCESS);
        CloseHandle(hToken);
        return res;
    }

    bool KillProcessByName(const char* processName)
    {
        bool found = false;
        HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnap == INVALID_HANDLE_VALUE) return false;

        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(pe);

        if (Process32First(hSnap, &pe)) {
            do {
                std::string exeName(pe.szExeFile);
                std::string targetName(processName);
                for (auto& c : exeName) c = (char)tolower((unsigned char)c);
                for (auto& c : targetName) c = (char)tolower((unsigned char)c);

                if (exeName == targetName) {
                    HANDLE hProc = OpenProcess(PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
                    if (hProc) {
                        TerminateProcess(hProc, 0);
                        CloseHandle(hProc);
                        found = true;
                    }
                }
            } while (Process32Next(hSnap, &pe));
        }

        CloseHandle(hSnap);
        return found;
    }

    bool StopServiceByName(const char* serviceName)
    {
        SC_HANDLE hSCM = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);
        if (!hSCM) return false;

        SC_HANDLE hService = OpenServiceA(hSCM, serviceName, SERVICE_STOP | SERVICE_QUERY_STATUS);
        if (!hService) {
            CloseServiceHandle(hSCM);
            return false;
        }

        SERVICE_STATUS status;
        ControlService(hService, SERVICE_CONTROL_STOP, &status);

        CloseServiceHandle(hService);
        CloseServiceHandle(hSCM);
        return true;
    }

    bool SetRegistryDword(HKEY hKeyParent, const char* subKey, const char* valueName, DWORD value)
    {
        HKEY hKey;
        if (RegCreateKeyExA(hKeyParent, subKey, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
            RegSetValueExA(hKey, valueName, 0, REG_DWORD, (const BYTE*)&value, sizeof(DWORD));
            RegCloseKey(hKey);
            return true;
        }
        return false;
    }

    // -------------------------------------------------------------------------
    // 1. Surgical Services & Autoruns Clean (Autoruns64)
    // -------------------------------------------------------------------------
    void SurgicalCleanServices()
    {
        AcquirePrivilege(SE_TAKE_OWNERSHIP_NAME);

        RegDeleteTreeA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\iqvw64e");
        RegDeleteTreeA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\intel_driver");
        RegDeleteTreeA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services\\monitorinspect");

        HKEY hServices;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Services", 0, KEY_READ | KEY_WRITE, &hServices) == ERROR_SUCCESS) {
            char subkeyName[256];
            DWORD index = 0;
            DWORD nameLen = sizeof(subkeyName);

            std::vector<std::string> keysToDelete;
            while (RegEnumKeyExA(hServices, index++, subkeyName, &nameLen, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) {
                nameLen = sizeof(subkeyName);
                std::string sName = subkeyName;

                char imagePath[512] = { 0 };
                DWORD pathLen = sizeof(imagePath);
                HKEY hSub;
                if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, (std::string("SYSTEM\\CurrentControlSet\\Services\\") + subkeyName).c_str(), 0, KEY_READ, &hSub) == ERROR_SUCCESS) {
                    if (RegQueryValueExA(hSub, "ImagePath", NULL, NULL, (LPBYTE)imagePath, &pathLen) == ERROR_SUCCESS) {
                        std::string imgStr = imagePath;
                        for (auto& c : imgStr) c = (char)tolower((unsigned char)c);
                        if (imgStr.find("temp") != std::string::npos && imgStr.find(".sys") != std::string::npos) {
                            keysToDelete.push_back(sName);
                        }
                    }
                    RegCloseKey(hSub);
                }
            }
            RegCloseKey(hServices);

            for (const auto& k : keysToDelete) {
                std::string fullKey = "SYSTEM\\CurrentControlSet\\Services\\" + k;
                RegDeleteTreeA(HKEY_LOCAL_MACHINE, fullKey.c_str());
            }
        }
    }

    // -------------------------------------------------------------------------
    // 2. Surgical Prefetch Clean (VortexPrefetch & WinPrefetchView)
    // Deletes ONLY our own executable and driver prefetch files! Leaves all system .pf intact.
    // -------------------------------------------------------------------------
    void SurgicalCleanPrefetch()
    {
        std::string myExeName = GetCurrentExeNameWithoutExt();
        for (auto& c : myExeName) c = (char)toupper((unsigned char)c);

        std::vector<std::string> targetPatterns = {
            myExeName,
            "IQVW64E",
            "MONITORINSPECT",
            "KDMAPPER"
        };

        try {
            std::filesystem::path pfDir("C:\\Windows\\Prefetch");
            if (std::filesystem::exists(pfDir)) {
                for (const auto& entry : std::filesystem::directory_iterator(pfDir, std::filesystem::directory_options::skip_permission_denied)) {
                    if (entry.is_regular_file()) {
                        std::string filename = entry.path().filename().string();
                        std::string upperFname = filename;
                        for (auto& c : upperFname) c = (char)toupper((unsigned char)c);

                        for (const auto& pattern : targetPatterns) {
                            if (!pattern.empty() && upperFname.find(pattern) != std::string::npos && upperFname.find(".PF") != std::string::npos) {
                                std::error_code ec;
                                std::filesystem::remove(entry.path(), ec);
                                break;
                            }
                        }
                    }
                }
            }
        }
        catch (...) {}
    }

    // -------------------------------------------------------------------------
    // 3. Surgical BAM/DAM Clean (LastActivityView & VortexViewer)
    // Deletes ONLY our process entry from BAM/DAM registry tables, leaving system history populated.
    // -------------------------------------------------------------------------
    void SurgicalCleanBAM()
    {
        AcquirePrivilege(SE_TAKE_OWNERSHIP_NAME);

        std::string myExeBase = GetCurrentExeBaseName();

        const char* bamPaths[] = {
            "SYSTEM\\CurrentControlSet\\Services\\bam\\State\\UserSettings",
            "SYSTEM\\CurrentControlSet\\Services\\dam\\State\\UserSettings",
            "SYSTEM\\CurrentControlSet\\Services\\bam\\UserSettings",
            "SYSTEM\\CurrentControlSet\\Services\\dam\\UserSettings"
        };

        for (const auto& basePath : bamPaths) {
            HKEY hBam;
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, basePath, 0, KEY_READ | KEY_WRITE, &hBam) == ERROR_SUCCESS) {
                char sidName[256];
                DWORD idx = 0;
                DWORD len = sizeof(sidName);

                while (RegEnumKeyExA(hBam, idx++, sidName, &len, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) {
                    len = sizeof(sidName);
                    std::string sidKeyPath = std::string(basePath) + "\\" + sidName;

                    HKEY hSidKey;
                    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, sidKeyPath.c_str(), 0, KEY_READ | KEY_WRITE, &hSidKey) == ERROR_SUCCESS) {
                        char valName[512];
                        DWORD valIdx = 0;
                        DWORD valLen = sizeof(valName);

                        std::vector<std::string> valsToDelete;
                        while (RegEnumValueA(hSidKey, valIdx++, valName, &valLen, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) {
                            valLen = sizeof(valName);
                            std::string lowerVal = valName;
                            for (auto& c : lowerVal) c = (char)tolower((unsigned char)c);

                            if (lowerVal.find(myExeBase) != std::string::npos ||
                                lowerVal.find("iqvw64e") != std::string::npos ||
                                lowerVal.find("monitorinspect") != std::string::npos) {
                                valsToDelete.push_back(valName);
                            }
                        }

                        for (const auto& v : valsToDelete) {
                            RegDeleteValueA(hSidKey, v.c_str());
                        }
                        RegCloseKey(hSidKey);
                    }
                }
                RegCloseKey(hBam);
            }
        }
    }

    // -------------------------------------------------------------------------
    // 4. Surgical UserAssist Clean (LastActivityView)
    // Deletes ONLY values matching our executable in ROT13 format.
    // -------------------------------------------------------------------------
    void SurgicalCleanUserAssist()
    {
        std::string myExeBase = GetCurrentExeBaseName();

        HKEY hUA;
        if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\UserAssist", 0, KEY_READ | KEY_WRITE, &hUA) == ERROR_SUCCESS) {
            char subKeyName[256];
            DWORD idx = 0;
            DWORD len = sizeof(subKeyName);
            std::vector<std::string> uakeys;

            while (RegEnumKeyExA(hUA, idx++, subKeyName, &len, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) {
                len = sizeof(subKeyName);
                uakeys.push_back(subKeyName);
            }

            for (const auto& k : uakeys) {
                std::string countPath = k + "\\Count";
                HKEY hCount;
                if (RegOpenKeyExA(HKEY_CURRENT_USER, (std::string("Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\UserAssist\\") + countPath).c_str(), 0, KEY_READ | KEY_WRITE, &hCount) == ERROR_SUCCESS) {
                    char valName[512];
                    DWORD vIdx = 0;
                    DWORD vLen = sizeof(valName);
                    std::vector<std::string> valsToDelete;

                    while (RegEnumValueA(hCount, vIdx++, valName, &vLen, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) {
                        vLen = sizeof(valName);
                        std::string decoded = Rot13(valName);
                        for (auto& c : decoded) c = (char)tolower((unsigned char)c);

                        if (decoded.find(myExeBase) != std::string::npos) {
                            valsToDelete.push_back(valName);
                        }
                    }

                    for (const auto& v : valsToDelete) {
                        RegDeleteValueA(hCount, v.c_str());
                    }
                    RegCloseKey(hCount);
                }
            }
            RegCloseKey(hUA);
        }
    }

    // -------------------------------------------------------------------------
    // 5. Surgical AppCompat & AmCache Clean (VortexAmCache)
    // -------------------------------------------------------------------------
    void SurgicalCleanAppCompat()
    {
        std::string myExeBase = GetCurrentExeBaseName();

        const char* storePaths[] = {
            "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\AppCompatFlags\\Compatibility Assistant\\Store",
            "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\AppCompatFlags\\Compatibility Assistant\\Persisted",
            "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\AppCompatFlags\\Layers"
        };

        for (const auto& storePath : storePaths) {
            HKEY hKey;
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, storePath, 0, KEY_READ | KEY_WRITE, &hKey) == ERROR_SUCCESS) {
                char valName[512];
                DWORD idx = 0;
                DWORD len = sizeof(valName);
                std::vector<std::string> valsToDelete;

                while (RegEnumValueA(hKey, idx++, valName, &len, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) {
                    len = sizeof(valName);
                    std::string lowerVal = valName;
                    for (auto& c : lowerVal) c = (char)tolower((unsigned char)c);

                    if (lowerVal.find(myExeBase) != std::string::npos || lowerVal.find("iqvw64e") != std::string::npos) {
                        valsToDelete.push_back(valName);
                    }
                }

                for (const auto& v : valsToDelete) {
                    RegDeleteValueA(hKey, v.c_str());
                }
                RegCloseKey(hKey);
            }
        }
    }

    // -------------------------------------------------------------------------
    // 6. Surgical Recent & MRU Clean
    // -------------------------------------------------------------------------
    void SurgicalCleanMRU()
    {
        std::string myExeBase = GetCurrentExeBaseName();

        const char* mruKeys[] = {
            "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\RecentDocs",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\ComDlg32\\OpenSavePIDlMRU",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\ComDlg32\\LastVisitedPdlMRU",
            "Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\RunMRU"
        };

        for (const auto& mruKey : mruKeys) {
            HKEY hKey;
            if (RegOpenKeyExA(HKEY_CURRENT_USER, mruKey, 0, KEY_READ | KEY_WRITE, &hKey) == ERROR_SUCCESS) {
                char valName[512];
                DWORD idx = 0;
                DWORD len = sizeof(valName);
                std::vector<std::string> valsToDelete;

                while (RegEnumValueA(hKey, idx++, valName, &len, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) {
                    len = sizeof(valName);
                    std::string lowerVal = valName;
                    for (auto& c : lowerVal) c = (char)tolower((unsigned char)c);

                    if (lowerVal.find(myExeBase) != std::string::npos) {
                        valsToDelete.push_back(valName);
                    }
                }

                for (const auto& v : valsToDelete) {
                    RegDeleteValueA(hKey, v.c_str());
                }
                RegCloseKey(hKey);
            }
        }
    }

    // -------------------------------------------------------------------------
    // 7. Clean any leftover local artifacts (weapons folder, txt, log, ini files)
    // -------------------------------------------------------------------------
    void SurgicalCleanLocalArtifacts()
    {
        char exePath[MAX_PATH] = { 0 };
        if (GetModuleFileNameA(NULL, exePath, MAX_PATH) > 0)
        {
            std::string dir = exePath;
            size_t p = dir.find_last_of("\\/");
            if (p != std::string::npos) dir = dir.substr(0, p);

            std::error_code ec;

            // 1. Delete weapons folder next to exe if any
            std::string weaponsDir = dir + "\\weapons";
            std::filesystem::remove_all(weaponsDir, ec);

            // 2. Delete any .txt, .ini, or .log files generated next to exe
            const char* badFiles[] = {
                "\\banned_hwids.txt",
                "\\imgui_log.txt",
                "\\imgui.ini"
            };
            for (const auto& bf : badFiles) {
                std::filesystem::remove(dir + bf, ec);
            }

            // Also check for any .txt in current directory
            for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
                if (entry.is_regular_file()) {
                    auto ext = entry.path().extension().string();
                    for (auto& c : ext) c = (char)tolower((unsigned char)c);
                    if (ext == ".txt" || ext == ".log") {
                        auto stem = entry.path().stem().string();
                        for (auto& c : stem) c = (char)tolower((unsigned char)c);
                        if (stem.find("imgui") != std::string::npos || stem.find("banned") != std::string::npos || stem.find("debug") != std::string::npos) {
                            std::filesystem::remove(entry.path(), ec);
                        }
                    }
                }
            }
        }
    }

    // -------------------------------------------------------------------------
    // Master Surgical Stealth Clean
    // Cleans ONLY our executable and driver entries, preserving all Windows logs
    // and preventing "Log Wiping / Чистка ПК" detection on PC checks!
    // -------------------------------------------------------------------------
    void CleanAllTraces()
    {
        SurgicalCleanLocalArtifacts();
        SurgicalCleanServices();
        SurgicalCleanPrefetch();
        SurgicalCleanBAM();
        SurgicalCleanUserAssist();
        SurgicalCleanAppCompat();
        SurgicalCleanMRU();
    }
}
