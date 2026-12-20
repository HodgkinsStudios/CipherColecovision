#include "z80.h"
#include <utility>

namespace coleco {

namespace {
constexpr u8 PARITY_TABLE[256] = {
    1,0,0,1,0,1,1,0,0,1,1,0,1,0,0,1, 0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0,
    0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0, 1,0,0,1,0,1,1,0,0,1,1,0,1,0,0,1,
    0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0, 1,0,0,1,0,1,1,0,0,1,1,0,1,0,0,1,
    1,0,0,1,0,1,1,0,0,1,1,0,1,0,0,1, 0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0,
    0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0, 1,0,0,1,0,1,1,0,0,1,1,0,1,0,0,1,
    1,0,0,1,0,1,1,0,0,1,1,0,1,0,0,1, 0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0,
    1,0,0,1,0,1,1,0,0,1,1,0,1,0,0,1, 0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0,
    0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0, 1,0,0,1,0,1,1,0,0,1,1,0,1,0,0,1
};

inline u8 xy_flags(u8 v) {
    return static_cast<u8>(v & (Z80::FLAG_X | Z80::FLAG_Y));
}
} // namespace

Z80::Z80() {
    reset();
}

void Z80::attach_bus(MemReadFn mr, MemWriteFn mw, IoReadFn ir, IoWriteFn iw) {
    mem_read_  = std::move(mr);
    mem_write_ = std::move(mw);
    io_read_   = std::move(ir);
    io_write_  = std::move(iw);
}

void Z80::reset() {
    a = f = b = c = d = e = h = l = 0;
    a_ = f_ = b_ = c_ = d_ = e_ = h_ = l_ = 0;
    ix = iy = 0;
    sp = 0xFFFF;
    pc = 0x0000;
    i = r = 0;
    im = 0;
    iff1 = iff2 = false;
    halted_ = false;
    nmi_pending_ = false;
    int_line_ = false;
    int_data_ = 0xFF;
    ei_delay_ = false;
    total_cycles_ = 0;
}

void Z80::trigger_int(u8 data_bus) {
    int_line_ = true;
    int_data_ = data_bus;
}

void Z80::clear_int() {
    int_line_ = false;
}

void Z80::trigger_nmi() {
    nmi_pending_ = true;
}

u8 Z80::parity(u8 v) const {
    return PARITY_TABLE[v] ? FLAG_PV : 0;
}

void Z80::set_szp(u8 v) {
    f = static_cast<u8>((v & FLAG_S) | (v == 0 ? FLAG_Z : 0) | xy_flags(v) | parity(v));
}

u8 Z80::add8(u8 x, u8 y, u8 carry) {
    u16 sum = static_cast<u16>(x) + y + carry;
    u8 res = static_cast<u8>(sum & 0xFF);
    u8 hf = ((x ^ y ^ res) & 0x10) ? FLAG_H : 0;
    u8 ov = ((~(x ^ y) & (x ^ res)) & 0x80) ? FLAG_PV : 0;
    f = static_cast<u8>((res & FLAG_S) | (res == 0 ? FLAG_Z : 0) | xy_flags(res) | hf | ov | ((sum > 0xFF) ? FLAG_C : 0));
    return res;
}

u8 Z80::sub8(u8 x, u8 y, u8 carry) {
    i32 diff = static_cast<i32>(x) - static_cast<i32>(y) - static_cast<i32>(carry);
    u8 res = static_cast<u8>(diff & 0xFF);
    u8 hf = ((x ^ y ^ res) & 0x10) ? FLAG_H : 0;
    u8 ov = (((x ^ y) & (x ^ res)) & 0x80) ? FLAG_PV : 0;
    f = static_cast<u8>((res & FLAG_S) | (res == 0 ? FLAG_Z : 0) | xy_flags(res) | hf | ov | FLAG_N | ((diff < 0) ? FLAG_C : 0));
    return res;
}

u8 Z80::inc8(u8 x) {
    u8 res = static_cast<u8>(x + 1);
    u8 hf = ((x & 0x0F) == 0x0F) ? FLAG_H : 0;
    u8 ov = (x == 0x7F) ? FLAG_PV : 0;
    f = static_cast<u8>((f & FLAG_C) | (res & FLAG_S) | (res == 0 ? FLAG_Z : 0) | xy_flags(res) | hf | ov);
    return res;
}

u8 Z80::dec8(u8 x) {
    u8 res = static_cast<u8>(x - 1);
    u8 hf = ((x & 0x0F) == 0x00) ? FLAG_H : 0;
    u8 ov = (x == 0x80) ? FLAG_PV : 0;
    f = static_cast<u8>((f & FLAG_C) | (res & FLAG_S) | (res == 0 ? FLAG_Z : 0) | xy_flags(res) | hf | ov | FLAG_N);
    return res;
}

void Z80::and8(u8 y) {
    a &= y;
    set_szp(a);
    f |= FLAG_H;
}

void Z80::xor8(u8 y) {
    a ^= y;
    set_szp(a);
}

void Z80::or8(u8 y) {
    a |= y;
    set_szp(a);
}

void Z80::cp8(u8 y) {
    i32 diff = static_cast<i32>(a) - static_cast<i32>(y);
    u8 res = static_cast<u8>(diff & 0xFF);
    u8 hf = ((a ^ y ^ res) & 0x10) ? FLAG_H : 0;
    u8 ov = (((a ^ y) & (a ^ res)) & 0x80) ? FLAG_PV : 0;
    // Note: CP sets X/Y from operand y, not result!
    f = static_cast<u8>((res & FLAG_S) | (res == 0 ? FLAG_Z : 0) | xy_flags(y) | hf | ov | FLAG_N | ((diff < 0) ? FLAG_C : 0));
}

u16 Z80::add16(u16 x, u16 y) {
    u32 sum = static_cast<u32>(x) + y;
    u16 res = static_cast<u16>(sum & 0xFFFF);
    u8 hf = (((x & 0x0FFF) + (y & 0x0FFF)) > 0x0FFF) ? FLAG_H : 0;
    f = static_cast<u8>((f & (FLAG_S | FLAG_Z | FLAG_PV)) | xy_flags(res >> 8) | hf | ((sum > 0xFFFF) ? FLAG_C : 0));
    return res;
}

u16 Z80::adc16(u16 x, u16 y) {
    u32 c_in = (f & FLAG_C) ? 1 : 0;
    u32 sum = static_cast<u32>(x) + y + c_in;
    u16 res = static_cast<u16>(sum & 0xFFFF);
    u8 hf = (((x & 0x0FFF) + (y & 0x0FFF) + c_in) > 0x0FFF) ? FLAG_H : 0;
    u8 ov = ((~(x ^ y) & (x ^ res)) & 0x8000) ? FLAG_PV : 0;
    f = static_cast<u8>(((res >> 8) & FLAG_S) | (res == 0 ? FLAG_Z : 0) | xy_flags(res >> 8) | hf | ov | ((sum > 0xFFFF) ? FLAG_C : 0));
    return res;
}

u16 Z80::sbc16(u16 x, u16 y) {
    i32 c_in = (f & FLAG_C) ? 1 : 0;
    i32 diff = static_cast<i32>(x) - static_cast<i32>(y) - c_in;
    u16 res = static_cast<u16>(diff & 0xFFFF);
    u8 hf = (((x & 0x0FFF) - (y & 0x0FFF) - c_in) < 0) ? FLAG_H : 0;
    u8 ov = (((x ^ y) & (x ^ res)) & 0x8000) ? FLAG_PV : 0;
    f = static_cast<u8>(((res >> 8) & FLAG_S) | (res == 0 ? FLAG_Z : 0) | xy_flags(res >> 8) | hf | ov | FLAG_N | ((diff < 0) ? FLAG_C : 0));
    return res;
}

void Z80::daa() {
    u8 correction = 0;
    u8 carry = f & FLAG_C;
    u8 half  = f & FLAG_H;
    u8 n     = f & FLAG_N;

    if (half || (!n && (a & 0x0F) > 0x09)) {
        correction |= 0x06;
    }
    if (carry || (!n && a > 0x99)) {
        correction |= 0x60;
        carry = FLAG_C;
    }

    u8 new_h = 0;
    if (n) {
        new_h = (half && (a & 0x0F) < 0x06) ? FLAG_H : 0;
        a = static_cast<u8>(a - correction);
    } else {
        new_h = ((a & 0x0F) > 0x09) ? FLAG_H : 0;
        a = static_cast<u8>(a + correction);
    }
    f = static_cast<u8>((a & FLAG_S) | (a == 0 ? FLAG_Z : 0) | xy_flags(a) | new_h | parity(a) | n | carry);
}

u8 Z80::rlc(u8 v) {
    u8 c_out = (v & 0x80) ? FLAG_C : 0;
    u8 res = static_cast<u8>((v << 1) | (v >> 7));
    set_szp(res);
    f |= c_out;
    return res;
}

u8 Z80::rrc(u8 v) {
    u8 c_out = (v & 0x01) ? FLAG_C : 0;
    u8 res = static_cast<u8>((v >> 1) | (v << 7));
    set_szp(res);
    f |= c_out;
    return res;
}

u8 Z80::rl(u8 v) {
    u8 c_in = (f & FLAG_C) ? 1 : 0;
    u8 c_out = (v & 0x80) ? FLAG_C : 0;
    u8 res = static_cast<u8>((v << 1) | c_in);
    set_szp(res);
    f |= c_out;
    return res;
}

u8 Z80::rr(u8 v) {
    u8 c_in = (f & FLAG_C) ? 0x80 : 0;
    u8 c_out = (v & 0x01) ? FLAG_C : 0;
    u8 res = static_cast<u8>((v >> 1) | c_in);
    set_szp(res);
    f |= c_out;
    return res;
}

u8 Z80::sla(u8 v) {
    u8 c_out = (v & 0x80) ? FLAG_C : 0;
    u8 res = static_cast<u8>(v << 1);
    set_szp(res);
    f |= c_out;
    return res;
}

u8 Z80::sra(u8 v) {
    u8 c_out = (v & 0x01) ? FLAG_C : 0;
    u8 res = static_cast<u8>((v >> 1) | (v & 0x80));
    set_szp(res);
    f |= c_out;
    return res;
}

u8 Z80::sll(u8 v) {
    u8 c_out = (v & 0x80) ? FLAG_C : 0;
    u8 res = static_cast<u8>((v << 1) | 1);
    set_szp(res);
    f |= c_out;
    return res;
}

u8 Z80::srl(u8 v) {
    u8 c_out = (v & 0x01) ? FLAG_C : 0;
    u8 res = static_cast<u8>(v >> 1);
    set_szp(res);
    f |= c_out;
    return res;
}

bool Z80::eval_cond(int cc) const {
    switch (cc & 7) {
        case 0: return (f & FLAG_Z)  == 0; // NZ
        case 1: return (f & FLAG_Z)  != 0; // Z
        case 2: return (f & FLAG_C)  == 0; // NC
        case 3: return (f & FLAG_C)  != 0; // C
        case 4: return (f & FLAG_PV) == 0; // PO
        case 5: return (f & FLAG_PV) != 0; // PE
        case 6: return (f & FLAG_S)  == 0; // P
        case 7: return (f & FLAG_S)  != 0; // M
    }
    return false;
}

u8 Z80::get_reg8(int idx, u16& idx_reg, bool use_idx) {
    switch (idx & 7) {
        case 0: return b;
        case 1: return c;
        case 2: return d;
        case 3: return e;
        case 4: return use_idx ? static_cast<u8>(idx_reg >> 8)   : h;
        case 5: return use_idx ? static_cast<u8>(idx_reg & 0xFF) : l;
        case 6: return rb(use_idx ? idx_reg : hl());
        case 7: return a;
    }
    return 0;
}

void Z80::set_reg8(int idx, u8 val, u16& idx_reg, bool use_idx) {
    switch (idx & 7) {
        case 0: b = val; break;
        case 1: c = val; break;
        case 2: d = val; break;
        case 3: e = val; break;
        case 4: if (use_idx) idx_reg = static_cast<u16>((val << 8) | (idx_reg & 0xFF)); else h = val; break;
        case 5: if (use_idx) idx_reg = static_cast<u16>((idx_reg & 0xFF00) | val); else l = val; break;
        case 6: wb(use_idx ? idx_reg : hl(), val); break;
        case 7: a = val; break;
    }
}

u16 Z80::get_rp(int idx, u16 idx_reg, bool use_idx) {
    switch (idx & 3) {
        case 0: return bc();
        case 1: return de();
        case 2: return use_idx ? idx_reg : hl();
        case 3: return sp;
    }
    return 0;
}

void Z80::set_rp(int idx, u16 val, u16& idx_reg, bool use_idx) {
    switch (idx & 3) {
        case 0: set_bc(val); break;
        case 1: set_de(val); break;
        case 2: if (use_idx) idx_reg = val; else set_hl(val); break;
        case 3: sp = val; break;
    }
}

int Z80::step() {
    // Handle NMI (edge-triggered, higher priority than INT)
    if (nmi_pending_) {
        nmi_pending_ = false;
        halted_ = false;
        iff2 = iff1;
        iff1 = false;
        inc_r();
        push16(pc);
        pc = 0x0066;
        total_cycles_ += 11;
        return 11;
    }

    // Handle maskable INT if enabled and not inside EI delay
    if (int_line_ && iff1 && !ei_delay_) {
        halted_ = false;
        iff1 = iff2 = false;
        inc_r();
        int cycles = 0;
        if (im == 0) {
            // Execute opcode from data bus (typically RST 38h)
            cycles = 2 + exec_base(int_data_);
        } else if (im == 1) {
            push16(pc);
            pc = 0x0038;
            cycles = 13;
        } else {
            push16(pc);
            u16 vec = static_cast<u16>((i << 8) | (int_data_ & 0xFE));
            pc = rw(vec);
            cycles = 19;
        }
        total_cycles_ += static_cast<u64>(cycles);
        return cycles;
    }

    ei_delay_ = false;

    if (halted_) {
        inc_r();
        total_cycles_ += 4;
        return 4;
    }

    inc_r();
    u8 op = fetch8();
    int cycles = exec_base(op);
    total_cycles_ += static_cast<u64>(cycles);
    return cycles;
}

int Z80::exec_base(u8 op) {
    u16 dummy_idx = 0;

    // 0x40 - 0x7F: LD r, r' (and HALT at 0x76)
    if (op >= 0x40 && op <= 0x7F) {
        if (op == 0x76) { halted_ = true; return 4; }
        int dst = (op >> 3) & 7;
        int src = op & 7;
        set_reg8(dst, get_reg8(src, dummy_idx, false), dummy_idx, false);
        return (dst == 6 || src == 6) ? 7 : 4;
    }

    // 0x80 - 0xBF: ALU A, r
    if (op >= 0x80 && op <= 0xBF) {
        int alu = (op >> 3) & 7;
        int src = op & 7;
        u8 v = get_reg8(src, dummy_idx, false);
        switch (alu) {
            case 0: a = add8(a, v, 0); break;
            case 1: a = add8(a, v, (f & FLAG_C) ? 1 : 0); break;
            case 2: a = sub8(a, v, 0); break;
            case 3: a = sub8(a, v, (f & FLAG_C) ? 1 : 0); break;
            case 4: and8(v); break;
            case 5: xor8(v); break;
            case 6: or8(v);  break;
            case 7: cp8(v);  break;
        }
        return (src == 6) ? 7 : 4;
    }

    switch (op) {
        case 0x00: return 4; // NOP
        case 0x01: set_bc(fetch16()); return 10;
        case 0x02: wb(bc(), a); return 7;
        case 0x03: set_bc(static_cast<u16>(bc() + 1)); return 6;
        case 0x04: b = inc8(b); return 4;
        case 0x05: b = dec8(b); return 4;
        case 0x06: b = fetch8(); return 7;
        case 0x07: { // RLCA
            u8 c_out = (a & 0x80) ? FLAG_C : 0;
            a = static_cast<u8>((a << 1) | (a >> 7));
            f = static_cast<u8>((f & (FLAG_S | FLAG_Z | FLAG_PV)) | xy_flags(a) | c_out);
            return 4;
        }
        case 0x08: std::swap(a, a_); std::swap(f, f_); return 4; // EX AF,AF'
        case 0x09: set_hl(add16(hl(), bc())); return 11;
        case 0x0A: a = rb(bc()); return 7;
        case 0x0B: set_bc(static_cast<u16>(bc() - 1)); return 6;
        case 0x0C: c = inc8(c); return 4;
        case 0x0D: c = dec8(c); return 4;
        case 0x0E: c = fetch8(); return 7;
        case 0x0F: { // RRCA
            u8 c_out = (a & 0x01) ? FLAG_C : 0;
            a = static_cast<u8>((a >> 1) | (a << 7));
            f = static_cast<u8>((f & (FLAG_S | FLAG_Z | FLAG_PV)) | xy_flags(a) | c_out);
            return 4;
        }
        case 0x10: { // DJNZ e
            i8 disp = static_cast<i8>(fetch8());
            if (--b != 0) { pc = static_cast<u16>(pc + disp); return 13; }
            return 8;
        }
        case 0x11: set_de(fetch16()); return 10;
        case 0x12: wb(de(), a); return 7;
        case 0x13: set_de(static_cast<u16>(de() + 1)); return 6;
        case 0x14: d = inc8(d); return 4;
        case 0x15: d = dec8(d); return 4;
        case 0x16: d = fetch8(); return 7;
        case 0x17: { // RLA
            u8 c_in = (f & FLAG_C) ? 1 : 0;
            u8 c_out = (a & 0x80) ? FLAG_C : 0;
            a = static_cast<u8>((a << 1) | c_in);
            f = static_cast<u8>((f & (FLAG_S | FLAG_Z | FLAG_PV)) | xy_flags(a) | c_out);
            return 4;
        }
        case 0x18: { i8 disp = static_cast<i8>(fetch8()); pc = static_cast<u16>(pc + disp); return 12; }
        case 0x19: set_hl(add16(hl(), de())); return 11;
        case 0x1A: a = rb(de()); return 7;
        case 0x1B: set_de(static_cast<u16>(de() - 1)); return 6;
        case 0x1C: e = inc8(e); return 4;
        case 0x1D: e = dec8(e); return 4;
        case 0x1E: e = fetch8(); return 7;
        case 0x1F: { // RRA
            u8 c_in = (f & FLAG_C) ? 0x80 : 0;
            u8 c_out = (a & 0x01) ? FLAG_C : 0;
            a = static_cast<u8>((a >> 1) | c_in);
            f = static_cast<u8>((f & (FLAG_S | FLAG_Z | FLAG_PV)) | xy_flags(a) | c_out);
            return 4;
        }
        case 0x20: { i8 disp = static_cast<i8>(fetch8()); if (!(f & FLAG_Z)) { pc = static_cast<u16>(pc + disp); return 12; } return 7; }
        case 0x21: set_hl(fetch16()); return 10;
        case 0x22: ww(fetch16(), hl()); return 16;
        case 0x23: set_hl(static_cast<u16>(hl() + 1)); return 6;
        case 0x24: h = inc8(h); return 4;
        case 0x25: h = dec8(h); return 4;
        case 0x26: h = fetch8(); return 7;
        case 0x27: daa(); return 4;
        case 0x28: { i8 disp = static_cast<i8>(fetch8()); if (f & FLAG_Z) { pc = static_cast<u16>(pc + disp); return 12; } return 7; }
        case 0x29: set_hl(add16(hl(), hl())); return 11;
        case 0x2A: set_hl(rw(fetch16())); return 16;
        case 0x2B: set_hl(static_cast<u16>(hl() - 1)); return 6;
        case 0x2C: l = inc8(l); return 4;
        case 0x2D: l = dec8(l); return 4;
        case 0x2E: l = fetch8(); return 7;
        case 0x2F: a = static_cast<u8>(~a); f = static_cast<u8>((f & (FLAG_S | FLAG_Z | FLAG_PV | FLAG_C)) | xy_flags(a) | FLAG_H | FLAG_N); return 4;
        case 0x30: { i8 disp = static_cast<i8>(fetch8()); if (!(f & FLAG_C)) { pc = static_cast<u16>(pc + disp); return 12; } return 7; }
        case 0x31: sp = fetch16(); return 10;
        case 0x32: wb(fetch16(), a); return 13;
        case 0x33: ++sp; return 6;
        case 0x34: { u16 addr = hl(); wb(addr, inc8(rb(addr))); return 11; }
        case 0x35: { u16 addr = hl(); wb(addr, dec8(rb(addr))); return 11; }
        case 0x36: wb(hl(), fetch8()); return 10;
        case 0x37: f = static_cast<u8>((f & (FLAG_S | FLAG_Z | FLAG_PV)) | xy_flags(a) | FLAG_C); return 4; // SCF
        case 0x38: { i8 disp = static_cast<i8>(fetch8()); if (f & FLAG_C) { pc = static_cast<u16>(pc + disp); return 12; } return 7; }
        case 0x39: set_hl(add16(hl(), sp)); return 11;
        case 0x3A: a = rb(fetch16()); return 13;
        case 0x3B: --sp; return 6;
        case 0x3C: a = inc8(a); return 4;
        case 0x3D: a = dec8(a); return 4;
        case 0x3E: a = fetch8(); return 7;
        case 0x3F: { // CCF
            u8 old_c = (f & FLAG_C) ? FLAG_H : 0;
            u8 new_c = (f & FLAG_C) ? 0 : FLAG_C;
            f = static_cast<u8>((f & (FLAG_S | FLAG_Z | FLAG_PV)) | xy_flags(a) | old_c | new_c);
            return 4;
        }
        // Conditional RET
        case 0xC0: case 0xC8: case 0xD0: case 0xD8:
        case 0xE0: case 0xE8: case 0xF0: case 0xF8:
            if (eval_cond((op >> 3) & 7)) { pc = pop16(); return 11; }
            return 5;
        // POP
        case 0xC1: set_bc(pop16()); return 10;
        case 0xD1: set_de(pop16()); return 10;
        case 0xE1: set_hl(pop16()); return 10;
        case 0xF1: set_af(pop16()); return 10;
        // Conditional JP
        case 0xC2: case 0xCA: case 0xD2: case 0xDA:
        case 0xE2: case 0xEA: case 0xF2: case 0xFA: {
            u16 addr = fetch16();
            if (eval_cond((op >> 3) & 7)) pc = addr;
            return 10;
        }
        case 0xC3: pc = fetch16(); return 10;
        // Conditional CALL
        case 0xC4: case 0xCC: case 0xD4: case 0xDC:
        case 0xE4: case 0xEC: case 0xF4: case 0xFC: {
            u16 addr = fetch16();
            if (eval_cond((op >> 3) & 7)) { push16(pc); pc = addr; return 17; }
            return 10;
        }
        // PUSH
        case 0xC5: push16(bc()); return 11;
        case 0xD5: push16(de()); return 11;
        case 0xE5: push16(hl()); return 11;
        case 0xF5: push16(af()); return 11;
        // Immediate ALU
        case 0xC6: a = add8(a, fetch8(), 0); return 7;
        case 0xCE: a = add8(a, fetch8(), (f & FLAG_C) ? 1 : 0); return 7;
        case 0xD6: a = sub8(a, fetch8(), 0); return 7;
        case 0xDE: a = sub8(a, fetch8(), (f & FLAG_C) ? 1 : 0); return 7;
        case 0xE6: and8(fetch8()); return 7;
        case 0xEE: xor8(fetch8()); return 7;
        case 0xF6: or8(fetch8());  return 7;
        case 0xFE: cp8(fetch8());  return 7;
        // RST
        case 0xC7: case 0xCF: case 0xD7: case 0xDF:
        case 0xE7: case 0xEF: case 0xF7: case 0xFF:
            push16(pc);
            pc = static_cast<u16>(op & 0x38);
            return 11;
        case 0xC9: pc = pop16(); return 10; // RET
        case 0xCB: return exec_cb();
        case 0xCD: { u16 addr = fetch16(); push16(pc); pc = addr; return 17; } // CALL
        case 0xD3: { u8 port = fetch8(); out_port(static_cast<u16>((a << 8) | port), a); return 11; }
        case 0xD9: // EXX
            std::swap(b, b_); std::swap(c, c_);
            std::swap(d, d_); std::swap(e, e_);
            std::swap(h, h_); std::swap(l, l_);
            return 4;
        case 0xDB: { u8 port = fetch8(); a = in_port(static_cast<u16>((a << 8) | port)); return 11; }
        case 0xDD: return exec_dd_fd(ix);
        case 0xE3: { u16 tmp = rw(sp); ww(sp, hl()); set_hl(tmp); return 19; } // EX (SP),HL
        case 0xE9: pc = hl(); return 4; // JP (HL)
        case 0xEB: std::swap(d, h); std::swap(e, l); return 4; // EX DE,HL
        case 0xED: return exec_ed();
        case 0xF3: iff1 = iff2 = false; return 4; // DI
        case 0xF9: sp = hl(); return 6; // LD SP,HL
        case 0xFB: iff1 = iff2 = true; ei_delay_ = true; return 4; // EI
        case 0xFD: return exec_dd_fd(iy);
    }
    return 4;
}

int Z80::exec_cb() {
    inc_r();
    u8 op = fetch8();
    int reg = op & 7;
    int bit = (op >> 3) & 7;
    int grp = (op >> 6) & 3;
    u16 dummy = 0;

    u8 v = get_reg8(reg, dummy, false);
    if (grp == 0) {
        switch (bit) {
            case 0: v = rlc(v); break;
            case 1: v = rrc(v); break;
            case 2: v = rl(v);  break;
            case 3: v = rr(v);  break;
            case 4: v = sla(v); break;
            case 5: v = sra(v); break;
            case 6: v = sll(v); break;
            case 7: v = srl(v); break;
        }
        set_reg8(reg, v, dummy, false);
        return (reg == 6) ? 15 : 8;
    } else if (grp == 1) { // BIT b, r
        u8 z = (v & (1 << bit)) ? 0 : (FLAG_Z | FLAG_PV);
        u8 s = (bit == 7 && (v & 0x80)) ? FLAG_S : 0;
        f = static_cast<u8>((f & FLAG_C) | s | z | FLAG_H | xy_flags(v));
        return (reg == 6) ? 12 : 8;
    } else if (grp == 2) { // RES b, r
        set_reg8(reg, static_cast<u8>(v & ~(1 << bit)), dummy, false);
        return (reg == 6) ? 15 : 8;
    } else { // SET b, r
        set_reg8(reg, static_cast<u8>(v | (1 << bit)), dummy, false);
        return (reg == 6) ? 15 : 8;
    }
}

int Z80::exec_ed() {
    inc_r();
    u8 op = fetch8();
    u16 dummy = 0;

    switch (op) {
        // IN r, (C)
        case 0x40: case 0x48: case 0x50: case 0x58:
        case 0x60: case 0x68: case 0x70: case 0x78: {
            u8 v = in_port(bc());
            u8 old_c = f & FLAG_C;
            set_szp(v);
            f |= old_c;
            if (op != 0x70) set_reg8((op >> 3) & 7, v, dummy, false);
            return 12;
        }
        // OUT (C), r
        case 0x41: case 0x49: case 0x51: case 0x59:
        case 0x61: case 0x69: case 0x71: case 0x79: {
            u8 v = (op == 0x71) ? 0 : get_reg8((op >> 3) & 7, dummy, false);
            out_port(bc(), v);
            return 12;
        }
        // SBC HL, ss
        case 0x42: case 0x52: case 0x62: case 0x72:
            set_hl(sbc16(hl(), get_rp((op >> 4) & 3, 0, false)));
            return 15;
        // ADC HL, ss
        case 0x4A: case 0x5A: case 0x6A: case 0x7A:
            set_hl(adc16(hl(), get_rp((op >> 4) & 3, 0, false)));
            return 15;
        // LD (nn), dd
        case 0x43: case 0x53: case 0x63: case 0x73:
            ww(fetch16(), get_rp((op >> 4) & 3, 0, false));
            return 20;
        // LD dd, (nn)
        case 0x4B: case 0x5B: case 0x6B: case 0x7B:
            set_rp((op >> 4) & 3, rw(fetch16()), dummy, false);
            return 20;
        // NEG
        case 0x44: case 0x4C: case 0x54: case 0x5C:
        case 0x64: case 0x6C: case 0x74: case 0x7C:
            a = sub8(0, a, 0);
            return 8;
        // RETN / RETI
        case 0x45: case 0x55: case 0x65: case 0x75:
        case 0x4D: case 0x5D: case 0x6D: case 0x7D:
            iff1 = iff2;
            pc = pop16();
            return 14;
        // IM 0 / 1 / 2
        case 0x46: case 0x4E: case 0x66: case 0x6E: im = 0; return 8;
        case 0x56: case 0x76: im = 1; return 8;
        case 0x5E: case 0x7E: im = 2; return 8;

        case 0x47: i = a; return 9;  // LD I, A
        case 0x4F: r = a; return 9;  // LD R, A
        case 0x57: { // LD A, I
            a = i;
            f = static_cast<u8>((f & FLAG_C) | (a & FLAG_S) | (a == 0 ? FLAG_Z : 0) | xy_flags(a) | (iff2 ? FLAG_PV : 0));
            return 9;
        }
        case 0x5F: { // LD A, R
            a = r;
            f = static_cast<u8>((f & FLAG_C) | (a & FLAG_S) | (a == 0 ? FLAG_Z : 0) | xy_flags(a) | (iff2 ? FLAG_PV : 0));
            return 9;
        }
        case 0x67: { // RRD
            u8 m = rb(hl());
            u8 old_a = a;
            a = static_cast<u8>((old_a & 0xF0) | (m & 0x0F));
            wb(hl(), static_cast<u8>(((old_a & 0x0F) << 4) | (m >> 4)));
            u8 old_c = f & FLAG_C;
            set_szp(a);
            f |= old_c;
            return 18;
        }
        case 0x6F: { // RLD
            u8 m = rb(hl());
            u8 old_a = a;
            a = static_cast<u8>((old_a & 0xF0) | (m >> 4));
            wb(hl(), static_cast<u8>(((m & 0x0F) << 4) | (old_a & 0x0F)));
            u8 old_c = f & FLAG_C;
            set_szp(a);
            f |= old_c;
            return 18;
        }
        // Block transfer: LDI / LDD / LDIR / LDDR
        case 0xA0: case 0xA8: case 0xB0: case 0xB8: {
            bool dec = (op & 0x08) != 0;
            bool rep = (op & 0x10) != 0;
            u8 v = rb(hl());
            wb(de(), v);
            set_hl(static_cast<u16>(hl() + (dec ? -1 : 1)));
            set_de(static_cast<u16>(de() + (dec ? -1 : 1)));
            set_bc(static_cast<u16>(bc() - 1));
            u8 n = static_cast<u8>(a + v);
            f = static_cast<u8>((f & (FLAG_S | FLAG_Z | FLAG_C)) | (n & FLAG_X) | ((n & 0x02) ? FLAG_Y : 0) | (bc() != 0 ? FLAG_PV : 0));
            if (rep && bc() != 0) { pc -= 2; return 21; }
            return 16;
        }
        // Block compare: CPI / CPD / CPIR / CPDR
        case 0xA1: case 0xA9: case 0xB1: case 0xB9: {
            bool dec = (op & 0x08) != 0;
            bool rep = (op & 0x10) != 0;
            u8 v = rb(hl());
            u8 res = static_cast<u8>(a - v);
            u8 hf = ((a & 0x0F) < (v & 0x0F)) ? FLAG_H : 0;
            set_hl(static_cast<u16>(hl() + (dec ? -1 : 1)));
            set_bc(static_cast<u16>(bc() - 1));
            u8 n = static_cast<u8>(res - (hf ? 1 : 0));
            f = static_cast<u8>((f & FLAG_C) | (res & FLAG_S) | (res == 0 ? FLAG_Z : 0) | hf |
                                (n & FLAG_X) | ((n & 0x02) ? FLAG_Y : 0) | (bc() != 0 ? FLAG_PV : 0) | FLAG_N);
            if (rep && bc() != 0 && res != 0) { pc -= 2; return 21; }
            return 16;
        }
        // Block I/O: INI / IND / INIR / INDR
        case 0xA2: case 0xAA: case 0xB2: case 0xBA: {
            bool dec = (op & 0x08) != 0;
            bool rep = (op & 0x10) != 0;
            u8 v = in_port(bc());
            wb(hl(), v);
            set_hl(static_cast<u16>(hl() + (dec ? -1 : 1)));
            --b;
            f = static_cast<u8>((b == 0 ? FLAG_Z : 0) | FLAG_N | (b & FLAG_S) | xy_flags(b));
            if (rep && b != 0) { pc -= 2; return 21; }
            return 16;
        }
        // Block I/O: OUTI / OUTD / OTIR / OTDR
        case 0xA3: case 0xAB: case 0xB3: case 0xBB: {
            bool dec = (op & 0x08) != 0;
            bool rep = (op & 0x10) != 0;
            u8 v = rb(hl());
            --b;
            out_port(bc(), v);
            set_hl(static_cast<u16>(hl() + (dec ? -1 : 1)));
            f = static_cast<u8>((b == 0 ? FLAG_Z : 0) | FLAG_N | (b & FLAG_S) | xy_flags(b));
            if (rep && b != 0) { pc -= 2; return 21; }
            return 16;
        }
        default:
            return 8; // Undocumented ED NOP
    }
}

int Z80::exec_dd_fd(u16& idx_reg) {
    inc_r();
    u8 op = fetch8();

    if (op == 0xCB) return exec_dd_fd_cb(idx_reg);

    // 0x40-0x7F: LD r, r' (with (IX+d) or IXH/IXL)
    if (op >= 0x40 && op <= 0x7F && op != 0x76) {
        int dst = (op >> 3) & 7;
        int src = op & 7;
        if (dst == 6 || src == 6) {
            i8 disp = static_cast<i8>(fetch8());
            u16 addr = static_cast<u16>(idx_reg + disp);
            if (dst == 6) {
                wb(addr, get_reg8(src, idx_reg, false)); // H/L NOT replaced when (IX+d) used
            } else {
                set_reg8(dst, rb(addr), idx_reg, false);
            }
            return 19;
        }
        set_reg8(dst, get_reg8(src, idx_reg, true), idx_reg, true);
        return 8;
    }

    // 0x80-0xBF: ALU A, r / (IX+d) / IXH / IXL
    if (op >= 0x80 && op <= 0xBF) {
        int alu = (op >> 3) & 7;
        int src = op & 7;
        u8 v = 0;
        int cycles = 8;
        if (src == 6) {
            i8 disp = static_cast<i8>(fetch8());
            v = rb(static_cast<u16>(idx_reg + disp));
            cycles = 19;
        } else {
            v = get_reg8(src, idx_reg, true);
        }
        switch (alu) {
            case 0: a = add8(a, v, 0); break;
            case 1: a = add8(a, v, (f & FLAG_C) ? 1 : 0); break;
            case 2: a = sub8(a, v, 0); break;
            case 3: a = sub8(a, v, (f & FLAG_C) ? 1 : 0); break;
            case 4: and8(v); break;
            case 5: xor8(v); break;
            case 6: or8(v);  break;
            case 7: cp8(v);  break;
        }
        return cycles;
    }

    switch (op) {
        case 0x09: idx_reg = add16(idx_reg, bc()); return 15;
        case 0x19: idx_reg = add16(idx_reg, de()); return 15;
        case 0x21: idx_reg = fetch16(); return 14;
        case 0x22: ww(fetch16(), idx_reg); return 20;
        case 0x23: ++idx_reg; return 10;
        case 0x24: idx_reg = static_cast<u16>((inc8(idx_reg >> 8) << 8) | (idx_reg & 0xFF)); return 8;
        case 0x25: idx_reg = static_cast<u16>((dec8(idx_reg >> 8) << 8) | (idx_reg & 0xFF)); return 8;
        case 0x26: idx_reg = static_cast<u16>((fetch8() << 8) | (idx_reg & 0xFF)); return 11;
        case 0x29: idx_reg = add16(idx_reg, idx_reg); return 15;
        case 0x2A: idx_reg = rw(fetch16()); return 20;
        case 0x2B: --idx_reg; return 10;
        case 0x2C: idx_reg = static_cast<u16>((idx_reg & 0xFF00) | inc8(idx_reg & 0xFF)); return 8;
        case 0x2D: idx_reg = static_cast<u16>((idx_reg & 0xFF00) | dec8(idx_reg & 0xFF)); return 8;
        case 0x2E: idx_reg = static_cast<u16>((idx_reg & 0xFF00) | fetch8()); return 11;
        case 0x34: { i8 disp = static_cast<i8>(fetch8()); u16 addr = static_cast<u16>(idx_reg + disp); wb(addr, inc8(rb(addr))); return 23; }
        case 0x35: { i8 disp = static_cast<i8>(fetch8()); u16 addr = static_cast<u16>(idx_reg + disp); wb(addr, dec8(rb(addr))); return 23; }
        case 0x36: { i8 disp = static_cast<i8>(fetch8()); u8 val = fetch8(); wb(static_cast<u16>(idx_reg + disp), val); return 19; }
        case 0x39: idx_reg = add16(idx_reg, sp); return 15;
        case 0xE1: idx_reg = pop16(); return 14;
        case 0xE3: { u16 tmp = rw(sp); ww(sp, idx_reg); idx_reg = tmp; return 23; }
        case 0xE5: push16(idx_reg); return 15;
        case 0xE9: pc = idx_reg; return 8;
        case 0xF9: sp = idx_reg; return 10;
        // Chained DD/FD prefix
        case 0xDD: return 4 + exec_dd_fd(ix);
        case 0xFD: return 4 + exec_dd_fd(iy);
        default:   return 4 + exec_base(op);
    }
}

int Z80::exec_dd_fd_cb(u16& idx_reg) {
    i8 disp = static_cast<i8>(fetch8());
    u8 op   = fetch8();
    u16 addr = static_cast<u16>(idx_reg + disp);
    u8 v = rb(addr);
    int reg = op & 7;
    int bit = (op >> 3) & 7;
    int grp = (op >> 6) & 3;
    u16 dummy = 0;

    if (grp == 0) {
        switch (bit) {
            case 0: v = rlc(v); break;
            case 1: v = rrc(v); break;
            case 2: v = rl(v);  break;
            case 3: v = rr(v);  break;
            case 4: v = sla(v); break;
            case 5: v = sra(v); break;
            case 6: v = sll(v); break;
            case 7: v = srl(v); break;
        }
        wb(addr, v);
        if (reg != 6) set_reg8(reg, v, dummy, false);
        return 23;
    } else if (grp == 1) { // BIT b, (IX+d)
        u8 z = (v & (1 << bit)) ? 0 : (FLAG_Z | FLAG_PV);
        u8 s = (bit == 7 && (v & 0x80)) ? FLAG_S : 0;
        f = static_cast<u8>((f & FLAG_C) | s | z | FLAG_H | xy_flags(addr >> 8));
        return 20;
    } else if (grp == 2) { // RES b, (IX+d)
        v = static_cast<u8>(v & ~(1 << bit));
        wb(addr, v);
        if (reg != 6) set_reg8(reg, v, dummy, false);
        return 23;
    } else { // SET b, (IX+d)
        v = static_cast<u8>(v | (1 << bit));
        wb(addr, v);
        if (reg != 6) set_reg8(reg, v, dummy, false);
        return 23;
    }
}

void Z80::save_state(StateWriter& w) const {
    w.write_u8(a); w.write_u8(f); w.write_u8(b); w.write_u8(c);
    w.write_u8(d); w.write_u8(e); w.write_u8(h); w.write_u8(l);
    w.write_u8(a_); w.write_u8(f_); w.write_u8(b_); w.write_u8(c_);
    w.write_u8(d_); w.write_u8(e_); w.write_u8(h_); w.write_u8(l_);
    w.write_u16(ix); w.write_u16(iy); w.write_u16(sp); w.write_u16(pc);
    w.write_u8(i); w.write_u8(r); w.write_u8(im);
    w.write_bool(iff1); w.write_bool(iff2);
    w.write_bool(halted_); w.write_bool(nmi_pending_);
    w.write_bool(int_line_); w.write_u8(int_data_);
    w.write_bool(ei_delay_);
}

void Z80::load_state(StateReader& r_in) {
    a = r_in.read_u8(); f = r_in.read_u8(); b = r_in.read_u8(); c = r_in.read_u8();
    d = r_in.read_u8(); e = r_in.read_u8(); h = r_in.read_u8(); l = r_in.read_u8();
    a_ = r_in.read_u8(); f_ = r_in.read_u8(); b_ = r_in.read_u8(); c_ = r_in.read_u8();
    d_ = r_in.read_u8(); e_ = r_in.read_u8(); h_ = r_in.read_u8(); l_ = r_in.read_u8();
    ix = r_in.read_u16(); iy = r_in.read_u16(); sp = r_in.read_u16(); pc = r_in.read_u16();
    i = r_in.read_u8(); r = r_in.read_u8(); im = r_in.read_u8();
    iff1 = r_in.read_bool(); iff2 = r_in.read_bool();
    halted_ = r_in.read_bool(); nmi_pending_ = r_in.read_bool();
    int_line_ = r_in.read_bool(); int_data_ = r_in.read_u8();
    ei_delay_ = r_in.read_bool();
}

} // namespace coleco
