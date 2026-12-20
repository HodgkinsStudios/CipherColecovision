#include "colecovision.h"
#include "config.h"
#ifndef COLECO_HEADLESS_ONLY
#include "sdl2_gui.h"
#endif

#include <iostream>
#include <string>
#include <cstdlib>

namespace {
void print_usage(const char* prog) {
    std::cout << "Usage: " << prog << " [options] [rom_file]\n"
              << "Options:\n"
              << "  --bios <path>         Path to 8 KB ColecoVision OS7 BIOS ROM\n"
              << "  --pal                 Use PAL (50 Hz) timing instead of NTSC (60 Hz)\n"
              << "  --no-scanlines        Disable CRT scanline overlay\n"
              << "  --no-sprite-limit     Disable 4-sprites-per-line flicker limit\n"
              << "  --scale <1..6>        Initial window integer scale (default: 3)\n"
              << "  --headless <frames>   Run N frames without GUI and exit\n"
              << "  --screenshot <path>   Dump final frame as PPM (headless mode)\n"
              << "  --info                Print BIOS/ROM header & CRC32 info and exit\n"
              << "  --help                Show this help\n";
}
} // namespace

int main(int argc, char** argv) {
    coleco::EmulatorConfig cfg;
    cfg.load();

    std::string bios_arg;
    std::string rom_arg;
    std::string screenshot_arg;
    int headless_frames = 0;
    bool show_info = false;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--help" || a == "-h") {
            print_usage(argv[0]);
            return 0;
        } else if (a == "--bios" && i + 1 < argc) {
            bios_arg = argv[++i];
        } else if (a == "--pal") {
            cfg.standard = coleco::VideoStandard::PAL;
        } else if (a == "--no-scanlines") {
            cfg.scanlines = false;
        } else if (a == "--no-sprite-limit") {
            cfg.sprite_limit = false;
        } else if (a == "--scale" && i + 1 < argc) {
            cfg.scale = std::max(1, std::min(6, std::atoi(argv[++i])));
        } else if (a == "--headless" && i + 1 < argc) {
            headless_frames = std::atoi(argv[++i]);
        } else if (a == "--screenshot" && i + 1 < argc) {
            screenshot_arg = argv[++i];
        } else if (a == "--info") {
            show_info = true;
        } else if (!a.empty() && a[0] != '-') {
            rom_arg = a;
        }
    }

    coleco::ColecoVision console;
    console.set_video_standard(cfg.standard);
    console.vdp().set_sprite_limit_enabled(cfg.sprite_limit);

    std::string err;
    std::string bios_to_load = !bios_arg.empty() ? bios_arg : cfg.bios_path;
    if (!bios_to_load.empty()) {
        if (!console.load_bios(bios_to_load, err)) {
            std::cerr << "Warning: " << err << "\n";
        } else {
            cfg.bios_path = bios_to_load;
        }
    }

    if (show_info) {
        if (console.has_bios()) {
            std::cout << "BIOS loaded: 8192 bytes, CRC32=" << std::hex << console.memory().bios_crc32() << std::dec << "\n";
        } else {
            std::cout << "BIOS: not loaded\n";
        }
        if (!rom_arg.empty()) {
            std::string ierr;
            if (!console.load_rom(rom_arg, ierr)) {
                std::cerr << "Error loading ROM: " << ierr << "\n";
                return 1;
            }
            const auto& info = console.memory().rom_info();
            std::cout << "ROM: " << rom_arg << " (" << info.size << " bytes, CRC32="
                      << std::hex << info.crc32 << std::dec << ")\n"
                      << "  Header: " << (info.valid_header ? (info.skip_title_screen ? "55 AA (direct boot)" : "AA 55 (title screen)") : "invalid/unknown") << "\n"
                      << "  Title:  " << (info.title.empty() ? "(none)" : info.title) << "\n"
                      << "  Author: " << (info.author.empty() ? "(none)" : info.author) << "\n"
                      << "  Year:   " << (info.year.empty() ? "(none)" : info.year) << "\n"
                      << "  MegaCart: " << (info.is_megacart ? std::to_string(info.num_banks) + " x 16KB banks" : "no") << "\n";
        }
        return 0;
    }

    if (!rom_arg.empty()) {
        if (!console.load_rom(rom_arg, err)) {
            std::cerr << "Error loading ROM: " << err << "\n";
            return 1;
        }
        cfg.add_recent_rom(rom_arg);
    }

#ifdef COLECO_HEADLESS_ONLY
    if (headless_frames <= 0) headless_frames = 10;
#endif

    if (headless_frames > 0) {
        for (int f = 0; f < headless_frames; ++f) {
            console.run_frame();
        }
        if (!screenshot_arg.empty()) {
            if (!console.save_screenshot_ppm(screenshot_arg, err)) {
                std::cerr << "Screenshot error: " << err << "\n";
                return 1;
            }
            std::cout << "Saved screenshot to " << screenshot_arg << "\n";
        }
        std::cout << "Ran " << headless_frames << " frames (PC=0x"
                  << std::hex << console.cpu().pc << std::dec << ")\n";
        return 0;
    }

#ifndef COLECO_HEADLESS_ONLY
    coleco::SDL2Gui gui(console, cfg);
    if (!gui.init()) return 1;
    gui.run();
    cfg.save();
    return 0;
#else
    return 0;
#endif
}
