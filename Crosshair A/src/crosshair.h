#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

constexpr int kCanvas = 384;
constexpr int kGrid = 31;
constexpr int kThumb = 40;

struct Lines {
    bool on = false;
    int length = 6;
    int thickness = 2;
    int gap = 4;
};

struct Crosshair {
    int mode = 0;
    float color[4] = {0.0f, 1.0f, 0.25f, 1.0f};

    Lines inner{true, 6, 2, 4};
    Lines outer{false, 4, 2, 16};
    bool armTop = true, armRight = true, armBottom = true, armLeft = true;

    bool dot = false;
    int dotSize = 2;
    bool dotRound = false;
    bool dotOwnColor = false;
    float dotColor[4] = {1.0f, 0.15f, 0.15f, 1.0f};

    bool circle = false;
    int radius = 14;
    int circleThickness = 2;

    bool outline = true;
    int outlineSize = 1;
    float outlineColor[4] = {0.0f, 0.0f, 0.0f, 0.8f};

    int rotation = 0;
    int offsetX = 0, offsetY = 0;

    int pixelScale = 1;
    std::vector<uint32_t> pixels = std::vector<uint32_t>(kGrid * kGrid, 0);
};

void renderCrosshair(const Crosshair& c, std::vector<uint32_t>& out);

bool saveCrosshair(const Crosshair& c, const std::filesystem::path& file);
bool loadCrosshair(Crosshair& c, const std::filesystem::path& file);

uint32_t packColor(const float c[4]);

std::string toUtf8(const std::wstring& s);
std::wstring toWide(const std::string& s);
