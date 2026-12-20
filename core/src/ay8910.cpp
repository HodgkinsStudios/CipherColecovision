#include "ay8910.h"
#include <algorithm>

namespace coleco {

namespace {
// Approximate logarithmic 16-level AY-3-8910 DAC table
constexpr i16 AY_VOLUME[16] = {
    0, 64, 96, 144, 216, 320, 480, 720,
    1080, 1600, 2320, 3280, 4480, 5880, 7040, 8191
};
} // namespace

AY8910::AY8910() {
    reset();
}

void AY8910::reset(double cpu_clock, int sample_rate) {
    cpu_clock_   = cpu_clock;
    sample_rate_ = sample_rate > 8000 ? sample_rate : 44100;
    cycle_accum_ = 0.0;
    sample_accum_ = 0.0;
    sample_sum_   = 0.0;
    sample_count_ = 0;

    regs_.fill(0);
    regs_[7] = 0x3F; // All channels disabled by default
    addr_latch_ = 0;
    active_     = false;

    tone_cnt_.fill(0);
    tone_out_.fill(1);
    noise_cnt_ = 0;
    lfsr_      = 0x1FFFF;
    env_cnt_   = 0;
    env_step_  = 15;
    env_holding_ = false;
    env_attack_  = false;
    env_alt_     = false;
    env_hold_    = false;
    env_cont_    = false;
    clear_buffer();
}

void AY8910::set_clock(double cpu_clock) {
    cpu_clock_ = cpu_clock;
}

void AY8910::set_sample_rate(int sample_rate) {
    if (sample_rate > 8000) sample_rate_ = sample_rate;
}

void AY8910::clear_buffer() {
    read_pos_ = 0;
    write_pos_ = 0;
    sample_sum_ = 0.0;
    sample_count_ = 0;
}

void AY8910::write_addr(u8 addr) {
    addr_latch_ = addr & 0x0F;
    active_ = true;
}

void AY8910::reset_envelope() {
    u8 shape = regs_[13] & 0x0F;
    env_cont_   = (shape & 0x08) != 0;
    env_attack_ = (shape & 0x04) != 0;
    env_alt_    = (shape & 0x02) != 0;
    env_hold_   = (shape & 0x01) != 0;
    env_holding_ = false;
    env_step_    = env_attack_ ? 0 : 15;
    env_cnt_     = 0;
}

void AY8910::write_data(u8 val) {
    active_ = true;
    u8 r = addr_latch_ & 0x0F;
    static constexpr u8 MASKS[16] = {
        0xFF, 0x0F, 0xFF, 0x0F, 0xFF, 0x0F, 0x1F, 0xFF,
        0x1F, 0x1F, 0x1F, 0xFF, 0xFF, 0x0F, 0xFF, 0xFF
    };
    regs_[r] = static_cast<u8>(val & MASKS[r]);
    if (r == 13) reset_envelope();
}

u8 AY8910::read_data() const {
    return regs_[addr_latch_ & 0x0F];
}

i16 AY8910::step_sample() {
    // 3 tone generators
    for (int ch = 0; ch < 3; ++ch) {
        i32 period = static_cast<i32>(regs_[ch * 2] | (regs_[ch * 2 + 1] << 8));
        if (period == 0) period = 1;
        if (++tone_cnt_[ch] >= period) {
            tone_cnt_[ch] = 0;
            tone_out_[ch] = -tone_out_[ch];
        }
    }

    // Noise generator (17-bit LFSR)
    i32 nperiod = static_cast<i32>(regs_[6] & 0x1F);
    if (nperiod == 0) nperiod = 1;
    if (++noise_cnt_ >= nperiod * 2) {
        noise_cnt_ = 0;
        u32 bit = ((lfsr_ ^ (lfsr_ >> 3)) & 1);
        lfsr_ = (lfsr_ >> 1) | (bit << 16);
    }
    i32 noise_bit = (lfsr_ & 1) ? 1 : -1;

    // Envelope generator
    i32 eperiod = static_cast<i32>(regs_[11] | (regs_[12] << 8));
    if (eperiod == 0) eperiod = 1;
    if (!env_holding_ && ++env_cnt_ >= eperiod * 2) {
        env_cnt_ = 0;
        if (env_attack_) ++env_step_;
        else             --env_step_;
        if (env_step_ < 0 || env_step_ > 15) {
            if (!env_cont_) {
                env_step_ = 0;
                env_holding_ = true;
            } else if (env_hold_) {
                env_step_ = (env_attack_ ^ env_alt_) ? 15 : 0;
                env_holding_ = true;
            } else {
                if (env_alt_) env_attack_ = !env_attack_;
                env_step_ = env_attack_ ? 0 : 15;
            }
        }
    }

    u8 mixer = regs_[7];
    i32 mix = 0;
    for (int ch = 0; ch < 3; ++ch) {
        bool tone_off  = (mixer & (1 << ch)) != 0;
        bool noise_off = (mixer & (1 << (ch + 3))) != 0;
        i32 out = 1;
        if (!tone_off)  out = tone_out_[ch];
        if (!noise_off && noise_bit < 0) out = -1;
        if (tone_off && noise_off) out = 0;

        u8 vol_reg = regs_[8 + ch];
        i16 amp = (vol_reg & 0x10) ? AY_VOLUME[env_step_ & 0x0F] : AY_VOLUME[vol_reg & 0x0F];
        mix += out * amp;
    }

    if (muted_ || !active_) return 0;
    i32 scaled = static_cast<i32>((mix / 2) * master_volume_);
    return static_cast<i16>(std::clamp(scaled, -32768, 32767));
}

void AY8910::push_sample(i16 s) {
    if (write_pos_ - read_pos_ >= RING_SIZE) ++read_pos_;
    ring_[write_pos_ & RING_MASK] = s;
    ++write_pos_;
}

void AY8910::tick(int cpu_cycles) {
    // AY-3-8910 clock is typically CPU/2, divided by 8 internally => /16
    const double cycles_per_ay = 16.0;
    const double cycles_per_sample = cpu_clock_ / static_cast<double>(sample_rate_);

    cycle_accum_ += static_cast<double>(cpu_cycles);
    while (cycle_accum_ >= cycles_per_ay) {
        cycle_accum_ -= cycles_per_ay;
        i16 s = step_sample();
        sample_sum_ += static_cast<double>(s);
        ++sample_count_;

        sample_accum_ += cycles_per_ay;
        if (sample_accum_ >= cycles_per_sample) {
            sample_accum_ -= cycles_per_sample;
            i16 avg = sample_count_ > 0
                ? static_cast<i16>(std::clamp(sample_sum_ / sample_count_, -32768.0, 32767.0))
                : 0;
            push_sample(avg);
            sample_sum_ = 0.0;
            sample_count_ = 0;
        }
    }
}

size_t AY8910::read_samples(i16* dst, size_t max_samples) {
    size_t avail = write_pos_ - read_pos_;
    size_t n = std::min(avail, max_samples);
    for (size_t i = 0; i < n; ++i) dst[i] = ring_[(read_pos_ + i) & RING_MASK];
    read_pos_ += n;
    return n;
}

void AY8910::save_state(StateWriter& w) const {
    w.write_bytes(regs_.data(), regs_.size());
    w.write_u8(addr_latch_);
    w.write_bool(active_);
    for (i32 c : tone_cnt_) w.write_i32(c);
    for (i32 o : tone_out_) w.write_i32(o);
    w.write_i32(noise_cnt_);
    w.write_u32(lfsr_);
    w.write_i32(env_cnt_);
    w.write_i32(env_step_);
    w.write_bool(env_holding_);
    w.write_bool(env_attack_);
    w.write_bool(env_alt_);
    w.write_bool(env_hold_);
    w.write_bool(env_cont_);
}

void AY8910::load_state(StateReader& r) {
    r.read_bytes(regs_.data(), regs_.size());
    addr_latch_ = r.read_u8();
    active_     = r.read_bool();
    for (i32& c : tone_cnt_) c = r.read_i32();
    for (i32& o : tone_out_) o = r.read_i32();
    noise_cnt_   = r.read_i32();
    lfsr_        = r.read_u32();
    env_cnt_     = r.read_i32();
    env_step_    = r.read_i32();
    env_holding_ = r.read_bool();
    env_attack_  = r.read_bool();
    env_alt_     = r.read_bool();
    env_hold_    = r.read_bool();
    env_cont_    = r.read_bool();
}

} // namespace coleco
