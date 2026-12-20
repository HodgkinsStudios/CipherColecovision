#pragma once

#include "types.h"
#include "core_export.h"

namespace coleco {

// General Instrument AY-3-8910 Programmable Sound Generator
// Used by the ColecoVision Super Game Module (SGM) at ports:
//   0x50: Register address latch (write)
//   0x51: Register data write
//   0x52: Register data read
class COLECO_API AY8910 {
public:
    AY8910();
    void reset(double cpu_clock = NTSC_CPU_CLOCK, int sample_rate = 44100);

    void set_clock(double cpu_clock);
    void set_sample_rate(int sample_rate);

    void write_addr(u8 addr);
    void write_data(u8 val);
    u8   read_data() const;

    bool active() const { return active_; }

    // Advance by CPU T-states and return mixed sample contribution (for combining with SN76489)
    void tick(int cpu_cycles);
    size_t read_samples(i16* dst, size_t max_samples);
    size_t available_samples() const { return write_pos_ - read_pos_; }
    void clear_buffer();

    void set_volume(float vol) { master_volume_ = vol < 0.0f ? 0.0f : (vol > 1.0f ? 1.0f : vol); }
    void set_muted(bool m) { muted_ = m; }

    void save_state(StateWriter& w) const;
    void load_state(StateReader& r);

private:
    double cpu_clock_   = NTSC_CPU_CLOCK;
    int    sample_rate_ = 44100;
    double cycle_accum_ = 0.0;
    double sample_accum_ = 0.0;
    double sample_sum_   = 0.0;
    int    sample_count_ = 0;

    std::array<u8, 16> regs_{};
    u8   addr_latch_ = 0;
    bool active_     = false;

    std::array<i32, 3> tone_cnt_{};
    std::array<i32, 3> tone_out_{};
    i32 noise_cnt_ = 0;
    u32 lfsr_      = 0x1FFFF; // 17-bit LFSR
    i32 env_cnt_   = 0;
    i32 env_step_  = 15;
    bool env_holding_ = false;
    bool env_attack_  = false;
    bool env_alt_     = false;
    bool env_hold_    = false;
    bool env_cont_    = false;

    float master_volume_ = 0.7f;
    bool  muted_ = false;

    static constexpr size_t RING_SIZE = 16384;
    static constexpr size_t RING_MASK = RING_SIZE - 1;
    std::array<i16, RING_SIZE> ring_{};
    size_t write_pos_ = 0;
    size_t read_pos_  = 0;

    i16 step_sample();
    void push_sample(i16 s);
    void reset_envelope();
};

} // namespace coleco
