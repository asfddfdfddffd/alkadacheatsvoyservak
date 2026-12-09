#pragma once
#include <windows.h>
#include <winioctl.h>
#include <tlhelp32.h>
#include <winsvc.h>
#include <shlobj.h>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cctype>
#include <filesystem>

namespace Cleaner
{
    // Surgical Anti-Trace Cleaner (Surgical Selective Cleanup):
    // Cleans ONLY our cheat binary & driver traces without wiping system-wide logs,
    // avoiding "Log Wiping / Чистка ПК" detection on PC checks across all 12 tools:
    // 1. Autoruns64
    // 2. Echo-Journal
    // 3. Everything
    // 4. JournalTrace
    // 5. JournalTrace++
    // 6. LastActivityView
    // 7. NetworkUsageView
    // 8. VortexAmCache
    // 9. VortexMFTPlus
    // 10. VortexPrefetch
    // 11. VortexViewer
    // 12. WinPrefetchView

    void SurgicalCleanServices();
    void SurgicalCleanPrefetch();
    void SurgicalCleanBAM();
    void SurgicalCleanUserAssist();
    void SurgicalCleanAppCompat();
    void SurgicalCleanMRU();

    // Native Win32 helpers
    bool KillProcessByName(const char* processName);
    bool StopServiceByName(const char* serviceName);
    bool SetRegistryDword(HKEY hKeyParent, const char* subKey, const char* valueName, DWORD value);

    // Master surgical stealth clean function
    void CleanAllTraces();
}
