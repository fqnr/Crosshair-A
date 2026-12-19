#include "overlay.h"

#include "crosshair.h"

bool Overlay::create(HINSTANCE inst) {
    WNDCLASSW wc{};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = inst;
    wc.lpszClassName = L"CrosshairOverlay";
    RegisterClassW(&wc);

    hwnd_ = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        wc.lpszClassName, L"", WS_POPUP, 0, 0, kCanvas, kCanvas, nullptr, nullptr, inst, nullptr);
    if (!hwnd_) return false;

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = kCanvas;
    bi.bmiHeader.biHeight = -kCanvas;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    dc_ = CreateCompatibleDC(nullptr);
    bmp_ = CreateDIBSection(dc_, &bi, DIB_RGB_COLORS, (void**)&bits_, nullptr, 0);
    if (!bmp_) return false;
    oldBmp_ = SelectObject(dc_, bmp_);
    return true;
}

void Overlay::destroy() {
    if (hwnd_) DestroyWindow(hwnd_);
    if (oldBmp_) SelectObject(dc_, oldBmp_);
    if (bmp_) DeleteObject(bmp_);
    if (dc_) DeleteDC(dc_);
    hwnd_ = nullptr;
    oldBmp_ = nullptr;
    bmp_ = nullptr;
    dc_ = nullptr;
}

void Overlay::setImage(const std::vector<uint32_t>& rgba) {
    // UpdateLayeredWindow erwartet BGRA mit vormultipliziertem Alpha.
    for (int i = 0; i < kCanvas * kCanvas; i++) {
        const uint32_t p = rgba[i], a = p >> 24;
        const uint32_t r = ((p & 255) * a + 127) / 255;
        const uint32_t g = ((p >> 8 & 255) * a + 127) / 255;
        const uint32_t b = ((p >> 16 & 255) * a + 127) / 255;
        bits_[i] = a << 24 | r << 16 | g << 8 | b;
    }
    present();
}

void Overlay::moveTo(int centreX, int centreY) {
    pos_ = {centreX - kCanvas / 2, centreY - kCanvas / 2};
    present();
}

void Overlay::present() {
    SIZE size{kCanvas, kCanvas};
    POINT src{};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(hwnd_, nullptr, &pos_, &size, dc_, &src, 0, &blend, ULW_ALPHA);
}

void Overlay::show(bool on) {
    if (on == visible_) return;
    visible_ = on;
    ShowWindow(hwnd_, on ? SW_SHOWNOACTIVATE : SW_HIDE);
    if (on) stayOnTop();
}

void Overlay::stayOnTop() {
    // Manche Spiele setzen sich selbst auf "immer oben", daher regelmäßig auffrischen.
    if (visible_)
        SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}
