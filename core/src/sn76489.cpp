#include "sn76489.h"
#include <algorithm>

namespace coleco {

namespace {
// 4-bit logarithmic volume table (2 dB per step, 15 = silence)
constexpr i16 VOLUME_TABLE[16] = {
    8191, 6507, 5168, 4105, 3261, 2590, 2057, 1634,
    1298, 1031,  819,  650,  516,  410,  326,    0
};
} // namespace

SN76489::SN76489() {
    reset();
}

void SN76489::reset(double cpu_clock, int sample_rate) {
    cpu_clock_   = cpu_clock;
    psg_clock_   = cpu_clock / 16.0;
    sample_rate_ = sample_rate > 8000 ? sample_rate : 44100;
    cycle_accum_ = 0.0;
    sample_accum_ = 0.0;
    sample_sum_   = 0.0;
    sample_count_ = 0;

    regs_.fill(0);
    atten_.fill(15); // Silent on reset
    tone_cnt_.fill(0);
    tone_out_.fill(1);
    noise_cnt_   = 0;
    noise_out_   = 1;
    lfsr_        = 0x8000;
    latched_ch_  = 0;
    latched_vol_ = false;
    clear_buffer();
}

void SN76489::set_sample_rate(int sample_rate) {
    if (sample_rate > 8000) sample_rate_ = sample_rate;
}

void SN76489::set_clock(double cpu_clock) {
    cpu_clock_ = cpu_clock;
    psg_clock_ = cpu_clock / 16.0;
}

void SN76489::clear_buffer() {
    read_pos_ = 0;
    write_pos_ = 0;
    sample_sum_ = 0.0;
    sample_count_ = 0;
}

void SN76489::write(u8 data) {
    if (data & 0x80) {
        // LATCH / DATA byte: 1 CC T DDDD
        latched_ch_  = (data >> 5) & 0x03;
        latched_vol_ = (data & 0x10) != 0;
        if (latched_vol_) {
            atten_[latched_ch_] = data & 0x0F;
        } else if (latched_ch_ == 3) {
            regs_[3] = data & 0x07;
            lfsr_ = 0x8000; // Writing noise register resets LFSR
        } else {
            regs_[latched_ch_] = static_cast<u16>((regs_[latched_ch_] & 0x3F0) | (data & 0x0F));
        }
    } else {
        // DATA byte: 0 X DDDDDD
        if (latched_vol_) {
            atten_[latched_ch_] = data & 0x0F;
        } else if (latched_ch_ == 3) {
            regs_[3] = data & 0x07;
            lfsr_ = 0x8000;
        } else {
            regs_[latched_ch_] = static_cast<u16>((regs_[latched_ch_] & 0x00F) | ((data & 0x3F) << 4));
        }
    }
}

i16 SN76489::step_psg_sample() {
    // Update 3 tone channels
    for (int ch = 0; ch < 3; ++ch) {
        if (tone_cnt_[ch] > 0) --tone_cnt_[ch];
        if (tone_cnt_[ch] <= 0) {
            u16 period = regs_[ch];
            if (period == 0) {
                tone_cnt_[ch] = 1;
                tone_out_[ch] = 1; // Constant DC +1 (standard SN76489 behavior)
            } else {
                tone_cnt_[ch] = static_cast<i32>(period);
                tone_out_[ch] = -tone_out_[ch];
            }
        }
    }

    // Update noise channel
    if (noise_cnt_ > 0) --noise_cnt_;
    if (noise_cnt_ <= 0) {
        u16 rate = regs_[3] & 0x03;
        if (rate == 0)      noise_cnt_ = 0x10;
        else if (rate == 1) noise_cnt_ = 0x20;
        else if (rate == 2) noise_cnt_ = 0x40;
        else                noise_cnt_ = regs_[2] > 0 ? static_cast<i32>(regs_[2]) : 1;

        bool white_noise = (regs_[3] & 0x04) != 0;
        u16 feedback = white_noise
            ? static_cast<u16>(((lfsr_ & 0x0001) ^ ((lfsr_ & 0x0008) >> 3)) & 1)
            : static_cast<u16>(lfsr_ & 0x0001);
        lfsr_ = static_cast<u16>((lfsr_ >> 1) | (feedback << 15));
        noise_out_ = (lfsr_ & 1) ? 1 : -1;
    }

    i32 mix = 0;
    for (int ch = 0; ch < 3; ++ch) {
        mix += tone_out_[ch] * VOLUME_TABLE[atten_[ch] & 0x0F];
    }
    mix += noise_out_ * VOLUME_TABLE[atten_[3] & 0x0F];

    if (muted_) return 0;
    i32 scaled = static_cast<i32>(mix * master_volume_);
    return static_cast<i16>(std::clamp(scaled, -32768, 32767));
}

void SN76489::push_sample(i16 s) {
    if (write_pos_ - read_pos_ >= RING_SIZE) {
        // Drop oldest sample on overflow to stay low-latency
        ++read_pos_;
    }
    ring_[write_pos_ & RING_MASK] = s;
    ++write_pos_;
}

void SN76489::tick(int cpu_cycles) {
    const double cycles_per_psg = 16.0;
    const double cycles_per_sample = cpu_clock_ / static_cast<double>(sample_rate_);

    cycle_accum_ += static_cast<double>(cpu_cycles);
    while (cycle_accum_ >= cycles_per_psg) {
        cycle_accum_ -= cycles_per_psg;
        i16 s = step_psg_sample();
        sample_sum_ += static_cast<double>(s);
        ++sample_count_;

        sample_accum_ += cycles_per_psg;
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

size_t SN76489::read_samples(i16* dst, size_t max_samples) {
    size_t avail = write_pos_ - read_pos_;
    size_t n = std::min(avail, max_samples);
    for (size_t i = 0; i < n; ++i) {
        dst[i] = ring_[(read_pos_ + i) & RING_MASK];
    }
    read_pos_ += n;
    return n;
}

void SN76489::save_state(StateWriter& w) const {
    for (u16 r : regs_) w.write_u16(r);
    for (u8  a : atten_) w.write_u8(a);
    for (i32 c : tone_cnt_) w.write_i32(c);
    for (i32 o : tone_out_) w.write_i32(o);
    w.write_i32(noise_cnt_);
    w.write_i32(noise_out_);
    w.write_u16(lfsr_);
    w.write_u8(latched_ch_);
    w.write_bool(latched_vol_);
}

void SN76489::load_state(StateReader& r) {
    for (u16& reg : regs_) reg = r.read_u16();
    for (u8&  att : atten_) att = r.read_u8();
    for (i32& c   : tone_cnt_) c = r.read_i32();
    for (i32& o   : tone_out_) o = r.read_i32();
    noise_cnt_   = r.read_i32();
    noise_out_   = r.read_i32();
    lfsr_        = r.read_u16();
    latched_ch_  = r.read_u8();
    latched_vol_ = r.read_bool();
}

} // namespace coleco
