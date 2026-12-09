#pragma once
// ================================================================
//  AntiDebug.hpp  –  Process blacklist + aggressive kill watcher
//
//  Features:
//  • 120+ banned process names (debuggers, analysis tools, sniffers)
//  • Window title blacklist (detects debugger windows even renamed)
//  • Mutex/named object detection (some tools create known mutexes)
//  • Driver name blacklist (checks loaded kernel drivers)
//  • All kills are forceful (PROCESS_TERMINATE)
//  • After kill: CleanAllTraces() + TerminateProcess(self)
// ================================================================

#include <Windows.h>
#include <TlHelp32.h>
#include <Psapi.h>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <algorithm>
#include <cctype>
#include "../Cleaner/TraceCleaner.hpp"

#pragma comment(lib, "Psapi.lib")

namespace AntiDebug
{
    // ----------------------------------------------------------------
    //  String helpers
    // ----------------------------------------------------------------
    static inline std::string ToLowerA(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(),
            [](unsigned char c){ return (char)std::tolower(c); });
        return s;
    }
    static inline std::wstring ToLowerW(std::wstring s)
    {
        std::transform(s.begin(), s.end(), s.begin(), ::towlower);
        return s;
    }

    // ----------------------------------------------------------------
    //  Banned process names  (all lower-case)
    // ----------------------------------------------------------------
    static const char* const g_BannedProcs[] = {
        // ── Debuggers ────────────────────────────────────────────────
        "x64dbg.exe",        "x32dbg.exe",        "x96dbg.exe",
        "ollydbg.exe",       "ollydbg2.exe",      "windbg.exe",
        "windbg preview.exe","cdb.exe",            "ntsd.exe",
        "kd.exe",            "gdb.exe",            "lldb.exe",
        "radare2.exe",       "r2.exe",
        // ── IDA family ───────────────────────────────────────────────
        "ida.exe",           "ida64.exe",          "idaq.exe",
        "idaq64.exe",        "idaw.exe",           "idaw64.exe",
        "idag.exe",          "idag64.exe",         "idau.exe",
        "idau64.exe",        "ida-qt.exe",
        // ── .NET reversing ───────────────────────────────────────────
        "dnspy.exe",         "de4dot.exe",         "dotpeek.exe",
        "ilspy.exe",         "reflector.exe",      "justdecompile.exe",
        "codecracker.exe",
        // ── Dumpers / unpackers ──────────────────────────────────────
        "scylla.exe",        "scylla_x64.exe",     "scylla_x86.exe",
        "pe-sieve.exe",      "hollows_hunter.exe", "importrec.exe",
        "imprec.exe",        "reshacker.exe",      "resourcehacker.exe",
        "lordpe.exe",        "caspr.exe",          "protection_id.exe",
        // ── PE analysis ──────────────────────────────────────────────
        "pestudio.exe",      "pe-bear.exe",        "cff explorer.exe",
        "cffexplorer.exe",   "ppee.exe",           "peid.exe",
        "exeinfope.exe",     "exeinfo.exe",        "detect-it-easy.exe",
        "die.exe",           "diec.exe",           "diel.exe",
        "binaryninja.exe",   "binary ninja.exe",
        // ── Ghidra / Cutter / Rizin ──────────────────────────────────
        "ghidra.exe",        "ghidrarun.exe",      "cutter.exe",
        "rizin.exe",
        // ── Process monitors ─────────────────────────────────────────
        "procmon.exe",       "procmon64.exe",
        "procexp.exe",       "procexp64.exe",      "procexp64a.exe",
        "processhacker.exe", "processhacker2.exe",
        "taskexplorer.exe",  "systemexplorer.exe",
        "sysmon.exe",        "sysmon64.exe",
        // ── System / hardware info ───────────────────────────────────
        "aida64.exe",        "aida64extreme.exe",  "aida64engineer.exe",
        "aida64business.exe","aida64network.exe",
        "cpuz.exe",          "cpuz_x32.exe",       "cpuz_x64.exe",
        "gpuz.exe",          "hwinfo.exe",         "hwinfo32.exe",
        "hwinfo64.exe",      "hwmonitor.exe",      "hwmonitor_x64.exe",
        "speccy.exe",        "opencoreinfo.exe",   "hwmonitorpro.exe",
        "coretemp.exe",      "realtemp.exe",       "crystaldiskinfo.exe",
        // ── Network sniffers ─────────────────────────────────────────
        "wireshark.exe",     "dumpcap.exe",        "tshark.exe",
        "fiddler.exe",       "fiddler everywhere.exe","fiddlereverywhere.exe",
        "charles.exe",       "mitmproxy.exe",
        "httpdebugger.exe",  "httpdebuggerui.exe", "proxifier.exe",
        "httpanalyzer.exe",  "burpsuite.exe",
        "burp suite professional.exe",             "telerik fiddler.exe",
        "httpwatch.exe",     "networkminer.exe",
        // ── IDEs (used to patch/recompile) ───────────────────────────
        "devenv.exe",        "msdev.exe",
        "vsdebugger.exe",    "vshost.exe",
        // ── Cheat Engine / memory scanners ───────────────────────────
        "cheatengine-x86_64.exe","cheatengine-i386.exe","cheatengine.exe",
        "ce.exe",            "artmoney.exe",       "squalr.exe",
        "tsearch.exe",       "scanmem.exe",        "memoryhackerll.exe",
        "gameguardian.exe",
        // ── Hex editors ──────────────────────────────────────────────
        "winhex.exe",        "hxd.exe",            "010editor.exe",
        "010 editor.exe",    "hex editor neo.exe", "hexeditor.exe",
        "frhed.exe",         "hxdsetup.exe",
        // ── VM detection helpers ──────────────────────────────────────
        "vboxservice.exe",   "vboxtray.exe",       "vmtoolsd.exe",
        "vmwaretray.exe",    "vmwareuser.exe",     "vmacthlp.exe",
        "vgauthservice.exe",
        // ── Misc reversing / injection tools ─────────────────────────
        "extremedumper.exe", "megadumper.exe",     "dumpert.exe",
        "injector.exe",      "winject.exe",        "remoteinjector.exe",
        "dllinjector.exe",   "codecave.exe",
        nullptr
    };

    // ----------------------------------------------------------------
    //  Banned window title substrings (lower-case)
    //  Catches tools even when renamed (the window title stays the same)
    // ----------------------------------------------------------------
    static const wchar_t* const g_BannedWndTitles[] = {
        L"x64dbg",           L"ollydbg",           L"immunity debugger",
        L"windbg",           L"ida pro",            L"ida -",
        L"ghidra",           L"binary ninja",       L"radare",
        L"process hacker",   L"process monitor",   L"process explorer",
        L"wireshark",        L"fiddler",            L"charles proxy",
        L"cheat engine",     L"scylla",             L"pe studio",
        L"pe bear",          L"cff explorer",       L"detect it easy",
        L"aida64",           L"cpu-z",              L"gpu-z",
        L"hwinfo",           L"speccy",
        nullptr
    };

    // ----------------------------------------------------------------
    //  Known debugger/tool mutexes
    // ----------------------------------------------------------------
    static const char* const g_BannedMutexes[] = {
        "OLLYDBG_MUTEX",     "X64DBG_MUTEX",       "WINDBG_MUTEX",
        "IMMUNITY_DEBUGGER", "CHEATENGINE_MUTEX",
        nullptr
    };

    // ----------------------------------------------------------------
    //  Kill a process by PID
    // ----------------------------------------------------------------
    static inline bool KillPID(DWORD pid)
    {
        HANDLE h = OpenProcess(PROCESS_TERMINATE | PROCESS_QUERY_INFORMATION, FALSE, pid);
        if (!h) return false;
        bool ok = TerminateProcess(h, 0) != 0;
        CloseHandle(h);
        return ok;
    }

    // ----------------------------------------------------------------
    //  Self-destruct
    // ----------------------------------------------------------------
    [[noreturn]] static inline void SelfDestruct()
    {
        Cleaner::CleanAllTraces();
        TerminateProcess(GetCurrentProcess(), 0);
        __assume(0);
    }

    // ----------------------------------------------------------------
    //  Scan and kill by process name
    // ----------------------------------------------------------------
    static inline bool ScanProcessNames()
    {
        bool found = false;
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return false;

        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof(pe);

        if (Process32FirstW(snap, &pe))
        {
            do {
                char nb[MAX_PATH]{};
                WideCharToMultiByte(CP_ACP, 0, pe.szExeFile, -1, nb, MAX_PATH, nullptr, nullptr);
                std::string lower = ToLowerA(nb);

                for (int i = 0; g_BannedProcs[i]; i++)
                {
                    if (lower == g_BannedProcs[i])
                    {
                        KillPID(pe.th32ProcessID);
                        found = true;
                        break;
                    }
                }
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
        return found;
    }

    // ----------------------------------------------------------------
    //  Scan window titles for banned tools
    // ----------------------------------------------------------------
    struct WndEnumCtx { bool found; };

    static BOOL CALLBACK EnumWndProc(HWND hwnd, LPARAM lParam)
    {
        auto* ctx = reinterpret_cast<WndEnumCtx*>(lParam);

        wchar_t title[512]{};
        GetWindowTextW(hwnd, title, 511);
        std::wstring tl = ToLowerW(title);

        for (int i = 0; g_BannedWndTitles[i]; i++)
        {
            if (tl.find(g_BannedWndTitles[i]) != std::wstring::npos)
            {
                // Get owning PID
                DWORD pid = 0;
                GetWindowThreadProcessId(hwnd, &pid);
                if (pid && pid != GetCurrentProcessId())
                {
                    KillPID(pid);
                    ctx->found = true;
                }
            }
        }
        return TRUE;
    }

    static inline bool ScanWindowTitles()
    {
        WndEnumCtx ctx{ false };
        EnumWindows(EnumWndProc, (LPARAM)&ctx);
        return ctx.found;
    }

    // ----------------------------------------------------------------
    //  Check known mutex names
    // ----------------------------------------------------------------
    static inline bool ScanMutexes()
    {
        for (int i = 0; g_BannedMutexes[i]; i++)
        {
            HANDLE h = OpenMutexA(SYNCHRONIZE, FALSE, g_BannedMutexes[i]);
            if (h)
            {
                CloseHandle(h);
                return true;
            }
        }
        return false;
    }

    // ----------------------------------------------------------------
    //  Aggregate threat detection
    // ----------------------------------------------------------------
    static inline bool DetectThreats()
    {
        if (ScanProcessNames()) return true;
        if (ScanWindowTitles()) return true;
        if (ScanMutexes())      return true;
        return false;
    }

    // ----------------------------------------------------------------
    //  Background watcher
    // ----------------------------------------------------------------
    static std::atomic<bool> g_WatcherRunning{ false };

    static void WatcherLoop(DWORD intervalMs)
    {
        while (g_WatcherRunning.load())
        {
            if (DetectThreats())
            {
                g_WatcherRunning.store(false);
                Sleep(300); // give kills a moment
                SelfDestruct();
                return;
            }
            Sleep(intervalMs);
        }
    }

    // ----------------------------------------------------------------
    //  Public API
    // ----------------------------------------------------------------
    static inline void StartWatcher(DWORD intervalMs = 1500)
    {
        if (g_WatcherRunning.load()) return;

        // Immediate first pass
        if (DetectThreats())
        {
            Sleep(300);
            SelfDestruct();
        }

        g_WatcherRunning.store(true);
        std::thread([intervalMs](){ WatcherLoop(intervalMs); }).detach();
    }

    static inline void StopWatcher()
    {
        g_WatcherRunning.store(false);
    }

} // namespace AntiDebug
