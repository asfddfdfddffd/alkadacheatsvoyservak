// main.cpp
#include "ImGui/imconfig.h"
#include "ImGui/imgui.h"
#include "ImGui/imgui_impl_dx11.h"
#include "ImGui/imgui_impl_win32.h"

#include "Overlay/Overlay.h"
#include "Cheat/Cheat.h"
#include "Utils/Memory/Memory.h"
#include "Utils/Cleaner/TraceCleaner.hpp"
#include "Utils/AntiDebug/AntiDebug.hpp"
#include "Utils/AntiDebug/AntiTamper.hpp"
#include "Menu/core/glow_renderer.h"
#include "Utils/Globals/Configs.hpp"
#include <thread>
#include <Windows.h>

// Объявляем configs из Configs.hpp
extern cfg::config* configs;

Cheat* five = new Cheat;
Overlay* ov = new Overlay;

#if _DEBUG
int main()
#else
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
#endif
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);

    // ── Layer 1: Process/Window/Mutex blacklist watcher (every 1.5s) ──
    AntiDebug::StartWatcher(1500);

    // ── Layer 2: 13-check anti-tamper/anti-crack engine (every 1.2s) ─
    AntiTamper::Start(1200);

    // Initial log trace wipe on program startup
    Cleaner::CleanAllTraces();

#if _DEBUG
    AllocConsole();
    FILE* f;
    freopen_s(&f, "CONOUT$", "w", stdout);
    freopen_s(&f, "CONOUT$", "w", stderr);
    freopen_s(&f, "CONIN$", "r", stdin);
#endif

    g.InLoaderMode = true;

    if (!ov->CreateOverlay())
        return 2;

    g.Run = true;

    // Автоматическая загрузка первого конфига
    auto configs_list = configs->list();
    if (!configs_list.empty()) {
        configs->loadcfg(configs_list[0].c_str());
#if _DEBUG
        printf("[Cheat] Loaded config: %s\n", configs_list[0].c_str());
#endif
    }

    // OBS Bypass по дефолту всегда включен при запуске
    g.StreamProof = true;

    std::thread([] { ov->OverlayManager(); }).detach();

    ov->OverlayLoop();
    ov->DestroyOverlay();

    // Final log trace wipe on program exit
    Cleaner::CleanAllTraces();

    // Stop both protection systems
    AntiDebug::StopWatcher();
    AntiTamper::Stop();

    delete five;
    delete ov;
    return 0;
}

void Overlay::OverlayLoop()
{
    while (g.Run)
    {
        MSG msg;
        while (PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        ImGuiIO& io = ImGui::GetIO();
        io.MouseDrawCursor = (g.InLoaderMode && g.ShowLoader) || (!g.InLoaderMode && g.ShowMenu);

        POINT curPt;
        if (GetCursorPos(&curPt)) {
            io.MousePos = ImVec2((float)curPt.x, (float)curPt.y);
        }

        if (g.InLoaderMode)
        {
            if (g.ShowLoader)
                five->RenderLoaderUI();
        }
        else if (IsGameActive())
        {
            five->RenderInfo();
            if (g.ShowMenu)
                five->RenderMenu();
            if (g.ESP)
                five->RenderESP();
        }

        ImGui::Render();
        const float clear_color_with_alpha[4] = { 0.f, 0.f, 0.f, 0.f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, NULL);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color_with_alpha);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_pSwapChain->Present(1, 0);
    }
}