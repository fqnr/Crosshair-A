#include "crosshair.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>

std::string toUtf8(const std::wstring& s) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string out(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), out.data(), n, nullptr, nullptr);
    return out;
}

std::wstring toWide(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring out(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), out.data(), n);
    return out;
}

static uint32_t toByte(float v) {
    return (uint32_t)(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
}

uint32_t packColor(const float c[4]) {
    return toByte(c[0]) | toByte(c[1]) << 8 | toByte(c[2]) << 16 | toByte(c[3]) << 24;
}

// --------------------------------------------------------------- Zeichnen

namespace {

struct Shape {
    enum Kind { Box, Disc, Ring } kind;
    float cx, cy;       // Mitte, relativ zur Crosshair-Mitte
    float a, b;         // Box: halbe Breite/Höhe, Disc: Radius, Ring: Radius + halbe Dicke
    const float* color;

    float distance(float x, float y) const {
        x -= cx;
        y -= cy;
        switch (kind) {
        case Box:  return std::max(std::fabs(x) - a, std::fabs(y) - b);
        case Disc: return std::sqrt(x * x + y * y) - a;
        default:   return std::fabs(std::sqrt(x * x + y * y) - a) - b;
        }
    }
};

}

static void renderPixels(const Crosshair& c, std::vector<uint32_t>& out) {
    const int s = c.pixelScale;
    const int origin = kCanvas / 2 - kGrid * s / 2;
    for (int y = 0; y < kGrid * s; y++)
        for (int x = 0; x < kGrid * s; x++)
            out[(origin + y) * kCanvas + origin + x] = c.pixels[(y / s) * kGrid + x / s];
}

void renderCrosshair(const Crosshair& c, std::vector<uint32_t>& out) {
    out.assign(kCanvas * kCanvas, 0);
    if (c.mode == 1) {
        renderPixels(c, out);
        return;
    }

    // Bei ungerader Dicke sitzt die Mitte auf einem Pixel statt dazwischen,
    // sonst wären die Kanten unscharf.
    int ref = c.inner.on ? c.inner.thickness : c.dot ? c.dotSize : c.outer.on ? c.outer.thickness : 2;
    const float half = (ref & 1) ? 0.5f : 0.0f;
    auto shift = [&](int size) { return ((size ^ ref) & 1) ? 0.5f : 0.0f; };

    std::vector<Shape> shapes;
    auto addLines = [&](const Lines& l) {
        if (!l.on) return;
        const float start = l.gap == 0 ? -half : half + l.gap;
        const float end = half + l.gap + l.length;
        const float mid = (start + end) / 2, len = (end - start) / 2;
        const float w = l.thickness / 2.0f, o = shift(l.thickness);
        if (c.armTop)    shapes.push_back({Shape::Box, o, -mid, w, len, c.color});
        if (c.armBottom) shapes.push_back({Shape::Box, o, mid, w, len, c.color});
        if (c.armLeft)   shapes.push_back({Shape::Box, -mid, o, len, w, c.color});
        if (c.armRight)  shapes.push_back({Shape::Box, mid, o, len, w, c.color});
    };

    if (c.dot) {
        const float r = c.dotSize / 2.0f, o = shift(c.dotSize);
        shapes.push_back({c.dotRound ? Shape::Disc : Shape::Box, o, o, r, r,
                          c.dotOwnColor ? c.dotColor : c.color});
    }
    addLines(c.inner);
    addLines(c.outer);
    if (c.circle)
        shapes.push_back({Shape::Ring, 0, 0, (float)c.radius, c.circleThickness / 2.0f, c.color});
    if (shapes.empty()) return;

    const float rad = c.rotation * 3.14159265f / 180.0f;
    const float cs = c.rotation ? std::cos(rad) : 1.0f;
    const float sn = c.rotation ? std::sin(rad) : 0.0f;
    const float centre = kCanvas / 2 + half;
    const float edge = c.outline ? (float)c.outlineSize : 0.0f;

    for (int py = 0; py < kCanvas; py++) {
        for (int px = 0; px < kCanvas; px++) {
            const float dx = px + 0.5f - centre, dy = py + 0.5f - centre;
            const float x = dx * cs + dy * sn, y = dy * cs - dx * sn;

            float best = 1e9f;
            const float* col = c.color;
            for (const Shape& s : shapes) {
                const float d = s.distance(x, y);
                if (d < best) {
                    best = d;
                    col = s.color;
                }
            }
            if (best > edge + 0.5f) continue;

            const float fill = std::clamp(0.5f - best, 0.0f, 1.0f);
            const float border = c.outline ? std::clamp(0.5f - (best - edge), 0.0f, 1.0f) - fill : 0.0f;
            const float af = fill * col[3], ab = border * c.outlineColor[3];
            const float alpha = af + ab;
            if (alpha <= 0.0f) continue;

            float rgba[4];
            for (int i = 0; i < 3; i++) rgba[i] = (col[i] * af + c.outlineColor[i] * ab) / alpha;
            rgba[3] = alpha;
            out[py * kCanvas + px] = packColor(rgba);
        }
    }
}

// --------------------------------------------------------------- Dateien

// Eine Liste für Laden und Speichern, damit beides nicht auseinanderläuft.
template <class C, class F>
static void visitFields(C& c, F&& f) {
    f.num("mode", c.mode, 0, 1);
    f.col("color", c.color);
    f.flag("inner", c.inner.on);
    f.num("inner_length", c.inner.length, 1, 60);
    f.num("inner_thickness", c.inner.thickness, 1, 20);
    f.num("inner_gap", c.inner.gap, 0, 60);
    f.flag("outer", c.outer.on);
    f.num("outer_length", c.outer.length, 1, 60);
    f.num("outer_thickness", c.outer.thickness, 1, 20);
    f.num("outer_gap", c.outer.gap, 0, 100);
    f.flag("arm_top", c.armTop);
    f.flag("arm_right", c.armRight);
    f.flag("arm_bottom", c.armBottom);
    f.flag("arm_left", c.armLeft);
    f.flag("dot", c.dot);
    f.num("dot_size", c.dotSize, 1, 40);
    f.flag("dot_round", c.dotRound);
    f.flag("dot_own_color", c.dotOwnColor);
    f.col("dot_color", c.dotColor);
    f.flag("circle", c.circle);
    f.num("circle_radius", c.radius, 2, 150);
    f.num("circle_thickness", c.circleThickness, 1, 20);
    f.flag("outline", c.outline);
    f.num("outline_size", c.outlineSize, 1, 6);
    f.col("outline_color", c.outlineColor);
    f.num("rotation", c.rotation, 0, 359);
    f.num("offset_x", c.offsetX, -500, 500);
    f.num("offset_y", c.offsetY, -500, 500);
    f.num("pixel_scale", c.pixelScale, 1, 8);
}

namespace {

struct Writer {
    std::ofstream& out;
    void num(const char* k, int v, int, int) { out << k << '=' << v << '\n'; }
    void flag(const char* k, bool v) { out << k << '=' << (v ? 1 : 0) << '\n'; }
    void col(const char* k, const float* v) {
        char buf[16];
        snprintf(buf, sizeof buf, "%02X%02X%02X%02X", toByte(v[0]), toByte(v[1]), toByte(v[2]), toByte(v[3]));
        out << k << '=' << buf << '\n';
    }
};

struct Reader {
    std::map<std::string, std::string>& kv;
    const std::string* get(const char* k) {
        auto it = kv.find(k);
        return it == kv.end() ? nullptr : &it->second;
    }
    void num(const char* k, int& v, int lo, int hi) {
        if (auto s = get(k)) v = std::clamp(atoi(s->c_str()), lo, hi);
    }
    void flag(const char* k, bool& v) {
        if (auto s = get(k)) v = atoi(s->c_str()) != 0;
    }
    void col(const char* k, float* v) {
        auto s = get(k);
        unsigned b[4];
        if (s && sscanf_s(s->c_str(), "%2x%2x%2x%2x", &b[0], &b[1], &b[2], &b[3]) == 4)
            for (int i = 0; i < 4; i++) v[i] = b[i] / 255.0f;
    }
};

}

bool saveCrosshair(const Crosshair& c, const std::filesystem::path& file) {
    std::ofstream out(file, std::ios::trunc);
    if (!out) return false;
    visitFields(c, Writer{out});
    for (int y = 0; y < kGrid; y++) {
        bool used = false;
        for (int x = 0; x < kGrid; x++) used |= c.pixels[y * kGrid + x] != 0;
        if (!used) continue;
        out << "row" << y << '=';
        for (int x = 0; x < kGrid; x++) {
            char buf[9];
            snprintf(buf, sizeof buf, "%08X", c.pixels[y * kGrid + x]);
            out << buf;
        }
        out << '\n';
    }
    out.close();
    return !out.fail();
}

bool loadCrosshair(Crosshair& c, const std::filesystem::path& file) {
    std::ifstream in(file);
    if (!in) return false;
    std::map<std::string, std::string> kv;
    for (std::string line; std::getline(in, line);) {
        size_t eq = line.find('=');
        if (eq != std::string::npos) kv[line.substr(0, eq)] = line.substr(eq + 1);
    }
    if (!kv.count("mode")) return false;

    visitFields(c, Reader{kv});
    for (int y = 0; y < kGrid; y++) {
        auto it = kv.find("row" + std::to_string(y));
        if (it == kv.end() || it->second.size() < kGrid * 8) continue;
        for (int x = 0; x < kGrid; x++)
            c.pixels[y * kGrid + x] = (uint32_t)strtoul(it->second.substr(x * 8, 8).c_str(), nullptr, 16);
    }
    return true;
}
