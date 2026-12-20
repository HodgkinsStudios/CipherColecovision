#include "config.h"
#include "platform.h"
#include <cstdlib>
#include <fstream>
#include <algorithm>
#include <filesystem>

namespace coleco {

namespace fs = std::filesystem;

std::string EmulatorConfig::data_dir() {
    return platform::app_data_dir();
}

std::string EmulatorConfig::bios_dir()        { return data_dir() + "/bios"; }
std::string EmulatorConfig::states_dir()      { return data_dir() + "/states"; }
std::string EmulatorConfig::screenshots_dir() { return data_dir() + "/screenshots"; }
std::string EmulatorConfig::default_bios_path()   { return bios_dir() + "/coleco.rom"; }
std::string EmulatorConfig::default_config_path() { return data_dir() + "/config.ini"; }

void EmulatorConfig::ensure_directories() {
    platform::ensure_dir(data_dir());
    platform::ensure_dir(bios_dir());
    platform::ensure_dir(states_dir());
    platform::ensure_dir(screenshots_dir());
}

bool EmulatorConfig::import_bios(const std::string& src_path, std::string& error_out) {
    ensure_directories();
    std::ifstream ifs(src_path, std::ios::binary | std::ios::ate);
    if (!ifs) {
        error_out = "Cannot open BIOS file: " + src_path;
        return false;
    }
    auto sz = ifs.tellg();
    if (sz != 8192) {
        error_out = "Invalid BIOS size (expected 8192 bytes, got " + std::to_string(sz) + ")";
        return false;
    }
    std::vector<u8> buf(8192);
    ifs.seekg(0, std::ios::beg);
    if (!ifs.read(reinterpret_cast<char*>(buf.data()), 8192)) {
        error_out = "Failed to read BIOS file: " + src_path;
        return false;
    }

    std::string dst = default_bios_path();
    std::ofstream ofs(dst, std::ios::binary | std::ios::trunc);
    if (!ofs) {
        error_out = "Cannot write imported BIOS to: " + dst;
        return false;
    }
    ofs.write(reinterpret_cast<const char*>(buf.data()), 8192);
    if (!ofs) {
        error_out = "Failed writing imported BIOS to: " + dst;
        return false;
    }
    bios_path = dst;
    return true;
}

bool EmulatorConfig::load(const std::string& path) {
    ensure_directories();
    std::string p = path.empty() ? default_config_path() : path;
    std::ifstream ifs(p);
    if (!ifs) {
        // Auto-detect already-imported BIOS if no config exists yet
        std::error_code ec;
        if (fs::exists(default_bios_path(), ec)) {
            bios_path = default_bios_path();
        }
        return false;
    }

    recent_roms.clear();
    std::string line;
    while (std::getline(ifs, line)) {
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);

        if (key == "bios_path")         bios_path = val;
        else if (key == "last_rom_dir") last_rom_dir = val;
        else if (key == "recent_rom")   { if (!val.empty()) recent_roms.push_back(val); }
        else if (key == "scale")        scale = std::clamp(std::stoi(val), 1, 6);
        else if (key == "fullscreen")   fullscreen = (val == "1" || val == "true");
        else if (key == "scanlines")    scanlines = (val == "1" || val == "true");
        else if (key == "sprite_limit") sprite_limit = (val == "1" || val == "true");
        else if (key == "muted")        muted = (val == "1" || val == "true");
        else if (key == "audio_lpf")    audio_lpf = (val == "1" || val == "true");
        else if (key == "state_slot")   state_slot = std::clamp(std::stoi(val), 0, 9);
        else if (key == "volume")       volume = std::clamp(std::stof(val), 0.0f, 1.0f);
        else if (key == "standard")     standard = (val == "PAL") ? VideoStandard::PAL : VideoStandard::NTSC;
    }

    std::error_code ec;
    if (bios_path.empty() && fs::exists(default_bios_path(), ec)) {
        bios_path = default_bios_path();
    }
    return true;
}

bool EmulatorConfig::save(const std::string& path) const {
    ensure_directories();
    std::string p = path.empty() ? default_config_path() : path;
    std::error_code ec;
    auto parent = fs::path(p).parent_path();
    if (!parent.empty()) fs::create_directories(parent, ec);

    std::ofstream ofs(p, std::ios::trunc);
    if (!ofs) return false;

    ofs << "# CipherColecoVision Configuration\n";
    ofs << "bios_path=" << bios_path << "\n";
    ofs << "last_rom_dir=" << last_rom_dir << "\n";
    ofs << "scale=" << scale << "\n";
    ofs << "fullscreen=" << (fullscreen ? 1 : 0) << "\n";
    ofs << "scanlines=" << (scanlines ? 1 : 0) << "\n";
    ofs << "sprite_limit=" << (sprite_limit ? 1 : 0) << "\n";
    ofs << "muted=" << (muted ? 1 : 0) << "\n";
    ofs << "audio_lpf=" << (audio_lpf ? 1 : 0) << "\n";
    ofs << "state_slot=" << state_slot << "\n";
    ofs << "volume=" << volume << "\n";
    ofs << "standard=" << (standard == VideoStandard::PAL ? "PAL" : "NTSC") << "\n";
    for (const auto& r : recent_roms) {
        ofs << "recent_rom=" << r << "\n";
    }
    return static_cast<bool>(ofs);
}

void EmulatorConfig::add_recent_rom(const std::string& path) {
    recent_roms.erase(std::remove(recent_roms.begin(), recent_roms.end(), path), recent_roms.end());
    recent_roms.insert(recent_roms.begin(), path);
    if (recent_roms.size() > 8) recent_roms.resize(8);
    last_rom_dir = fs::path(path).parent_path().string();
}

} // namespace coleco
