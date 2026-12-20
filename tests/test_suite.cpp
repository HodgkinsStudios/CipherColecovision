#include "colecovision.h"
#include "config.h"
#include "platform.h"
#include <iostream>
#include <cassert>
#include <cmath>
#include <vector>
#include <array>
#include <filesystem>

using namespace coleco;

static int g_passed = 0;
static int g_failed = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { \
        std::cerr << "[FAIL] " << msg << " (line " << __LINE__ << ")\n"; \
        ++g_failed; \
    } else { \
        ++g_passed; \
    } \
} while (0)

static void test_z80_core() {
    std::array<u8, 65536> mem{};
    std::array<u8, 256> ports{};
    Z80 cpu;
    cpu.attach_bus(
        [&](u16 a) { return mem[a]; },
        [&](u16 a, u8 v) { mem[a] = v; },
        [&](u16 p) { return ports[p & 0xFF]; },
        [&](u16 p, u8 v) { ports[p & 0xFF] = v; }
    );

    // 1. Basic ADD / SUB / flags / DAA
    mem[0] = 0x3E; mem[1] = 0x29; // LD A, 0x29
    mem[2] = 0xC6; mem[3] = 0x38; // ADD A, 0x38 (= 0x61, needs DAA -> 0x67)
    mem[4] = 0x27;                // DAA -> A = 0x67
    mem[5] = 0x76;                // HALT
    cpu.reset();
    for (int i = 0; i < 4; ++i) cpu.step();
    CHECK(cpu.a == 0x67, "Z80 DAA BCD add 0x29 + 0x38 == 0x67");
    CHECK(cpu.is_halted(), "Z80 HALT flag set");

    // 2. LDIR block transfer
    mem.fill(0);
    mem[0] = 0x21; mem[1] = 0x00; mem[2] = 0x10; // LD HL, 0x1000
    mem[3] = 0x11; mem[4] = 0x00; mem[5] = 0x20; // LD DE, 0x2000
    mem[6] = 0x01; mem[7] = 0x04; mem[8] = 0x00; // LD BC, 4
    mem[9] = 0xED; mem[10] = 0xB0;               // LDIR
    mem[0x1000] = 0xDE; mem[0x1001] = 0xAD; mem[0x1002] = 0xBE; mem[0x1003] = 0xEF;
    cpu.reset();
    for (int i = 0; i < 10; ++i) cpu.step();
    CHECK(mem[0x2000] == 0xDE && mem[0x2001] == 0xAD &&
          mem[0x2002] == 0xBE && mem[0x2003] == 0xEF, "Z80 LDIR copied 4 bytes");
    CHECK(cpu.bc() == 0, "Z80 LDIR cleared BC");

    // 3. IX indexed load + DDCB SET bit
    mem.fill(0);
    mem[0] = 0xDD; mem[1] = 0x21; mem[2] = 0x00; mem[3] = 0x30; // LD IX, 0x3000
    mem[4] = 0xDD; mem[5] = 0x36; mem[6] = 0x05; mem[7] = 0x01; // LD (IX+5), 0x01
    mem[8] = 0xDD; mem[9] = 0xCB; mem[10] = 0x05; mem[11] = 0xF6; // SET 6, (IX+5)
    cpu.reset();
    cpu.step(); cpu.step(); cpu.step();
    CHECK(mem[0x3005] == 0x41, "Z80 DDCB SET 6,(IX+5) -> 0x41");

    // 4. NEG instruction
    mem.fill(0);
    mem[0] = 0x3E; mem[1] = 0x01; // LD A, 1
    mem[2] = 0xED; mem[3] = 0x44; // NEG -> 0xFF, C=1
    cpu.reset();
    cpu.step(); cpu.step();
    CHECK(cpu.a == 0xFF && (cpu.f & Z80::FLAG_C), "Z80 NEG 1 == 0xFF with Carry");

    // 5. CALL / RET / PUSH / POP
    mem.fill(0);
    mem[0] = 0x31; mem[1] = 0x00; mem[2] = 0xF0; // LD SP, 0xF000
    mem[3] = 0xCD; mem[4] = 0x10; mem[5] = 0x00; // CALL 0x0010
    mem[6] = 0x76;                               // HALT
    mem[0x10] = 0x3E; mem[0x11] = 0x5A;          // LD A, 0x5A
    mem[0x12] = 0xC9;                            // RET
    cpu.reset();
    for (int i = 0; i < 5; ++i) cpu.step();
    CHECK(cpu.a == 0x5A && cpu.sp == 0xF000 && cpu.is_halted(), "Z80 CALL/RET round-trip");

    // 6. NMI vector to 0x0066
    mem.fill(0);
    mem[0] = 0x00; // NOP
    mem[0x66] = 0x3E; mem[0x67] = 0x77; // LD A, 0x77
    mem[0x68] = 0xED; mem[0x69] = 0x45; // RETN
    cpu.reset();
    cpu.sp = 0xF000;
    cpu.pc = 0x0000;
    cpu.trigger_nmi();
    cpu.step(); // accept NMI -> PC=0x0066
    CHECK(cpu.pc == 0x0066, "Z80 NMI jumps to 0x0066");
    cpu.step(); cpu.step(); // LD A, 0x77; RETN
    CHECK(cpu.a == 0x77 && cpu.pc == 0x0000, "Z80 RETN returns to interrupted PC");

    // 7. EI delay + IM1 INT to 0x0038
    mem.fill(0);
    mem[0] = 0xFB; // EI
    mem[1] = 0x00; // NOP (EI delay should protect this instruction)
    mem[0x38] = 0x3E; mem[0x39] = 0x99; // LD A, 0x99
    cpu.reset();
    cpu.sp = 0xF000;
    mem[0] = 0xED; mem[1] = 0x56; // IM 1
    mem[2] = 0xFB;                // EI
    mem[3] = 0x00;                // NOP
    cpu.trigger_int();
    cpu.step(); // IM 1
    cpu.step(); // EI
    cpu.step(); // NOP (protected by EI delay!)
    CHECK(cpu.pc == 0x0004, "Z80 EI delay defers INT by one instruction");
    cpu.step(); // Now INT accepted -> 0x0038
    CHECK(cpu.pc == 0x0038, "Z80 IM1 INT jumps to 0x0038");
}

static void test_memory_and_megacart() {
    Memory m;
    std::vector<u8> bios(Memory::BIOS_SIZE, 0x42);
    bios[0] = 0xC3;
    CHECK(m.load_bios_data(bios.data(), bios.size()), "Load 8KB BIOS");
    CHECK(m.read(0x0000) == 0xC3 && m.read(0x1FFF) == 0x42, "BIOS readable at 0x0000-0x1FFF");
    m.write(0x0000, 0x99);
    CHECK(m.read(0x0000) == 0xC3, "BIOS is read-only");
    CHECK(m.read(0x3000) == 0xFF, "Unmapped expansion reads 0xFF");

    // 1KB SRAM mirroring across 0x6000-0x7FFF
    m.write(0x6005, 0xAB);
    CHECK(m.read(0x6405) == 0xAB && m.read(0x7C05) == 0xAB, "1KB SRAM mirrors every 1KB");

    // MegaCart (4 banks x 16KB = 64KB)
    std::vector<u8> mc(4 * Memory::BANK_SIZE, 0);
    for (int bank = 0; bank < 4; ++bank) {
        mc[bank * Memory::BANK_SIZE] = static_cast<u8>(0xB0 + bank);
    }
    CHECK(m.load_cart_data(mc.data(), mc.size()) && m.is_megacart(), "Detect 64KB MegaCart");
    CHECK(m.read(0x8000) == 0xB3, "MegaCart fixed bank at 0x8000 is last bank");
    CHECK(m.read(0xC000) == 0xB0, "MegaCart default switchable bank is 0");
    (void)m.read(0xFFC2); // Select bank 2
    CHECK(m.megacart_bank() == 2 && m.read(0xC000) == 0xB2, "MegaCart reading 0xFFC2 switches to bank 2");
}

static void test_controllers() {
    ControllerInput in;
    in.select_joystick();
    CHECK(in.read(0) == 0x7F, "Idle joystick reads 0x7F");
    in.player(0).up = true;
    in.player(0).fire1 = true;
    CHECK((in.read(0) & 0x01) == 0 && (in.read(0) & 0x40) == 0, "Joystick up & fire1 active-low");

    in.select_keypad();
    CHECK(in.read(0) == 0x7F, "Idle keypad reads 0x7F");
    in.player(0).keypad[static_cast<size_t>(KeypadKey::Key1)] = true;
    CHECK((in.read(0) & 0x0F) == 0x0D, "Keypad '1' encodes to 0x0D");
    in.player(0).keypad[static_cast<size_t>(KeypadKey::Key1)] = false;
    in.player(0).keypad[static_cast<size_t>(KeypadKey::Key9)] = true;
    CHECK((in.read(0) & 0x0F) == 0x0B, "Keypad '9' encodes to 0x0B");
    in.player(0).keypad[static_cast<size_t>(KeypadKey::Key9)] = false;
    in.player(0).keypad[static_cast<size_t>(KeypadKey::Star)] = true;
    CHECK((in.read(0) & 0x0F) == 0x09, "Keypad '*' encodes to 0x09");
    in.player(0).keypad[static_cast<size_t>(KeypadKey::Star)] = false;
    in.player(0).keypad[static_cast<size_t>(KeypadKey::Hash)] = true;
    CHECK((in.read(0) & 0x0F) == 0x06, "Keypad '#' encodes to 0x06");
}

static void test_vdp_modes_and_sprites() {
    TMS9918A vdp;
    auto write_reg = [&](u8 reg, u8 val) {
        vdp.write_ctrl(val);
        vdp.write_ctrl(static_cast<u8>(0x80 | reg));
    };
    auto set_wr_addr = [&](u16 addr) {
        vdp.write_ctrl(static_cast<u8>(addr & 0xFF));
        vdp.write_ctrl(static_cast<u8>(0x40 | ((addr >> 8) & 0x3F)));
    };
    auto set_rd_addr = [&](u16 addr) {
        vdp.write_ctrl(static_cast<u8>(addr & 0xFF));
        vdp.write_ctrl(static_cast<u8>((addr >> 8) & 0x3F));
    };

    // VRAM write + read-ahead check
    set_wr_addr(0x0100);
    vdp.write_data(0xAA);
    vdp.write_data(0x55);
    set_rd_addr(0x0100);
    CHECK(vdp.read_data() == 0xAA && vdp.read_data() == 0x55, "VDP VRAM read-ahead & auto-increment");

    // Configure Graphics I mode: R0=0, R1=0xE0 (enable + IRQ), R2=0x06 (NT=0x1800), R3=0x80 (CT=0x2000), R4=0x00 (PT=0x0000), R5=0x36 (SAT=0x1B00), R6=0x07 (SPT=0x3800), R7=0x04 (dark blue backdrop)
    write_reg(0, 0x00);
    write_reg(1, 0xE0);
    write_reg(2, 0x06);
    write_reg(3, 0x80);
    write_reg(4, 0x00);
    write_reg(5, 0x36);
    write_reg(6, 0x07);
    write_reg(7, 0x04);

    // Tile 1 = solid 8x8 foreground white on black
    set_wr_addr(0x0008);
    for (int i = 0; i < 8; ++i) vdp.write_data(0xFF);
    set_wr_addr(0x2000);
    vdp.write_data(0xF1); // FG=15 (white), BG=1 (black)
    set_wr_addr(0x1800);
    vdp.write_data(1); // place tile 1 at (0,0)

    // Place 5 overlapping sprites on scanline 20 to test 5S flag & collision C flag
    set_wr_addr(0x3800);
    for (int i = 0; i < 8; ++i) vdp.write_data(0xFF); // solid 8x8 sprite pattern 0
    set_wr_addr(0x1B00);
    for (int s = 0; s < 5; ++s) {
        vdp.write_data(19);  // Y = 19 -> renders at line 20..27
        vdp.write_data(40);  // X = 40 (all overlap!)
        vdp.write_data(0);   // pattern 0
        vdp.write_data(static_cast<u8>(8)); // red
    }
    vdp.write_data(0xD0); // end of list

    for (int line = 0; line <= 192; ++line) vdp.render_scanline(line);
    CHECK(vdp.framebuffer()[0] == TMS9918A::palette_argb(15), "VDP Graphics I tile pixel rendered white");
    CHECK(vdp.framebuffer()[20 * SCREEN_WIDTH + 40] == TMS9918A::palette_argb(8), "VDP sprite pixel rendered red");
    CHECK(vdp.irq_pending(), "VDP VBlank IRQ flag asserted at line 192");

    u8 st = vdp.read_status();
    CHECK((st & TMS9918A::STATUS_F) != 0, "VDP status F flag set");
    CHECK((st & TMS9918A::STATUS_5S) != 0 && (st & 0x1F) == 4, "VDP 5th sprite flag reports sprite #4");
    CHECK((st & TMS9918A::STATUS_C) != 0, "VDP sprite collision flag set");
    CHECK(!vdp.irq_pending(), "VDP reading status clears F flag");
}

static void test_psg_audio() {
    SN76489 psg;
    psg.reset(NTSC_CPU_CLOCK, 44100);

    // Channel 0 tone, period 0x0FE (~440 Hz), volume 0 (loudest)
    psg.write(0x8E); // Latch ch0 tone low 4 bits = 0xE
    psg.write(0x0F); // High 6 bits = 0x0F -> 0x0FE
    psg.write(0x90); // Latch ch0 vol = 0 (max)

    psg.tick(static_cast<int>(NTSC_CPU_CLOCK / 30.0)); // ~33ms
    std::array<i16, 2048> samples{};
    size_t n = psg.read_samples(samples.data(), samples.size());
    CHECK(n > 500, "PSG emitted PCM samples");

    i16 min_s = 32767, max_s = -32768;
    for (size_t i = 0; i < n; ++i) {
        if (samples[i] < min_s) min_s = samples[i];
        if (samples[i] > max_s) max_s = samples[i];
    }
    CHECK(max_s > 1000 && min_s < -1000, "PSG square wave oscillates between positive and negative");

    // Mute test
    psg.set_muted(true);
    psg.clear_buffer();
    psg.tick(5000);
    n = psg.read_samples(samples.data(), samples.size());
    bool all_zero = true;
    for (size_t i = 0; i < n; ++i) if (samples[i] != 0) all_zero = false;
    CHECK(all_zero, "PSG muted produces silence");
}

static void test_end_to_end_and_savestate() {
    ColecoVision cv;
    // Build a tiny synthetic BIOS that:
    //  - writes VDP R7 = 0x02 (medium green backdrop)
    //  - enables display & NMI (R1 = 0xE0)
    //  - writes 0x42 to SRAM 0x6010
    //  - loops waiting for NMI, incrementing SRAM 0x6011 inside NMI handler at 0x0066
    std::vector<u8> bios(Memory::BIOS_SIZE, 0x00);
    size_t p = 0;
    bios[p++] = 0x31; bios[p++] = 0xFF; bios[p++] = 0x63; // LD SP, 0x63FF
    bios[p++] = 0x3E; bios[p++] = 0x02;                   // LD A, 0x02 (medium green)
    bios[p++] = 0xD3; bios[p++] = 0xBF;                   // OUT (0xBF), A
    bios[p++] = 0x3E; bios[p++] = 0x87;                   // LD A, 0x87 (reg 7)
    bios[p++] = 0xD3; bios[p++] = 0xBF;                   // OUT (0xBF), A
    bios[p++] = 0x3E; bios[p++] = 0xE0;                   // LD A, 0xE0 (enable + NMI)
    bios[p++] = 0xD3; bios[p++] = 0xBF;                   // OUT (0xBF), A
    bios[p++] = 0x3E; bios[p++] = 0x81;                   // LD A, 0x81 (reg 1)
    bios[p++] = 0xD3; bios[p++] = 0xBF;                   // OUT (0xBF), A
    bios[p++] = 0x3E; bios[p++] = 0x42;                   // LD A, 0x42
    bios[p++] = 0x32; bios[p++] = 0x10; bios[p++] = 0x60; // LD (0x6010), A
    size_t loop_addr = p; bios[p++] = 0xC3; bios[p++] = static_cast<u8>(loop_addr & 0xFF); bios[p++] = static_cast<u8>((loop_addr >> 8) & 0xFF); // JP loop (spin)

    // NMI handler at 0x0066: read VDP status, increment (0x6011), RETN
    size_t nmi = 0x0066;
    bios[nmi++] = 0xF5;                                     // PUSH AF
    bios[nmi++] = 0xDB; bios[nmi++] = 0xBF;                 // IN A, (0xBF) (ack VBlank)
    bios[nmi++] = 0x3A; bios[nmi++] = 0x11; bios[nmi++] = 0x60; // LD A, (0x6011)
    bios[nmi++] = 0x3C;                                     // INC A
    bios[nmi++] = 0x32; bios[nmi++] = 0x11; bios[nmi++] = 0x60; // LD (0x6011), A
    bios[nmi++] = 0xF1;                                     // POP AF
    bios[nmi++] = 0xED; bios[nmi++] = 0x45;                 // RETN

    CHECK(cv.load_bios_data(bios.data(), bios.size()), "E2E load synthetic BIOS");
    for (int f = 0; f < 5; ++f) cv.run_frame();

    CHECK(cv.memory().ram_at(0x10) == 0x42, "E2E CPU executed BIOS and wrote SRAM");
    CHECK(cv.memory().ram_at(0x11) == 5, "E2E VBlank NMI fired 5 times in 5 frames");
    CHECK(cv.framebuffer()[0] == TMS9918A::palette_argb(2), "E2E framebuffer displays medium green backdrop");

    // Save state round-trip
    auto state = cv.save_state();
    for (int f = 0; f < 3; ++f) cv.run_frame();
    CHECK(cv.memory().ram_at(0x11) == 8, "E2E state progressed to 8 NMIs");
    CHECK(cv.load_state(state), "E2E load_state succeeded");
    CHECK(cv.memory().ram_at(0x11) == 5, "E2E load_state restored NMI counter to 5");

    // Screenshot PPM test
    std::string ppm = "/tmp/coleco_test_shot.ppm";
    std::string err;
    CHECK(cv.save_screenshot_ppm(ppm, err), "E2E save PPM screenshot");
    std::filesystem::remove(ppm);
}


static void test_sgm_ay8910_and_rom_header() {
    ColecoVision cv;
    std::vector<u8> bios(Memory::BIOS_SIZE, 0x00);
    bios[0] = 0xC3;
    CHECK(cv.load_bios_data(bios.data(), bios.size()), "SGM test BIOS loaded");

    // Test ROM header parser (AA 55 + title/author/year at offset 0x24)
    std::vector<u8> rom(24576, 0xFF); // 24 KB cart
    rom[0] = 0xAA; rom[1] = 0x55;
    const char* meta = "SPACE HERO/COLECO/1983";
    for (size_t i = 0; meta[i] != '\0'; ++i) rom[0x24 + i] = static_cast<u8>(meta[i]);
    CHECK(cv.load_rom_data(rom.data(), rom.size()), "Load 24KB cart");
    CHECK(cv.memory().rom_info().valid_header && !cv.memory().rom_info().skip_title_screen, "Header AA 55 detected");
    CHECK(cv.memory().rom_info().title == "SPACE HERO", "Header title parsed");
    CHECK(cv.memory().rom_info().author == "COLECO", "Header author parsed");
    CHECK(cv.memory().rom_info().year == "1983", "Header year parsed");
    CHECK(cv.memory().read(0xE000) == 0xFF, "24KB cart tail reads 0xFF");

    // Test SGM RAM switching: enable high RAM (0x2000-0x7FFF) and low RAM (0x0000-0x1FFF)
    cv.memory().set_sgm_high_ram(true);
    cv.memory().write(0x3000, 0x5A);
    CHECK(cv.memory().read(0x3000) == 0x5A, "SGM high RAM readable/writable at 0x3000");

    cv.memory().set_sgm_low_ram(true);
    cv.memory().write(0x0000, 0x77);
    CHECK(cv.memory().read(0x0000) == 0x77, "SGM low RAM swaps over BIOS at 0x0000");
    cv.memory().set_sgm_low_ram(false);
    CHECK(cv.memory().read(0x0000) == 0xC3, "Disabling SGM low RAM restores BIOS");

    // Test AY-3-8910 tone synthesis & read-back
    cv.ay().reset(NTSC_CPU_CLOCK, 44100);
    cv.ay().write_addr(0);  cv.ay().write_data(0x50); // Channel A period low
    cv.ay().write_addr(1);  cv.ay().write_data(0x01); // Channel A period high
    cv.ay().write_addr(7);  cv.ay().write_data(0x3E); // Enable tone A only
    cv.ay().write_addr(8);  cv.ay().write_data(0x0F); // Max volume
    cv.ay().write_addr(0);
    CHECK(cv.ay().read_data() == 0x50, "AY-3-8910 register read-back");

    cv.ay().tick(static_cast<int>(NTSC_CPU_CLOCK / 30.0));
    std::array<i16, 2048> samples{};
    size_t n = cv.ay().read_samples(samples.data(), samples.size());
    CHECK(n > 500, "AY-3-8910 emitted PCM samples");
    i16 min_s = 32767, max_s = -32768;
    for (size_t i = 0; i < n; ++i) {
        if (samples[i] < min_s) min_s = samples[i];
        if (samples[i] > max_s) max_s = samples[i];
    }
    CHECK(max_s > 500 && min_s < -500, "AY-3-8910 square wave oscillates");

    // Verify v2 save state preserves SGM RAM + AY state
    auto st = cv.save_state();
    cv.memory().set_sgm_high_ram(true);
    cv.memory().write(0x3000, 0x00);
    CHECK(cv.load_state(st), "v2 save state loads cleanly");
    CHECK(cv.memory().read(0x3000) == 0x5A, "v2 save state restored SGM high RAM");
}


static void test_sac_roller_and_audio_lpf() {
    ControllerInput ci;
    // Super Action Controller extra buttons (Fire 3 = 0x04, Fire 4 = 0x08)
    ci.set_type(ControllerType::SuperAction);
    ci.select_keypad();
    ci.player(0).fire3 = true;
    CHECK((ci.read(0) & 0x0F) == 0x04, "SAC Fire 3 (purple) encodes to 0x04");
    ci.player(0).fire3 = false;
    ci.player(0).fire4 = true;
    CHECK((ci.read(0) & 0x0F) == 0x08, "SAC Fire 4 (blue) encodes to 0x08");

    // Roller Controller Gray-code quadrature transitions on bits 4-5
    ci.reset();
    ci.set_type(ControllerType::Roller);
    ci.select_joystick();
    u8 q0 = ci.read(0) & 0x30;
    ci.add_spinner_delta(0, 1);
    ci.tick_spinner();
    u8 q1 = ci.read(0) & 0x30;
    ci.add_spinner_delta(0, 1);
    ci.tick_spinner();
    u8 q2 = ci.read(0) & 0x30;
    CHECK(q0 != q1 && q1 != q2 && q0 != q2, "Roller spinner produces distinct quadrature phases");

    // Audio low-pass filter smoothing check
    ColecoVision cv;
    cv.set_audio_lpf_enabled(true);
    cv.psg().write(0x81); cv.psg().write(0x00); // Very high-freq tone
    cv.psg().write(0x90);                       // Max volume
    cv.psg().tick(10000);
    std::array<i16, 256> buf{};
    size_t n = cv.read_audio_samples(buf.data(), buf.size());
    CHECK(n > 10, "Mixed+LPF audio output emits samples");
}


static void test_z80_extended_accuracy_and_platform() {
    std::array<u8, 65536> mem{};
    std::array<u8, 256> ports{};
    Z80 cpu;
    cpu.attach_bus(
        [&](u16 a) { return mem[a]; },
        [&](u16 a, u8 v) { mem[a] = v; },
        [&](u16 p) { return ports[p & 0xFF]; },
        [&](u16 p, u8 v) { ports[p & 0xFF] = v; }
    );

    // IM 2 vectored interrupt
    cpu.reset();
    cpu.sp = 0xF000;
    cpu.i  = 0x40;
    cpu.im = 2;
    cpu.iff1 = cpu.iff2 = true;
    mem[0x4024] = 0x34;
    mem[0x4025] = 0x12; // ISR at 0x1234
    cpu.trigger_int(0x24);
    cpu.step();
    CHECK(cpu.pc == 0x1234, "Z80 IM2 jumps to vector table address 0x1234");

    // ADC HL, DE and SBC HL, BC
    cpu.reset();
    cpu.set_hl(0x1000); cpu.set_de(0x2345); cpu.f = Z80::FLAG_C;
    mem[0] = 0xED; mem[1] = 0x5A; // ADC HL, DE
    cpu.step();
    CHECK(cpu.hl() == 0x3346 && (cpu.f & Z80::FLAG_C) == 0, "Z80 ADC HL,DE with carry == 0x3346");
    cpu.set_bc(0x0346);
    mem[2] = 0xED; mem[3] = 0x42; // SBC HL, BC
    cpu.step();
    CHECK(cpu.hl() == 0x3000 && (cpu.f & Z80::FLAG_C) == 0, "Z80 SBC HL,BC == 0x3000");

    // RRD and RLD nibble rotate through (HL)
    cpu.reset();
    cpu.set_hl(0x2000);
    cpu.a = 0x12;
    mem[0x2000] = 0x34;
    mem[0] = 0xED; mem[1] = 0x67; // RRD -> A=0x14, (HL)=0x23
    cpu.step();
    CHECK(cpu.a == 0x14 && mem[0x2000] == 0x23, "Z80 RRD rotates nibbles right");
    mem[2] = 0xED; mem[3] = 0x6F; // RLD -> A=0x12, (HL)=0x34
    cpu.step();
    CHECK(cpu.a == 0x12 && mem[0x2000] == 0x34, "Z80 RLD rotates nibbles left");

    // EX (SP), HL & EXX
    cpu.reset();
    cpu.sp = 0xE000;
    mem[0xE000] = 0x78; mem[0xE001] = 0x56;
    cpu.set_hl(0xABCD);
    mem[0] = 0xE3; // EX (SP), HL
    cpu.step();
    CHECK(cpu.hl() == 0x5678 && mem[0xE000] == 0xCD && mem[0xE001] == 0xAB, "Z80 EX (SP),HL swaps correctly");

    cpu.set_bc(0x1122); cpu.b_ = 0x33; cpu.c_ = 0x44;
    mem[1] = 0xD9; // EXX
    cpu.step();
    CHECK(cpu.bc() == 0x3344 && cpu.b_ == 0x11 && cpu.c_ == 0x22, "Z80 EXX swaps shadow registers");

    // Cross-platform data dir check
    std::string dir = platform::app_data_dir();
    CHECK(dir.find("HodgkinsStudios") != std::string::npos &&
          dir.find("CipherColecoVision") != std::string::npos,
          "platform::app_data_dir contains HodgkinsStudios/CipherColecoVision");
}

int main() {
    test_z80_core();
    test_memory_and_megacart();
    test_controllers();
    test_vdp_modes_and_sprites();
    test_psg_audio();
    test_end_to_end_and_savestate();
    test_sgm_ay8910_and_rom_header();
    test_sac_roller_and_audio_lpf();
    test_z80_extended_accuracy_and_platform();

    std::cout << "\n=== Test Results: " << g_passed << " passed, " << g_failed << " failed ===\n";
    return g_failed == 0 ? 0 : 1;
}
