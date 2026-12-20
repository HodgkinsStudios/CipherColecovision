#pragma once

#include "types.h"
#include "core_export.h"

namespace coleco {

// Texas Instruments SN76489A Programmable Sound Generator (PSG)
// 3 square-wave tone channels + 1 LFSR noise channel, 4-bit volume attenuation.
class COLECO_API SN76489 {
public:
    SN76489();
    void reset(double cpu_clock = NTSC_CPU_CLOCK, int sample_rate = 44100);

    void set_sample_rate(int sample_rate);
    void set_clock(double cpu_clock);
    void write(u8 data);

    // Advance PSG by given CPU T-states and emit signed 16-bit PCM samples
    // into internal ring buffer (ready to drain by audio backend or headless test).
    void tick(int cpu_cycles);

    // Drain up to max_samples into dst; returns number of samples written.
    size_t read_samples(i16* dst, size_t max_samples);
    size_t available_samples() const { return write_pos_ - read_pos_; }
    void clear_buffer();

    void set_volume(float vol) { master_volume_ = vol < 0.0f ? 0.0f : (vol > 1.0f ? 1.0f : vol); }
    float volume() const { return master_volume_; }
    void set_muted(bool m) { muted_ = m; }
    bool muted() const { return muted_; }

    void save_state(StateWriter& w) const;
    void load_state(StateReader& r);

private:
    double cpu_clock_   = NTSC_CPU_CLOCK;
    int    sample_rate_ = 44100;
    double psg_clock_   = NTSC_CPU_CLOCK / 16.0;
    double cycle_accum_ = 0.0;
    double sample_accum_ = 0.0;
    double sample_sum_   = 0.0;
    int    sample_count_ = 0;

    std::array<u16, 4> regs_{};         // 3 tone periods (10-bit) + 1 noise ctrl (3-bit)
    std::array<u8,  4> atten_{};        // 4-bit attenuation (0 = max, 15 = off)
    std::array<i32, 3> tone_cnt_{};
    std::array<i32, 3> tone_out_{};
    i32 noise_cnt_  = 0;
    i32 noise_out_  = 1;
    u16 lfsr_       = 0x8000;
    u8  latched_ch_ = 0;
    bool latched_vol_ = false;

    float master_volume_ = 0.7f;
    bool  muted_ = false;

    static constexpr size_t RING_SIZE = 16384;
    static constexpr size_t RING_MASK = RING_SIZE - 1;
    std::array<i16, RING_SIZE> ring_{};
    size_t write_pos_ = 0;
    size_t read_pos_  = 0;

    i16 step_psg_sample();
    void push_sample(i16 s);
};

} // namespace coleco
