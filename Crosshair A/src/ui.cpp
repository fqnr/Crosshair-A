#include "app.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

// --------------------------------------------------------------- Farben und Stil

struct Palette {
    ImU32 window, sidebar, card, line, text, secondary, control, controlHover, track, pill, off, accent;
};

static const Palette kLightPalette = {
    IM_COL32(245, 245, 247, 255), IM_COL32(232, 232, 237, 255), IM_COL32(255, 255, 255, 255),
    IM_COL32(0, 0, 0, 22),        IM_COL32(29, 29, 31, 255),    IM_COL32(110, 110, 115, 255),
    IM_COL32(236, 236, 239, 255), IM_COL32(226, 226, 230, 255), IM_COL32(227, 227, 231, 255),
    IM_COL32(255, 255, 255, 255), IM_COL32(214, 214, 219, 255), IM_COL32(0, 122, 255, 255)};

static const Palette kDarkPalette = {
    IM_COL32(30, 30, 32, 255),    IM_COL32(41, 41, 44, 255),    IM_COL32(43, 43, 46, 255),
    IM_COL32(255, 255, 255, 20),  IM_COL32(245, 245, 247, 255), IM_COL32(152, 152, 157, 255),
    IM_COL32(60, 60, 64, 255),    IM_COL32(72, 72, 76, 255),    IM_COL32(56, 56, 60, 255),
    IM_COL32(99, 99, 102, 255),   IM_COL32(78, 78, 82, 255),    IM_COL32(10, 132, 255, 255)};

static const ImU32 kWhite = IM_COL32(255, 255, 255, 255);
static const ImU32 kRed = IM_COL32(255, 59, 48, 255);

static const ImU32 kBackgrounds[] = {
    IM_COL32(44, 44, 46, 255),  IM_COL32(229, 229, 234, 255), IM_COL32(190, 163, 120, 255),
    IM_COL32(88, 117, 66, 255), IM_COL32(125, 165, 200, 255),
};
static const char* kBackgroundNames[] = {"Dunkel", "Hell", "Sand", "Gras", "Himmel"};

static float S = 1.0f;  // DPI-Faktor
static Palette P = kLightPalette;
static ImFont* s_bold = nullptr;

static const float kSidebar = 212, kPanel = 336, kRow = 36, kPad = 12;

void loadFonts() {
    wchar_t win[MAX_PATH];
    GetWindowsDirectoryW(win, MAX_PATH);
    auto add = [&](const wchar_t* file) -> ImFont* {
        const std::filesystem::path p = std::filesystem::path(win) / L"Fonts" / file;
        std::error_code ec;
        if (!std::filesystem::exists(p, ec)) return nullptr;
        return ImGui::GetIO().Fonts->AddFontFromFileTTF(toUtf8(p.wstring()).c_str());
    };
    add(L"segoeui.ttf");
    s_bold = add(L"seguisb.ttf");
}

void applyStyle(float scale) {
    DWORD light = 1, size = sizeof light;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
    P = light ? kLightPalette : kDarkPalette;
    S = scale;

    ImGuiStyle& st = ImGui::GetStyle();
    st = ImGuiStyle();
    st.WindowPadding = {kPad, kPad};
    st.FramePadding = {10, 4};
    st.ItemSpacing = {8, 8};
    st.ItemInnerSpacing = {6, 4};
    st.FrameRounding = 6;
    st.ChildRounding = 10;
    st.PopupRounding = 10;
    st.WindowRounding = 12;
    st.WindowBorderSize = 0;
    st.ChildBorderSize = 0;
    st.PopupBorderSize = 1;
    st.FrameBorderSize = 0;
    st.ScrollbarSize = 8;
    st.ScrollbarRounding = 4;
    st.ScaleAllSizes(scale);
    st.FontSizeBase = 16.0f;
    st.FontScaleDpi = scale;

    auto v = [](ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); };
    const ImVec4 none(0, 0, 0, 0);
    ImVec4* c = st.Colors;
    c[ImGuiCol_Text] = v(P.text);
    c[ImGuiCol_TextDisabled] = v(P.secondary);
    c[ImGuiCol_WindowBg] = v(P.window);
    c[ImGuiCol_ChildBg] = none;
    c[ImGuiCol_PopupBg] = v(P.card);
    c[ImGuiCol_Border] = v(P.line);
    c[ImGuiCol_FrameBg] = c[ImGuiCol_Button] = v(P.control);
    c[ImGuiCol_FrameBgHovered] = c[ImGuiCol_ButtonHovered] = v(P.controlHover);
    c[ImGuiCol_FrameBgActive] = c[ImGuiCol_ButtonActive] = v(P.track);
    c[ImGuiCol_ScrollbarBg] = none;
    c[ImGuiCol_ScrollbarGrab] = v(P.off);
    c[ImGuiCol_ScrollbarGrabHovered] = c[ImGuiCol_ScrollbarGrabActive] = v(P.secondary);
    c[ImGuiCol_Header] = v(P.control);
    c[ImGuiCol_HeaderHovered] = c[ImGuiCol_HeaderActive] = v(P.controlHover);
    c[ImGuiCol_NavCursor] = none;
    c[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, 0.3f);
    ImVec4 sel = v(P.accent);
    sel.w = 0.35f;
    c[ImGuiCol_TextSelectedBg] = sel;
}

// --------------------------------------------------------------- Bausteine

static ImDrawList* dl() { return ImGui::GetWindowDrawList(); }

static ImU32 rgb(const float* c) { return ImGui::ColorConvertFloat4ToU32({c[0], c[1], c[2], 1}); }

static void shadowedPill(ImVec2 a, ImVec2 b, float r, ImU32 col) {
    dl()->AddRectFilled({a.x - 0.5f * S, a.y}, {b.x + 0.5f * S, b.y + 1.5f * S}, IM_COL32(0, 0, 0, 22), r + 1);
    dl()->AddRectFilled({a.x, a.y}, {b.x, b.y + 0.5f * S}, IM_COL32(0, 0, 0, 30), r);
    dl()->AddRectFilled(a, b, col, r);
}

static void textCentred(ImVec2 a, ImVec2 b, const char* s, ImU32 col) {
    const ImVec2 t = ImGui::CalcTextSize(s, nullptr, true);
    dl()->AddText({std::floor((a.x + b.x - t.x) / 2), std::floor((a.y + b.y - t.y) / 2)}, col, s,
                  ImGui::FindRenderedTextEnd(s));
}

// Weicher Übergang von 0 nach 1, pro Element gemerkt
static float animate(ImGuiID id, bool on) {
    float* t = ImGui::GetStateStorage()->GetFloatRef(id, on ? 1.0f : 0.0f);
    const float step = ImGui::GetIO().DeltaTime / 0.15f;
    *t = std::clamp(*t + (on ? step : -step), 0.0f, 1.0f);
    return *t * *t * (3 - 2 * *t);
}

static bool button(const char* label, float width, ImU32 bg = 0, ImU32 fg = 0) {
    const bool clicked = ImGui::InvisibleButton(label, {width, 28 * S});
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    const bool hover = ImGui::IsItemHovered();
    dl()->AddRectFilled(a, b, bg ? bg : hover ? P.controlHover : P.control, 7 * S);
    if (!bg) dl()->AddRect(a, b, P.line, 7 * S);
    if (ImGui::IsItemActive() || (bg && hover)) dl()->AddRectFilled(a, b, IM_COL32(0, 0, 0, 24), 7 * S);
    textCentred(a, b, label, fg ? fg : P.text);
    return clicked;
}

static bool segmented(const char* id, const char* const* labels, int count, int* sel, float width) {
    bool changed = false;
    const float h = 28 * S, w = width / count, m = 2 * S;
    const ImVec2 o = ImGui::GetCursorScreenPos();
    ImGui::PushID(id);
    dl()->AddRectFilled(o, {o.x + width, o.y + h}, P.track, 8 * S);

    float* pos = ImGui::GetStateStorage()->GetFloatRef(ImGui::GetID("pos"), (float)*sel);
    *pos += ((float)*sel - *pos) * std::min(1.0f, ImGui::GetIO().DeltaTime * 18);
    const float x = o.x + *pos * w;
    shadowedPill({x + m, o.y + m}, {x + w - m, o.y + h - m}, 6 * S, P.pill);

    for (int i = 0; i < count; i++) {
        ImGui::PushID(i);
        ImGui::SetCursorScreenPos({o.x + i * w, o.y});
        if (ImGui::InvisibleButton("##seg", {w, h}) && *sel != i) {
            *sel = i;
            changed = true;
        }
        textCentred({o.x + i * w, o.y}, {o.x + (i + 1) * w, o.y + h}, labels[i], P.text);
        ImGui::PopID();
    }
    ImGui::PopID();
    return changed;
}

// --------------------------------------------------------------- Karten mit Zeilen

static bool s_firstRow;
static ImVec2 s_row;

static void beginCard(const char* title, const char* id) {
    if (title) {
        ImGui::Dummy({0, 2 * S});
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4 * S);
        ImGui::PushFont(s_bold, 0);
        ImGui::TextUnformatted(title);
        ImGui::PopFont();
    }
    ImGui::PushStyleColor(ImGuiCol_ChildBg, P.card);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {kPad * S, 2 * S});
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1);
    ImGui::BeginChild(id, {0, 0}, ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {6 * S, 0});
    s_firstRow = true;
}

static void endCard() {
    ImGui::PopStyleVar();
    ImGui::EndChild();
}

// Beschriftung links, der Cursor steht danach rechtsbündig für ein Element der Größe (w, h)
static void beginRow(const char* label, float w, float h) {
    s_row = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x, rowH = kRow * S;
    if (!s_firstRow) dl()->AddRectFilled(s_row, {s_row.x + width, s_row.y + 1}, P.line);
    s_firstRow = false;
    dl()->AddText({s_row.x, std::floor(s_row.y + (rowH - ImGui::GetFontSize()) / 2)}, P.text, label);
    ImGui::SetCursorScreenPos({s_row.x + width - w, std::floor(s_row.y + (rowH - h) / 2)});
}

static void endRow() {
    ImGui::SetCursorScreenPos({s_row.x, s_row.y + kRow * S});
    ImGui::Dummy({0, 0});
}

static bool toggleRow(const char* label, bool* v) {
    const float w = 38 * S, h = 22 * S;
    beginRow(label, w, h);
    ImGui::PushID(v);
    const bool clicked = ImGui::InvisibleButton("##t", {w, h});
    if (clicked) *v = !*v;
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    const float t = animate(ImGui::GetItemID(), *v);
    const ImVec4 off = ImGui::ColorConvertU32ToFloat4(P.off), on = ImGui::ColorConvertU32ToFloat4(P.accent);
    dl()->AddRectFilled(a, b, ImGui::ColorConvertFloat4ToU32(ImLerp(off, on, t)), h / 2);
    const float r = h / 2 - 2 * S, x = ImLerp(a.x + h / 2, b.x - h / 2, t), y = (a.y + b.y) / 2;
    shadowedPill({x - r, y - r}, {x + r, y + r}, r, kWhite);
    ImGui::PopID();
    endRow();
    return clicked;
}

static bool sliderRow(const char* label, int* v, int lo, int hi, const char* fmt = "%d", const void* id = nullptr) {
    const float width = ImGui::GetContentRegionAvail().x;
    const float field = 52 * S, gap = 10 * S, h = 22 * S, w = width - 92 * S - field - gap;
    bool changed = false;
    beginRow(label, w + gap + field, h);
    ImGui::PushID(id ? id : v);

    ImGui::InvisibleButton("##s", {w, h});
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    const float r = 8 * S, x0 = a.x + r, x1 = b.x - r, y = (a.y + b.y) / 2;
    if (ImGui::IsItemActive()) {
        const float t = std::clamp((ImGui::GetIO().MousePos.x - x0) / (x1 - x0), 0.0f, 1.0f);
        const int n = lo + (int)std::lround(t * (hi - lo));
        changed = n != *v;
        *v = n;
    }
    const float x = x0 + (x1 - x0) * (*v - lo) / (float)(hi - lo);
    dl()->AddRectFilled({a.x, y - 2 * S}, {b.x, y + 2 * S}, P.off, 2 * S);
    // Geht der Bereich durch null, beginnt der blaue Balken in der Mitte
    const float from = lo < 0 ? x0 + (x1 - x0) * -lo / (float)(hi - lo) : a.x;
    dl()->AddRectFilled({std::min(from, x), y - 2 * S}, {std::max(from, x), y + 2 * S}, P.accent, 2 * S);
    shadowedPill({x - r, y - r}, {x + r, y + r}, r, kWhite);

    ImGui::SameLine(0, gap);
    ImGui::SetNextItemWidth(field);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {4 * S, std::floor((h - ImGui::GetFontSize()) / 2)});
    changed |= ImGui::DragInt("##v", v, 0.2f, lo, hi, fmt, ImGuiSliderFlags_AlwaysClamp);
    ImGui::PopStyleVar();
    ImGui::SetItemTooltip("Doppelklick: Wert eintippen");
    ImGui::PopID();
    endRow();
    return changed;
}

static bool colorRows(const char* label, float* col) {
    static const float swatches[][3] = {
        {0, 1, 0.25f}, {1, 1, 1}, {1, 0.9f, 0.1f}, {1, 0.2f, 0.2f}, {0.1f, 0.95f, 1}, {0, 0, 0},
    };
    const int n = IM_ARRAYSIZE(swatches);
    const float d = 20 * S, gap = 6 * S;
    bool changed = false;
    beginRow(label, (n + 1) * d + n * gap, d);
    ImGui::PushID(col);
    for (int i = 0; i <= n; i++) {
        if (i) ImGui::SameLine(0, gap);
        ImGui::PushID(i);
        const bool clicked = ImGui::InvisibleButton("##c", {d, d});
        ImGui::PopID();
        const ImVec2 a = ImGui::GetItemRectMin();
        const ImVec2 m{a.x + d / 2, a.y + d / 2};
        if (i < n) {
            const float* s = swatches[i];
            if (clicked) {
                memcpy(col, s, 3 * sizeof(float));
                changed = true;
            }
            const bool sel = std::fabs(col[0] - s[0]) + std::fabs(col[1] - s[1]) + std::fabs(col[2] - s[2]) < 0.02f;
            const float r = d / 2 - (sel ? 3.5f : 1) * S;
            dl()->AddCircleFilled(m, r, rgb(s));
            dl()->AddCircle(m, r, IM_COL32(128, 128, 128, 110));
            if (sel) dl()->AddCircle(m, d / 2 - 0.5f * S, P.accent, 0, 2 * S);
        } else {
            // Das Farbrad öffnet die freie Farbwahl, in der Mitte steht die aktuelle Farbe
            const int seg = 24;
            for (int k = 0; k < seg; k++) {
                dl()->PathArcTo(m, d / 2 - 2 * S, k * IM_PI * 2 / seg, (k + 1.2f) * IM_PI * 2 / seg, 4);
                dl()->PathStroke(ImColor::HSV(k / (float)seg, 0.8f, 1.0f), 0, 3 * S);
            }
            dl()->AddCircleFilled(m, d / 2 - 4.5f * S, rgb(col));
            if (clicked) ImGui::OpenPopup("farbwahl");
            ImGui::SetItemTooltip("Eigene Farbe wählen");
        }
    }
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {6 * S, 6 * S});
    if (ImGui::BeginPopup("farbwahl")) {
        ImGui::SetNextItemWidth(220 * S);
        changed |= ImGui::ColorPicker3("##p", col, ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_DisplayHex |
                                                       ImGuiColorEditFlags_NoLabel);
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
    ImGui::PopID();
    endRow();

    int percent = (int)std::lround(col[3] * 100);
    if (sliderRow("Deckkraft", &percent, 0, 100, "%d %%", col + 3)) {
        col[3] = percent / 100.0f;
        changed = true;
    }
    return changed;
}

static void drawSharp(const Texture& t, ImVec2 a, ImVec2 b) {
    ImGuiPlatformIO& pio = ImGui::GetPlatformIO();
    dl()->AddCallback(pio.DrawCallback_SetSamplerNearest, nullptr);
    dl()->AddImage((ImTextureID)(intptr_t)t.srv, a, b);
    dl()->AddCallback(pio.DrawCallback_SetSamplerLinear, nullptr);
}

// --------------------------------------------------------------- Titelleiste

static void drawTitleBar(App& app) {
    const ImVec2 w = ImGui::GetWindowPos();
    const float width = ImGui::GetWindowWidth(), bw = kCaptionButtons * S / 3, bh = kCaptionHeight * S;
    const bool focused = GetForegroundWindow() == app.hwnd, zoomed = IsZoomed(app.hwnd) != 0;

    // Minimieren, Maximieren, Schließen wie bei jedem Windows-Fenster
    for (int i = 0; i < 3; i++) {
        const ImVec2 a{std::floor(w.x + width - (3 - i) * bw), w.y}, b{a.x + bw, a.y + bh};
        ImGui::PushID(i);
        ImGui::SetCursorScreenPos(a);
        if (ImGui::InvisibleButton("##fenster", {bw, bh})) {
            if (i == 2) PostMessageW(app.hwnd, WM_CLOSE, 0, 0);
            else PostMessageW(app.hwnd, WM_SYSCOMMAND, i == 0 ? SC_MINIMIZE : zoomed ? SC_RESTORE : SC_MAXIMIZE, 0);
        }
        ImGui::PopID();
        const bool hover = ImGui::IsItemHovered();
        if (hover) dl()->AddRectFilled(a, b, i == 2 ? IM_COL32(196, 43, 28, 255) : P.controlHover);

        const ImU32 ink = hover && i == 2 ? kWhite : focused || hover ? P.text : P.secondary;
        const float k = std::floor(5 * S), t = std::max(1.0f, std::floor(S));
        const ImVec2 m{std::floor((a.x + b.x) / 2), std::floor((a.y + b.y) / 2)};
        if (i == 0) {
            dl()->AddRectFilled({m.x - k, m.y}, {m.x + k, m.y + t}, ink);
        } else if (i == 1 && zoomed) {
            const float o = std::floor(2 * S);
            dl()->AddLine({m.x - k + o, m.y - k}, {m.x + k, m.y - k}, ink, t);
            dl()->AddLine({m.x + k, m.y - k}, {m.x + k, m.y + k - o}, ink, t);
            dl()->AddRect({m.x - k, m.y - k + o}, {m.x + k - o, m.y + k}, ink, 1 * S, 0, t);
        } else if (i == 1) {
            dl()->AddRect({m.x - k, m.y - k}, {m.x + k, m.y + k}, ink, 1 * S, 0, t);
        } else {
            dl()->AddLine({m.x - k, m.y - k}, {m.x + k, m.y + k}, ink, 1.1f * S);
            dl()->AddLine({m.x - k, m.y + k}, {m.x + k, m.y - k}, ink, 1.1f * S);
        }
    }

    ImGui::PushFont(s_bold, 0);
    const float y = std::floor(w.y + (kTitleBar * S - ImGui::GetFontSize()) / 2);
    dl()->AddText({w.x + 16 * S, y}, P.text, "Crosshair A");
    dl()->AddText({w.x + (kSidebar + 16) * S, y}, P.text, app.profiles[app.active].name.c_str());
    ImGui::PopFont();
}

// --------------------------------------------------------------- Seitenleiste

enum Icon { IconPlus, IconMinus, IconCopy };

static bool iconButton(const char* id, Icon icon, const char* tip) {
    const bool clicked = ImGui::InvisibleButton(id, {30 * S, 26 * S});
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    if (ImGui::IsItemHovered()) dl()->AddRectFilled(a, b, P.line, 6 * S);
    ImGui::SetItemTooltip("%s", tip);
    const ImVec2 m{std::floor((a.x + b.x) / 2), std::floor((a.y + b.y) / 2)};
    const ImU32 col = ImGui::GetColorU32(ImGuiCol_Text);
    const float k = 5.5f * S, t = 1.5f * S;
    if (icon == IconCopy) {
        dl()->AddRect({m.x - k, m.y - k}, {m.x + k * 0.4f, m.y + k * 0.4f}, col, 2 * S, 0, t);
        dl()->AddRectFilled({m.x - k * 0.4f, m.y - k * 0.4f}, {m.x + k, m.y + k}, P.sidebar, 2 * S);
        dl()->AddRect({m.x - k * 0.4f, m.y - k * 0.4f}, {m.x + k, m.y + k}, col, 2 * S, 0, t);
    } else {
        dl()->AddRectFilled({m.x - k, m.y - t / 2}, {m.x + k, m.y + t / 2}, col);
        if (icon == IconPlus) dl()->AddRectFilled({m.x - t / 2, m.y - k}, {m.x + t / 2, m.y + k}, col);
    }
    return clicked;
}

static void drawSidebar(App& app) {
    ImGui::BeginChild("liste", {0, -34 * S});
    const float tile = kThumb * S, rowH = tile + 10 * S;
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, 2 * S});
    for (int i = 0; i < (int)app.profiles.size(); i++) {
        Profile& p = app.profiles[i];
        ImGui::PushID(i);
        const bool sel = i == app.active;
        if (ImGui::InvisibleButton("##p", {ImGui::GetContentRegionAvail().x, rowH}) && !sel) {
            app.action = Action::Select;
            app.actionIndex = i;
        }
        if (ImGui::IsItemVisible()) {
            const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            if (sel || ImGui::IsItemHovered()) dl()->AddRectFilled(a, b, sel ? P.accent : P.line, 8 * S);
            const ImVec2 ta{std::floor(a.x + 5 * S), std::floor(a.y + 5 * S)}, tb{ta.x + tile, ta.y + tile};
            dl()->AddRectFilled(ta, tb, kBackgrounds[app.settings.background], 6 * S);
            dl()->AddRect(ta, tb, P.line, 6 * S);
            drawSharp(p.thumb, ta, tb);
            dl()->PushClipRect({tb.x, a.y}, {b.x - 6 * S, b.y}, true);
            dl()->AddText({tb.x + 10 * S, std::floor((a.y + b.y - ImGui::GetFontSize()) / 2)}, sel ? kWhite : P.text,
                          p.name.c_str());
            dl()->PopClipRect();
        }
        ImGui::PopID();
    }
    ImGui::PopStyleVar();
    ImGui::EndChild();

    if (iconButton("##neu", IconPlus, "Neues Crosshair")) app.action = Action::New;
    ImGui::SameLine(0, 2 * S);
    ImGui::BeginDisabled(app.profiles.size() < 2);
    const bool askDelete = iconButton("##weg", IconMinus, "Löschen");
    ImGui::EndDisabled();
    ImGui::SameLine(0, 2 * S);
    if (iconButton("##kopie", IconCopy, "Duplizieren")) app.action = Action::Duplicate;

    if (askDelete) ImGui::OpenPopup("loeschen");
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, {0.5f, 0.5f});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {20 * S, 18 * S});
    if (ImGui::BeginPopupModal("loeschen", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar |
                                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::PushFont(s_bold, 0);
        ImGui::Text("\"%s\" löschen?", app.profiles[app.active].name.c_str());
        ImGui::PopFont();
        ImGui::TextDisabled("Das lässt sich nicht rückgängig machen.");
        ImGui::Dummy({0, 4 * S});
        if (button("Abbrechen", 132 * S) || ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
        ImGui::SameLine();
        if (button("Löschen", 132 * S, kRed, kWhite)) {
            app.action = Action::Delete;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
}

// --------------------------------------------------------------- Vorschau / Zeichenfläche

static bool s_mirrorX = true, s_mirrorY = true;

static void setPixel(Crosshair& c, int x, int y, uint32_t v) {
    if (x < 0 || y < 0 || x >= kGrid || y >= kGrid) return;
    const int mx = kGrid - 1 - x, my = kGrid - 1 - y;
    c.pixels[y * kGrid + x] = v;
    if (s_mirrorX) c.pixels[y * kGrid + mx] = v;
    if (s_mirrorY) c.pixels[my * kGrid + x] = v;
    if (s_mirrorX && s_mirrorY) c.pixels[my * kGrid + mx] = v;
}

static void drawPixelCanvas(App& app, ImVec2 a, ImVec2 size) {
    Crosshair& c = app.current();
    const float cell = std::max(2.0f, std::floor((std::min(size.x, size.y) - 16 * S) / kGrid));
    const float side = cell * kGrid;
    const ImVec2 o{std::floor(a.x + (size.x - side) / 2), std::floor(a.y + (size.y - side) / 2)};
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const bool valid = ImGui::IsMousePosValid();
    const int cx = valid ? (int)std::floor((mouse.x - o.x) / cell) : -1;
    const int cy = valid ? (int)std::floor((mouse.y - o.y) / cell) : -1;

    static int lastX, lastY;
    if (ImGui::IsItemActive() && valid) {
        if (ImGui::IsItemActivated()) {
            lastX = cx;
            lastY = cy;
        }
        const uint32_t v = ImGui::IsMouseDown(ImGuiMouseButton_Right) ? 0 : packColor(c.color);
        // Zwischenschritte füllen, sonst reißt der Strich bei schnellen Bewegungen ab
        const int steps = std::max({std::abs(cx - lastX), std::abs(cy - lastY), 1});
        for (int i = 0; i <= steps; i++)
            setPixel(c, lastX + (cx - lastX) * i / steps, lastY + (cy - lastY) * i / steps, v);
        lastX = cx;
        lastY = cy;
        app.imageDirty = app.needsCommit = true;
    }

    for (int y = 0; y < kGrid; y++)
        for (int x = 0; x < kGrid; x++)
            if (uint32_t p = c.pixels[y * kGrid + x])
                dl()->AddRectFilled({o.x + x * cell, o.y + y * cell}, {o.x + (x + 1) * cell, o.y + (y + 1) * cell}, p);

    const ImU32 line = IM_COL32(128, 128, 128, 60), axis = IM_COL32(128, 128, 128, 150);
    for (int i = 0; i <= kGrid; i++) {
        const ImU32 col = i == kGrid / 2 || i == kGrid / 2 + 1 ? axis : line;
        dl()->AddRectFilled({o.x + i * cell, o.y}, {o.x + i * cell + 1, o.y + side + 1}, col);
        dl()->AddRectFilled({o.x, o.y + i * cell}, {o.x + side + 1, o.y + i * cell + 1}, col);
    }
    if (ImGui::IsItemHovered() && cx >= 0 && cy >= 0 && cx < kGrid && cy < kGrid)
        dl()->AddRect({o.x + cx * cell, o.y + cy * cell}, {o.x + (cx + 1) * cell + 1, o.y + (cy + 1) * cell + 1},
                      P.accent, 0, 0, 2 * S);
}

static void drawPreview(App& app, float reserve) {
    Crosshair& c = app.current();
    Settings& st = app.settings;
    const ImVec2 o = ImGui::GetCursorScreenPos();
    const ImVec2 avail = ImGui::GetContentRegionAvail();

    const float d = 22 * S;
    for (int i = 0; i < IM_ARRAYSIZE(kBackgrounds); i++) {
        const ImVec2 p{o.x + i * (d + 6 * S), o.y + 3 * S}, m{p.x + d / 2, p.y + d / 2};
        ImGui::PushID(i);
        ImGui::SetCursorScreenPos(p);
        if (ImGui::InvisibleButton("##bg", {d, d})) {
            st.background = i;
            app.saveSettings();
        }
        ImGui::SetItemTooltip("Hintergrund: %s", kBackgroundNames[i]);
        ImGui::PopID();
        const bool sel = i == st.background;
        const float r = d / 2 - (sel ? 4 : 2) * S;
        dl()->AddCircleFilled(m, r, kBackgrounds[i]);
        dl()->AddCircle(m, r, IM_COL32(128, 128, 128, 90));
        if (sel) dl()->AddCircle(m, d / 2 - 1 * S, P.accent, 0, 2 * S);
    }

    if (c.mode == 0) {
        static const char* labels[] = {"1x", "2x", "4x", "8x"};
        int z = st.zoom >= 8 ? 3 : st.zoom >= 4 ? 2 : st.zoom >= 2 ? 1 : 0;
        ImGui::SetCursorScreenPos({o.x + avail.x - 168 * S, o.y});
        if (segmented("zoom", labels, 4, &z, 168 * S)) {
            st.zoom = 1 << z;
            app.saveSettings();
        }
    }

    const ImVec2 a{o.x, o.y + 38 * S};
    const ImVec2 size{std::max(50.0f, avail.x), std::max(50.0f, avail.y - 38 * S - reserve)};
    const ImVec2 b{a.x + size.x, a.y + size.y};
    ImGui::SetCursorScreenPos(a);
    ImGui::InvisibleButton("##flaeche", size, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    dl()->PushClipRect(a, b, true);
    dl()->AddRectFilled(a, b, kBackgrounds[st.background], 10 * S);
    if (c.mode == 1) {
        drawPixelCanvas(app, a, size);
    } else {
        const float wheel = ImGui::IsItemHovered() ? ImGui::GetIO().MouseWheel : 0;
        if (wheel != 0) st.zoom = wheel > 0 ? std::min(8, st.zoom * 2) : std::max(1, st.zoom / 2);
        const float r = kCanvas / 2 * (float)st.zoom;
        const ImVec2 m{std::floor((a.x + b.x) / 2), std::floor((a.y + b.y) / 2)};
        drawSharp(app.preview, {m.x - r, m.y - r}, {m.x + r, m.y + r});
    }
    dl()->PopClipRect();
    dl()->AddRect(a, b, P.line, 10 * S);
}

// --------------------------------------------------------------- Anzeige-Optionen unter der Vorschau

static void drawDisplayOptions(App& app) {
    Settings& st = app.settings;
    beginCard(nullptr, "anzeige");
    if (toggleRow("Crosshair anzeigen", &st.visible)) app.saveSettings();
    if (toggleRow("Bei rechter Maustaste ausblenden", &st.hideOnAim)) app.saveSettings();

    beginRow("Taste zum Ein- und Ausblenden", 150 * S, 28 * S);
    const std::string key = app.capturingHotkey ? "Taste drücken" : app.hotkeyName();
    if (button((key + "###hotkey").c_str(), 150 * S, app.capturingHotkey ? P.accent : 0,
               app.capturingHotkey ? kWhite : app.hotkeyOk ? 0 : kRed)) {
        app.capturingHotkey = !app.capturingHotkey;
        if (app.capturingHotkey) UnregisterHotKey(app.hwnd, 1);
        else app.bindHotkey();
    }
    if (app.capturingHotkey) ImGui::SetItemTooltip("Esc bricht ab");
    else if (!app.hotkeyOk) ImGui::SetItemTooltip("Von einem anderen Programm belegt");
    endRow();

    auto name = [&](int i) {
        const RECT& r = app.monitors[i];
        char buf[64];
        snprintf(buf, sizeof buf, "%d: %ld x %ld", i + 1, r.right - r.left, r.bottom - r.top);
        return std::string(buf);
    };
    const int sel = st.monitor >= 0 && st.monitor < (int)app.monitors.size() ? st.monitor : 0;
    const float w = 150 * S, h = ImGui::GetFrameHeight();
    beginRow("Monitor", w, h);
    ImGui::SetNextItemWidth(w);
    const ImVec2 a = ImGui::GetCursorScreenPos();
    if (ImGui::BeginCombo("##monitor", name(sel).c_str(), ImGuiComboFlags_NoArrowButton)) {
        for (int i = 0; i < (int)app.monitors.size(); i++) {
            if (ImGui::Selectable(name(i).c_str(), i == sel)) {
                st.monitor = i;
                app.placeOverlay();
                app.saveSettings();
            }
        }
        ImGui::EndCombo();
    }
    const ImVec2 m{a.x + w - 13 * S, a.y + h / 2};
    for (float s : {-1.0f, 1.0f}) {
        const ImVec2 pts[] = {{m.x - 3 * S, m.y + s * 2 * S}, {m.x, m.y + s * 5 * S}, {m.x + 3 * S, m.y + s * 2 * S}};
        dl()->AddPolyline(pts, 3, P.secondary, 0, 1.5f * S);
    }
    endRow();
    endCard();
}

// --------------------------------------------------------------- Einstellungen rechts

static bool lineRows(const char* label, Lines& l, int maxGap) {
    bool ch = toggleRow(label, &l.on);
    if (l.on) {
        ch |= sliderRow("Länge", &l.length, 1, 60);
        ch |= sliderRow("Dicke", &l.thickness, 1, 20);
        ch |= sliderRow("Abstand", &l.gap, 0, maxGap);
    }
    return ch;
}

static bool armRow(Crosshair& c) {
    struct {
        const char* tip;
        bool* v;
        float dx, dy;
    } arms[] = {{"Oben", &c.armTop, 0, -1},
                {"Unten", &c.armBottom, 0, 1},
                {"Links", &c.armLeft, -1, 0},
                {"Rechts", &c.armRight, 1, 0}};
    const float w = 36 * S, h = 24 * S, gap = 5 * S;
    bool ch = false;
    beginRow("Seiten", 4 * w + 3 * gap, h);
    for (int i = 0; i < 4; i++) {
        auto& arm = arms[i];
        if (i) ImGui::SameLine(0, gap);
        ImGui::PushID(i);
        if (ImGui::InvisibleButton("##arm", {w, h})) {
            *arm.v = !*arm.v;
            ch = true;
        }
        ImGui::PopID();
        ImGui::SetItemTooltip("%s", arm.tip);
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        dl()->AddRectFilled(a, b, *arm.v ? P.accent : P.control, 6 * S);
        const ImVec2 m{(a.x + b.x) / 2, (a.y + b.y) / 2};
        const float k = 4 * S, q = 2 * S;
        const ImVec2 pts[] = {{m.x - arm.dx * q - arm.dy * k, m.y - arm.dy * q - arm.dx * k},
                              {m.x + arm.dx * q, m.y + arm.dy * q},
                              {m.x - arm.dx * q + arm.dy * k, m.y - arm.dy * q + arm.dx * k}};
        dl()->AddPolyline(pts, 3, *arm.v ? kWhite : P.secondary, 0, 1.8f * S);
    }
    endRow();
    return ch;
}

static bool shapeOptions(Crosshair& c) {
    bool ch = false;
    beginCard("Farbe", "farbe");
    ch |= colorRows("Farbe", c.color);
    endCard();

    beginCard("Linien", "linien");
    ch |= lineRows("Innere Linien", c.inner, 60);
    ch |= lineRows("Äußere Linien", c.outer, 100);
    if (c.inner.on || c.outer.on) ch |= armRow(c);
    endCard();

    beginCard("Mitte", "mitte");
    ch |= toggleRow("Punkt", &c.dot);
    if (c.dot) {
        ch |= sliderRow("Größe", &c.dotSize, 1, 40);
        ch |= toggleRow("Rund", &c.dotRound);
        ch |= toggleRow("Eigene Farbe", &c.dotOwnColor);
        if (c.dotOwnColor) ch |= colorRows("Punktfarbe", c.dotColor);
    }
    ch |= toggleRow("Kreis", &c.circle);
    if (c.circle) {
        ch |= sliderRow("Radius", &c.radius, 2, 150);
        ch |= sliderRow("Dicke", &c.circleThickness, 1, 20);
    }
    endCard();

    beginCard("Rand", "rand");
    ch |= toggleRow("Umrandung", &c.outline);
    if (c.outline) {
        ch |= sliderRow("Dicke", &c.outlineSize, 1, 6);
        ch |= colorRows("Farbe", c.outlineColor);
    }
    endCard();
    return ch;
}

static bool pixelOptions(App& app) {
    Crosshair& c = app.current();
    bool ch = false;
    beginCard("Stift", "stift");
    ch |= colorRows("Farbe", c.color);
    toggleRow("Links und rechts spiegeln", &s_mirrorX);
    toggleRow("Oben und unten spiegeln", &s_mirrorY);
    endCard();
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4 * S);
    ImGui::TextDisabled("Linke Maustaste malt, rechte radiert.");

    beginCard("Bild", "bild");
    ch |= sliderRow("Größe", &c.pixelScale, 1, 8, "%dx");
    endCard();
    const float w = std::floor((ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2);
    if (button("Aus Formen", w)) {
        Crosshair shapes = c;
        shapes.mode = 0;
        std::vector<uint32_t> img;
        renderCrosshair(shapes, img);
        const int o = kCanvas / 2 - kGrid / 2;
        for (int y = 0; y < kGrid; y++)
            for (int x = 0; x < kGrid; x++) c.pixels[y * kGrid + x] = img[(o + y) * kCanvas + o + x];
        ch = true;
    }
    ImGui::SetItemTooltip("Übernimmt das Crosshair aus \"Formen\" als Pixel");
    ImGui::SameLine();
    if (button("Leeren", w)) {
        std::fill(c.pixels.begin(), c.pixels.end(), 0u);
        ch = true;
    }
    return ch;
}

static void drawOptions(App& app) {
    Crosshair& c = app.current();
    static const char* modes[] = {"Formen", "Zeichnen"};
    bool ch = segmented("modus", modes, 2, &c.mode, ImGui::GetContentRegionAvail().x);

    // Das Feld wird beim Wechsel des Crosshairs oder nach dem Umbenennen neu gefüllt
    static char name[64];
    static bool editing = false;
    if (!editing) snprintf(name, sizeof name, "%s", app.profiles[app.active].name.c_str());
    beginCard(nullptr, "name");
    beginRow("Name", 200 * S, ImGui::GetFrameHeight());
    ImGui::SetNextItemWidth(200 * S);
    ImGui::PushID(app.profiles[app.active].name.c_str());
    ImGui::InputText("##name", name, sizeof name);
    editing = ImGui::IsItemActive();
    const bool renamed = ImGui::IsItemDeactivatedAfterEdit();
    ImGui::PopID();
    endRow();
    endCard();
    if (renamed) app.rename(name);

    ch |= c.mode == 0 ? shapeOptions(c) : pixelOptions(app);

    beginCard("Position", "position");
    if (c.mode == 0) ch |= sliderRow("Drehung", &c.rotation, 0, 359, "%d°");
    ch |= sliderRow("Horizontal", &c.offsetX, -500, 500);
    ch |= sliderRow("Vertikal", &c.offsetY, -500, 500);
    endCard();

    if (ch) app.imageDirty = app.needsCommit = true;
}

// --------------------------------------------------------------- Fenster

void drawEditor(App& app) {
    app.runAction();

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->Pos);
    ImGui::SetNextWindowSize(vp->Size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
    ImGui::Begin("editor", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar(2);

    const float top = kTitleBar * S, side = kSidebar * S, panel = kPanel * S, gap = 16 * S;
    dl()->AddRectFilled({0, 0}, {side, vp->Size.y}, P.sidebar);
    dl()->AddRectFilled({side, 0}, {side + 1, vp->Size.y}, P.line);
    drawTitleBar(app);

    ImGui::SetCursorPos({10 * S, top});
    ImGui::BeginChild("links", {side - 20 * S, vp->Size.y - top - 6 * S});
    drawSidebar(app);
    ImGui::EndChild();

    ImGui::SetCursorPos({side + gap, top});
    ImGui::BeginChild("zentrum", {vp->Size.x - side - panel - 2 * gap, vp->Size.y - top}, 0,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    const float footer = 32 * S, card = 4 * kRow * S + 4 * S;
    drawPreview(app, card + gap + footer);
    ImGui::SetCursorPos({0, ImGui::GetWindowHeight() - footer - card});
    drawDisplayOptions(app);
    ImGui::SetCursorPos({4 * S, ImGui::GetWindowHeight() - footer + 6 * S});
    if (!app.error.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, kRed);
        ImGui::TextUnformatted(app.error.c_str());
        ImGui::PopStyleColor();
    } else {
        ImGui::TextDisabled("Wird automatisch gespeichert. Strg+Z macht rückgängig.");
    }
    ImGui::EndChild();

    ImGui::SetCursorPos({vp->Size.x - panel, top});
    ImGui::BeginChild("rechts", {panel - 4 * S, vp->Size.y - top - 12 * S});
    // Platz zur Scrollleiste lassen, auch wenn sie gerade nicht da ist
    ImGui::BeginChild("optionen", {panel - gap - 2 * S, 0}, ImGuiChildFlags_AutoResizeY);
    drawOptions(app);
    ImGui::EndChild();
    ImGui::EndChild();
    ImGui::End();

    // Erst speichern, wenn der Regler losgelassen wurde
    if (!ImGui::IsAnyItemActive()) {
        if (app.needsCommit) app.commit();
        if (!ImGui::GetIO().WantTextInput && ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z))
            app.undoStep();
    }
    if (app.imageDirty) app.refreshImage();
}
