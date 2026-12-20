#include "tms9918a.h"

namespace coleco {

namespace {
// Standard TMS9918A 16-color palette (ARGB8888)
constexpr u32 TMS_PALETTE[16] = {
    0xFF000000, //  0: Transparent (renders as backdrop)
    0xFF000000, //  1: Black
    0xFF21C842, //  2: Medium Green
    0xFF5EDC78, //  3: Light Green
    0xFF5455ED, //  4: Dark Blue
    0xFF7D76FC, //  5: Light Blue
    0xFFD4524D, //  6: Dark Red
    0xFF42EBF5, //  7: Cyan
    0xFFFC5554, //  8: Medium Red
    0xFFFF7978, //  9: Light Red
    0xFFD4C154, // 10: Dark Yellow
    0xFFE6CE80, // 11: Light Yellow
    0xFF21B03B, // 12: Dark Green
    0xFFC95BBA, // 13: Magenta
    0xFFCCCCCC, // 14: Gray
    0xFFFFFFFF  // 15: White
};
} // namespace

TMS9918A::TMS9918A() {
    reset();
}

void TMS9918A::reset() {
    vram_.fill(0);
    regs_.fill(0);
    fb_.fill(0xFF000000);
    status_       = 0;
    vram_addr_    = 0;
    read_buffer_  = 0;
    ctrl_latch_   = 0;
    second_write_ = false;
}

u32 TMS9918A::palette_argb(u8 index) {
    return TMS_PALETTE[index & 0x0F];
}

u8 TMS9918A::read_data() {
    second_write_ = false;
    u8 val = read_buffer_;
    read_buffer_ = vram_[vram_addr_ & 0x3FFF];
    vram_addr_ = static_cast<u16>((vram_addr_ + 1) & 0x3FFF);
    return val;
}

void TMS9918A::write_data(u8 val) {
    second_write_ = false;
    vram_[vram_addr_ & 0x3FFF] = val;
    read_buffer_ = val;
    vram_addr_ = static_cast<u16>((vram_addr_ + 1) & 0x3FFF);
}

u8 TMS9918A::read_status() {
    second_write_ = false;
    u8 val = status_;
    status_ &= static_cast<u8>(~(STATUS_F | STATUS_5S | STATUS_C));
    status_ &= 0xE0; // Clear 5th sprite index too on status read
    return val;
}

void TMS9918A::write_ctrl(u8 val) {
    if (!second_write_) {
        ctrl_latch_ = val;
        second_write_ = true;
    } else {
        second_write_ = false;
        u8 code = (val >> 6) & 0x03;
        if (code == 0x02) {
            // Register write
            u8 reg_idx = val & 0x07;
            regs_[reg_idx] = ctrl_latch_;
        } else {
            // VRAM address set (read = 0x00, write = 0x01)
            vram_addr_ = static_cast<u16>(ctrl_latch_ | ((val & 0x3F) << 8));
            if (code == 0x00) {
                read_buffer_ = vram_[vram_addr_ & 0x3FFF];
                vram_addr_ = static_cast<u16>((vram_addr_ + 1) & 0x3FFF);
            }
        }
    }
}

void TMS9918A::render_scanline(int line) {
    if (line == 192) {
        status_ |= STATUS_F;
        return;
    }
    if (line < 0 || line >= SCREEN_HEIGHT) return;

    const u8 backdrop_idx = regs_[7] & 0x0F;
    const u32 backdrop = TMS_PALETTE[backdrop_idx];
    const bool display_enabled = (regs_[1] & 0x40) != 0;

    std::array<u32, SCREEN_WIDTH> line_buf;
    if (!display_enabled) {
        line_buf.fill(backdrop);
        u32* dst = fb_.data() + line * SCREEN_WIDTH;
        for (int x = 0; x < SCREEN_WIDTH; ++x) dst[x] = line_buf[x];
        return;
    }

    // Determine video mode: M1 (R1 bit 4), M2 (R1 bit 3), M3 (R0 bit 1)
    const bool m1 = (regs_[1] & 0x10) != 0;
    const bool m2 = (regs_[1] & 0x08) != 0;
    const bool m3 = (regs_[0] & 0x02) != 0;

    const u16 name_table = static_cast<u16>((regs_[2] & 0x0F) << 10);
    const u16 row = static_cast<u16>(line >> 3);
    const u16 row_y = static_cast<u16>(line & 7);

    if (m1 && !m2 && !m3) {
        // Mode 1: Text Mode (40 x 24 characters, 6x8 pixels, 8 px border L/R)
        const u16 pattern_base = static_cast<u16>((regs_[4] & 0x07) << 11);
        const u32 fg = TMS_PALETTE[(regs_[7] >> 4) & 0x0F];
        const u32 bg = backdrop;
        for (int x = 0; x < 8; ++x) line_buf[x] = bg;
        for (int x = 248; x < 256; ++x) line_buf[x] = bg;

        for (int col = 0; col < 40; ++col) {
            u8 ch = vram_[(name_table + row * 40 + col) & 0x3FFF];
            u8 pat = vram_[(pattern_base + ch * 8 + row_y) & 0x3FFF];
            int px = 8 + col * 6;
            for (int bit = 0; bit < 6; ++bit) {
                line_buf[px + bit] = (pat & (0x80 >> bit)) ? fg : bg;
            }
        }
        // Text mode does not display sprites
    } else if (!m1 && m2 && !m3) {
        // Mode 3: Multicolor Mode (64 x 48 chunky 4x4 pixels)
        const u16 pattern_base = static_cast<u16>((regs_[4] & 0x07) << 11);
        const u16 mc_row = static_cast<u16>(((row & 0x03) << 1) | ((line & 4) >> 2));
        for (int col = 0; col < 32; ++col) {
            u8 ch = vram_[(name_table + row * 32 + col) & 0x3FFF];
            u8 color_byte = vram_[(pattern_base + ch * 8 + mc_row) & 0x3FFF];
            u8 c_left  = (color_byte >> 4) & 0x0F;
            u8 c_right = color_byte & 0x0F;
            u32 left_px  = c_left  ? TMS_PALETTE[c_left]  : backdrop;
            u32 right_px = c_right ? TMS_PALETTE[c_right] : backdrop;
            int px = col * 8;
            for (int i = 0; i < 4; ++i) line_buf[px + i] = left_px;
            for (int i = 4; i < 8; ++i) line_buf[px + i] = right_px;
        }
        render_sprites(line, line_buf);
    } else if (!m1 && !m2 && m3) {
        // Mode 2: Graphics II Mode (3 banks of 256 patterns + per-row colors)
        const u16 pattern_base = static_cast<u16>((regs_[4] & 0x04) << 11);
        const u16 color_base   = static_cast<u16>((regs_[3] & 0x80) << 6);
        const u16 pattern_mask = static_cast<u16>(((regs_[4] & 0x03) << 8) | 0xFF);
        const u16 color_mask   = static_cast<u16>(((regs_[3] & 0x7F) << 3) | 0x07);
        const u16 bank_offset  = static_cast<u16>((row >> 3) * 256);

        for (int col = 0; col < 32; ++col) {
            u8 ch = vram_[(name_table + row * 32 + col) & 0x3FFF];
            u16 pat_idx = static_cast<u16>((bank_offset + ch) & pattern_mask);
            u16 col_idx = static_cast<u16>((bank_offset + ch) & color_mask);
            u8 pat = vram_[(pattern_base + pat_idx * 8 + row_y) & 0x3FFF];
            u8 cb  = vram_[(color_base   + col_idx * 8 + row_y) & 0x3FFF];
            u8 fg_idx = (cb >> 4) & 0x0F;
            u8 bg_idx = cb & 0x0F;
            u32 fg = fg_idx ? TMS_PALETTE[fg_idx] : backdrop;
            u32 bg = bg_idx ? TMS_PALETTE[bg_idx] : backdrop;
            int px = col * 8;
            for (int bit = 0; bit < 8; ++bit) {
                line_buf[px + bit] = (pat & (0x80 >> bit)) ? fg : bg;
            }
        }
        render_sprites(line, line_buf);
    } else {
        // Mode 0: Graphics I Mode (32 x 24 tiles, 1 color byte per 8 tiles)
        const u16 pattern_base = static_cast<u16>((regs_[4] & 0x07) << 11);
        const u16 color_base   = static_cast<u16>(regs_[3] << 6);

        for (int col = 0; col < 32; ++col) {
            u8 ch = vram_[(name_table + row * 32 + col) & 0x3FFF];
            u8 pat = vram_[(pattern_base + ch * 8 + row_y) & 0x3FFF];
            u8 cb  = vram_[(color_base   + (ch >> 3)) & 0x3FFF];
            u8 fg_idx = (cb >> 4) & 0x0F;
            u8 bg_idx = cb & 0x0F;
            u32 fg = fg_idx ? TMS_PALETTE[fg_idx] : backdrop;
            u32 bg = bg_idx ? TMS_PALETTE[bg_idx] : backdrop;
            int px = col * 8;
            for (int bit = 0; bit < 8; ++bit) {
                line_buf[px + bit] = (pat & (0x80 >> bit)) ? fg : bg;
            }
        }
        render_sprites(line, line_buf);
    }

    u32* dst = fb_.data() + line * SCREEN_WIDTH;
    for (int x = 0; x < SCREEN_WIDTH; ++x) dst[x] = line_buf[x];
}

void TMS9918A::render_sprites(int line, std::array<u32, SCREEN_WIDTH>& line_buf) {
    const u16 sat_base = static_cast<u16>((regs_[5] & 0x7F) << 7);
    const u16 spt_base = static_cast<u16>((regs_[6] & 0x07) << 11);
    const bool size16  = (regs_[1] & 0x02) != 0;
    const bool mag     = (regs_[1] & 0x01) != 0;
    const int  dim     = size16 ? 16 : 8;
    const int  height  = mag ? dim * 2 : dim;

    std::array<bool, SCREEN_WIDTH> opaque{};
    std::array<bool, SCREEN_WIDTH> drawn{};
    opaque.fill(false);
    drawn.fill(false);

    int visible_count = 0;

    for (int s = 0; s < 32; ++s) {
        const u16 entry = static_cast<u16>(sat_base + s * 4);
        int sy = vram_[entry & 0x3FFF];
        if (sy == 0xD0) break; // End-of-list sentinel

        // Y is offset by -1; 224..255 wrap above top of screen (-32..-1)
        if (sy > 0xD0) sy -= 256;
        sy += 1;

        if (line < sy || line >= sy + height) continue;

        ++visible_count;
        if (visible_count > 4) {
            if ((status_ & STATUS_5S) == 0) {
                status_ = static_cast<u8>((status_ & 0xE0) | STATUS_5S | (s & 0x1F));
            }
            if (sprite_limit_enabled_) break;
        }

        int sx = vram_[(entry + 1) & 0x3FFF];
        u8 pattern = vram_[(entry + 2) & 0x3FFF];
        u8 color_ec = vram_[(entry + 3) & 0x3FFF];
        if (color_ec & 0x80) sx -= 32; // Early clock shifts left 32 px
        u8 color = color_ec & 0x0F;

        int py = line - sy;
        if (mag) py >>= 1;

        if (size16) {
            pattern &= 0xFC;
        }

        const int cols = size16 ? 2 : 1;
        for (int c = 0; c < cols; ++c) {
            u16 pat_addr = static_cast<u16>(spt_base + (pattern + c * 2) * 8 + py);
            u8 bits = vram_[pat_addr & 0x3FFF];
            for (int b = 0; b < 8; ++b) {
                if ((bits & (0x80 >> b)) == 0) continue;
                int x_start = sx + (c * 8 + b) * (mag ? 2 : 1);
                int x_end   = x_start + (mag ? 2 : 1);
                for (int px = x_start; px < x_end; ++px) {
                    if (px < 0 || px >= SCREEN_WIDTH) continue;
                    // Hardware collision sets C even if sprite color is transparent (0)
                    if (opaque[px]) {
                        status_ |= STATUS_C;
                    }
                    opaque[px] = true;
                    if (color != 0 && !drawn[px]) {
                        line_buf[px] = TMS_PALETTE[color];
                        drawn[px] = true;
                    }
                }
            }
        }
    }
}

void TMS9918A::save_state(StateWriter& w) const {
    w.write_bytes(vram_.data(), vram_.size());
    w.write_bytes(regs_.data(), regs_.size());
    w.write_u8(status_);
    w.write_u16(vram_addr_);
    w.write_u8(read_buffer_);
    w.write_u8(ctrl_latch_);
    w.write_bool(second_write_);
}

void TMS9918A::load_state(StateReader& r) {
    r.read_bytes(vram_.data(), vram_.size());
    r.read_bytes(regs_.data(), regs_.size());
    status_       = r.read_u8();
    vram_addr_    = r.read_u16();
    read_buffer_  = r.read_u8();
    ctrl_latch_   = r.read_u8();
    second_write_ = r.read_bool();
}

} // namespace coleco
