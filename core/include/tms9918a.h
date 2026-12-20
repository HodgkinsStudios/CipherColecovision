#pragma once

#include "types.h"
#include "core_export.h"

namespace coleco {

// Texas Instruments TMS9918A (NTSC) / TMS9929A (PAL) Video Display Processor
// Supports Graphics I (Mode 0), Text (Mode 1), Graphics II (Mode 2),
// Multicolor (Mode 3), 32 hardware sprites (8x8 / 16x16, magnification,
// early clock, 4-per-line limit, collision detection), and VBlank interrupt.
class COLECO_API TMS9918A {
public:
    static constexpr int VRAM_SIZE = 16384; // 16 KB

    // Status register bits
    static constexpr u8 STATUS_F  = 0x80; // Vertical blank interrupt flag
    static constexpr u8 STATUS_5S = 0x40; // 5th sprite on scanline flag
    static constexpr u8 STATUS_C  = 0x20; // Sprite collision flag

    TMS9918A();
    void reset();

    // CPU I/O interface
    u8   read_data();          // Port 0xBE (even 0xA0-0xBF)
    void write_data(u8 val);   // Port 0xBE
    u8   read_status();        // Port 0xBF (odd 0xA0-0xBF)
    void write_ctrl(u8 val);   // Port 0xBF

    // Render one scanline (0..191 active area, 192 sets VBlank flag)
    void render_scanline(int line);

    // Current IRQ output state (wired to Z80 NMI on ColecoVision)
    bool irq_pending() const {
        return (status_ & STATUS_F) != 0 && (regs_[1] & 0x20) != 0;
    }

    // 256x192 ARGB8888 framebuffer
    const u32* framebuffer() const { return fb_.data(); }

    // Option to disable the 4-sprites-per-scanline limit (reduces flicker)
    void set_sprite_limit_enabled(bool enabled) { sprite_limit_enabled_ = enabled; }
    bool sprite_limit_enabled() const { return sprite_limit_enabled_; }

    // Direct accessors for debugging & tests
    u8   reg(int idx) const { return regs_[idx & 7]; }
    u8   status() const { return status_; }
    const std::array<u8, VRAM_SIZE>& vram() const { return vram_; }
    u8   read_vram(u16 addr) const { return vram_[addr & 0x3FFF]; }
    void write_vram(u16 addr, u8 val) { vram_[addr & 0x3FFF] = val; }
    static u32 palette_argb(u8 index);

    void save_state(StateWriter& w) const;
    void load_state(StateReader& r);

private:
    std::array<u8, VRAM_SIZE> vram_{};
    std::array<u8, 8> regs_{};
    std::array<u32, SCREEN_WIDTH * SCREEN_HEIGHT> fb_{};

    u8   status_       = 0;
    u16  vram_addr_    = 0;
    u8   read_buffer_  = 0;
    u8   ctrl_latch_   = 0;
    bool second_write_ = false;
    bool sprite_limit_enabled_ = true;

    void render_sprites(int line, std::array<u32, SCREEN_WIDTH>& line_buf);
};

} // namespace coleco
