#pragma once

#include "colecovision.h"
#include "config.h"
#include <string>

namespace coleco {

// CipherSMS-styled cross-platform desktop frontend for CipherColecoVision.
// Dynamically loads libSDL2-2.0.so.0 at runtime (no libsdl2-dev link dependency),
// optional libcairo.so.2 for crisp sans-serif UI typography (5x7 bitmap fallback),
// and optional libgio-2.0.so.0 for GNOME light/dark theme auto-detection.
class SDL2Gui {
public:
    SDL2Gui(ColecoVision& console, EmulatorConfig& cfg);
    ~SDL2Gui();

    SDL2Gui(const SDL2Gui&) = delete;
    SDL2Gui& operator=(const SDL2Gui&) = delete;

    bool init();
    void run();
    void shutdown();

    void show_toast(const std::string& msg, u32 duration_ms = 2400);

private:
    struct Impl;
    Impl* impl_ = nullptr;
};

} // namespace coleco
