#include "app.h"

#include <algorithm>
#include <fstream>

namespace fs = std::filesystem;

fs::path App::fileFor(const std::string& name) const {
    return dir / L"crosshairs" / (toWide(name) + L".txt");
}

std::string App::freeName(const std::string& base) const {
    std::error_code ec;
    if (!fs::exists(fileFor(base), ec)) return base;
    for (int i = 2;; i++) {
        std::string n = base + " " + std::to_string(i);
        if (!fs::exists(fileFor(n), ec)) return n;
    }
}

static std::vector<Profile> starterSet() {
    std::vector<Profile> list;
    auto add = [&](const char* name) -> Crosshair& {
        list.push_back({name});
        return list.back().c;
    };
    auto color = [](Crosshair& c, float r, float g, float b) {
        c.color[0] = r;
        c.color[1] = g;
        c.color[2] = b;
    };

    add("Klassisch");
    {
        Crosshair& c = add("Punkt");
        c.inner.on = false;
        c.dot = true;
        c.dotSize = 4;
        color(c, 1.0f, 1.0f, 1.0f);
    }
    {
        Crosshair& c = add("T-Form");
        c.armTop = false;
        c.inner = {true, 8, 2, 3};
        color(c, 1.0f, 0.9f, 0.1f);
    }
    {
        Crosshair& c = add("Kreis");
        c.inner.on = false;
        c.circle = true;
        c.radius = 12;
        c.dot = true;
        c.dotSize = 2;
        color(c, 0.1f, 0.95f, 1.0f);
    }
    {
        Crosshair& c = add("Fadenkreuz");
        c.inner = {true, 14, 1, 0};
        c.outline = false;
        color(c, 1.0f, 0.2f, 0.2f);
    }
    return list;
}

void App::load() {
    std::ifstream in(dir / "settings.ini");
    for (std::string line; std::getline(in, line);) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        const int n = atoi(v.c_str());
        if (k == "active") settings.active = v;
        else if (k == "monitor") settings.monitor = n;
        else if (k == "hotkey") settings.hotkey = std::clamp(n, 1, 254);
        else if (k == "hotkey_mods") settings.hotkeyMods = n & (MOD_ALT | MOD_CONTROL | MOD_SHIFT);
        else if (k == "visible") settings.visible = n != 0;
        else if (k == "hide_on_aim") settings.hideOnAim = n != 0;
        else if (k == "background") settings.background = std::clamp(n, 0, 4);
        else if (k == "zoom") settings.zoom = std::clamp(n, 1, 16);
    }

    std::error_code ec;
    fs::create_directories(dir / "crosshairs", ec);
    for (fs::directory_iterator it(dir / "crosshairs", ec), end; !ec && it != end; it.increment(ec)) {
        if (it->path().extension() != L".txt") continue;
        Profile p;
        p.name = toUtf8(it->path().stem().wstring());
        if (loadCrosshair(p.c, it->path())) profiles.push_back(std::move(p));
    }
    std::sort(profiles.begin(), profiles.end(), [](const Profile& a, const Profile& b) {
        return lstrcmpiW(toWide(a.name).c_str(), toWide(b.name).c_str()) < 0;
    });

    if (profiles.empty()) {
        profiles = starterSet();
        for (Profile& p : profiles)
            if (!saveCrosshair(p.c, fileFor(p.name)))
                error = "Kann nicht speichern: kein Schreibzugriff auf den Programmordner";
    }

    for (Profile& p : profiles) {
        renderCrosshair(p.c, image);
        updateThumb(p, image);
    }
    int index = 0;
    for (int i = 0; i < (int)profiles.size(); i++)
        if (profiles[i].name == settings.active) index = i;
    select(index);
}

void App::saveSettings() {
    std::ofstream out(dir / "settings.ini", std::ios::trunc);
    out << "active=" << profiles[active].name << '\n'
        << "monitor=" << settings.monitor << '\n'
        << "hotkey=" << settings.hotkey << '\n'
        << "hotkey_mods=" << settings.hotkeyMods << '\n'
        << "visible=" << settings.visible << '\n'
        << "hide_on_aim=" << settings.hideOnAim << '\n'
        << "background=" << settings.background << '\n'
        << "zoom=" << settings.zoom << '\n';
}

void App::commit() {
    needsCommit = false;
    undo.push_back(saved);
    if (undo.size() > 100) undo.erase(undo.begin());
    saved = current();
    error = saveCrosshair(saved, fileFor(profiles[active].name)) ? "" : "Speichern fehlgeschlagen";
}

void App::undoStep() {
    if (undo.empty()) return;
    current() = saved = undo.back();
    undo.pop_back();
    error = saveCrosshair(saved, fileFor(profiles[active].name)) ? "" : "Speichern fehlgeschlagen";
    imageDirty = true;
}

bool App::rename(std::string name) {
    for (char& ch : name)
        if ((unsigned char)ch < 32 || strchr("<>:\"/\\|?*", ch)) ch = '-';
    while (!name.empty() && (name.back() == ' ' || name.back() == '.')) name.pop_back();
    while (!name.empty() && name.front() == ' ') name.erase(0, 1);

    Profile& p = profiles[active];
    if (name.empty() || name == p.name) return false;
    for (int i = 0; i < (int)profiles.size(); i++) {
        if (i != active && lstrcmpiW(toWide(profiles[i].name).c_str(), toWide(name).c_str()) == 0) {
            error = "\"" + name + "\" gibt es schon";
            return false;
        }
    }
    if (!MoveFileExW(fileFor(p.name).c_str(), fileFor(name).c_str(), 0)) {
        error = "Umbenennen fehlgeschlagen";
        return false;
    }
    p.name = name;
    error.clear();
    saveSettings();
    return true;
}

void App::select(int i) {
    active = std::clamp(i, 0, (int)profiles.size() - 1);
    saved = current();
    undo.clear();
    imageDirty = true;
}

void App::runAction() {
    const Action a = action;
    action = Action::None;
    if (a == Action::None) return;
    if (needsCommit) commit();

    if (a == Action::Select) {
        select(actionIndex);
    } else if (a == Action::New || a == Action::Duplicate) {
        Profile p;
        if (a == Action::Duplicate) p.c = current();
        p.name = freeName(a == Action::New ? "Neues Crosshair" : profiles[active].name);
        error = saveCrosshair(p.c, fileFor(p.name)) ? "" : "Speichern fehlgeschlagen";
        const int at = a == Action::New ? (int)profiles.size() : active + 1;
        profiles.insert(profiles.begin() + at, std::move(p));
        select(at);
    } else if (a == Action::Delete && profiles.size() > 1) {
        if (!DeleteFileW(fileFor(profiles[active].name).c_str()) && GetLastError() != ERROR_FILE_NOT_FOUND) {
            error = "Löschen fehlgeschlagen";
            return;
        }
        profiles[active].thumb.release();
        profiles.erase(profiles.begin() + active);
        select(active);
    }
    saveSettings();
}

void App::updateThumb(Profile& p, const std::vector<uint32_t>& img) {
    std::vector<uint32_t> cut(kThumb * kThumb);
    const int o = (kCanvas - kThumb) / 2;
    for (int y = 0; y < kThumb; y++)
        for (int x = 0; x < kThumb; x++) cut[y * kThumb + x] = img[(o + y) * kCanvas + o + x];
    p.thumb.upload(cut.data(), kThumb);
}

void App::refreshImage() {
    if (!imageDirty) return;
    imageDirty = false;
    renderCrosshair(current(), image);
    preview.upload(image.data(), kCanvas);
    updateThumb(profiles[active], image);
    overlay.setImage(image);
    placeOverlay();
}

void App::refreshMonitors() {
    monitors.clear();
    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR m, HDC, LPRECT, LPARAM lp) -> BOOL {
        MONITORINFO mi{sizeof mi};
        if (GetMonitorInfoW(m, &mi)) {
            auto& list = *(std::vector<RECT>*)lp;
            // Hauptmonitor nach vorne
            list.insert(mi.dwFlags & MONITORINFOF_PRIMARY ? list.begin() : list.end(), mi.rcMonitor);
        }
        return TRUE;
    }, (LPARAM)&monitors);
    if (monitors.empty())
        monitors.push_back({0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)});
}

void App::placeOverlay() {
    const int m = settings.monitor >= 0 && settings.monitor < (int)monitors.size() ? settings.monitor : 0;
    const RECT& r = monitors[m];
    overlay.moveTo((r.left + r.right) / 2 + current().offsetX, (r.top + r.bottom) / 2 + current().offsetY);
}

void App::bindHotkey() {
    UnregisterHotKey(hwnd, 1);
    hotkeyOk = RegisterHotKey(hwnd, 1, settings.hotkeyMods | MOD_NOREPEAT, settings.hotkey) != 0;
}

std::string App::hotkeyName() const {
    std::string s;
    if (settings.hotkeyMods & MOD_CONTROL) s += "Strg+";
    if (settings.hotkeyMods & MOD_ALT) s += "Alt+";
    if (settings.hotkeyMods & MOD_SHIFT) s += "Umschalt+";

    UINT scan = MapVirtualKeyW(settings.hotkey, MAPVK_VK_TO_VSC_EX);
    LONG lp = (scan & 0xFF) << 16;
    // Pfeiltasten, Einfg, Entf usw. teilen sich Scancodes mit dem Nummernblock
    if ((scan & 0xFF00) || (settings.hotkey >= VK_PRIOR && settings.hotkey <= VK_DELETE)) lp |= 1 << 24;
    wchar_t buf[64];
    const int n = GetKeyNameTextW(lp, buf, 64);
    return s + (n ? toUtf8(std::wstring(buf, n)) : "Taste " + std::to_string(settings.hotkey));
}
