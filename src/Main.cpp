#include "Renderer.h"

#include <windowsx.h>
#include <shellapi.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string_view>

namespace
{
    Scene scene;
    bool warp = false;
    bool capture = false;

    void UpdateTitle(HWND window)
    {
        constexpr const wchar_t* names[] = { L"", L"頂点色", L"テクスチャ", L"照明" };
        const auto title = std::format(L"DirectX 12  |  {}  ·  {}{}{}{}    [1–3] 表示  [T] 形状  [W] 辺  [Space] 回転  [ドラッグ] 光源",
            scene.triangle ? L"三角形" : L"三葉結び", names[scene.mode],
            scene.showEdges ? L" + 辺" : L"", scene.paused ? L"  (停止中)" : L"",
            warp ? L"  (WARP)" : L"");
        SetWindowTextW(window, title.c_str());
    }

    void MoveLight(HWND window, LPARAM point)
    {
        RECT area{};
        GetClientRect(window, &area);
        if (area.right > 0 && area.bottom > 0)
        {
            const float x = float(GET_X_LPARAM(point)) / area.right;
            const float y = float(GET_Y_LPARAM(point)) / area.bottom;
            scene.light = { 12 * (std::clamp(x, 0.f, 1.f) - 0.5f),
                            12 * (0.5f - std::clamp(y, 0.f, 1.f)) };
        }
    }

    LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM key, LPARAM param)
    {
        switch (message)
        {
        case WM_KEYDOWN:
            if (param & (1LL << 30)) // Ignore key repeats.
                return 0;
            switch (key)
            {
            case '1': case '2': case '3': scene.mode = static_cast<uint32_t>(key - '0'); break;
            case 'T': scene.triangle = !scene.triangle; break;
            case 'W': scene.showEdges = !scene.showEdges; break;
            case VK_SPACE: scene.paused = !scene.paused; break;
            case 'R': scene = Scene{}; break;
            case VK_ESCAPE: PostQuitMessage(0); return 0;
            default: return DefWindowProcW(window, message, key, param);
            }
            UpdateTitle(window);
            return 0;
        case WM_LBUTTONDOWN:
            SetCapture(window);
            MoveLight(window, param);
            return 0;
        case WM_MOUSEMOVE:
            if (GetCapture() == window)
                MoveLight(window, param);
            return 0;
        case WM_LBUTTONUP:
            ReleaseCapture();
            return 0;
        case WM_CLOSE:
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(window, message, key, param);
    }

    void CaptureExamples(Renderer& renderer)
    {
        std::filesystem::create_directories(L"captures");
        renderer.Draw(scene, L"captures/knot.png");
        scene.showEdges = true;
        renderer.Draw(scene, L"captures/edges.png");
        renderer.Resize(544, 480);
        scene.showEdges = false;
        scene.triangle = true;
        scene.mode = 1;
        renderer.Draw(scene, L"captures/color.png");
        scene.mode = 2;
        renderer.Draw(scene, L"captures/texture.png");
        scene.mode = 3;
        renderer.Draw(scene, L"captures/lighting.png");
    }

    void Run(HWND window, int show)
    {
        RECT area{};
        GetClientRect(window, &area);
        Renderer renderer(window, area.right, area.bottom, warp);
        if (capture)
        {
            CaptureExamples(renderer);
            return;
        }

        warp = renderer.UsesWarp();
        UpdateTitle(window);
        ShowWindow(window, show);
        using Clock = std::chrono::steady_clock;
        auto previous = Clock::now();
        while (true)
        {
            MSG message{};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
            {
                if (message.message == WM_QUIT)
                    return;
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }

            GetClientRect(window, &area);
            const bool visible = !IsIconic(window) && area.right > 0 && area.bottom > 0;
            const bool animate = visible && !scene.paused && !scene.triangle;
            const auto now = Clock::now();
            if (animate)
                scene.time += std::min(0.1f, std::chrono::duration<float>(now - previous).count());
            previous = now;
            if (visible)
            {
                renderer.Resize(area.right, area.bottom);
                renderer.Draw(scene);
            }
            if (!animate)
            {
                WaitMessage();
                previous = Clock::now();
            }
        }
    }
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show)
{
    int argc = 0;
    auto args = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; i < argc; ++i)
    {
        const std::wstring_view option(args[i]);
        if (option == L"--capture") capture = true;
        if (option == L"--warp") warp = true;
    }
    LocalFree(args);

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    int exitCode = 0;
    try
    {
        Check(com);
        WNDCLASSW wc{};
        wc.hInstance = instance;
        wc.lpfnWndProc = WindowProc;
        wc.lpszClassName = L"PixelShaderWindow";
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        if (!RegisterClassW(&wc))
            Check(HRESULT_FROM_WIN32(GetLastError()));

        RECT rect{ 0, 0, 1120, 760 };
        AdjustWindowRectExForDpi(&rect, WS_OVERLAPPEDWINDOW, FALSE, 0, GetDpiForSystem());
        HWND window = CreateWindowW(wc.lpszClassName, L"DirectX 12", WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
            nullptr, nullptr, instance, nullptr);
        if (!window)
            Check(HRESULT_FROM_WIN32(GetLastError()));
        Run(window, show);
        DestroyWindow(window);
    }
    catch (const std::exception& error)
    {
        OutputDebugStringA(error.what());
        if (capture)
            std::fprintf(stderr, "%s\n", error.what());
        else
            MessageBoxA(nullptr, error.what(), "PixelShader", MB_ICONERROR);
        exitCode = 1;
    }
    if (SUCCEEDED(com))
        CoUninitialize();
    return exitCode;
}
