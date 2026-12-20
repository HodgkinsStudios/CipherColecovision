#pragma once

#include "types.h"
#include "core_export.h"

namespace coleco {

// Zilog Z80A CPU Emulator
// Supports full base, CB, ED, DD (IX), FD (IY), DDCB, FDCB instruction sets,
// undocumented IXH/IXL/IYH/IYL and undocumented F flags (bits 3 & 5),
// accurate IFF1/IFF2, EI delay, HALT, NMI, and INT modes 0/1/2.
class COLECO_API Z80 {
public:
    using MemReadFn  = std::function<u8(u16)>;
    using MemWriteFn = std::function<void(u16, u8)>;
    using IoReadFn   = std::function<u8(u16)>;
    using IoWriteFn  = std::function<void(u16, u8)>;

    // Flag bit masks
    static constexpr u8 FLAG_C  = 0x01; // Carry
    static constexpr u8 FLAG_N  = 0x02; // Add/Subtract
    static constexpr u8 FLAG_PV = 0x04; // Parity/Overflow
    static constexpr u8 FLAG_X  = 0x08; // Undocumented bit 3
    static constexpr u8 FLAG_H  = 0x10; // Half-carry
    static constexpr u8 FLAG_Y  = 0x20; // Undocumented bit 5
    static constexpr u8 FLAG_Z  = 0x40; // Zero
    static constexpr u8 FLAG_S  = 0x80; // Sign

    Z80();

    void attach_bus(MemReadFn mr, MemWriteFn mw, IoReadFn ir, IoWriteFn iw);
    void reset();

    // Execute one instruction and return T-states consumed.
    int step();

    // Trigger maskable interrupt (INT). data_bus used for IM0/IM2.
    void trigger_int(u8 data_bus = 0xFF);
    void clear_int();

    // Trigger non-maskable interrupt (NMI) — edge-triggered.
    // On ColecoVision, the TMS9918A VBlank INT pin is connected here.
    void trigger_nmi();

    bool is_halted() const { return halted_; }
    u64 total_cycles() const { return total_cycles_; }

    // Direct register access (for debugging & unit tests)
    u8  a = 0, f = 0, b = 0, c = 0, d = 0, e = 0, h = 0, l = 0;
    u8  a_ = 0, f_ = 0, b_ = 0, c_ = 0, d_ = 0, e_ = 0, h_ = 0, l_ = 0;
    u16 ix = 0, iy = 0, sp = 0xFFFF, pc = 0;
    u8  i = 0, r = 0;
    u8  im = 0;
    bool iff1 = false, iff2 = false;

    u16 af() const { return static_cast<u16>((a << 8) | f); }
    u16 bc() const { return static_cast<u16>((b << 8) | c); }
    u16 de() const { return static_cast<u16>((d << 8) | e); }
    u16 hl() const { return static_cast<u16>((h << 8) | l); }
    void set_af(u16 v) { a = v >> 8; f = v & 0xFF; }
    void set_bc(u16 v) { b = v >> 8; c = v & 0xFF; }
    void set_de(u16 v) { d = v >> 8; e = v & 0xFF; }
    void set_hl(u16 v) { h = v >> 8; l = v & 0xFF; }

    void save_state(StateWriter& w) const;
    void load_state(StateReader& r);

private:
    MemReadFn  mem_read_;
    MemWriteFn mem_write_;
    IoReadFn   io_read_;
    IoWriteFn  io_write_;

    bool halted_      = false;
    bool nmi_pending_ = false;
    bool int_line_    = false;
    u8   int_data_    = 0xFF;
    bool ei_delay_    = false;
    u64  total_cycles_ = 0;

    u8  rb(u16 addr) { return mem_read_(addr); }
    void wb(u16 addr, u8 val) { mem_write_(addr, val); }
    u16 rw(u16 addr) {
        u16 lo = rb(addr);
        u16 hi = rb(static_cast<u16>(addr + 1));
        return static_cast<u16>(lo | (hi << 8));
    }
    void ww(u16 addr, u16 val) {
        wb(addr, static_cast<u8>(val & 0xFF));
        wb(static_cast<u16>(addr + 1), static_cast<u8>((val >> 8) & 0xFF));
    }
    u8  fetch8() { return rb(pc++); }
    u16 fetch16() { u16 lo = fetch8(); u16 hi = fetch8(); return static_cast<u16>(lo | (hi << 8)); }
    void push16(u16 v) { sp -= 2; ww(sp, v); }
    u16  pop16() { u16 v = rw(sp); sp += 2; return v; }
    void inc_r() { r = static_cast<u8>((r & 0x80) | ((r + 1) & 0x7F)); }

    u8  in_port(u16 port) { return io_read_(port); }
    void out_port(u16 port, u8 val) { io_write_(port, val); }

    // ALU helpers
    u8  parity(u8 v) const;
    void set_szp(u8 v);
    u8  add8(u8 x, u8 y, u8 carry);
    u8  sub8(u8 x, u8 y, u8 carry);
    u8  inc8(u8 x);
    u8  dec8(u8 x);
    void and8(u8 y);
    void xor8(u8 y);
    void or8(u8 y);
    void cp8(u8 y);
    u16 add16(u16 x, u16 y);
    u16 adc16(u16 x, u16 y);
    u16 sbc16(u16 x, u16 y);
    void daa();

    // Rotate/shift helpers
    u8 rlc(u8 v);
    u8 rrc(u8 v);
    u8 rl(u8 v);
    u8 rr(u8 v);
    u8 sla(u8 v);
    u8 sra(u8 v);
    u8 sll(u8 v);
    u8 srl(u8 v);

    // Indexed helpers
    u8  get_reg8(int idx, u16& idx_reg, bool use_idx);
    void set_reg8(int idx, u8 val, u16& idx_reg, bool use_idx);
    u16 get_rp(int idx, u16 idx_reg, bool use_idx);
    void set_rp(int idx, u16 val, u16& idx_reg, bool use_idx);
    bool eval_cond(int cc) const;

    // Prefix dispatchers
    int exec_base(u8 op);
    int exec_cb();
    int exec_ed();
    int exec_dd_fd(u16& idx_reg);
    int exec_dd_fd_cb(u16& idx_reg);
};

} // namespace coleco
