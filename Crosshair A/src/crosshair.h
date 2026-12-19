#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

// Kantenlänge des gerenderten Bildes. Die Mitte liegt auf der Grenze
// zwischen Pixel 191 und 192, genau wie bei einem Bildschirm mit gerader Breite.
constexpr int kCanvas = 384;
constexpr int kGrid = 31;      // Pixelraster im Zeichenmodus (ungerade = echter Mittelpunkt)
constexpr int kThumb = 40;

struct Lines {
    bool on = false;
    int length = 6;
    int thickness = 2;
    int gap = 4;
};

struct Crosshair {
    int mode = 0;                                   // 0 = Formen, 1 = gezeichnet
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
    std::vector<uint32_t> pixels = std::vector<uint32_t>(kGrid * kGrid, 0);   // 0xAABBGGRR
};

// Alle Bilder: kCanvas * kCanvas, Format 0xAABBGGRR, Alpha nicht vormultipliziert.
void renderCrosshair(const Crosshair& c, std::vector<uint32_t>& out);

bool saveCrosshair(const Crosshair& c, const std::filesystem::path& file);
bool loadCrosshair(Crosshair& c, const std::filesystem::path& file);

uint32_t packColor(const float c[4]);

std::string toUtf8(const std::wstring& s);
std::wstring toWide(const std::string& s);
