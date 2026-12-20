#pragma once

#include "types.h"
#include "core_export.h"

namespace coleco {

struct COLECO_API EmulatorConfig {
    std::string bios_path;
    std::string last_rom_dir;
    std::vector<std::string> recent_roms;
    int   scale          = 3;
    bool  fullscreen     = false;
    bool  scanlines      = true;
    bool  sprite_limit   = true;
    bool  muted          = false;
    bool  audio_lpf      = true;
    int   state_slot     = 0;
    float volume         = 0.7f;
    VideoStandard standard = VideoStandard::NTSC;

    // All generated/imported files live under:
    //   $HOME/.local/share/HodgkinsStudios/CipherColecoVision/
    static std::string data_dir();
    static std::string bios_dir();
    static std::string states_dir();
    static std::string screenshots_dir();
    static std::string default_bios_path();
    static std::string default_config_path();
    static void ensure_directories();

    // Copies an 8 KB BIOS file into bios/coleco.rom and returns the destination path.
    bool import_bios(const std::string& src_path, std::string& error_out);

    bool load(const std::string& path = "");
    bool save(const std::string& path = "") const;
    void add_recent_rom(const std::string& path);
};

} // namespace coleco
