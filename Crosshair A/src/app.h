#pragma once
#include <windows.h>
#include <d3d11.h>

#include <string>
#include <vector>

#include "crosshair.h"
#include "overlay.h"

struct Texture {
    ID3D11Texture2D* tex = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;
    void upload(const uint32_t* rgba, int size);
    void release();
};

struct Profile {
    std::string name;       // zugleich der Dateiname
    Crosshair c;
    Texture thumb;
};

struct Settings {
    std::string active;
    int monitor = 0;
    int hotkey = VK_F8;
    int hotkeyMods = 0;
    bool visible = true;
    bool hideOnAim = false;
    int background = 0;
    int zoom = 4;
};

enum class Action { None, New, Duplicate, Delete, Select };

struct App {
    HWND hwnd = nullptr;
    float scale = 1.0f;
    std::filesystem::path dir;              // Ordner der Exe

    std::vector<Profile> profiles;
    int active = 0;
    Settings settings;
    Overlay overlay;
    std::vector<RECT> monitors;

    std::vector<uint32_t> image;            // aktuelles Crosshair, fertig gerendert
    Texture preview;
    bool imageDirty = true;
    bool needsCommit = false;

    Crosshair saved;                        // letzter gespeicherter Stand
    std::vector<Crosshair> undo;

    Action action = Action::None;           // wird am Anfang des nächsten Frames ausgeführt
    int actionIndex = 0;

    bool capturingHotkey = false;
    bool hotkeyOk = true;
    std::string error;

    Crosshair& current() { return profiles[active].c; }

    void load();
    void saveSettings();
    void commit();                          // Änderung speichern + Undo-Schritt anlegen
    void undoStep();
    bool rename(std::string name);
    void runAction();
    void refreshImage();
    void refreshMonitors();
    void placeOverlay();
    void bindHotkey();
    std::string hotkeyName() const;

private:
    std::filesystem::path fileFor(const std::string& name) const;
    std::string freeName(const std::string& base) const;
    void updateThumb(Profile& p, const std::vector<uint32_t>& img);
    void select(int i);
};

// Selbst gezeichnete Titelleiste: Höhe, dazu Breite und Höhe der drei Fensterknöpfe (bei 100 %)
constexpr float kTitleBar = 48, kCaptionButtons = 138, kCaptionHeight = 32;

void loadFonts();
void applyStyle(float scale);
void drawEditor(App& app);
