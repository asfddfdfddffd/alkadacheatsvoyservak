#include "Overlay.h"
#include "..\Utils\Globals\byte.h"
#include "..\Utils\Globals\namespace.h"
#include "..\Menu\core\glow_renderer.h"
#include "..\Cheat\SDK\weapon_icons.h"
#include "..\Menu\data\verdana.h"
#include "..\Menu\data\verdanab.h"
#include "..\Menu\RustUI\RustMenu.hpp"
#include <iostream>
#include <tlhelp32.h>
#include <tchar.h>
#include <objbase.h>

#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "ole32.lib")

// Z-Band enum from revamp
enum ZBID : DWORD
{
    ZBID_DEFAULT = 0,
    ZBID_DESKTOP = 1,
    ZBID_UIACCESS = 2,
    ZBID_IMMERSIVE_IHM = 3,
    ZBID_IMMERSIVE_NOTIFICATION = 4,
    ZBID_IMMERSIVE_APPCHROME = 5,
    ZBID_IMMERSIVE_MOGO = 6,
    ZBID_IMMERSIVE_EDGY = 7,
    ZBID_IMMERSIVE_INACTIVEMOBODY = 8,
    ZBID_IMMERSIVE_INACTIVEDOCK = 9,
    ZBID_IMMERSIVE_ACTIVEMOBODY = 10,
    ZBID_IMMERSIVE_ACTIVEDOCK = 11,
    ZBID_IMMERSIVE_BACKGROUND = 12,
    ZBID_IMMERSIVE_SEARCH = 13,
    ZBID_GENUINE_WINDOWS = 14,
    ZBID_IMMERSIVE_RESTRICTED = 15,
    ZBID_SYSTEM_TOOLS = 16,
    ZBID_LOCK = 17,
    ZBID_ABOVELOCK_UX = 18,
};

typedef HWND(WINAPI* fn_CreateWindowInBand)(
    DWORD dwExStyle,
    LPCWSTR lpClassName,
    LPCWSTR lpWindowName,
    DWORD dwStyle,
    int X, int Y, int nWidth, int nHeight,
    HWND hWndParent,
    HMENU hMenu,
    HINSTANCE hInstance,
    LPVOID lpParam,
    DWORD dwBand);

static fn_CreateWindowInBand pCreateWindowInBand = nullptr;

static bool ResolveCreateWindowInBand()
{
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32) user32 = LoadLibraryW(L"user32.dll");
    if (!user32) return false;
    pCreateWindowInBand = (fn_CreateWindowInBand)GetProcAddress(user32, "CreateWindowInBand");
    return pCreateWindowInBand != nullptr;
}

inline HHOOK hKeyboardHook = NULL;
static HWND g_OverlayHwnd = NULL;

inline LRESULT CALLBACK KeyboardCallBack(int nCode, WPARAM wParam, LPARAM lParam)
{
    // Do not inject artificial WM_KEYDOWN/WM_KEYUP into the overlay message queue.
    // Artificial PostMessage caused double and triple character input in ImGui search/input boxes
    // because Windows and TranslateMessage already deliver native WM_KEYDOWN and WM_CHAR.
    // All cheat hotkeys use GetAsyncKeyState/IsKeyDown and do not need posted messages.
    return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
}

LONG MenuStyle = WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST;
LONG ESPStyle = WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST;

ID3D11Device* g_pd3dDevice = NULL;
ID3D11DeviceContext* g_pd3dDeviceContext = NULL;
IDXGISwapChain* g_pSwapChain = NULL;
ID3D11RenderTargetView* g_mainRenderTargetView = NULL;

namespace fonts {
    ImFont* medium;
    ImFont* semibold;
    ImFont* pixel;
    ImFont* MontSerrat;
    ImFont* Poppins;
    ImFont* verdana;
    ImFont* verdanabold;
}

void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
bool CreateDeviceD3D(HWND hWnd);
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);



bool Overlay::CreateOverlay()
{
    int x = 0, y = 0;
    int w = GetSystemMetrics(SM_CXSCREEN);
    int h = GetSystemMetrics(SM_CYSCREEN);

    if (g.GameHwnd)
    {
        GetClientRect(g.GameHwnd, &g.GameRect);
        ClientToScreen(g.GameHwnd, &g.GamePoint);
        x = g.GamePoint.x;
        y = g.GamePoint.y;
        w = g.GameRect.right - g.GameRect.left;
        h = g.GameRect.bottom - g.GameRect.top;
    }

    static bool classRegistered = false;
    static const wchar_t* kClassW = L"ExternalOverlayBandWnd";
    if (!classRegistered)
    {
        WNDCLASSEXW wcw = {};
        wcw.cbSize = sizeof(wcw);
        wcw.style = CS_CLASSDC;
        wcw.lpfnWndProc = WndProc;
        wcw.hInstance = GetModuleHandleW(nullptr);
        wcw.lpszClassName = kClassW;
        RegisterClassExW(&wcw);
        classRegistered = true;
    }
    wc = { sizeof(WNDCLASSEXA), 0, WndProc, 0, 0, NULL, NULL, NULL, NULL, Title, Class, NULL };
    RegisterClassExA(&wc);

    const DWORD exStyle = g.InLoaderMode ? (WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST)
                                         : (WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_TOPMOST);
    const DWORD style = WS_POPUP | WS_VISIBLE;
    HINSTANCE hInst = GetModuleHandleW(nullptr);
    Hwnd = nullptr;

    if (ResolveCreateWindowInBand())
    {
        Hwnd = pCreateWindowInBand(exStyle, kClassW, L"Overlay", style, x, y, w, h, nullptr, nullptr, hInst, nullptr, ZBID_UIACCESS);
        if (!Hwnd)
            Hwnd = pCreateWindowInBand(exStyle, kClassW, L"Overlay", style, x, y, w, h, nullptr, nullptr, hInst, nullptr, ZBID_SYSTEM_TOOLS);
    }
    if (!Hwnd)
    {
        Hwnd = CreateWindowExA(exStyle, wc.lpszClassName, wc.lpszMenuName, style, x, y, w, h, NULL, NULL, wc.hInstance, NULL);
    }
    if (!Hwnd) return false;

    g_OverlayHwnd = Hwnd;

    SetLayeredWindowAttributes(Hwnd, RGB(0, 0, 0), 255, LWA_ALPHA);
    MARGINS margin = { -1 };
    DwmExtendFrameIntoClientArea(Hwnd, &margin);

    if (!CreateDeviceD3D(Hwnd))
    {
        CleanupDeviceD3D();
        DestroyWindow(Hwnd);
        Hwnd = nullptr;
        g_OverlayHwnd = nullptr;
        return false;
    }

    ShowWindow(Hwnd, SW_SHOWDEFAULT);
    UpdateWindow(Hwnd);
    SetWindowPos(Hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;

    ImGui_ImplWin32_Init(Hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, KeyboardCallBack, NULL, 0);

    ImFontConfig font_config;
    font_config.PixelSnapH = false;
    font_config.OversampleH = 5;
    font_config.OversampleV = 5;
    font_config.RasterizerMultiply = 1.2f;

    static const ImWchar ranges[] = { 0x0020, 0x00FF, 0x0400, 0x052F, 0x2DE0, 0x2DFF, 0xA640, 0xA69F, 0xE000, 0xE226, 0 };

    font_config.GlyphRanges = ranges;
    fonts::MontSerrat = io.Fonts->AddFontFromMemoryTTF(Montserrat, sizeof(Montserrat), 17, &font_config, ranges);
    fonts::medium = io.Fonts->AddFontFromMemoryTTF(RegularFont, sizeof(RegularFont), 17, &font_config, ranges);
    fonts::semibold = io.Fonts->AddFontFromMemoryTTF(BoldFont, sizeof(BoldFont), 20, &font_config, ranges);
    fonts::pixel = io.Fonts->AddFontFromMemoryTTF(pixel, sizeof(pixel), 21, &font_config, ranges);
    fonts::Poppins = io.Fonts->AddFontFromMemoryTTF(Poppins, sizeof(Poppins), 15, &font_config, ranges);
    fonts::verdana = io.Fonts->AddFontFromMemoryTTF((void*)font_verdana, sizeof(font_verdana), 11.0f, &font_config, ranges);
    fonts::verdanabold = io.Fonts->AddFontFromMemoryTTF((void*)font_verdanabold, sizeof(font_verdanabold), 11.0f, &font_config, ranges);

    RustMenu::InitFonts(io);

    glow_renderer::init(g_pd3dDevice);
    weapon_icons::init(g_pd3dDevice);
    return true;
}

void Overlay::DestroyOverlay()
{
    if (hKeyboardHook)
    {
        UnhookWindowsHookEx(hKeyboardHook);
        hKeyboardHook = NULL;
    }
    g_OverlayHwnd = NULL;

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    glow_renderer::shutdown();
    weapon_icons::shutdown();
    CleanupDeviceD3D();
    if (Hwnd) { DestroyWindow(Hwnd); Hwnd = nullptr; }
    UnregisterClassA(wc.lpszClassName, wc.hInstance);
}

bool Overlay::IsGameActive()
{
    if (g.InLoaderMode)
        return true;

    if (!g.GameHwnd || !IsWindow(g.GameHwnd))
        return false;

    if (IsIconic(g.GameHwnd))
        return false;

    HWND activeWnd = GetForegroundWindow();
    if (!activeWnd)
        return true;

    if (activeWnd == g.GameHwnd || activeWnd == Hwnd)
        return true;

    DWORD activePid = 0;
    GetWindowThreadProcessId(activeWnd, &activePid);

    DWORD gamePid = 0;
    GetWindowThreadProcessId(g.GameHwnd, &gamePid);

    if (gamePid != 0 && activePid == gamePid)
        return true;

    return false;
}

void Overlay::OverlayManager()
{
    while (g.Run)
    {
        if (g.InLoaderMode)
        {
            static bool loader_key_state = false;
            bool isComboPressed = (IsKeyDown(VK_TAB) && (IsKeyDown(VK_XBUTTON1) || IsKeyDown(VK_XBUTTON2))) || (g.MenuKey != 0 && IsKeyDown(g.MenuKey));
            if (isComboPressed && !loader_key_state) { 
                g.ShowLoader = !g.ShowLoader; 
                loader_key_state = true; 
            }
            else if (!isComboPressed && loader_key_state) { 
                loader_key_state = false; 
            }

            if (!g.ShowLoader) {
                ShowWindow(Hwnd, SW_HIDE);
                Sleep(20);
                continue;
            }

            DWORD Flag = NULL;
            GetWindowDisplayAffinity(Hwnd, &Flag);
            if (g.StreamProof && Flag != 0x00000011) SetWindowDisplayAffinity(Hwnd, 0x00000011);
            else if (!g.StreamProof && Flag != 0x00000000) SetWindowDisplayAffinity(Hwnd, 0x00000000);

            int screenW = GetSystemMetrics(SM_CXSCREEN);
            int screenH = GetSystemMetrics(SM_CYSCREEN);

            // Check if Windows Snipping Tool (Win+Shift+S) or screenshot key is active
            bool isSnipActive = false;
            bool winKey = ((GetAsyncKeyState(VK_LWIN) & 0x8000) != 0) || ((GetAsyncKeyState(VK_RWIN) & 0x8000) != 0);
            bool shiftKey = ((GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0);
            bool sKey = ((GetAsyncKeyState('S') & 0x8000) != 0);
            if ((winKey && shiftKey && sKey) || ((GetAsyncKeyState(VK_SNAPSHOT) & 0x8000) != 0)) {
                isSnipActive = true;
            }
            if (!isSnipActive) {
                HWND fg = GetForegroundWindow();
                if (fg && fg != Hwnd) {
                    char title[128] = {};
                    GetWindowTextA(fg, title, sizeof(title));
                    if (strstr(title, "Snipping") || strstr(title, "ScreenClippingHost") || strstr(title, "Snip"))
                        isSnipActive = true;
                }
            }

            // Hit test cursor against loader window: allow click-through outside the loader box
            POINT pt;
            GetCursorPos(&pt);
            int boxW = g.HasActiveLicense ? 530 : 310;
            int boxH = g.HasActiveLicense ? 410 : 220;
            int boxX = (screenW - boxW) / 2;
            int boxY = (screenH - boxH) / 2;
            bool insideLoader = (pt.x >= boxX && pt.x <= boxX + boxW && pt.y >= boxY && pt.y <= boxY + boxH);

            LONG neededStyle = (!isSnipActive && insideLoader) ? MenuStyle : ESPStyle;
            LONG TmpLong = GetWindowLong(Hwnd, GWL_EXSTYLE);
            if (TmpLong != neededStyle) {
                SetWindowLong(Hwnd, GWL_EXSTYLE, neededStyle);
            }

            ShowWindow(Hwnd, SW_SHOWNOACTIVATE);

            static bool initial_pos = false;
            if (!initial_pos) {
                SetWindowPos(Hwnd, HWND_TOPMOST, 0, 0, screenW, screenH, SWP_NOACTIVATE | SWP_SHOWWINDOW);
                initial_pos = true;
            } else if (!isSnipActive && insideLoader) {
                SetWindowPos(Hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            }

            Sleep(15);
            continue;
        }

        if (!g.GameHwnd) {
            ShowWindow(Hwnd, SW_HIDE);
            Sleep(50);
            continue;
        }

        bool gameActive = IsGameActive();

        if (!gameActive)
        {
            LONG TmpLong = GetWindowLong(Hwnd, GWL_EXSTYLE);
            if (ESPStyle != TmpLong) {
                SetWindowLong(Hwnd, GWL_EXSTYLE, ESPStyle);
            }
            ShowWindow(Hwnd, SW_HIDE);
            Sleep(25);
            continue;
        }

        ShowWindow(Hwnd, SW_SHOWNOACTIVATE);

        DWORD Flag = NULL;
        GetWindowDisplayAffinity(Hwnd, &Flag);
        if (g.StreamProof && Flag != 0x00000011) SetWindowDisplayAffinity(Hwnd, 0x00000011);
        else if (!g.StreamProof && Flag != 0x00000000) SetWindowDisplayAffinity(Hwnd, 0x00000000);

        LONG TmpLong = GetWindowLong(Hwnd, GWL_EXSTYLE);
        if (g.ShowMenu && MenuStyle != TmpLong) {
            SetWindowLong(Hwnd, GWL_EXSTYLE, MenuStyle);
            SetWindowPos(Hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        }
        else if (!g.ShowMenu && ESPStyle != TmpLong) {
            SetWindowLong(Hwnd, GWL_EXSTYLE, ESPStyle);
            SetWindowPos(Hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED | SWP_NOACTIVATE);
        }

        static bool menu_key_state = false;
        bool isComboPressed = (IsKeyDown(VK_TAB) && (IsKeyDown(VK_XBUTTON1) || IsKeyDown(VK_XBUTTON2))) || (g.MenuKey != 0 && IsKeyDown(g.MenuKey));
        if (isComboPressed && !menu_key_state) { 
            g.ShowMenu = !g.ShowMenu; 
            menu_key_state = true; 
        }
        else if (!isComboPressed && menu_key_state) { 
            menu_key_state = false; 
        }

        RECT TmpRect{}; POINT TmpPoint{};
        if (g.GameHwnd && GetClientRect(g.GameHwnd, &TmpRect)) {
            ClientToScreen(g.GameHwnd, &TmpPoint);
        }

        int targetX = TmpPoint.x;
        int targetY = TmpPoint.y;
        int targetW = TmpRect.right - TmpRect.left;
        int targetH = TmpRect.bottom - TmpRect.top;

        int screenW = GetSystemMetrics(SM_CXSCREEN);
        int screenH = GetSystemMetrics(SM_CYSCREEN);

        if (targetW <= 0 || targetH <= 0 || targetX < -5000 || targetY < -5000) {
            targetX = 0;
            targetY = 0;
            targetW = screenW;
            targetH = screenH;
        }

        g.GamePoint.x = targetX;
        g.GamePoint.y = targetY;
        g.GameRect.right = targetW;
        g.GameRect.bottom = targetH;

        SetWindowPos(Hwnd, HWND_TOPMOST, targetX, targetY, targetW, targetH, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        Sleep(2);
    }
}

void CleanupRenderTarget() { if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = NULL; } }
void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = NULL; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = NULL; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = NULL; }
}
void CreateRenderTarget()
{
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, NULL, &g_mainRenderTargetView);
    pBackBuffer->Release();
}
bool CreateDeviceD3D(HWND hWnd)
{
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };

    if (D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext) != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;

    switch (msg)
    {
    case WM_SIZE:
        if (g_pd3dDevice != NULL && wParam != SIZE_MINIMIZED)
        {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}