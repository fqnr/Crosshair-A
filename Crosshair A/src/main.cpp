#include "app.h"
#include "imgui/imgui.h"
#include "imgui/imgui_impl_dx11.h"
#include "imgui/imgui_impl_win32.h"

#include <dwmapi.h>
#include <windowsx.h>

#include <algorithm>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

static ID3D11Device* g_dev;
static ID3D11DeviceContext* g_ctx;
static IDXGISwapChain* g_swap;
static ID3D11RenderTargetView* g_rtv;
static App g_app;
static bool g_ready = false;
static bool g_inFrame = false;

template <class T>
static void release(T*& p) {
    if (p) p->Release();
    p = nullptr;
}

void Texture::upload(const uint32_t* rgba, int size) {
    if (!tex) {
        D3D11_TEXTURE2D_DESC d{};
        d.Width = d.Height = size;
        d.MipLevels = d.ArraySize = 1;
        d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        d.SampleDesc.Count = 1;
        d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(g_dev->CreateTexture2D(&d, nullptr, &tex))) return;
        g_dev->CreateShaderResourceView(tex, nullptr, &srv);
    }
    g_ctx->UpdateSubresource(tex, 0, nullptr, rgba, size * 4, 0);
}

void Texture::release() {
    ::release(srv);
    ::release(tex);
}

static void createTarget() {
    ID3D11Texture2D* back = nullptr;
    if (FAILED(g_swap->GetBuffer(0, IID_PPV_ARGS(&back)))) return;
    g_dev->CreateRenderTargetView(back, nullptr, &g_rtv);
    back->Release();
}

static bool createDevice(HWND hwnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    const D3D_FEATURE_LEVEL want[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    for (D3D_DRIVER_TYPE type : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP}) {
        if (SUCCEEDED(D3D11CreateDeviceAndSwapChain(nullptr, type, nullptr, 0, want, 2, D3D11_SDK_VERSION, &sd,
                                                    &g_swap, &g_dev, nullptr, &g_ctx))) {
            createTarget();
            return true;
        }
    }
    return false;
}

static void frame() {
    if (!g_ready || g_inFrame || IsIconic(g_app.hwnd)) return;
    g_inFrame = true;

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    drawEditor(g_app);
    ImGui::Render();

    const float clear[4] = {0, 0, 0, 1};
    g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
    g_ctx->ClearRenderTargetView(g_rtv, clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    // Verdeckte Fenster warten nicht auf VSync, sonst würde die Schleife durchdrehen
    if (g_swap->Present(1, 0) == DXGI_STATUS_OCCLUDED) Sleep(30);
    g_inFrame = false;
}

static void captureHotkey(WPARAM vk) {
    if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || vk == VK_LWIN || vk == VK_RWIN) return;
    g_app.capturingHotkey = false;
    if (vk != VK_ESCAPE) {
        g_app.settings.hotkey = (int)vk;
        g_app.settings.hotkeyMods = (GetKeyState(VK_CONTROL) < 0 ? MOD_CONTROL : 0) |
                                    (GetKeyState(VK_MENU) < 0 ? MOD_ALT : 0) |
                                    (GetKeyState(VK_SHIFT) < 0 ? MOD_SHIFT : 0);
        g_app.saveSettings();
    }
    g_app.bindHotkey();
}

static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (g_ready && g_app.capturingHotkey && (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN)) {
        captureHotkey(wp);
        return 0;
    }
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp)) return 1;

    switch (msg) {
    case WM_SIZE:
        if (g_swap && wp != SIZE_MINIMIZED) {
            release(g_rtv);
            g_swap->ResizeBuffers(0, LOWORD(lp), HIWORD(lp), DXGI_FORMAT_UNKNOWN, 0);
            createTarget();
            frame();
        }
        return 0;
    case WM_NCCALCSIZE:
        if (!wp) break;
        if (IsZoomed(hwnd)) {
            // Maximierte Fenster ragen um die Rahmenbreite über den Bildschirm hinaus
            const UINT dpi = GetDpiForWindow(hwnd);
            const int pad = GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
            InflateRect((RECT*)lp, -GetSystemMetricsForDpi(SM_CXFRAME, dpi) - pad,
                        -GetSystemMetricsForDpi(SM_CYFRAME, dpi) - pad);
        }
        return 0;
    case WM_NCHITTEST: {
        POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        RECT r;
        ScreenToClient(hwnd, &p);
        GetClientRect(hwnd, &r);
        const float s = GetDpiForWindow(hwnd) / 96.0f;
        if (p.y >= 0 && p.y < kCaptionHeight * s && p.x >= r.right - kCaptionButtons * s) return HTCLIENT;
        if (!IsZoomed(hwnd)) {
            const int e = (int)(6 * s);
            const bool left = p.x < e, right = p.x >= r.right - e, up = p.y < e, down = p.y >= r.bottom - e;
            if (up) return left ? HTTOPLEFT : right ? HTTOPRIGHT : HTTOP;
            if (down) return left ? HTBOTTOMLEFT : right ? HTBOTTOMRIGHT : HTBOTTOM;
            if (left) return HTLEFT;
            if (right) return HTRIGHT;
        }
        return p.y < kTitleBar * s ? HTCAPTION : HTCLIENT;
    }
    case WM_SETTINGCHANGE:
        if (g_ready && lp && !lstrcmpiW((const wchar_t*)lp, L"ImmersiveColorSet"))
            applyStyle(GetDpiForWindow(hwnd) / 96.0f);
        break;
    case WM_GETMINMAXINFO: {
        const float s = GetDpiForWindow(hwnd) / 96.0f;
        ((MINMAXINFO*)lp)->ptMinTrackSize = {(LONG)(980 * s), (LONG)(560 * s)};
        return 0;
    }
    case WM_DPICHANGED: {
        const RECT& r = *(RECT*)lp;
        if (g_ready) applyStyle(LOWORD(wp) / 96.0f);
        SetWindowPos(hwnd, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_DISPLAYCHANGE:
        if (g_ready) {
            g_app.refreshMonitors();
            g_app.placeOverlay();
        }
        break;
    case WM_HOTKEY:
        g_app.settings.visible = !g_app.settings.visible;
        g_app.saveSettings();
        return 0;
    case WM_KILLFOCUS:
        if (g_ready && g_app.capturingHotkey) {
            g_app.capturingHotkey = false;
            g_app.bindHotkey();
        }
        break;
    case WM_SYSCOMMAND:
        if ((wp & 0xFFF0) == SC_KEYMENU) return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void updateOverlay() {
    const Settings& s = g_app.settings;
    const bool aiming = s.hideOnAim && (GetAsyncKeyState(VK_RBUTTON) & 0x8000) &&
                        GetForegroundWindow() != g_app.hwnd;
    g_app.overlay.show(s.visible && !aiming);

    static ULONGLONG last = 0;
    if (GetTickCount64() - last > 1000) {
        last = GetTickCount64();
        g_app.overlay.stayOnTop();
    }
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    // Zweiter Start holt nur das vorhandene Fenster nach vorne
    HANDLE mutex = CreateMutexW(nullptr, TRUE, L"CrosshairEditorRunning");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND other = FindWindowW(L"CrosshairEditor", nullptr)) {
            if (IsIconic(other)) ShowWindow(other, SW_RESTORE);
            SetForegroundWindow(other);
        }
        return 0;
    }

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    wchar_t path[MAX_PATH * 4];
    GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    g_app.dir = std::filesystem::path(path).parent_path();

    WNDCLASSEXW wc{sizeof wc};
    wc.style = CS_CLASSDC;
    wc.lpfnWndProc = wndProc;
    wc.hInstance = inst;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"CrosshairEditor";
    RegisterClassExW(&wc);

    const float scale = GetDpiForSystem() / 96.0f;
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"Crosshair A", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                              (int)(1100 * scale), (int)(760 * scale), nullptr, nullptr, inst, nullptr);
    g_app.hwnd = hwnd;

    // Schatten und runde Ecken behalten, obwohl die Titelleiste selbst gezeichnet wird
    const MARGINS margins{0, 0, 0, 1};
    DwmExtendFrameIntoClientArea(hwnd, &margins);
    const int round = 2;
    DwmSetWindowAttribute(hwnd, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &round, sizeof round);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);

    if (!createDevice(hwnd) || !g_app.overlay.create(inst)) {
        MessageBoxW(hwnd, L"Direct3D 11 konnte nicht gestartet werden.", L"Crosshair", MB_ICONERROR);
        return 1;
    }

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    loadFonts();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_dev, g_ctx);
    applyStyle(GetDpiForWindow(hwnd) / 96.0f);

    g_app.refreshMonitors();
    g_app.load();
    g_app.refreshImage();
    g_app.bindHotkey();
    g_ready = true;

    ShowWindow(hwnd, SW_SHOWDEFAULT);

    for (bool run = true; run;) {
        // Im Hintergrund kaum Last erzeugen, damit das Spiel nichts davon merkt
        const bool focused = GetForegroundWindow() == hwnd;
        if (!focused) {
            const DWORD wait = g_app.settings.hideOnAim ? 8 : 100;
            MsgWaitForMultipleObjectsEx(0, nullptr, wait, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        } else if (IsIconic(hwnd)) {
            Sleep(10);
        }
        for (MSG msg; PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE);) {
            if (msg.message == WM_QUIT) run = false;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!run) break;

        updateOverlay();
        static ULONGLONG lastFrame = 0;
        if (focused || GetTickCount64() - lastFrame >= 100) {
            lastFrame = GetTickCount64();
            frame();
        }
    }

    g_ready = false;
    if (g_app.needsCommit) g_app.commit();
    g_app.saveSettings();
    g_app.overlay.destroy();
    for (Profile& p : g_app.profiles) p.thumb.release();
    g_app.preview.release();
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    release(g_rtv);
    release(g_swap);
    release(g_ctx);
    release(g_dev);
    CloseHandle(mutex);
    return 0;
}
