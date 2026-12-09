#include "Memory.h"
#include <psapi.h>
#include "../Globals/Globals.h"
#include "../Cleaner/TraceCleaner.hpp"
#include <sstream>
#include "kdmapper.hpp"
#include "driverbyte.h"

namespace driver
{
    HANDLE driver_handle = nullptr;
    INT32 process_id = 0;

    bool find_driver()
    {
        if (driver_handle && driver_handle != INVALID_HANDLE_VALUE)
            return true;

        driver_handle = CreateFileA(
            "\\\\.\\monitorinspect",
            GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            NULL,
            OPEN_EXISTING,
            0,
            NULL
        );

        if (!driver_handle || driver_handle == INVALID_HANDLE_VALUE)
        {
            driver_handle = nullptr;
            return false;
        }

        return true;
    }

    void read_physical_memory(PVOID address, PVOID buffer, DWORD size)
    {
        virtual_request arguments{};

        arguments.security_code = code_security;
        arguments.address = (ULONGLONG)address;
        arguments.buffer = (ULONGLONG)buffer;
        arguments.size = size;
        arguments.process_id = process_id;
        arguments.virtual_mode = physical_read;

        DeviceIoControl(
            driver_handle,
            code_physical,
            &arguments,
            sizeof(arguments),
            nullptr,
            0,
            nullptr,
            nullptr
        );
    }

    void write_physical_memory(PVOID address, PVOID buffer, DWORD size)
    {
        virtual_request arguments{};

        arguments.security_code = code_security;
        arguments.address = (ULONGLONG)address;
        arguments.buffer = (ULONGLONG)buffer;
        arguments.size = size;
        arguments.process_id = process_id;
        arguments.virtual_mode = physical_write;

        DeviceIoControl(
            driver_handle,
            code_physical,
            &arguments,
            sizeof(arguments),
            nullptr,
            0,
            nullptr,
            nullptr
        );
    }

    uintptr_t find_image()
    {
        uintptr_t image_address = 0;
        image_request arguments{};

        arguments.security_code = code_security;
        arguments.process_id = process_id;
        arguments.address = &image_address;

        DeviceIoControl(
            driver_handle,
            code_image,
            &arguments,
            sizeof(arguments),
            nullptr,
            0,
            nullptr,
            nullptr
        );

        return image_address;
    }

    INT32 find_process(LPCTSTR process_name)
    {
        PROCESSENTRY32 pt{};
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

        pt.dwSize = sizeof(PROCESSENTRY32);

        if (Process32First(snapshot, &pt))
        {
            do
            {
                if (!lstrcmpi(pt.szExeFile, process_name))
                {
                    CloseHandle(snapshot);
                    process_id = pt.th32ProcessID;
                    return pt.th32ProcessID;
                }

            } while (Process32Next(snapshot, &pt));
        }

        CloseHandle(snapshot);
        return 0;
    }
}

bool Memory::IsDriverLoaded()
{
    return driver::find_driver();
}

bool Memory::IsGameRunning()
{
    return driver::find_process("GTA5.exe") != 0;
}

bool Memory::UnloadDriver()
{
    if (driver::driver_handle && driver::driver_handle != INVALID_HANDLE_VALUE)
    {
        CloseHandle(driver::driver_handle);
        driver::driver_handle = nullptr;
    }
    DefineDosDeviceA(DDD_REMOVE_DEFINITION, "monitorinspect", NULL);
    driver::process_id = 0;
    BaseAddress = 0;
    g.LoaderStatusLog = "Driver unloaded successfully.";
    return true;
}

static void ExecSilentCommand(const char* cmd)
{
    STARTUPINFOA si = { 0 };
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION pi = { 0 };
    char commandLine[512];
    snprintf(commandLine, sizeof(commandLine), "cmd.exe /c %s", cmd);

    if (CreateProcessA(NULL, commandLine, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
    {
        WaitForSingleObject(pi.hProcess, 2000);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}

bool Memory::LoadDriver()
{
    if (IsDriverLoaded())
    {
        g.LoaderStatusLog = "Driver is already loaded in kernel!";
        return true;
    }

    g.LoaderStatusLog = "Stopping conflicting services and loading driver...";
    Cleaner::KillProcessByName("EpicGamesLauncher.exe");
    Cleaner::KillProcessByName("EasyAntiCheatLauncher.exe");
    Cleaner::StopServiceByName("BEService");
    Cleaner::StopServiceByName("BEDaisy");
    Cleaner::StopServiceByName("EasyAntiCheat");
    Cleaner::StopServiceByName("EasyAntiCheatSys");
    Cleaner::SetRegistryDword(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\CI\\Config", "VulnerableDriverBlocklistEnable", 0);

    std::vector<uint8_t> SixNine(driverBuffer, driverBuffer + sizeof(driverBuffer));

    HANDLE iqvw64e_device_handle = intel_driver::Load();
    if (iqvw64e_device_handle == INVALID_HANDLE_VALUE) {
        if (service::last_status == 0xC0000603 || service::last_status == 0xC0000428) {
            g.LoaderStatusLog = "Failed: Win11 blocked driver! Disable HVCI (Memory Integrity) in Win Security.";
        }
        else if (service::last_status == 0xC0000022 || service::last_status == 0xC0000061) {
            g.LoaderStatusLog = "Failed: Access Denied! Run loader as Administrator.";
        }
        else if (service::last_status != 0) {
            char errBuf[128];
            snprintf(errBuf, sizeof(errBuf), "Failed: Driver load failed (NtLoadDriver Status 0x%X)!", (unsigned int)service::last_status);
            g.LoaderStatusLog = errBuf;
        }
        else {
            g.LoaderStatusLog = "Failed: Could not load vulnerable Intel driver!";
        }
        return false;
    }

    NTSTATUS exitCode = 0;
    if (!kdmapper::MapDriver(iqvw64e_device_handle, SixNine.data(), 0, 0, false, true, kdmapper::AllocationMode::AllocatePool, false, kdmapper::mapCallback(false), &exitCode)) {
        if (exitCode != 0) {
            char errBuf[128];
            snprintf(errBuf, sizeof(errBuf), "Failed: Driver mapping failed via kdmapper (Exit Code 0x%X)!", (unsigned int)exitCode);
            g.LoaderStatusLog = errBuf;
        } else {
            g.LoaderStatusLog = "Failed: Driver mapping failed via kdmapper!";
        }
        intel_driver::Unload(iqvw64e_device_handle);
        Cleaner::CleanAllTraces();
        return false;
    }

    if (!intel_driver::Unload(iqvw64e_device_handle)) {
        g.LoaderStatusLog = "Warning: Intel driver unload failed, but driver was mapped.";
    }

    // Clean all launch traces (Autoruns64, USN Journal, LastActivityView, NetworkUsageView, AmCache, Prefetch, EventLogs)
    Cleaner::CleanAllTraces();

    Sleep(1000);
    if (IsDriverLoaded()) {
        g.LoaderStatusLog = "Success: Kernel driver mapped and active!";
        return true;
    }
    else {
        g.LoaderStatusLog = "Failed: Driver mapped but device handle was not created!";
        return false;
    }
}

HWND wnd = nullptr;

BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam)
{
    DWORD windowPid = 0;
    GetWindowThreadProcessId(hwnd, &windowPid);

    if (windowPid == (DWORD)lParam && IsWindowVisible(hwnd))
    {
        wnd = hwnd;
        return FALSE; // нашли — стопаем EnumWindows
    }

    return TRUE;
}

std::wstring GetClassNameByProcessId(DWORD pid)
{
    wnd = nullptr;

    EnumWindows(EnumWindowsProc, (LPARAM)pid);

    if (wnd)
    {
        wchar_t className[256];
        GetClassNameW(wnd, className, 256);
        return std::wstring(className);
    }

    return L"";
}

bool Memory::AttachToGame()
{
    if (!IsDriverLoaded())
    {
        g.LoaderStatusLog = "Error: Driver is not loaded. Please click 'Load Driver' first!";
        return false;
    }

    if (!driver::find_process("GTA5.exe"))
    {
        g.LoaderStatusLog = "Error: GTA5.exe process not found. Please start FiveM / GTA V!";
        return false;
    }

    BaseAddress = driver::find_image();
    if (!BaseAddress)
    {
        g.LoaderStatusLog = "Error: Could not retrieve process base address from driver!";
        return false;
    }

    MultiplayerBase = GetModuleBase("multiplayer.dll");
    SharpBase = GetModuleBase("sharp.dll");
    if (!SharpBase) SharpBase = GetModuleBase("ragemp-sharp.dll");
    if (!SharpBase) SharpBase = GetModuleBase("sharp_v.dll");
    ClientBase = GetModuleBase("client.dll");
    if (!ClientBase) ClientBase = GetModuleBase("ragemp_v.dll");
    if (!ClientBase) ClientBase = GetModuleBase("cgame_mp.dll");

    TargetClass = GetClassNameByProcessId(driver::process_id);
    g.GameHwnd = FindWindowW(TargetClass.c_str(), nullptr);
    if (!g.GameHwnd)
    {
        g.GameHwnd = FindWindowA("grcWindow", nullptr);
    }

    if (!g.GameHwnd)
    {
        g.GameHwnd = FindWindowA(nullptr, "FiveM");
    }

    if (!g.GameHwnd)
    {
        g.LoaderStatusLog = "Error: Could not find GTA5/FiveM game window!";
        return false;
    }

    LONG style = GetWindowLong(g.GameHwnd, GWL_STYLE);
    if ((style & WS_CAPTION) || (style & WS_THICKFRAME)) {
        style &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZE | WS_MAXIMIZE | WS_SYSMENU);
        style |= WS_POPUP;
        SetWindowLong(g.GameHwnd, GWL_STYLE, style);
        int sw = GetSystemMetrics(SM_CXSCREEN);
        int sh = GetSystemMetrics(SM_CYSCREEN);
        SetWindowPos(g.GameHwnd, HWND_NOTOPMOST, 0, 0, sw, sh, SWP_FRAMECHANGED | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }

    g.LoaderStatusLog = "Success: Attached to GTA5! Starting cheat...";
    return true;
}

bool Memory::Init()
{
    if (!IsDriverLoaded())
    {
        if (!LoadDriver())
            return false;
    }
    return AttachToGame();
}

uintptr_t Memory::GetModuleBase(const std::string& moduleName)
{
    if (!driver::process_id) return 0;
    uintptr_t modBaseAddr = 0;

    // 1. Try Toolhelp32 Snapshot
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, driver::process_id);
    if (hSnap != INVALID_HANDLE_VALUE)
    {
        MODULEENTRY32W me32;
        me32.dwSize = sizeof(MODULEENTRY32W);
        if (Module32FirstW(hSnap, &me32))
        {
            std::wstring wModName(moduleName.begin(), moduleName.end());
            std::wstring targetLower = wModName;
            for (auto& c : targetLower) c = towlower(c);

            uintptr_t fallbackAddr = 0;

            do
            {
                std::wstring currentMod(me32.szModule);
                std::wstring currentLower = currentMod;
                for (auto& c : currentLower) c = towlower(c);

                if (currentLower == targetLower)
                {
                    modBaseAddr = (uintptr_t)me32.modBaseAddr;
                    break;
                }
                if (fallbackAddr == 0 && currentLower.find(targetLower) != std::wstring::npos)
                {
                    fallbackAddr = (uintptr_t)me32.modBaseAddr;
                }
            } while (Module32NextW(hSnap, &me32));

            if (modBaseAddr == 0) modBaseAddr = fallbackAddr;
        }
        CloseHandle(hSnap);
    }

    if (modBaseAddr != 0) return modBaseAddr;

    // 2. Try OpenProcess + EnumProcessModules (fallback for elevated processes)
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, driver::process_id);
    if (hProcess)
    {
        HMODULE hMods[1024];
        DWORD cbNeeded;
        if (EnumProcessModules(hProcess, hMods, sizeof(hMods), &cbNeeded))
        {
            std::wstring wModName(moduleName.begin(), moduleName.end());
            std::wstring targetLower = wModName;
            for (auto& c : targetLower) c = towlower(c);

            for (unsigned int i = 0; i < (cbNeeded / sizeof(HMODULE)); i++)
            {
                wchar_t szModName[MAX_PATH];
                if (GetModuleBaseNameW(hProcess, hMods[i], szModName, sizeof(szModName) / sizeof(wchar_t)))
                {
                    std::wstring currentMod(szModName);
                    std::wstring currentLower = currentMod;
                    for (auto& c : currentLower) c = towlower(c);

                    if (currentLower.find(targetLower) != std::wstring::npos)
                    {
                        modBaseAddr = (uintptr_t)hMods[i];
                        break;
                    }
                }
            }
        }
        CloseHandle(hProcess);
    }

    return modBaseAddr;
}

// ─── PatternScan ─────────────────────────────────────────────────────────────
// Ищет паттерн в памяти игрового процесса через ReadProcessMemory.
// pattern формат: "f3 0f 11 47 ? f3 0f 10" — пробел-разделитель, '?' = wildcard
uintptr_t Memory::PatternScan(const char* pattern, uintptr_t start, size_t scanSize) const noexcept
{
    if (!driver::process_id || !BaseAddress) return 0;
    if (start == 0) start = BaseAddress;

    // Парсим паттерн
    std::vector<int> bytes; // -1 = wildcard, 0-255 = конкретный байт
    const char* ptr = pattern;
    while (*ptr) {
        while (*ptr == ' ') ++ptr;
        if (!*ptr) break;
        if (*ptr == '?') {
            bytes.push_back(-1);
            ++ptr;
            if (*ptr == '?') ++ptr; // skip "??"
        } else {
            bytes.push_back((int)strtol(ptr, (char**)&ptr, 16));
        }
    }
    if (bytes.empty()) return 0;

    HANDLE hProc = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, driver::process_id);

    const size_t CHUNK = 0x40000; // 256KB chunks
    std::vector<uint8_t> buf(CHUNK + bytes.size());
    size_t patLen = bytes.size();

    for (size_t offset = 0; offset < scanSize; offset += CHUNK)
    {
        SIZE_T bytesRead = 0;
        uintptr_t addr = start + offset;
        if (hProc) {
            ReadProcessMemory(hProc, (LPCVOID)addr, buf.data(), CHUNK + patLen, &bytesRead);
        } else {
            driver::read_physical_memory((PVOID)addr, buf.data(), (DWORD)(CHUNK + patLen));
            bytesRead = CHUNK + patLen;
        }
        if (bytesRead < patLen) continue;

        for (size_t i = 0; i <= bytesRead - patLen; ++i)
        {
            bool found = true;
            for (size_t j = 0; j < patLen; ++j) {
                if (bytes[j] != -1 && buf[i + j] != (uint8_t)bytes[j]) {
                    found = false;
                    break;
                }
            }
            if (found) {
                if (hProc) CloseHandle(hProc);
                return addr + i;
            }
        }
    }

    CloseHandle(hProc);
    return 0;
}

Memory m;