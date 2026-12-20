#include "sdl2_gui.h"
#include "ac_coupling.hpp"
#include "bitmap_font.h"
#include "desktop_ui.hpp"
#include "desktop_style.hpp"
#include "frame_pacer.hpp"
#include "host_features.hpp"
#include "platform.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

namespace coleco {

namespace {

constexpr int kBarH = 32;
constexpr int kStatusH = 26;
constexpr int kItemH = 30;
constexpr int kActions = 8; // Up, Down, Left, Right, Fire1, Fire2, Fire3, Fire4

enum Panel {
    PanelGame = 0,
    PanelSettings,
    PanelController,
    PanelShortcuts,
    PanelAbout,
    PanelBrowser
};

enum CmdId {
    CmdNone = 0,
    // File
    CmdOpen = 10,
    CmdImportBios,
    CmdQuit,
    // Emulation
    CmdPause = 20,
    CmdReset,
    CmdSave,
    CmdLoad,
    CmdNextSlot,
    CmdGroupSlot,
    CmdGroupSpeed,
    // View
    CmdWindow = 40,
    CmdFull,
    CmdStretch,
    CmdStatusToggle,
    CmdScanlines,
    CmdSpriteLimit,
    CmdShot,
    // Settings
    CmdPreferences = 60,
    CmdInputConfig,
    CmdMute,
    CmdLpf,
    CmdAcAudio,
    CmdVolDown,
    CmdVolUp,
    CmdGroupAudio,
    CmdGroupCtrlMode,
    // Tools
    CmdGroupTas = 80,
    CmdTasStart,
    CmdTasStop,
    CmdTasPlay,
    CmdTasStopPlay,
    CmdTasReset,
    CmdRomInfo,
    CmdBrowser,
    // Help
    CmdShortcuts = 100,
    CmdAbout,
    // Appearance
    CmdAppearanceSystem = 120,
    CmdAppearanceLight,
    CmdAppearanceDark,
    // Hardware / standard
    CmdNTSC = 130,
    CmdPAL,
    CmdConfirmHardware,
    CmdCancelHardware,
    // Speed
    CmdSpeed100 = 140,
    CmdSpeed50,
    CmdSpeed25,
    // Controller modes
    CmdCtrlStd = 150,
    CmdCtrlSac,
    CmdCtrlWhl,
    // Slots 0..9
    CmdSlotBase = 200,
    // Pref tabs
    CmdPrefTabBase = 300,
    // Controller panel
    CmdPrefPort1 = 350,
    CmdPrefPort2,
    CmdResetBindings,
    CmdUnassign,
    CmdSaveBindings,
    // Navigation
    CmdBack = 400,
    // Hit ranges
    CmdMenuBase = 6000,
    CmdBindBase = 4000,
    CmdDeviceCycleBase = 3000,
    CmdBrowserItemBase = 7000,
    CmdBrowserUp = 7999,
};

struct HitRect {
    SDL_Rect r;
    int action;
};

struct MenuDef {
    std::string title;
    std::vector<std::pair<int, std::string>> items;
};

struct Binding {
    int key = 0;
    desktop::PadBinding pad;
};

inline bool pointInRect(int x, int y, const SDL_Rect& r) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

inline void defaultBindings(std::array<std::array<Binding, kActions>, 2>& b) {
    // Player 1
    b[0][0] = {SDL_SCANCODE_UP,     {desktop::PAD_BIND_GAMEPAD_BUTTON, 11, 0}};
    b[0][1] = {SDL_SCANCODE_DOWN,   {desktop::PAD_BIND_GAMEPAD_BUTTON, 12, 0}};
    b[0][2] = {SDL_SCANCODE_LEFT,   {desktop::PAD_BIND_GAMEPAD_BUTTON, 13, 0}};
    b[0][3] = {SDL_SCANCODE_RIGHT,  {desktop::PAD_BIND_GAMEPAD_BUTTON, 14, 0}};
    b[0][4] = {SDL_SCANCODE_Z,      {desktop::PAD_BIND_GAMEPAD_BUTTON, 0, 0}};
    b[0][5] = {SDL_SCANCODE_X,      {desktop::PAD_BIND_GAMEPAD_BUTTON, 1, 0}};
    b[0][6] = {SDL_SCANCODE_V,      {desktop::PAD_BIND_GAMEPAD_BUTTON, 2, 0}};
    b[0][7] = {SDL_SCANCODE_B,      {desktop::PAD_BIND_GAMEPAD_BUTTON, 3, 0}};
    // Player 2
    b[1][0] = {SDL_SCANCODE_I,      {desktop::PAD_BIND_GAMEPAD_BUTTON, 11, 0}};
    b[1][1] = {SDL_SCANCODE_K,      {desktop::PAD_BIND_GAMEPAD_BUTTON, 12, 0}};
    b[1][2] = {SDL_SCANCODE_J,      {desktop::PAD_BIND_GAMEPAD_BUTTON, 13, 0}};
    b[1][3] = {SDL_SCANCODE_L,      {desktop::PAD_BIND_GAMEPAD_BUTTON, 14, 0}};
    b[1][4] = {SDL_SCANCODE_U,      {desktop::PAD_BIND_GAMEPAD_BUTTON, 0, 0}};
    b[1][5] = {SDL_SCANCODE_Y,      {desktop::PAD_BIND_GAMEPAD_BUTTON, 1, 0}};
    b[1][6] = {0,                   {}};
    b[1][7] = {0,                   {}};
}

const char* const kActionNames[kActions] = {
    "Up", "Down", "Left", "Right", "Fire 1", "Fire 2", "SAC Fire 3", "SAC Fire 4"
};

} // namespace

struct SDL2Gui::Impl {
    ColecoVision& console;
    EmulatorConfig& cfg;

    desktop::SDLApi s;
    SDL_Window* win = nullptr;
    SDL_Renderer* ren = nullptr;
    SDL_Texture* tex = nullptr;
    SDL_AudioDeviceID audio = 0;

    int w = 960;
    int h = 680;
    int mx = 0;
    int my = 0;
    int dx = 0;
    int dy = 0;

    bool running = false;
    bool paused = false;
    bool focused = true;
    bool showMenus = true;
    bool dirty = true;
    bool padReady = false;
    bool wasRewind = false;
    bool acCoupledAudio = false;
    bool resetBeforeMovie = true;

    int displayMode = 0; // 0=Windowed, 1=Fullscreen, 2=Fullscreen stretched
    int speed = 100;     // 100 / 50 / 25
    int lastSpeed = 100;
    int pendingHardware = 0;

    Panel panel = PanelGame;
    int prefTab = 0;
    int prefScroll = 0;
    int prefPort = 0;

    int menu = -1;
    int submenu = -1;
    int menuFocus = -1;
    int subFocus = -1;
    size_t menuHitStart = 0;

    std::vector<MenuDef> menus;
    std::vector<HitRect> hits;
    SDL_Rect gameRect{};

    std::string currentRomPath;
    std::string displayLabel = "No ROM loaded";
    std::string notice;
    Uint32 noticeUntil = 0;

    // Input & Gamepads
    std::vector<desktop::HostController> pads;
    std::array<int, 2> assigned{-1, -1};
    std::array<std::array<Binding, kActions>, 2> binds{};
    std::array<std::array<Binding, kActions>, 2> working{};
    int capturePort = 0;
    int captureIndex = -1;
    bool capturePad = false;
    int spinnerAccum = 0;

    // Audio & Rewind & TAS
    std::vector<int16_t> pcm;
    double audioPhase = 0.0;
    AcCoupling acFilter;
    cvui::History history;
    int tasMode = 0; // 0=off, 1=recording, 2=playing
    cvui::Movie movie;
    size_t movieCursor = 0;

    // File browser fallback
    bool browserBiosMode = false;
    std::string browserDir;
    std::vector<std::string> browserEntries;
    size_t browserScroll = 0;

    // Frame pacing
    FramePacer::Time nextDeadline{};
    uint64_t fraction = 0;

    Impl(ColecoVision& c, EmulatorConfig& config) : console(c), cfg(config) {
        defaultBindings(binds);
        working = binds;
    }

    ~Impl() {
        shutdown();
    }

    void toast(const std::string& msg, u32 ms = 2400) {
        notice = msg;
        noticeUntil = (s.GetTicks ? s.GetTicks() : 0) + ms;
        dirty = true;
    }

    fs::path desktopConfigPath() const {
        return fs::path(EmulatorConfig::data_dir()) / "desktop.ini";
    }

    void loadDesktopConfig() {
        std::ifstream f(desktopConfigPath());
        if (!f) return;
        std::string tag;
        while (f >> tag) {
            if (tag == "ui") {
                int a = 0, st = 1, ac = 0;
                if (f >> a >> st >> ac) {
                    modern::appearance = std::clamp(a, 0, 2);
                    modern::statusBar = (st != 0);
                    acCoupledAudio = (ac != 0);
                }
            } else if (tag == "bind") {
                int p, i, k, a, b, d;
                if (f >> p >> i >> k >> a >> b >> d) {
                    if (p >= 0 && p < 2 && i >= 0 && i < kActions && k >= 0 && k < 512 &&
                        a >= 0 && a <= 6 && b >= -1 && b < 256 && d >= -1 && d <= 8) {
                        binds[p][i] = {k, desktop::PadBinding(a, b, d)};
                    }
                }
            } else {
                std::string discard;
                std::getline(f, discard);
            }
        }
        working = binds;
    }

    bool saveDesktopConfig() const {
        std::ostringstream o;
        o << "ui " << modern::appearance << " " << (modern::statusBar ? 1 : 0) << " " << (acCoupledAudio ? 1 : 0) << "\n";
        for (int p = 0; p < 2; ++p) {
            for (int i = 0; i < kActions; ++i) {
                const auto& b = binds[p][i];
                o << "bind " << p << " " << i << " " << b.key << " "
                  << b.pad.kind << " " << b.pad.control << " " << b.pad.direction << "\n";
            }
        }
        return cvui::atomicText(desktopConfigPath(), o.str());
    }

    std::string statePath() const {
        fs::path p(currentRomPath.empty() ? "cart" : currentRomPath);
        return (fs::path(EmulatorConfig::states_dir()) /
                (cvui::safeName(p.stem().string()) + ".slot" + std::to_string(cfg.state_slot) + ".state")).string();
    }

    std::string moviePath() const {
        fs::path p(currentRomPath.empty() ? "cart" : currentRomPath);
        return (fs::path(EmulatorConfig::states_dir()) /
                (cvui::safeName(p.stem().string()) + ".ccvtas")).string();
    }

    // ---- Drawing helpers (CipherSMS style) ----
    int textWidth(const std::string& t, int scale = 2) {
        return modern::textCache.width(t, scale);
    }

    void fill(SDL_Rect r, modern::Color c, uint8_t a = 255) {
        s.SetRenderDrawColor(ren, c.r, c.g, c.b, a);
        s.RenderFillRect(ren, &r);
    }

    void outline(SDL_Rect r, modern::Color c, uint8_t a = 255) {
        s.SetRenderDrawColor(ren, c.r, c.g, c.b, a);
        s.RenderDrawRect(ren, &r);
    }

    void drawBitmapText(int x, int y, const std::string& t, int scale, modern::Color c) {
        int cx = x;
        s.SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
        for (char ch : t) {
            const uint8_t* rows = font_glyph_5x7(ch);
            for (int row = 0; row < 7; ++row) {
                uint8_t bits = rows[row];
                for (int col = 0; col < 5; ++col) {
                    if (bits & (1 << (4 - col))) {
                        SDL_Rect px{cx + col * scale, y + row * scale, scale, scale};
                        s.RenderFillRect(ren, &px);
                    }
                }
            }
            cx += 6 * scale;
        }
    }

    void text(int x, int y, std::string t, int scale, modern::Color c, int maxW = 0) {
        if (maxW > 0 && textWidth(t, scale) > maxW) {
            while (!t.empty() && textWidth(t + "...", scale) > maxW) {
                t.pop_back();
            }
            t += "...";
            if (textWidth(t, scale) > maxW) return;
        }
        if (!modern::textCache.draw(s, ren, x, y, t, scale, c)) {
            drawBitmapText(x, y, t, scale, c);
        }
    }

    void button(SDL_Rect r, std::string label, int id, bool primary = false) {
        const auto& th = modern::theme();
        bool hov = pointInRect(mx, my, r);
        fill(r, primary ? (hov ? th.accent : th.selected) : (hov ? th.hover : th.field));
        outline(r, hov || primary ? th.accent : th.border);
        label = modern::labelCase(label);
        int sc = textWidth(label, 2) <= r.w - 14 ? 2 : 1;
        text(r.x + std::max(6, (r.w - textWidth(label, sc)) / 2),
             r.y + (r.h - modern::fontSize(sc)) / 2,
             label, sc, th.text, r.w - 12);
        hits.push_back({r, id});
    }

    void mark(SDL_Rect r, bool on, bool radio = false) {
        const auto& t = modern::theme();
        int cx = r.x + r.w - 18;
        int cy = r.y + r.h / 2;
        if (radio) {
            for (int y = -7; y <= 7; ++y) {
                int x = int(std::sqrt(49 - y * y));
                s.SetRenderDrawColor(ren, t.secondary.r, t.secondary.g, t.secondary.b, 255);
                s.RenderDrawLine(ren, cx - x, cy + y, cx - x, cy + y);
                s.RenderDrawLine(ren, cx + x, cy + y, cx + x, cy + y);
                if (on && std::abs(y) <= 3) {
                    x = int(std::sqrt(9 - y * y));
                    s.SetRenderDrawColor(ren, t.accent.r, t.accent.g, t.accent.b, 255);
                    s.RenderDrawLine(ren, cx - x, cy + y, cx + x, cy + y);
                }
            }
        } else {
            SDL_Rect q{cx - 7, cy - 7, 15, 15};
            fill(q, on ? t.accent : t.field);
            outline(q, on ? t.accent : t.border);
            if (on) {
                s.SetRenderDrawColor(ren, 255, 255, 255, 255);
                s.RenderDrawLine(ren, cx - 4, cy, cx - 1, cy + 3);
                s.RenderDrawLine(ren, cx - 1, cy + 3, cx + 5, cy - 4);
            }
        }
    }

    void heading(const std::string& title, const std::string& sub) {
        const auto& t = modern::theme();
        fill({0, kBarH, w, h - kBarH - kStatusH}, t.surface);
        text(24, kBarH + 18, title, 3, t.accent);
        text(24, kBarH + 48, sub, 2, t.secondary, w - 48);
    }

    void bottom(const std::vector<std::pair<int, std::string>>& btns) {
        if (btns.empty()) return;
        int bw = (w - 40 - int(btns.size() - 1) * 10) / int(btns.size());
        for (size_t i = 0; i < btns.size(); ++i) {
            button({20 + int(i) * (bw + 10), h - kStatusH - 50, bw, 34}, btns[i].second, btns[i].first);
        }
    }

    // ---- Menus ----
    bool isGroup(int id) const {
        return id == CmdGroupSlot || id == CmdGroupSpeed || id == CmdGroupAudio ||
               id == CmdGroupCtrlMode || id == CmdGroupTas;
    }

    void buildMenus() {
        menus = {
            {"File", {
                {CmdOpen, "Open ROM..."},
                {CmdBrowser, "Browse files..."},
                {CmdImportBios, "Import BIOS..."},
                {CmdQuit, "Quit"}
            }},
            {"Emulation", {
                {CmdPause, "Pause / resume"},
                {CmdReset, "Reset"},
                {CmdSave, "Save state"},
                {CmdLoad, "Load state"},
                {CmdGroupSlot, "Save state slot"},
                {CmdGroupSpeed, "Speed"}
            }},
            {"View", {
                {CmdWindow, "Windowed"},
                {CmdFull, "Fullscreen"},
                {CmdStretch, "Fullscreen (stretched)"},
                {CmdScanlines, "CRT scanlines"},
                {CmdSpriteLimit, "4-sprite line limit"},
                {CmdStatusToggle, "Show status bar"},
                {CmdShot, "Screenshot (PNG)"}
            }},
            {"Settings", {
                {CmdPreferences, "Preferences..."},
                {CmdInputConfig, "Controller configuration..."},
                {CmdGroupCtrlMode, "Controller mode"},
                {CmdMute, "Mute"},
                {CmdGroupAudio, "Audio options"}
            }},
            {"Tools", {
                {CmdGroupTas, "TAS recording / playback"},
                {CmdRomInfo, "ROM info"}
            }},
            {"Help", {
                {CmdShortcuts, "Keyboard shortcuts"},
                {CmdAbout, "About CipherColecoVision"}
            }}
        };
    }

    std::vector<std::pair<int, std::string>> subItems(int id) const {
        switch (id) {
            case CmdGroupSpeed:
                return {{CmdSpeed100, "100%"}, {CmdSpeed50, "50%"}, {CmdSpeed25, "25%"}};
            case CmdGroupSlot: {
                std::vector<std::pair<int, std::string>> v;
                for (int i = 0; i < 10; ++i) {
                    v.push_back({CmdSlotBase + i, "Slot " + std::to_string(i + 1)});
                }
                return v;
            }
            case CmdGroupAudio:
                return {
                    {CmdMute, "Mute"},
                    {CmdLpf, "Low-pass filter (LPF)"},
                    {CmdAcAudio, "AC-coupled playback (experimental)"},
                    {CmdVolDown, "Volume down"},
                    {CmdVolUp, "Volume up"}
                };
            case CmdGroupCtrlMode:
                return {
                    {CmdCtrlStd, "Standard controller"},
                    {CmdCtrlSac, "Super Action Controller"},
                    {CmdCtrlWhl, "Roller / Driving Wheel"}
                };
            case CmdGroupTas:
                return {
                    {CmdTasStart, "Record inputs"},
                    {CmdTasStop, "Stop recording"},
                    {CmdTasPlay, "Replay recorded inputs"},
                    {CmdTasStopPlay, "Stop playback"},
                    {CmdTasReset, "Reset before recording"}
                };
            default:
                return {};
        }
    }

    bool radio(int id) const {
        return (id >= CmdAppearanceSystem && id <= CmdAppearanceDark) ||
               (id >= CmdWindow && id <= CmdStretch) ||
               (id >= CmdSpeed100 && id <= CmdSpeed25) ||
               (id >= CmdSlotBase && id < CmdSlotBase + 10) ||
               (id >= CmdCtrlStd && id <= CmdCtrlWhl) ||
               id == CmdNTSC || id == CmdPAL ||
               id == CmdPrefPort1 || id == CmdPrefPort2;
    }

    bool checkable(int id) const {
        return radio(id) || id == CmdStatusToggle || id == CmdScanlines ||
               id == CmdSpriteLimit || id == CmdMute || id == CmdLpf ||
               id == CmdAcAudio || id == CmdPause || id == CmdTasReset;
    }

    bool checked(int id) const {
        if (id >= CmdAppearanceSystem && id <= CmdAppearanceDark) return modern::appearance == (id - CmdAppearanceSystem);
        if (id >= CmdWindow && id <= CmdStretch) return displayMode == (id - CmdWindow);
        if (id == CmdSpeed100) return speed == 100;
        if (id == CmdSpeed50) return speed == 50;
        if (id == CmdSpeed25) return speed == 25;
        if (id >= CmdSlotBase && id < CmdSlotBase + 10) return cfg.state_slot == (id - CmdSlotBase);
        if (id == CmdCtrlStd) return console.input().type() == ControllerType::Standard;
        if (id == CmdCtrlSac) return console.input().type() == ControllerType::SuperAction;
        if (id == CmdCtrlWhl) return console.input().type() == ControllerType::Roller;
        if (id == CmdNTSC) return cfg.standard == VideoStandard::NTSC;
        if (id == CmdPAL) return cfg.standard == VideoStandard::PAL;
        if (id == CmdStatusToggle) return modern::statusBar;
        if (id == CmdScanlines) return cfg.scanlines;
        if (id == CmdSpriteLimit) return cfg.sprite_limit;
        if (id == CmdMute) return cfg.muted;
        if (id == CmdLpf) return cfg.audio_lpf;
        if (id == CmdAcAudio) return acCoupledAudio;
        if (id == CmdPause) return paused;
        if (id == CmdTasReset) return resetBeforeMovie;
        if (id == CmdPrefPort1) return prefPort == 0;
        if (id == CmdPrefPort2) return prefPort == 1;
        return false;
    }

    std::vector<std::pair<int, std::string>> preferenceItems() const {
        switch (prefTab) {
            case 0: // General
                return {
                    {CmdAppearanceSystem, "System appearance"},
                    {CmdAppearanceLight, "Light appearance"},
                    {CmdAppearanceDark, "Dark appearance"},
                    {CmdStatusToggle, "Show status bar"}
                };
            case 1: // Video
                return {
                    {CmdWindow, "Windowed"},
                    {CmdFull, "Fullscreen"},
                    {CmdStretch, "Fullscreen (stretched)"},
                    {CmdScanlines, "CRT scanlines"},
                    {CmdSpriteLimit, "4-sprites-per-line limit (flicker)"}
                };
            case 2: // Audio
                return {
                    {CmdMute, "Mute"},
                    {CmdLpf, "Low-pass filter (~7.5 kHz)"},
                    {CmdAcAudio, "AC-coupled playback (experimental)"},
                    {CmdVolDown, "Volume down"},
                    {CmdVolUp, "Volume up"}
                };
            case 3: // Input
                return {
                    {CmdInputConfig, "Configure bindings..."},
                    {CmdCtrlStd, "Mode: Standard controller"},
                    {CmdCtrlSac, "Mode: Super Action Controller"},
                    {CmdCtrlWhl, "Mode: Roller / Driving Wheel"}
                };
            case 4: // Emulation
                return {
                    {CmdNTSC, "NTSC (60 Hz)"},
                    {CmdPAL, "PAL (50 Hz)"},
                    {CmdSpeed100, "100% speed"},
                    {CmdSpeed50, "50% speed"},
                    {CmdSpeed25, "25% speed"},
                    {CmdSlotBase + 0, "Save slot 1"},
                    {CmdSlotBase + 1, "Save slot 2"},
                    {CmdSlotBase + 2, "Save slot 3"},
                    {CmdSlotBase + 3, "Save slot 4"},
                    {CmdSlotBase + 4, "Save slot 5"},
                    {CmdSlotBase + 5, "Save slot 6"},
                    {CmdSlotBase + 6, "Save slot 7"},
                    {CmdSlotBase + 7, "Save slot 8"},
                    {CmdSlotBase + 8, "Save slot 9"},
                    {CmdSlotBase + 9, "Save slot 10"}
                };
            default: // Hardware
                return {
                    {CmdImportBios, "Import BIOS..."},
                    {CmdRomInfo, "Show ROM info"}
                };
        }
    }

    // ---- Audio / Pacing ----
    void clearAudio() {
        if (audio && s.ClearQueuedAudio) s.ClearQueuedAudio(audio);
        audioPhase = 0.0;
        acFilter.reset();
    }

    void resetClock() {
        nextDeadline = FramePacer::now();
        fraction = 0;
    }

    void queuePcm(const std::vector<int16_t>& buf, int rate) {
        if (!audio || cfg.muted || buf.empty() || !s.QueueAudio || !s.GetQueuedAudioSize) return;
        if (s.GetQueuedAudioSize(audio) > 16000) {
            acFilter.reset();
            return;
        }
        if (rate == 100) {
            if (acCoupledAudio) {
                auto out = buf;
                acFilter.process(out.data(), out.size());
                s.QueueAudio(audio, out.data(), static_cast<Uint32>(out.size() * 2));
            } else {
                s.QueueAudio(audio, buf.data(), static_cast<Uint32>(buf.size() * 2));
            }
            return;
        }
        std::vector<int16_t> out;
        double step = rate / 100.0;
        for (; audioPhase < buf.size(); audioPhase += step) {
            size_t i = static_cast<size_t>(audioPhase);
            double f = audioPhase - i;
            size_t j = std::min(i + 1, buf.size() - 1);
            out.push_back(static_cast<int16_t>(buf[i] * (1.0 - f) + buf[j] * f));
        }
        audioPhase -= buf.size();
        if (!out.empty()) {
            if (acCoupledAudio) acFilter.process(out.data(), out.size());
            s.QueueAudio(audio, out.data(), static_cast<Uint32>(out.size() * 2));
        }
    }

    // ---- Gamepad hot-plug ----
    void refreshPads() {
        for (auto& p : pads) {
            if (p.gamepad && s.GameControllerClose) s.GameControllerClose(p.gamepad);
            else if (p.joystick && s.JoystickClose) s.JoystickClose(p.joystick);
        }
        pads.clear();
        if (!padReady || !s.NumJoysticks) return;
        int count = s.NumJoysticks();
        for (int i = 0; i < count; ++i) {
            desktop::HostController hc;
            if (s.IsGameController && s.IsGameController(i) && s.GameControllerOpen) {
                hc.gamepad = s.GameControllerOpen(i);
                if (hc.gamepad) {
                    hc.mapped = true;
                    hc.joystick = s.GameControllerGetJoystick ? s.GameControllerGetJoystick(hc.gamepad) : nullptr;
                    const char* n = s.GameControllerName ? s.GameControllerName(hc.gamepad) : "Gamepad";
                    hc.name = n ? n : "Gamepad";
                }
            } else if (s.JoystickOpen) {
                hc.joystick = s.JoystickOpen(i);
                if (hc.joystick) {
                    const char* n = s.JoystickNameForIndex ? s.JoystickNameForIndex(i) : "Joystick";
                    hc.name = n ? n : "Joystick";
                }
            }
            if (hc.joystick && s.JoystickInstanceID) {
                hc.instanceId = s.JoystickInstanceID(hc.joystick);
                pads.push_back(std::move(hc));
            }
        }
        if (assigned[0] >= static_cast<int>(pads.size())) assigned[0] = pads.empty() ? -1 : 0;
        if (assigned[1] >= static_cast<int>(pads.size())) assigned[1] = -1;
        if (assigned[0] < 0 && !pads.empty()) assigned[0] = 0;
        if (assigned[1] < 0 && pads.size() > 1 && assigned[0] != 1) assigned[1] = 1;
    }

    bool padActionDown(int port, const desktop::PadBinding& b) const {
        if (b.kind == desktop::PAD_BIND_NONE || port < 0 || port > 1) return false;
        int idx = assigned[port];
        if (idx < 0 || idx >= static_cast<int>(pads.size())) return false;
        const auto& hc = pads[idx];
        switch (b.kind) {
            case desktop::PAD_BIND_GAMEPAD_BUTTON:
                return hc.gamepad && s.GameControllerGetButton && s.GameControllerGetButton(hc.gamepad, b.control) != 0;
            case desktop::PAD_BIND_GAMEPAD_AXIS:
                if (!hc.gamepad || !s.GameControllerGetAxis) return false;
                return b.direction < 0 ? s.GameControllerGetAxis(hc.gamepad, b.control) < -16000
                                       : s.GameControllerGetAxis(hc.gamepad, b.control) > 16000;
            case desktop::PAD_BIND_JOYSTICK_BUTTON:
                return hc.joystick && s.JoystickGetButton && s.JoystickGetButton(hc.joystick, b.control) != 0;
            case desktop::PAD_BIND_JOYSTICK_AXIS:
                if (!hc.joystick || !s.JoystickGetAxis) return false;
                return b.direction < 0 ? s.JoystickGetAxis(hc.joystick, b.control) < -16000
                                       : s.JoystickGetAxis(hc.joystick, b.control) > 16000;
            case desktop::PAD_BIND_JOYSTICK_HAT:
                return hc.joystick && s.JoystickGetHat && (s.JoystickGetHat(hc.joystick, b.control) & b.direction) != 0;
            default:
                return false;
        }
    }

    bool actionDown(int port, int act) const {
        const Uint8* ks = s.GetKeyboardState ? s.GetKeyboardState(nullptr) : nullptr;
        const auto& b = binds[port][act];
        if (ks && b.key > 0 && b.key < 512 && ks[b.key]) return true;
        if (port == 0 && ks) {
            if (act == 0 && ks[SDL_SCANCODE_W]) return true;
            if (act == 1 && ks[SDL_SCANCODE_S]) return true;
            if (act == 2 && ks[SDL_SCANCODE_A]) return true;
            if (act == 3 && ks[SDL_SCANCODE_D]) return true;
            if (act == 4 && (ks[SDL_SCANCODE_SPACE] || ks[SDL_SCANCODE_LCTRL])) return true;
            if (act == 5 && ks[SDL_SCANCODE_LSHIFT]) return true;
        }
        return padActionDown(port, b.pad);
    }

    int8_t readKeypadP1() const {
        const Uint8* ks = s.GetKeyboardState ? s.GetKeyboardState(nullptr) : nullptr;
        if (!ks) return -1;
        if (ks[SDL_SCANCODE_0]) return 0;
        if (ks[SDL_SCANCODE_1]) return 1;
        if (ks[SDL_SCANCODE_2]) return 2;
        if (ks[SDL_SCANCODE_3]) return 3;
        if (ks[SDL_SCANCODE_4]) return 4;
        if (ks[SDL_SCANCODE_5]) return 5;
        if (ks[SDL_SCANCODE_6]) return 6;
        if (ks[SDL_SCANCODE_7]) return 7;
        if (ks[SDL_SCANCODE_8]) return 8;
        if (ks[SDL_SCANCODE_9]) return 9;
        if (ks[SDL_SCANCODE_MINUS]) return 10;  // *
        if (ks[SDL_SCANCODE_EQUALS]) return 11; // #
        return -1;
    }

    // ---- File dialogs & browser ----
    std::string nativeDialog(const std::string& title, const std::string& filter) {
        std::string cmd = "zenity --file-selection --title=\"" + title + "\" --file-filter=\"" + filter + "\" 2>/dev/null";
        FILE* pipe = popen(cmd.c_str(), "r");
        if (!pipe) return "";
        char buf[1024];
        std::string out;
        while (fgets(buf, sizeof(buf), pipe)) out += buf;
        int rc = pclose(pipe);
        if (rc != 0) return "";
        while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
        return out;
    }

    void refreshBrowser(const std::string& dir) {
        browserDir = dir.empty() ? fs::current_path().string() : dir;
        browserEntries.clear();
        browserScroll = 0;
        std::error_code ec;
        std::vector<std::string> dirs, files;
        for (const auto& e : fs::directory_iterator(browserDir, ec)) {
            std::string name = e.path().filename().string();
            if (name.empty() || name[0] == '.') continue;
            if (e.is_directory(ec)) {
                dirs.push_back(name + "/");
            } else {
                std::string ext = e.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return char(std::tolower(c)); });
                if (ext == ".col" || ext == ".rom" || ext == ".bin") files.push_back(name);
            }
        }
        std::sort(dirs.begin(), dirs.end());
        std::sort(files.begin(), files.end());
        browserEntries.insert(browserEntries.end(), dirs.begin(), dirs.end());
        browserEntries.insert(browserEntries.end(), files.begin(), files.end());
    }

    void openBrowser(bool biosMode) {
        browserBiosMode = biosMode;
        refreshBrowser(cfg.last_rom_dir.empty() ? fs::current_path().string() : cfg.last_rom_dir);
        panel = PanelBrowser;
        dirty = true;
    }

    // ---- Actions ----
    void setFullscreen(int mode) {
        displayMode = std::clamp(mode, 0, 2);
        if (win && s.SetWindowFullscreen) {
            s.SetWindowFullscreen(win, displayMode ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
        }
        cfg.fullscreen = (displayMode != 0);
        updateGameRect();
        dirty = true;
    }

    void updateGameRect() {
        if (!console.has_rom()) {
            gameRect = {};
            return;
        }
        int top = displayMode ? 0 : kBarH;
        int availH = std::max(1, displayMode ? h : h - kBarH - (modern::statusBar ? kStatusH : 0));
        double sc = std::min(double(w) / SCREEN_WIDTH, double(availH) / SCREEN_HEIGHT);
        if (sc >= 1.0) sc = std::floor(sc);
        if (displayMode == 2) {
            gameRect = {0, top, w, availH};
        } else {
            int gw = int(SCREEN_WIDTH * sc);
            int gh = int(SCREEN_HEIGHT * sc);
            gameRect = {(w - gw) / 2, top + (availH - gh) / 2, gw, gh};
        }
    }

    void loadRomPath(const std::string& path) {
        std::string err;
        if (!console.load_rom(path, err)) {
            toast("Load failed: " + err, 3500);
            return;
        }
        currentRomPath = path;
        cfg.add_recent_rom(path);
        cfg.last_rom_dir = fs::path(path).parent_path().string();
        cfg.save();
        const auto& info = console.memory().rom_info();
        displayLabel = !info.title.empty() ? info.title : fs::path(path).stem().string();
        paused = false;
        tasMode = 0;
        history.clear();
        clearAudio();
        panel = PanelGame;
        updateGameRect();
        toast("Loaded: " + displayLabel);
    }

    void importBiosPath(const std::string& path) {
        std::string err;
        if (!cfg.import_bios(path, err)) {
            toast("BIOS error: " + err, 3500);
            return;
        }
        if (!console.load_bios(cfg.bios_path, err)) {
            toast("BIOS load failed: " + err, 3500);
            return;
        }
        cfg.save();
        toast("BIOS imported to bios/coleco.rom");
    }

    void actionOpenRom() {
        std::string p = nativeDialog("Open ColecoVision ROM", "ColecoVision ROMs | *.col *.rom *.bin");
        if (!p.empty()) {
            loadRomPath(p);
        } else {
            openBrowser(false);
        }
    }

    void actionImportBios() {
        std::string p = nativeDialog("Import ColecoVision OS7 BIOS (8 KB)", "BIOS ROM | *.rom *.col *.bin");
        if (!p.empty()) {
            importBiosPath(p);
        } else {
            openBrowser(true);
        }
    }

    void saveState() {
        if (!console.has_rom()) { toast("No ROM loaded"); return; }
        std::string err;
        if (console.save_state_file(statePath(), err)) {
            toast("Saved slot " + std::to_string(cfg.state_slot + 1));
        } else {
            toast("Save failed: " + err, 3500);
        }
    }

    void loadState() {
        if (!console.has_rom()) { toast("No ROM loaded"); return; }
        std::string err;
        if (console.load_state_file(statePath(), err)) {
            history.clear();
            clearAudio();
            toast("Loaded slot " + std::to_string(cfg.state_slot + 1));
        } else {
            toast("Load failed: " + err, 3500);
        }
    }

    void screenshot() {
        fs::path out = fs::path(EmulatorConfig::screenshots_dir()) /
                       (cvui::safeName(fs::path(currentRomPath.empty() ? "cv" : currentRomPath).stem().string()) +
                        "_" + std::to_string(console.frame_count()) + ".png");
        if (cvui::writePng(out, console.framebuffer(), SCREEN_WIDTH, SCREEN_HEIGHT)) {
            toast("Saved PNG: " + out.filename().string());
        } else {
            toast("Screenshot failed", 3000);
        }
    }

    void showRomInfo() {
        if (!console.has_rom()) {
            toast(console.has_bios() ? "BIOS loaded (8 KB) | No ROM" : "No BIOS or ROM loaded");
            return;
        }
        const auto& info = console.memory().rom_info();
        std::ostringstream o;
        o << (info.title.empty() ? "Unknown" : info.title)
          << " | " << (info.size / 1024) << " KB"
          << " | CRC32 " << cvui::hex(info.crc32, 8);
        if (info.is_megacart) o << " | MegaCart " << info.num_banks << "x16K";
        toast(o.str(), 4000);
    }

    void startTasRecord() {
        if (!console.has_rom()) { toast("Load a ROM first"); return; }
        if (resetBeforeMovie) console.reset();
        movie = {};
        movie.startState = console.save_state();
        movieCursor = 0;
        tasMode = 1;
        paused = false;
        history.clear();
        toast("TAS recording started");
    }

    void stopTas() {
        if (tasMode == 1) {
            auto bytes = cvui::encodeMovie(movie);
            if (cvui::atomicWrite(moviePath(), bytes)) {
                toast("TAS saved (" + std::to_string(movie.frames.size()) + " frames)");
            } else {
                toast("TAS save failed");
            }
        } else if (tasMode == 2) {
            toast("TAS playback stopped");
        }
        tasMode = 0;
    }

    void startTasPlay() {
        if (!console.has_rom()) { toast("Load a ROM first"); return; }
        auto raw = cvui::readFile(moviePath());
        cvui::Movie loaded;
        if (!cvui::decodeMovie(raw, loaded) || !console.load_state(loaded.startState)) {
            toast("No valid TAS movie for this ROM");
            return;
        }
        movie = std::move(loaded);
        movieCursor = 0;
        tasMode = 2;
        paused = false;
        history.clear();
        clearAudio();
        toast("TAS playback started");
    }

    void applyHardwareCmd(int cmd) {
        if (cmd == CmdNTSC) cfg.standard = VideoStandard::NTSC;
        else if (cmd == CmdPAL) cfg.standard = VideoStandard::PAL;
        console.set_video_standard(cfg.standard);
        cfg.save();
        history.clear();
        clearAudio();
        resetClock();
        toast(cfg.standard == VideoStandard::PAL ? "Video standard: PAL (50 Hz)" : "Video standard: NTSC (60 Hz)");
    }

    void dispatch(int cmd) {
        if (isGroup(cmd)) {
            submenu = cmd;
            subFocus = -1;
            dirty = true;
            return;
        }
        menu = submenu = -1;
        menuFocus = subFocus = -1;
        dirty = true;

        if (cmd >= CmdPrefTabBase && cmd < CmdPrefTabBase + 6) {
            prefTab = cmd - CmdPrefTabBase;
            prefScroll = 0;
            return;
        }
        if (cmd >= CmdSlotBase && cmd < CmdSlotBase + 10) {
            cfg.state_slot = cmd - CmdSlotBase;
            cfg.save();
            toast("Slot " + std::to_string(cfg.state_slot + 1));
            return;
        }
        if (cmd == CmdNTSC || cmd == CmdPAL) {
            if (console.has_rom()) pendingHardware = cmd;
            else applyHardwareCmd(cmd);
            return;
        }

        switch (cmd) {
            case CmdConfirmHardware: {
                int c = pendingHardware;
                pendingHardware = 0;
                if (c) applyHardwareCmd(c);
                break;
            }
            case CmdCancelHardware: pendingHardware = 0; break;
            case CmdOpen: actionOpenRom(); break;
            case CmdBrowser: openBrowser(false); break;
            case CmdImportBios: actionImportBios(); break;
            case CmdQuit: running = false; break;
            case CmdPause: paused = !paused; resetClock(); break;
            case CmdReset:
                console.reset();
                paused = false;
                history.clear();
                clearAudio();
                toast("System reset");
                break;
            case CmdSave: saveState(); break;
            case CmdLoad: loadState(); break;
            case CmdNextSlot:
                cfg.state_slot = (cfg.state_slot + 1) % 10;
                cfg.save();
                toast("Slot " + std::to_string(cfg.state_slot + 1));
                break;
            case CmdWindow: setFullscreen(0); break;
            case CmdFull: setFullscreen(1); break;
            case CmdStretch: setFullscreen(2); break;
            case CmdScanlines:
                cfg.scanlines = !cfg.scanlines;
                cfg.save();
                break;
            case CmdSpriteLimit:
                cfg.sprite_limit = !cfg.sprite_limit;
                console.vdp().set_sprite_limit_enabled(cfg.sprite_limit);
                cfg.save();
                break;
            case CmdStatusToggle:
                modern::statusBar = !modern::statusBar;
                updateGameRect();
                saveDesktopConfig();
                break;
            case CmdShot: screenshot(); break;
            case CmdPreferences: panel = PanelSettings; break;
            case CmdInputConfig: working = binds; captureIndex = -1; panel = PanelController; break;
            case CmdMute:
                cfg.muted = !cfg.muted;
                console.set_audio_muted(cfg.muted);
                clearAudio();
                cfg.save();
                break;
            case CmdLpf:
                cfg.audio_lpf = !cfg.audio_lpf;
                console.set_audio_lpf_enabled(cfg.audio_lpf);
                cfg.save();
                break;
            case CmdAcAudio:
                acCoupledAudio = !acCoupledAudio;
                clearAudio();
                saveDesktopConfig();
                toast(acCoupledAudio ? "AC-coupled audio ON" : "AC-coupled audio OFF");
                break;
            case CmdVolDown:
                cfg.volume = std::max(0.0f, cfg.volume - 0.1f);
                console.set_audio_volume(cfg.volume);
                cfg.save();
                toast("Volume " + std::to_string(int(std::round(cfg.volume * 100))) + "%");
                break;
            case CmdVolUp:
                cfg.volume = std::min(1.0f, cfg.volume + 0.1f);
                console.set_audio_volume(cfg.volume);
                cfg.save();
                toast("Volume " + std::to_string(int(std::round(cfg.volume * 100))) + "%");
                break;
            case CmdCtrlStd: console.input().set_type(ControllerType::Standard); toast("Mode: Standard"); break;
            case CmdCtrlSac: console.input().set_type(ControllerType::SuperAction); toast("Mode: Super Action"); break;
            case CmdCtrlWhl: console.input().set_type(ControllerType::Roller); toast("Mode: Roller / Wheel"); break;
            case CmdSpeed100: speed = 100; resetClock(); break;
            case CmdSpeed50: speed = 50; resetClock(); break;
            case CmdSpeed25: speed = 25; resetClock(); break;
            case CmdTasStart: startTasRecord(); break;
            case CmdTasStop: case CmdTasStopPlay: stopTas(); break;
            case CmdTasPlay: startTasPlay(); break;
            case CmdTasReset: resetBeforeMovie = !resetBeforeMovie; break;
            case CmdRomInfo: showRomInfo(); break;
            case CmdShortcuts: panel = PanelShortcuts; break;
            case CmdAbout: panel = PanelAbout; break;
            case CmdAppearanceSystem:
            case CmdAppearanceLight:
            case CmdAppearanceDark:
                modern::appearance = cmd - CmdAppearanceSystem;
                saveDesktopConfig();
                break;
            case CmdPrefPort1: case CmdPrefPort2: prefPort = cmd - CmdPrefPort1; break;
            case CmdResetBindings: defaultBindings(working); captureIndex = -1; break;
            case CmdUnassign:
                if (captureIndex >= 0) {
                    if (capturePad) working[capturePort][captureIndex].pad = {};
                    else working[capturePort][captureIndex].key = 0;
                    captureIndex = -1;
                }
                break;
            case CmdSaveBindings:
                binds = working;
                toast(saveDesktopConfig() ? "Bindings saved" : "Failed to save bindings");
                break;
            case CmdBack: panel = PanelGame; break;
            default: break;
        }
    }

    // ---- Rendering (CipherSMS Desktop Style) ----
    void drawWelcome() {
        const auto& t = modern::theme();
        fill({0, 0, w, h}, t.surface);
        std::string title = "CipherColecoVision";
        text((w - textWidth(title, 4)) / 2, h / 2 - 84, title, 4, t.text);
        std::string sub = "ColecoVision emulator";
        text((w - textWidth(sub, 2)) / 2, h / 2 - 42, sub, 2, t.secondary);

        std::string biosStatus = console.has_bios()
            ? "BIOS ready: bios/coleco.rom"
            : "BIOS missing — import 8 KB OS7 BIOS to begin";
        text((w - textWidth(biosStatus, 2)) / 2, h / 2 - 10,
             biosStatus, 2, console.has_bios() ? t.success : t.warning);

        if (panel == PanelGame) {
            button({w / 2 - 180, h / 2 + 34, 170, 38}, "Open ROM...", CmdOpen, true);
            button({w / 2 + 10, h / 2 + 34, 170, 38}, "Import BIOS...", CmdImportBios, false);
        }
    }

    void drawSettings() {
        const auto& t = modern::theme();
        fill({0, kBarH, w, h - kBarH - kStatusH}, t.surface);
        int ww = std::min(900, w - 48);
        int x = (w - ww) / 2;
        int y = 52;
        int hh = h - kStatusH - y - 20;
        SDL_Rect box{x, y, ww, hh};
        fill(box, t.panel);
        outline(box, t.border);

        text(x + 18, y + 18, "Preferences", 3, t.text);
        const char* tabs[] = {"General", "Video", "Audio", "Input", "Emulation", "Hardware"};
        const char* descs[] = {
            "Appearance and application chrome. Changes save automatically.",
            "Display modes, scanlines, and sprite limit apply immediately.",
            "Audio volume, low-pass filtering, and experimental AC coupling.",
            "Controller mode and keyboard / gamepad bindings.",
            "Video standard, speed presets, and save-state slots.",
            "BIOS import and loaded cartridge information."
        };
        fill({x + 9, y + 55, 160, hh - 68}, t.surface);
        for (int i = 0; i < 6; ++i) {
            SDL_Rect tr{x + 12, y + 55 + i * 40, 152, 36};
            if (i == prefTab || pointInRect(mx, my, tr)) {
                fill(tr, i == prefTab ? t.selected : t.hover);
            }
            text(tr.x + 12, tr.y + 10, tabs[i], 2, t.text);
            hits.push_back({tr, CmdPrefTabBase + i});
        }

        int rx = x + 186;
        int rw = ww - 204;
        text(rx, y + 18, tabs[prefTab], 3, t.text);
        text(rx, y + 50, descs[prefTab], 2, t.secondary, rw);

        auto items = preferenceItems();
        int visible = std::max(1, (hh - 140) / 34);
        prefScroll = std::clamp(prefScroll, 0, std::max(0, int(items.size()) - visible));
        for (int i = 0; i < visible && i + prefScroll < int(items.size()); ++i) {
            const auto& item = items[i + prefScroll];
            SDL_Rect r{rx, y + 80 + i * 34, rw, 31};
            fill(r, pointInRect(mx, my, r) ? t.hover : (i % 2 == 0 ? t.field : t.panel));
            text(r.x + 10, r.y + 8, item.second, 2, t.text, r.w - 43);
            if (checkable(item.first)) mark(r, checked(item.first), radio(item.first));
            else text(r.x + r.w - 20, r.y + 8, ">", 2, t.secondary);
            hits.push_back({r, item.first});
        }
        if (int(items.size()) > visible) {
            std::string sc = "Scroll to see more (" + std::to_string(prefScroll + 1) + "-" +
                             std::to_string(std::min(int(items.size()), prefScroll + visible)) +
                             " of " + std::to_string(items.size()) + ")";
            text(rx, y + hh - 40, sc, 1, t.secondary, rw - 155);
        }
        button({x + ww - 150, y + hh - 45, 136, 32}, "Close", CmdBack);
    }

    void drawInput() {
        heading("Controller configuration", "Select a keyboard or gamepad binding. Esc cancels capture.");
        const auto& t = modern::theme();
        int cw = (w - 60) / 2;
        for (int p = 0; p < 2; ++p) {
            int x = 20 + p * (cw + 20);
            SDL_Rect card{x, 112, cw, h - kStatusH - 172};
            fill(card, t.panel);
            outline(card, t.border);
            text(x + 12, 124, "Port " + std::to_string(p + 1), 2, t.accent);
            std::string dev = assigned[p] < 0 ? "Keyboard" : pads[assigned[p]].name;
            button({x + 10, 148, cw - 20, 26}, "Device: " + dev, CmdDeviceCycleBase + p);

            int keyX = x + cw * 40 / 100;
            int keyW = cw * 27 / 100;
            int padX = keyX + keyW + 6;
            int padW = x + cw - 10 - padX;
            text(keyX, 182, "Keyboard", 1, t.secondary);
            text(padX, 182, "Gamepad", 1, t.secondary);

            int rh = std::min(34, (h - kStatusH - 255) / kActions);
            for (int i = 0; i < kActions; ++i) {
                int y = 202 + i * rh;
                text(x + 10, y + 6, kActionNames[i], 2, t.text, keyX - x - 14);
                const auto& b = working[p][i];
                bool capK = (capturePort == p && captureIndex == i && !capturePad);
                bool capP = (capturePort == p && captureIndex == i && capturePad);
                button({keyX, y, keyW, rh - 4}, capK ? "Press key" : cvui::scancodeName(b.key), CmdBindBase + p * 100 + i * 2);
                button({padX, y, padW, rh - 4}, capP ? "Press pad" : cvui::padBindingName(b.pad), CmdBindBase + p * 100 + i * 2 + 1);
            }
        }
        bottom({{CmdResetBindings, "Reset defaults"}, {CmdUnassign, "Unassign"}, {CmdSaveBindings, "Save"}, {CmdBack, "Return"}});
    }

    void drawShortcuts() {
        heading("Keyboard shortcuts", "Default bindings. Gameplay keys can be remapped in Settings.");
        const char* keys[] = {
            "Arrow / WASD", "Z, Space, LCtrl / X, LShift", "V / B  |  Q / E",
            "0-9, -, =", "Tab / Ctrl+F1", "O / F3", "F5 / F8 / F7",
            "F12 / F11 / Esc", "Hold R / T"
        };
        const char* acts[] = {
            "Player 1 movement (P2: IJKL)", "Fire 1 / Fire 2 (P2: U / Y)",
            "SAC Fire 3 / 4  |  Spinner Left / Right", "Keypad 0-9, *, #",
            "Keyboard menu bar navigation", "Open ROM / Built-in file browser",
            "Save state / Load state / Cycle slot", "Screenshot (PNG) / Fullscreen / Back",
            "Rewind / Fast-forward (150%)"
        };
        const auto& t = modern::theme();
        int ww = std::min(850, w - 48);
        int x = (w - ww) / 2;
        for (int i = 0; i < 9; ++i) {
            SDL_Rect r{x, kBarH + 86 + i * 38, ww, 34};
            fill(r, i % 2 ? t.panel : t.field);
            text(x + 12, r.y + 9, keys[i], 2, t.text);
            text(x + 280, r.y + 9, acts[i], 2, t.secondary, ww - 294);
        }
        bottom({{CmdBack, "Close"}});
    }

    void drawAbout() {
        heading("About CipherColecoVision", "");
        const auto& t = modern::theme();
        int pw = std::min(720, w - 48);
        int ph = std::min(280, h - kBarH - kStatusH - 80);
        SDL_Rect p{(w - pw) / 2, (h - ph) / 2, pw, ph};
        fill(p, t.panel);
        outline(p, t.border);
        text(p.x + 36, p.y + 42, "CipherColecoVision v0.1", 4, t.accent);
        text(p.x + 36, p.y + 92, "HodgkinsStudios", 2, t.text);
        text(p.x + 36, p.y + 128, "ColecoVision emulator with shared core library", 2, t.secondary);
        text(p.x + 36, p.y + 162, "Data directory: ~/.local/share/HodgkinsStudios/CipherColecoVision/", 1, t.secondary, pw - 72);
        text(p.x + 36, p.y + 194, "Ubuntu / Linux  |  libciphercolecovision_core.so  |  SDL2 dynamic loader", 2, t.warning, pw - 72);
        bottom({{CmdBack, "Return"}});
    }

    void drawBrowser() {
        heading(browserBiosMode ? "Import BIOS" : "Open ROM", browserDir);
        const auto& t = modern::theme();
        int ww = std::min(880, w - 48);
        int x = (w - ww) / 2;
        int top = kBarH + 84;
        int avail = h - kStatusH - top - 70;
        int rowH = 30;
        int visible = std::max(1, avail / rowH);
        button({x, top, 120, 28}, ".. (Parent)", CmdBrowserUp);
        int listTop = top + 36;
        for (int i = 0; i < visible && browserScroll + i < browserEntries.size(); ++i) {
            size_t idx = browserScroll + i;
            SDL_Rect r{x, listTop + i * rowH, ww, rowH - 2};
            fill(r, pointInRect(mx, my, r) ? t.hover : (i % 2 ? t.panel : t.field));
            text(r.x + 10, r.y + 6, browserEntries[idx], 2, t.text, ww - 20);
            hits.push_back({r, CmdBrowserItemBase + int(idx)});
        }
        bottom({{CmdBack, "Cancel"}});
    }

    void drawMenuBar() {
        const auto& t = modern::theme();
        menuHitStart = hits.size();
        if (displayMode && panel == PanelGame && !showMenus && menu < 0) return;

        fill({0, 0, w, kBarH}, t.panel);
        s.SetRenderDrawColor(ren, t.border.r, t.border.g, t.border.b, 255);
        s.RenderDrawLine(ren, 0, kBarH - 1, w, kBarH - 1);

        int x = 8;
        for (size_t i = 0; i < menus.size(); ++i) {
            int ww = textWidth(menus[i].title, 2) + 28;
            SDL_Rect r{x, 3, ww, kBarH - 6};
            if (menu == int(i) || pointInRect(mx, my, r)) {
                fill(r, menu == int(i) ? t.selected : t.hover);
            }
            text(x + 12, 9, menus[i].title, 2, t.text);
            hits.push_back({r, CmdMenuBase + int(i)});
            x += ww;
        }

        if (menu >= 0 && menu < int(menus.size())) {
            int xx = 8;
            for (int i = 0; i < menu; ++i) xx += textWidth(menus[i].title, 2) + 28;
            const auto& m = menus[menu];
            int ww = 280;
            for (const auto& item : m.items) ww = std::max(ww, textWidth(item.second, 2) + 64);
            ww = std::min(ww, w);
            xx = std::clamp(xx, 0, w - ww);
            SDL_Rect drop{xx, kBarH, ww, int(m.items.size()) * kItemH};
            fill(drop, t.panel);
            outline(drop, t.border);

            for (size_t j = 0; j < m.items.size(); ++j) {
                SDL_Rect r{xx, kBarH + int(j) * kItemH, ww, kItemH};
                if (pointInRect(mx, my, r) || menuFocus == int(j)) {
                    fill(r, menuFocus == int(j) ? t.selected : t.hover);
                }
                int id = m.items[j].first;
                bool grp = isGroup(id);
                text(r.x + 10, r.y + 8, m.items[j].second, 2, t.text, ww - 54);
                if (grp) text(r.x + ww - 20, r.y + 8, ">", 2, t.secondary);
                else if (checkable(id)) mark(r, checked(id), radio(id));
                hits.push_back({r, id});

                if (grp && submenu == id) {
                    auto sub = subItems(id);
                    int sw = 250;
                    for (const auto& entry : sub) sw = std::max(sw, textWidth(entry.second, 2) + 64);
                    int sx = xx + ww;
                    if (sx + sw > w) sx = std::max(0, xx - sw);
                    int sy = std::min(r.y, h - int(sub.size()) * kItemH);
                    SDL_Rect sbox{sx, sy, sw, int(sub.size()) * kItemH};
                    fill(sbox, t.panel);
                    outline(sbox, t.border);
                    for (size_t k = 0; k < sub.size(); ++k) {
                        SDL_Rect sr{sx, sy + int(k) * kItemH, sw, kItemH};
                        if (pointInRect(mx, my, sr) || subFocus == int(k)) {
                            fill(sr, subFocus == int(k) ? t.selected : t.hover);
                        }
                        text(sr.x + 10, sr.y + 8, sub[k].second, 2, t.text, sw - 54);
                        if (checkable(sub[k].first)) mark(sr, checked(sub[k].first), radio(sub[k].first));
                        hits.push_back({sr, sub[k].first});
                    }
                }
            }
        }
    }

    void render() {
        if (s.GetWindowSize) s.GetWindowSize(win, &w, &h);
        hits.clear();
        const auto& t = modern::theme();
        fill({0, 0, w, h}, t.surface);

        if (console.has_rom()) {
            if (tex) {
                s.UpdateTexture(tex, nullptr, console.framebuffer(), SCREEN_WIDTH * 4);
                updateGameRect();
                s.RenderCopy(ren, tex, nullptr, &gameRect);
                if (cfg.scanlines) {
                    s.SetRenderDrawColor(ren, 0, 0, 0, 72);
                    for (int y = gameRect.y; y < gameRect.y + gameRect.h; y += 2) {
                        s.RenderDrawLine(ren, gameRect.x, y, gameRect.x + gameRect.w, y);
                    }
                }
            }
        } else {
            drawWelcome();
        }

        if (panel == PanelSettings) drawSettings();
        else if (panel == PanelController) drawInput();
        else if (panel == PanelShortcuts) drawShortcuts();
        else if (panel == PanelAbout) drawAbout();
        else if (panel == PanelBrowser) drawBrowser();

        if ((!displayMode && modern::statusBar) || panel != PanelGame) {
            fill({0, h - kStatusH, w, kStatusH}, t.panel);
            s.SetRenderDrawColor(ren, t.border.r, t.border.g, t.border.b, 255);
            s.RenderDrawLine(ren, 0, h - kStatusH, w, h - kStatusH);
            const char* modeStr = console.input().type() == ControllerType::Standard ? "STD"
                                : console.input().type() == ControllerType::SuperAction ? "SAC" : "WHL";
            std::string st = displayLabel + "  |  Slot " + std::to_string(cfg.state_slot + 1) +
                             "  " + (cfg.standard == VideoStandard::PAL ? "PAL" : "NTSC") +
                             "  " + modeStr + "  " + std::to_string(lastSpeed) + "%" +
                             (cfg.muted ? "  MUTED" : "") +
                             (paused ? "  PAUSED" : "") +
                             (wasRewind ? "  REWIND" : "") +
                             (tasMode == 1 ? "  TAS REC " + std::to_string(movieCursor) :
                              tasMode == 2 ? "  TAS PLAY " + std::to_string(movieCursor) : "");
            text(10, h - kStatusH + 6, st, 2, t.text, w - 20);
        }

        if (noticeUntil && s.GetTicks && Sint32(noticeUntil - s.GetTicks()) > 0) {
            int tw = std::min(w - 20, textWidth(notice, 2) + 30);
            SDL_Rect r{(w - tw) / 2, panel == PanelGame ? h - (displayMode ? 58 : kStatusH + 56) : kBarH + 62, tw, 40};
            fill(r, t.panel);
            outline(r, t.accent);
            text(r.x + 15, r.y + 12, notice, 2, t.text, r.w - 30);
        }

        drawMenuBar();

        if (pendingHardware) {
            hits.clear();
            menuHitStart = 0;
            fill({0, 0, w, h}, {0, 0, 0}, 125);
            SDL_Rect r{(w - 490) / 2, (h - 166) / 2, 490, 166};
            fill(r, t.panel);
            outline(r, t.border);
            text(r.x + 18, r.y + 18, "Apply hardware configuration?", 3, t.text);
            text(r.x + 18, r.y + 60, "Changing NTSC/PAL updates system timing.", 2, t.secondary, r.w - 36);
            button({r.x + 222, r.y + 112, 118, 34}, "Cancel", CmdCancelHardware);
            button({r.x + 352, r.y + 112, 120, 34}, "Apply", CmdConfirmHardware, true);
        }

        s.RenderPresent(ren);
        dirty = false;
    }

    // ---- Events ----
    void handleClick() {
        for (size_t idx = hits.size(); idx-- > 0;) {
            if (menu >= 0 && idx < menuHitStart) continue;
            const auto& hr = hits[idx];
            if (!pointInRect(mx, my, hr.r)) continue;
            int id = hr.action;
            if (id >= CmdBrowserItemBase && id < CmdBrowserUp) {
                size_t bi = size_t(id - CmdBrowserItemBase);
                if (bi < browserEntries.size()) {
                    const std::string& name = browserEntries[bi];
                    fs::path full = fs::path(browserDir) / (name.back() == '/' ? name.substr(0, name.size() - 1) : name);
                    if (name.back() == '/') {
                        refreshBrowser(full.string());
                    } else if (browserBiosMode) {
                        importBiosPath(full.string());
                        panel = PanelGame;
                    } else {
                        loadRomPath(full.string());
                    }
                }
            } else if (id == CmdBrowserUp) {
                refreshBrowser(fs::path(browserDir).parent_path().string());
            } else if (id >= CmdMenuBase) {
                int m = id - CmdMenuBase;
                menu = (menu == m ? -1 : m);
                submenu = -1;
                menuFocus = subFocus = -1;
                clearAudio();
            } else if (id >= CmdBindBase) {
                int q = id - CmdBindBase;
                capturePort = q / 100;
                captureIndex = (q % 100) / 2;
                capturePad = (q % 2) != 0;
            } else if (id >= CmdDeviceCycleBase) {
                int p = id - CmdDeviceCycleBase;
                assigned[p]++;
                if (assigned[p] >= int(pads.size())) assigned[p] = -1;
            } else {
                dispatch(id);
            }
            dirty = true;
            return;
        }
        if (menu >= 0) {
            menu = submenu = -1;
            resetClock();
            dirty = true;
        }
    }

    void capturePadBinding(const desktop::PadBinding& b, int instanceId) {
        if (panel != PanelController || captureIndex < 0 || !capturePad) return;
        for (size_t i = 0; i < pads.size(); ++i) {
            if (pads[i].instanceId == instanceId) {
                assigned[capturePort] = int(i);
                working[capturePort][captureIndex].pad = b;
                captureIndex = -1;
                dirty = true;
                return;
            }
        }
    }

    void handleKey(int k, int mod) {
        dirty = true;
        if (pendingHardware) {
            if (k == SDL_SCANCODE_ESCAPE) dispatch(CmdCancelHardware);
            else if (k == SDL_SCANCODE_RETURN) dispatch(CmdConfirmHardware);
            return;
        }
        if (k == SDL_SCANCODE_ESCAPE) {
            if (captureIndex >= 0) { captureIndex = -1; return; }
            if (menu >= 0) { menu = submenu = -1; menuFocus = subFocus = -1; resetClock(); return; }
            if (panel != PanelGame) { panel = PanelGame; return; }
            setFullscreen(displayMode ? 0 : 1);
            return;
        }
        if (captureIndex >= 0 && !capturePad) {
            working[capturePort][captureIndex].key = k;
            captureIndex = -1;
            return;
        }
        if (k == SDL_SCANCODE_TAB || ((mod & KMOD_CTRL) && k == SDL_SCANCODE_F1)) {
            menu = menu >= 0 ? -1 : 0;
            submenu = -1;
            menuFocus = menu >= 0 ? 0 : -1;
            subFocus = -1;
            clearAudio();
            return;
        }
        if (menu >= 0) {
            const auto& items = menus[menu].items;
            int n = int(items.size());
            if (submenu >= 0) {
                auto sub = subItems(submenu);
                int cnt = int(sub.size());
                if (k == SDL_SCANCODE_LEFT) { submenu = -1; subFocus = -1; }
                else if (k == SDL_SCANCODE_UP || k == SDL_SCANCODE_DOWN) {
                    subFocus = subFocus < 0 ? (k == SDL_SCANCODE_UP ? cnt - 1 : 0)
                                            : (subFocus + (k == SDL_SCANCODE_UP ? cnt - 1 : 1)) % cnt;
                } else if (k == SDL_SCANCODE_RETURN && subFocus >= 0) {
                    dispatch(sub[subFocus].first);
                }
                return;
            }
            if (k == SDL_SCANCODE_UP || k == SDL_SCANCODE_DOWN) {
                menuFocus = menuFocus < 0 ? (k == SDL_SCANCODE_UP ? n - 1 : 0)
                                          : (menuFocus + (k == SDL_SCANCODE_UP ? n - 1 : 1)) % n;
            } else if (k == SDL_SCANCODE_RIGHT || k == SDL_SCANCODE_LEFT) {
                menu = (menu + (k == SDL_SCANCODE_LEFT ? int(menus.size()) - 1 : 1)) % int(menus.size());
                menuFocus = 0;
            } else if (k == SDL_SCANCODE_RETURN && menuFocus >= 0) {
                int id = items[menuFocus].first;
                dispatch(id);
                if (isGroup(id)) subFocus = 0;
            }
            return;
        }
        if (panel == PanelSettings && (k == SDL_SCANCODE_UP || k == SDL_SCANCODE_DOWN)) {
            prefScroll = std::max(0, prefScroll + (k == SDL_SCANCODE_DOWN ? 1 : -1));
            return;
        }
        if (panel != PanelGame) return;

        switch (k) {
            case SDL_SCANCODE_O: actionOpenRom(); break;
            case SDL_SCANCODE_F1: panel = PanelShortcuts; break;
            case SDL_SCANCODE_F2: showRomInfo(); break;
            case SDL_SCANCODE_F3: openBrowser(false); break;
            case SDL_SCANCODE_F5: saveState(); break;
            case SDL_SCANCODE_F6:
                if (console.input().type() == ControllerType::Standard) dispatch(CmdCtrlSac);
                else if (console.input().type() == ControllerType::SuperAction) dispatch(CmdCtrlWhl);
                else dispatch(CmdCtrlStd);
                break;
            case SDL_SCANCODE_F7: dispatch(CmdNextSlot); break;
            case SDL_SCANCODE_F8: loadState(); break;
            case SDL_SCANCODE_F9: dispatch(CmdReset); break;
            case SDL_SCANCODE_F11: setFullscreen(displayMode ? 0 : 1); break;
            case SDL_SCANCODE_F12: screenshot(); break;
            case SDL_SCANCODE_P: dispatch(CmdPause); break;
            case SDL_SCANCODE_M: dispatch(CmdMute); break;
            case 47: dispatch(CmdVolDown); break;
            case 48: dispatch(CmdVolUp); break;
            default: break;
        }
    }

    void pollEvents() {
        SDL_Event e;
        while (s.PollEvent(&e)) {
            switch (e.type) {
                case SDL_QUIT: running = false; break;
                case SDL_WINDOWEVENT:
                    if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                        if (s.GetWindowSize) s.GetWindowSize(win, &w, &h);
                        updateGameRect();
                    } else if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                        focused = false;
                        clearAudio();
                    } else if (e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
                        focused = true;
                        resetClock();
                    } else if (e.window.event == SDL_WINDOWEVENT_CLOSE) {
                        running = false;
                    }
                    dirty = true;
                    break;
                case SDL_MOUSEMOTION:
                    mx = e.motion.x;
                    my = e.motion.y;
                    dx += e.motion.xrel;
                    dy += e.motion.yrel;
                    showMenus = (my < kBarH) || (menu >= 0);
                    dirty = true;
                    break;
                case SDL_MOUSEBUTTONDOWN:
                    if (e.button.button == SDL_BUTTON_LEFT) {
                        mx = e.button.x;
                        my = e.button.y;
                        if (dirty) render();
                        handleClick();
                    }
                    break;
                case SDL_MOUSEWHEEL:
                    if (panel == PanelSettings) prefScroll = std::max(0, prefScroll - e.wheel.y * 3);
                    else if (panel == PanelBrowser) {
                        size_t maxSc = browserEntries.size() > 1 ? browserEntries.size() - 1 : 0;
                        int next = int(browserScroll) - e.wheel.y * 3;
                        browserScroll = size_t(std::clamp(next, 0, int(maxSc)));
                    }
                    dirty = true;
                    break;
                case SDL_DROPFILE:
                    if (e.drop.file) {
                        loadRomPath(e.drop.file);
                        if (s.Free) s.Free(e.drop.file);
                    }
                    break;
                case SDL_CONTROLLERDEVICEADDED:
                case SDL_CONTROLLERDEVICEREMOVED:
                case SDL_JOYDEVICEADDED:
                case SDL_JOYDEVICEREMOVED:
                    refreshPads();
                    break;
                case SDL_CONTROLLERBUTTONDOWN:
                    capturePadBinding({desktop::PAD_BIND_GAMEPAD_BUTTON, e.cbutton.button, 0}, e.cbutton.which);
                    break;
                case SDL_CONTROLLERAXISMOTION:
                    if (std::abs(e.caxis.value) > 20000) {
                        capturePadBinding({desktop::PAD_BIND_GAMEPAD_AXIS, e.caxis.axis, e.caxis.value < 0 ? -1 : 1}, e.caxis.which);
                    }
                    break;
                case SDL_JOYBUTTONDOWN:
                    capturePadBinding({desktop::PAD_BIND_JOYSTICK_BUTTON, e.jbutton.button, 0}, e.jbutton.which);
                    break;
                case SDL_JOYAXISMOTION:
                    if (std::abs(e.jaxis.value) > 20000) {
                        capturePadBinding({desktop::PAD_BIND_JOYSTICK_AXIS, e.jaxis.axis, e.jaxis.value < 0 ? -1 : 1}, e.jaxis.which);
                    }
                    break;
                case SDL_JOYHATMOTION:
                    if (e.jhat.value) {
                        capturePadBinding({desktop::PAD_BIND_JOYSTICK_HAT, e.jhat.hat, e.jhat.value}, e.jhat.which);
                    }
                    break;
                case SDL_KEYDOWN:
                    if (!e.key.repeat) handleKey(e.key.keysym.scancode, e.key.keysym.mod);
                    break;
                default:
                    break;
            }
        }
    }

    void stepFrame() {
        if (!console.has_rom() || !focused || panel != PanelGame || menu >= 0 || pendingHardware || paused) {
            resetClock();
            return;
        }
        const Uint8* ks = s.GetKeyboardState ? s.GetKeyboardState(nullptr) : nullptr;
        bool rw = (ks && ks[SDL_SCANCODE_R]) && tasMode == 0;
        bool ff = (ks && ks[SDL_SCANCODE_T]) && tasMode == 0;
        int rate = ff ? 150 : speed;

        if (rate != lastSpeed || rw != wasRewind) {
            clearAudio();
            lastSpeed = rate;
            wasRewind = rw;
        }

        if (rw) {
            size_t cursor = 0;
            if (history.pop(console, cursor, pcm)) {
                queuePcm(pcm, 100);
                dirty = true;
            }
            return;
        }

        auto& in = console.input();
        if (tasMode == 2) {
            if (movieCursor >= movie.frames.size()) {
                stopTas();
                paused = true;
                return;
            }
            const auto& f = movie.frames[movieCursor++];
            in.player(0).up = f.up != 0; in.player(0).down = f.down != 0;
            in.player(0).left = f.left != 0; in.player(0).right = f.right != 0;
            in.player(0).fire1 = f.fire1 != 0; in.player(0).fire2 = f.fire2 != 0;
            in.player(0).fire3 = f.fire3 != 0; in.player(0).fire4 = f.fire4 != 0;
            in.player(0).keypad.fill(false); if (f.keypad >= 0 && f.keypad < 12) in.player(0).keypad[f.keypad] = true;
            if (f.spinner != 0) in.add_spinner_delta(0, f.spinner);
        } else {
            in.player(0).up = actionDown(0, 0);
            in.player(0).down = actionDown(0, 1);
            in.player(0).left = actionDown(0, 2);
            in.player(0).right = actionDown(0, 3);
            in.player(0).fire1 = actionDown(0, 4);
            in.player(0).fire2 = actionDown(0, 5);
            in.player(0).fire3 = actionDown(0, 6);
            in.player(0).fire4 = actionDown(0, 7);
            { int8_t kp = readKeypadP1(); in.player(0).keypad.fill(false); if (kp >= 0 && kp < 12) in.player(0).keypad[kp] = true; }

            in.player(1).up = actionDown(1, 0);
            in.player(1).down = actionDown(1, 1);
            in.player(1).left = actionDown(1, 2);
            in.player(1).right = actionDown(1, 3);
            in.player(1).fire1 = actionDown(1, 4);
            in.player(1).fire2 = actionDown(1, 5);

            int8_t sp = 0;
            if (ks && ks[SDL_SCANCODE_Q]) sp -= 2;
            if (ks && ks[SDL_SCANCODE_E]) sp += 2;
            if (console.input().type() == ControllerType::Roller && dx != 0) {
                sp = static_cast<int8_t>(std::clamp(dx / 2, -8, 8));
                dx = 0;
            }
            if (sp != 0) in.add_spinner_delta(0, sp);
            spinnerAccum = sp;

            if (tasMode == 1) {
                cvui::MovieFrame mf;
                mf.up = in.player(0).up; mf.down = in.player(0).down; mf.left = in.player(0).left; mf.right = in.player(0).right;
                mf.fire1 = in.player(0).fire1; mf.fire2 = in.player(0).fire2; mf.fire3 = in.player(0).fire3; mf.fire4 = in.player(0).fire4;
                mf.keypad = readKeypadP1();
                mf.spinner = sp;
                movie.frames.push_back(mf);
                movieCursor = movie.frames.size();
                if (movieCursor >= 1000000) stopTas();
            }
        }

        console.run_frame();
        pcm.resize(2048);
        size_t got = console.read_audio_samples(pcm.data(), pcm.size());
        pcm.resize(got);
        queuePcm(pcm, rate);
        if (tasMode == 0) history.push(console, pcm, movieCursor);
        dirty = true;
    }

    bool init() {
        EmulatorConfig::ensure_directories();
        if (!s.load()) {
            std::cerr << "SDL2 runtime not found. Install libsdl2-2.0-0.\n";
            return false;
        }
        if (s.Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
            std::cerr << "SDL_Init failed: " << (s.GetError ? s.GetError() : "unknown") << "\n";
            return false;
        }
        if (s.SetHint) s.SetHint("SDL_RENDER_SCALE_QUALITY", "0");
        padReady = (s.InitSubSystem && s.InitSubSystem(SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) == 0);
        if (s.InitSubSystem && s.InitSubSystem(SDL_INIT_AUDIO) == 0 && s.OpenAudioDevice) {
            SDL_AudioSpec spec{};
            spec.freq = 44100;
            spec.format = SDL_AUDIO_S16SYS;
            spec.channels = 1;
            spec.samples = 512;
            audio = s.OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
            if (audio && s.PauseAudioDevice) s.PauseAudioDevice(audio, 0);
        }

        win = s.CreateWindow("CipherColecoVision", SDL_WINDOWPOS_CENTERED_MASK, SDL_WINDOWPOS_CENTERED_MASK,
                             w, h, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
        if (!win) return false;
        if (s.SetWindowMinimumSize) s.SetWindowMinimumSize(win, 900, 620);
        ren = s.CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
        if (!ren) ren = s.CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
        if (!ren) return false;
        if (s.SetRenderDrawBlendMode) s.SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

        tex = s.CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_WIDTH, SCREEN_HEIGHT);
        if (!tex) return false;

        console.set_audio_sample_rate(44100);
        console.set_audio_volume(cfg.volume);
        console.set_audio_muted(cfg.muted);
        console.set_audio_lpf_enabled(cfg.audio_lpf);

        loadDesktopConfig();
        refreshPads();
        buildMenus();

        if (console.has_rom()) {
            const auto& info = console.memory().rom_info();
            displayLabel = !info.title.empty() ? info.title : "ROM loaded";
        } else if (console.has_bios()) {
            displayLabel = "BIOS ready";
        }

        if (cfg.fullscreen) setFullscreen(1);
        resetClock();
        running = true;
        return true;
    }

    void run() {
        while (running) {
            pollEvents();
            auto now = FramePacer::now();
            if (now >= nextDeadline) {
                stepFrame();
                now = FramePacer::now();
                bool isPal = (cfg.standard == VideoStandard::PAL);
                uint64_t den = FramePacer::denominator(isPal) * uint64_t(std::max(1, lastSpeed));
                uint64_t num = FramePacer::numerator(isPal) * 100ULL + fraction;
                auto dt = FramePacer::Ns(num / den);
                fraction = num % den;
                nextDeadline += dt;
                if (now > nextDeadline && (now - nextDeadline) > dt * 2) {
                    nextDeadline = now;
                    fraction = 0;
                }
            }
            if (dirty || (noticeUntil && s.GetTicks && Sint32(noticeUntil - s.GetTicks()) <= 0)) {
                if (noticeUntil && s.GetTicks && Sint32(noticeUntil - s.GetTicks()) <= 0) noticeUntil = 0;
                render();
            }
            std::this_thread::sleep_until(std::min(nextDeadline, FramePacer::now() + std::chrono::milliseconds(3)));
        }
    }

    void shutdown() {
        if (win) saveDesktopConfig();
        for (auto& p : pads) {
            if (p.gamepad && s.GameControllerClose) s.GameControllerClose(p.gamepad);
            else if (p.joystick && s.JoystickClose) s.JoystickClose(p.joystick);
        }
        pads.clear();
        if (audio && s.CloseAudioDevice) { s.CloseAudioDevice(audio); audio = 0; }
        if (tex && s.DestroyTexture) { s.DestroyTexture(tex); tex = nullptr; }
        if (ren) { modern::textCache.clear(s); if (s.DestroyRenderer) s.DestroyRenderer(ren); ren = nullptr; }
        if (win && s.DestroyWindow) { s.DestroyWindow(win); win = nullptr; }
        if (s.library && s.Quit) s.Quit();
    }
};

SDL2Gui::SDL2Gui(ColecoVision& console, EmulatorConfig& cfg)
    : impl_(new Impl(console, cfg)) {}

SDL2Gui::~SDL2Gui() {
    delete impl_;
}

bool SDL2Gui::init() {
    return impl_->init();
}

void SDL2Gui::run() {
    impl_->run();
}

void SDL2Gui::shutdown() {
    impl_->shutdown();
}

void SDL2Gui::show_toast(const std::string& msg, u32 duration_ms) {
    impl_->toast(msg, duration_ms);
}

} // namespace coleco
