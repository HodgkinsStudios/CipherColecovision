#include "colecovision.h"
#include <fstream>
#include <cstring>
#include <algorithm>
#include <vector>

namespace coleco {

namespace {
constexpr u8 STATE_MAGIC[4] = { 'C', 'V', 'S', 'T' };
constexpr u32 STATE_VERSION = 3;
} // namespace

ColecoVision::ColecoVision() {
    cpu_.attach_bus(
        [this](u16 addr)          { return mem_.read(addr); },
        [this](u16 addr, u8 val)  { mem_.write(addr, val); },
        [this](u16 port)          { return io_read(port); },
        [this](u16 port, u8 val)  { io_write(port, val); }
    );
    reset();
}

void ColecoVision::reset() {
    double clk = standard_ == VideoStandard::NTSC ? NTSC_CPU_CLOCK : PAL_CPU_CLOCK;
    mem_.reset();
    vdp_.reset();
    psg_.reset(clk);
    ay_.reset(clk);
    input_.reset();
    cpu_.reset();
    prev_nmi_line_ = false;
    lpf_state_     = 0.0f;
    dc_prev_in_    = 0.0f;
    dc_prev_out_   = 0.0f;
    frame_count_   = 0;
}

void ColecoVision::set_video_standard(VideoStandard std) {
    standard_ = std;
    double clk = std == VideoStandard::NTSC ? NTSC_CPU_CLOCK : PAL_CPU_CLOCK;
    psg_.set_clock(clk);
    ay_.set_clock(clk);
}

void ColecoVision::set_audio_sample_rate(int rate) {
    psg_.set_sample_rate(rate);
    ay_.set_sample_rate(rate);
}

void ColecoVision::set_audio_volume(float vol) {
    psg_.set_volume(vol);
    ay_.set_volume(vol);
}

void ColecoVision::set_audio_muted(bool muted) {
    psg_.set_muted(muted);
    ay_.set_muted(muted);
}

size_t ColecoVision::read_audio_samples(i16* dst, size_t max_samples) {
    size_t n = psg_.read_samples(dst, max_samples);
    if (ay_.active() && n > 0) {
        std::vector<i16> ay_buf(n, 0);
        ay_.read_samples(ay_buf.data(), n);
        for (size_t i = 0; i < n; ++i) {
            i32 mixed = static_cast<i32>(dst[i]) + static_cast<i32>(ay_buf[i]);
            dst[i] = static_cast<i16>(std::clamp(mixed, -32768, 32767));
        }
    } else if (ay_.available_samples() > 0) {
        ay_.clear_buffer();
    }
    // Gentle DC-blocker (~20 Hz) removes static offset from SN76489A tone period 0
    if (n > 0) {
        constexpr float r = 0.997f;
        for (size_t i = 0; i < n; ++i) {
            float x = static_cast<float>(dst[i]);
            float y = x - dc_prev_in_ + r * dc_prev_out_;
            dc_prev_in_ = x;
            dc_prev_out_ = y;
            dst[i] = static_cast<i16>(std::clamp(static_cast<i32>(y), -32768, 32767));
        }
    }
    // Single-pole RC low-pass filter (~7.5 kHz warm RF roll-off at 44.1 kHz)
    if (audio_lpf_ && n > 0) {
        constexpr float alpha = 0.52f;
        for (size_t i = 0; i < n; ++i) {
            lpf_state_ += alpha * (static_cast<float>(dst[i]) - lpf_state_);
            dst[i] = static_cast<i16>(std::clamp(static_cast<i32>(lpf_state_), -32768, 32767));
        }
    }
    return n;
}

bool ColecoVision::load_bios(const std::string& path, std::string& error_out) {
    if (!mem_.load_bios(path, error_out)) return false;
    reset();
    return true;
}

bool ColecoVision::load_bios_data(const u8* data, size_t size) {
    if (!mem_.load_bios_data(data, size)) return false;
    reset();
    return true;
}

bool ColecoVision::load_rom(const std::string& path, std::string& error_out) {
    if (!mem_.load_cart(path, error_out)) return false;
    reset();
    return true;
}

bool ColecoVision::load_rom_data(const u8* data, size_t size) {
    if (!mem_.load_cart_data(data, size)) return false;
    reset();
    return true;
}

void ColecoVision::unload_rom() {
    mem_.unload_cart();
    reset();
}

u8 ColecoVision::io_read(u16 port) {
    u8 p = static_cast<u8>(port & 0xFF);
    if (p == 0x52) {
        // SGM AY-3-8910 data read
        return ay_.read_data();
    }
    switch (p & 0xE0) {
        case 0xA0: // VDP read (0xA0-0xBF)
            if (p & 0x01) {
                u8 st = vdp_.read_status();
                check_nmi();
                return st;
            }
            return vdp_.read_data();
        case 0xE0: // Controller read (0xE0-0xFF)
            return input_.read((p & 0x02) ? 1 : 0);
        default:
            return 0xFF;
    }
}

void ColecoVision::io_write(u16 port, u8 val) {
    u8 p = static_cast<u8>(port & 0xFF);
    // Super Game Module (SGM) dedicated ports
    if (p == 0x50) { ay_.write_addr(val); return; }
    if (p == 0x51) { ay_.write_data(val); return; }
    if (p == 0x53) { mem_.set_sgm_high_ram((val & 0x01) != 0); return; }
    if (p == 0x7F) { mem_.set_sgm_low_ram((val & 0x02) == 0); return; }

    switch (p & 0xE0) {
        case 0x80: // Keypad select (0x80-0x9F)
            input_.select_keypad();
            break;
        case 0xA0: // VDP write (0xA0-0xBF)
            if (p & 0x01) {
                vdp_.write_ctrl(val);
                check_nmi();
            } else {
                vdp_.write_data(val);
            }
            break;
        case 0xC0: // Joystick select (0xC0-0xDF)
            input_.select_joystick();
            break;
        case 0xE0: // SN76489A PSG write (0xE0-0xFF)
            psg_.write(val);
            break;
        default:
            break;
    }
}

void ColecoVision::check_nmi() {
    bool line = vdp_.irq_pending();
    if (line && !prev_nmi_line_) {
        cpu_.trigger_nmi();
    }
    prev_nmi_line_ = line;
}

void ColecoVision::run_frame() {
    const int scanlines = standard_ == VideoStandard::NTSC ? NTSC_SCANLINES : PAL_SCANLINES;
    const int cycles_per_line = standard_ == VideoStandard::NTSC ? CYCLES_PER_LINE_NTSC : CYCLES_PER_LINE_PAL;

    for (int line = 0; line < scanlines; ++line) {
        int line_cycles = 0;
        while (line_cycles < cycles_per_line) {
            int used = cpu_.step();
            line_cycles += used;
            psg_.tick(used);
            if (ay_.active()) ay_.tick(used);
        }
        if ((line & 3) == 0) input_.tick_spinner();
        vdp_.render_scanline(line);
        check_nmi();
    }
    ++frame_count_;
}

std::vector<u8> ColecoVision::save_state() const {
    StateWriter w;
    w.write_bytes(STATE_MAGIC, 4);
    w.write_u32(STATE_VERSION);
    w.write_u8(static_cast<u8>(standard_));
    w.write_bool(prev_nmi_line_);
    cpu_.save_state(w);
    mem_.save_state(w);
    vdp_.save_state(w);
    psg_.save_state(w);
    ay_.save_state(w);
    input_.save_state(w);
    return w.data();
}

bool ColecoVision::load_state(const std::vector<u8>& data) {
    StateReader r(data);
    u8 magic[4]{};
    r.read_bytes(magic, 4);
    if (!r.ok() || std::memcmp(magic, STATE_MAGIC, 4) != 0) return false;
    u32 ver = r.read_u32();
    if (ver != STATE_VERSION) return false;

    standard_ = static_cast<VideoStandard>(r.read_u8() & 1);
    prev_nmi_line_ = r.read_bool();
    cpu_.load_state(r);
    mem_.load_state(r);
    vdp_.load_state(r);
    psg_.load_state(r);
    ay_.load_state(r);
    input_.load_state(r);
    double clk = standard_ == VideoStandard::NTSC ? NTSC_CPU_CLOCK : PAL_CPU_CLOCK;
    psg_.set_clock(clk);
    ay_.set_clock(clk);
    return r.ok();
}

bool ColecoVision::save_state_file(const std::string& path, std::string& error_out) const {
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs) {
        error_out = "Cannot open state file for writing: " + path;
        return false;
    }
    auto data = save_state();
    ofs.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    return static_cast<bool>(ofs);
}

bool ColecoVision::load_state_file(const std::string& path, std::string& error_out) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs) {
        error_out = "Cannot open state file: " + path;
        return false;
    }
    auto sz = ifs.tellg();
    if (sz <= 0) {
        error_out = "State file is empty: " + path;
        return false;
    }
    std::vector<u8> data(static_cast<size_t>(sz));
    ifs.seekg(0, std::ios::beg);
    if (!ifs.read(reinterpret_cast<char*>(data.data()), sz)) {
        error_out = "Failed to read state file: " + path;
        return false;
    }
    if (!load_state(data)) {
        error_out = "Invalid or incompatible save state file";
        return false;
    }
    return true;
}

bool ColecoVision::save_screenshot_ppm(const std::string& path, std::string& error_out) const {
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs) {
        error_out = "Cannot open screenshot file: " + path;
        return false;
    }
    ofs << "P6\n" << SCREEN_WIDTH << " " << SCREEN_HEIGHT << "\n255\n";
    const u32* fb = vdp_.framebuffer();
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; ++i) {
        u32 px = fb[i];
        u8 rgb[3] = {
            static_cast<u8>((px >> 16) & 0xFF),
            static_cast<u8>((px >> 8) & 0xFF),
            static_cast<u8>(px & 0xFF)
        };
        ofs.write(reinterpret_cast<const char*>(rgb), 3);
    }
    return static_cast<bool>(ofs);
}

} // namespace coleco
