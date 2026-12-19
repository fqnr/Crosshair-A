#pragma once
#include <windows.h>

#include <cstdint>
#include <vector>

// Durchklickbares Fenster, das immer oben liegt und nur das Crosshair zeigt.
class Overlay {
public:
    bool create(HINSTANCE inst);
    void destroy();

    void setImage(const std::vector<uint32_t>& rgba);
    void moveTo(int centreX, int centreY);
    void show(bool on);
    void stayOnTop();

private:
    void present();

    HWND hwnd_ = nullptr;
    HDC dc_ = nullptr;
    HBITMAP bmp_ = nullptr;
    HGDIOBJ oldBmp_ = nullptr;
    uint32_t* bits_ = nullptr;
    POINT pos_{};
    bool visible_ = false;
};
