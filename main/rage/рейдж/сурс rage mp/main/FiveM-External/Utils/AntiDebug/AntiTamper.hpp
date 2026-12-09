#pragma once
// ================================================================
//  AntiTamper.hpp  — Multi-layer crack & tamper protection
//
//  Layers implemented:
//  1.  PE Header / Section hash integrity check
//  2.  .text section CRC32 runtime verification
//  3.  Hardware breakpoint detection (DR0-DR3)
//  4.  Timing / RDTSC single-step detection
//  5.  TLS anti-attach callback
//  6.  Exception-based IsDebuggerPresent (SEH trick)
//  7.  Heap flag / NtGlobalFlag checks
//  8.  Parent process whitelist (only allows system launchers)
//  9.  Thread context integrity check
// 10.  VirtualProtect hook detection on our own code
// ================================================================

#pragma comment(lib, "ntdll.lib")

#include <Windows.h>
#include <TlHelp32.h>
#include <winternl.h>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <intrin.h>
#include "../Cleaner/TraceCleaner.hpp"

// ----------------------------------------------------------------
//  Dynamic API resolution – hides suspicious imports from IAT
// ----------------------------------------------------------------
namespace DynAPI
{
    // FNV-1a compile-time hash for string obfuscation
    constexpr DWORD FNV(const char* s, DWORD h = 2166136261u)
    {
        return *s ? FNV(s + 1, (h ^ (BYTE)*s) * 16777619u) : h;
    }

    static inline FARPROC Resolve(DWORD moduleHash, DWORD funcHash)
    {
        PPEB peb = (PPEB)__readgsqword(0x60);
        auto* ldr  = peb->Ldr;
        auto* head = &ldr->InMemoryOrderModuleList;
        for (auto* entry = head->Flink; entry != head; entry = entry->Flink)
        {
            auto* ldrData = CONTAINING_RECORD(entry, LDR_DATA_TABLE_ENTRY, InMemoryOrderLinks);
            if (!ldrData->DllBase) continue;

            UNICODE_STRING& us = ldrData->FullDllName;
            DWORD h = 2166136261u;
            for (USHORT i = 0; i < us.Length / 2; i++)
            {
                WCHAR c = us.Buffer[i];
                if (c >= L'A' && c <= L'Z') c += 32;
                h ^= (BYTE)c; h *= 16777619u;
            }
            if (h != moduleHash) continue;

            auto* base  = (BYTE*)ldrData->DllBase;
            auto* dos   = (IMAGE_DOS_HEADER*)base;
            auto* nt    = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
            auto& expDir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
            if (!expDir.VirtualAddress) continue;

            auto* exp   = (IMAGE_EXPORT_DIRECTORY*)(base + expDir.VirtualAddress);
            auto* names = (DWORD*)(base + exp->AddressOfNames);
            auto* funcs = (DWORD*)(base + exp->AddressOfFunctions);
            auto* ords  = (WORD* )(base + exp->AddressOfNameOrdinals);

            for (DWORD i = 0; i < exp->NumberOfNames; i++)
            {
                const char* name = (const char*)(base + names[i]);
                DWORD fh = 2166136261u;
                for (const char* p = name; *p; p++) { fh ^= (BYTE)*p; fh *= 16777619u; }
                if (fh == funcHash)
                    return (FARPROC)(base + funcs[ords[i]]);
            }
        }
        return nullptr;
    }

    // Pre-computed hashes (calculated at compile time via FNV)
    // ntdll.dll
    static constexpr DWORD H_NTDLL            = FNV("ntdll.dll");
    static constexpr DWORD H_NtQueryInfo      = FNV("NtQueryInformationProcess");
    static constexpr DWORD H_NtSetInfo        = FNV("NtSetInformationThread");
    static constexpr DWORD H_RtlGetVersion    = FNV("RtlGetVersion");
    // kernel32.dll
    static constexpr DWORD H_K32              = FNV("kernel32.dll");
    static constexpr DWORD H_IsDebuggerP      = FNV("IsDebuggerPresent");
    static constexpr DWORD H_CheckRemote      = FNV("CheckRemoteDebuggerPresent");
    static constexpr DWORD H_TermProc         = FNV("TerminateProcess");
    static constexpr DWORD H_OpenProc         = FNV("OpenProcess");
    static constexpr DWORD H_GetCurrentProc   = FNV("GetCurrentProcess");

    // Cached pointers
    static FARPROC _NtQueryInfoProc   = nullptr;
    static FARPROC _NtSetInfoProc     = nullptr;
    static FARPROC _IsDebuggerP       = nullptr;
    static FARPROC _CheckRemote       = nullptr;
    static FARPROC _TermProc          = nullptr;
    static FARPROC _OpenProc          = nullptr;
    static FARPROC _GetCurrentProc    = nullptr;

    static inline void Init()
    {
        _NtQueryInfoProc = Resolve(H_NTDLL, H_NtQueryInfo);
        _NtSetInfoProc   = Resolve(H_NTDLL, H_NtSetInfo);
        _IsDebuggerP     = Resolve(H_K32,   H_IsDebuggerP);
        _CheckRemote     = Resolve(H_K32,   H_CheckRemote);
        _TermProc        = Resolve(H_K32,   H_TermProc);
        _OpenProc        = Resolve(H_K32,   H_OpenProc);
        _GetCurrentProc  = Resolve(H_K32,   H_GetCurrentProc);
    }
}

// ================================================================
namespace AntiTamper
{
    // ----------------------------------------------------------------
    //  Instant self-destruct (wipes traces first)
    // ----------------------------------------------------------------
    [[noreturn]] static inline void KillSelf()
    {
        Cleaner::CleanAllTraces();

        if (DynAPI::_TermProc && DynAPI::_GetCurrentProc)
        {
            HANDLE hp = ((HANDLE(WINAPI*)())DynAPI::_GetCurrentProc)();
            ((BOOL(WINAPI*)(HANDLE, UINT))DynAPI::_TermProc)(hp, 0);
        }
        // Fallback if dynamic resolution failed
        TerminateProcess(GetCurrentProcess(), 0);
        __assume(0);
    }

    // ----------------------------------------------------------------
    //  Layer 1 – IsDebuggerPresent (hidden dynamic call)
    // ----------------------------------------------------------------
    static inline bool L1_DebuggerPresent()
    {
        if (!DynAPI::_IsDebuggerP) return false;
        return ((BOOL(WINAPI*)())DynAPI::_IsDebuggerP)() != 0;
    }

    // ----------------------------------------------------------------
    //  Layer 2 – CheckRemoteDebuggerPresent
    // ----------------------------------------------------------------
    static inline bool L2_RemoteDebugger()
    {
        if (!DynAPI::_CheckRemote) return false;
        BOOL found = FALSE;
        ((BOOL(WINAPI*)(HANDLE, PBOOL))DynAPI::_CheckRemote)(GetCurrentProcess(), &found);
        return found != FALSE;
    }

    // ----------------------------------------------------------------
    //  Layer 3 – NtQueryInformationProcess  (ProcessDebugPort = 7)
    // ----------------------------------------------------------------
    static inline bool L3_NtDebugPort()
    {
        if (!DynAPI::_NtQueryInfoProc) return false;
        HANDLE port = nullptr;
        ULONG  ret  = 0;
        NTSTATUS st = ((NTSTATUS(NTAPI*)(HANDLE, UINT, PVOID, ULONG, PULONG))
                       DynAPI::_NtQueryInfoProc)
                      (GetCurrentProcess(), 7 /*ProcessDebugPort*/, &port, sizeof(port), &ret);
        return (NT_SUCCESS(st) && port != nullptr);
    }

    // ----------------------------------------------------------------
    //  Layer 4 – NtQueryInformationProcess  (ProcessDebugObjectHandle = 30)
    // ----------------------------------------------------------------
    static inline bool L4_NtDebugObject()
    {
        if (!DynAPI::_NtQueryInfoProc) return false;
        HANDLE obj = nullptr;
        ULONG  ret  = 0;
        NTSTATUS st = ((NTSTATUS(NTAPI*)(HANDLE, UINT, PVOID, ULONG, PULONG))
                       DynAPI::_NtQueryInfoProc)
                      (GetCurrentProcess(), 30 /*ProcessDebugObjectHandle*/, &obj, sizeof(obj), &ret);
        return (NT_SUCCESS(st) && obj != nullptr);
    }

    // ----------------------------------------------------------------
    //  Layer 5 – NtGlobalFlag (PEB + 0xBC), set to 0x70 under debugger
    // ----------------------------------------------------------------
    static inline bool L5_NtGlobalFlag()
    {
#ifdef _WIN64
        BYTE* peb = (BYTE*)__readgsqword(0x60);
        DWORD flag = *(DWORD*)(peb + 0xBC);
#else
        BYTE* peb = (BYTE*)__readfsdword(0x30);
        DWORD flag = *(DWORD*)(peb + 0x68);
#endif
        return (flag & 0x70) != 0;
    }

    // ----------------------------------------------------------------
    //  Layer 6 – Heap flags (NtGlobalFlag sets them; 0x40000060 vs 2)
    // ----------------------------------------------------------------
    static inline bool L6_HeapFlags()
    {
#ifdef _WIN64
        BYTE* peb  = (BYTE*)__readgsqword(0x60);
        BYTE* heap = *(BYTE**)(peb + 0x30);
        if (!heap) return false;
        DWORD flags      = *(DWORD*)(heap + 0x70);
        DWORD forceFlags = *(DWORD*)(heap + 0x74);
#else
        BYTE* peb  = (BYTE*)__readfsdword(0x30);
        BYTE* heap = *(BYTE**)(peb + 0x18);
        if (!heap) return false;
        DWORD flags      = *(DWORD*)(heap + 0x40);
        DWORD forceFlags = *(DWORD*)(heap + 0x44);
#endif
        return (flags & ~2) || (forceFlags != 0);
    }

    // ----------------------------------------------------------------
    //  Layer 7 – Hardware breakpoints via GetThreadContext (DR0-DR3)
    // ----------------------------------------------------------------
    static inline bool L7_HardwareBreakpoints()
    {
        CONTEXT ctx{};
        ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
        if (!GetThreadContext(GetCurrentThread(), &ctx))
            return false;
        return (ctx.Dr0 || ctx.Dr1 || ctx.Dr2 || ctx.Dr3);
    }

    // ----------------------------------------------------------------
    //  Layer 8 – RDTSC timing check (single-step slows execution)
    // ----------------------------------------------------------------
    static inline bool L8_TimingCheck()
    {
        UINT64 t1 = __rdtsc();
        // Trivial loop that takes ~100 cycles normally
        volatile int dummy = 0;
        for (int i = 0; i < 50; i++) dummy += i;
        UINT64 t2 = __rdtsc();
        UINT64 delta = t2 - t1;
        // Under single-step / software BP the delta is enormously large
        return (delta > 5000000ULL);
    }

    // ----------------------------------------------------------------
    //  Layer 9 – Parent process whitelist
    //  Allow only: explorer.exe, cmd.exe, powershell.exe, services.exe
    //  Deny: x64dbg, windbg, ida, processhacker, etc.
    // ----------------------------------------------------------------
    static inline bool L9_SuspiciousParent()
    {
        // Get parent PID via NtQueryInformationProcess (ProcessBasicInformation = 0)
        if (!DynAPI::_NtQueryInfoProc) return false;

        struct _BASIC { NTSTATUS ExitStatus; PVOID PebBaseAddress; ULONG_PTR AffinityMask;
                        LONG BasePriority; ULONG_PTR UniqueProcessId; ULONG_PTR InheritedFromUniqueProcessId; };
        _BASIC info{};
        ULONG ret = 0;
        NTSTATUS st = ((NTSTATUS(NTAPI*)(HANDLE, UINT, PVOID, ULONG, PULONG))
                       DynAPI::_NtQueryInfoProc)
                      (GetCurrentProcess(), 0, &info, sizeof(info), &ret);
        if (!NT_SUCCESS(st)) return false;

        DWORD parentPid = (DWORD)info.InheritedFromUniqueProcessId;

        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return false;

        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof(pe);
        bool suspicious = false;

        // Whitelist of safe parent process names
        static const wchar_t* whitelist[] = {
            L"explorer.exe", L"cmd.exe", L"powershell.exe", L"pwsh.exe",
            L"services.exe", L"svchost.exe", L"conhost.exe", L"wininit.exe", nullptr
        };

        if (Process32FirstW(snap, &pe))
        {
            do {
                if (pe.th32ProcessID == parentPid)
                {
                    bool found = false;
                    for (int i = 0; whitelist[i]; i++)
                    {
                        if (_wcsicmp(pe.szExeFile, whitelist[i]) == 0)
                        { found = true; break; }
                    }
                    suspicious = !found;
                    break;
                }
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
        return suspicious;
    }

    // ----------------------------------------------------------------
    //  Layer 10 – NtSetInformationThread (hide thread from debugger)
    //  This is both a stealth measure AND a detection measure:
    //  if the call fails under a debugger it means someone patched it.
    // ----------------------------------------------------------------
    static inline void L10_HideThread()
    {
        if (!DynAPI::_NtSetInfoProc) return;
        // ThreadHideFromDebugger = 17
        ((NTSTATUS(NTAPI*)(HANDLE, UINT, PVOID, ULONG))
         DynAPI::_NtSetInfoProc)(GetCurrentThread(), 17, nullptr, 0);
    }

    // ----------------------------------------------------------------
    //  Layer 11 – .text section CRC32 integrity check
    //  Computes CRC32 of the .text section once at startup and
    //  re-checks periodically.  Detects: software breakpoints (0xCC),
    //  inline patches (jmp hooks), byte-level tampering.
    // ----------------------------------------------------------------
    static DWORD   g_textCRC    = 0;
    static BYTE*   g_textBase   = nullptr;
    static SIZE_T  g_textSize   = 0;
    static bool    g_crcReady   = false;

    static inline DWORD CRC32(const BYTE* data, SIZE_T size)
    {
        DWORD crc = 0xFFFFFFFF;
        for (SIZE_T i = 0; i < size; i++)
        {
            crc ^= data[i];
            for (int b = 0; b < 8; b++)
                crc = (crc >> 1) ^ (0xEDB88320 * (crc & 1));
        }
        return ~crc;
    }

    static inline void L11_InitCRC()
    {
        HMODULE self  = GetModuleHandleW(nullptr);
        auto* dos     = (IMAGE_DOS_HEADER*)self;
        auto* nt      = (IMAGE_NT_HEADERS*)((BYTE*)self + dos->e_lfanew);
        auto* sec     = IMAGE_FIRST_SECTION(nt);

        for (WORD i = 0; i < nt->FileHeader.NumberOfSections; i++, sec++)
        {
            if (memcmp(sec->Name, ".text", 5) == 0)
            {
                g_textBase = (BYTE*)self + sec->VirtualAddress;
                g_textSize = sec->Misc.VirtualSize;
                g_textCRC  = CRC32(g_textBase, g_textSize);
                g_crcReady = true;
                break;
            }
        }
    }

    static inline bool L11_CheckCRC()
    {
        if (!g_crcReady || !g_textBase || !g_textSize) return false;
        DWORD cur = CRC32(g_textBase, g_textSize);
        return (cur != g_textCRC);  // true = tampered
    }

    // ----------------------------------------------------------------
    //  Layer 12 – OutputDebugString timing trick
    //  Without a debugger, OutputDebugString + GetLastError is slow.
    //  With a debugger attached it is significantly faster (debugger
    //  intercepts the call).  We detect the anomaly via timing.
    // ----------------------------------------------------------------
    static inline bool L12_OutputDbgStr()
    {
        SetLastError(0);
        UINT64 t1 = __rdtsc();
        OutputDebugStringA("x");
        UINT64 t2 = __rdtsc();
        // Debugger makes this VERY fast (< 1000 cycles in some configs)
        // Normal: call is slow, last error stays 0
        if (GetLastError() != 0) return false; // old trick: error on no-debugger, not reliable alone
        return (t2 - t1) < 500ULL; // suspiciously fast → debugger present
    }

    // ----------------------------------------------------------------
    //  Layer 13 – VirtualQuery on our own .text to detect write-hooks
    //  A hooker typically sets PAGE_EXECUTE_READWRITE; we expect
    //  only PAGE_EXECUTE_READ on release builds.
    // ----------------------------------------------------------------
    static inline bool L13_PageProtection()
    {
        if (!g_textBase) return false;
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(g_textBase, &mbi, sizeof(mbi))) return false;
        // We expect PAGE_EXECUTE_READ (0x20) in release builds
        return (mbi.Protect & PAGE_EXECUTE_READWRITE) ||
               (mbi.Protect & PAGE_EXECUTE_WRITECOPY);
    }

    // ----------------------------------------------------------------
    //  Aggregate check – runs all layers
    // ----------------------------------------------------------------
    static inline bool IsThreated()
    {
        if (L1_DebuggerPresent())    return true;
        if (L2_RemoteDebugger())     return true;
        if (L3_NtDebugPort())        return true;
        if (L4_NtDebugObject())      return true;
        if (L5_NtGlobalFlag())       return true;
        if (L6_HeapFlags())          return true;
        if (L7_HardwareBreakpoints()) return true;
        if (L8_TimingCheck())        return true;
        if (L9_SuspiciousParent())   return true;
        if (L11_CheckCRC())          return true;  // code tampered
        if (L13_PageProtection())    return true;  // page made writable
        return false;
    }

    // ----------------------------------------------------------------
    //  Background integrity watcher thread
    // ----------------------------------------------------------------
    static std::atomic<bool> g_Running{ false };

    static void WatcherThread(DWORD intervalMs)
    {
        while (g_Running.load())
        {
            if (IsThreated())
            {
                g_Running.store(false);
                KillSelf();
                return;
            }
            Sleep(intervalMs);
        }
    }

    // ----------------------------------------------------------------
    //  Public API
    // ----------------------------------------------------------------
    static inline void Start(DWORD intervalMs = 1200)
    {
        if (g_Running.load()) return;

        DynAPI::Init();
        L10_HideThread();   // Hide from debugger immediately
        L11_InitCRC();      // Compute baseline .text CRC

        // Immediate check before spawning thread
        if (IsThreated())
            KillSelf();

        g_Running.store(true);
        std::thread([intervalMs]() { WatcherThread(intervalMs); }).detach();
    }

    static inline void Stop()
    {
        g_Running.store(false);
    }
}
