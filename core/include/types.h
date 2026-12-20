#pragma once

#include <cstdint>
#include <cstddef>
#include <array>
#include <vector>
#include <string>
#include <functional>

namespace coleco {

using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using i8  = int8_t;
using i16 = int16_t;
using i32 = int32_t;

// ColecoVision display constants (TMS9918A / TMS9929A active area)
constexpr int SCREEN_WIDTH  = 256;
constexpr int SCREEN_HEIGHT = 192;

// Timing constants
constexpr double NTSC_CPU_CLOCK = 3579545.0;   // Hz (NTSC colorburst)
constexpr double PAL_CPU_CLOCK  = 3546895.0;   // Hz (PAL)
constexpr int    NTSC_FPS       = 60;
constexpr int    PAL_FPS        = 50;
constexpr int    NTSC_SCANLINES = 262;
constexpr int    PAL_SCANLINES  = 313;
constexpr int    CYCLES_PER_LINE_NTSC = 228;   // 3579545 / (60 * 262) ~= 227.7
constexpr int    CYCLES_PER_LINE_PAL  = 227;   // 3546895 / (50 * 313) ~= 226.6

enum class VideoStandard : u8 {
    NTSC = 0,
    PAL  = 1
};

// Simple binary serialization helpers for save states
class StateWriter {
public:
    StateWriter() { buf_.reserve(18000); }
    void write_u8(u8 v)   { buf_.push_back(v); }
    void write_bool(bool v) { buf_.push_back(v ? 1 : 0); }
    void write_u16(u16 v) {
        buf_.push_back(static_cast<u8>(v & 0xFF));
        buf_.push_back(static_cast<u8>((v >> 8) & 0xFF));
    }
    void write_u32(u32 v) {
        for (int i = 0; i < 4; ++i)
            buf_.push_back(static_cast<u8>((v >> (i * 8)) & 0xFF));
    }
    void write_i32(i32 v) { write_u32(static_cast<u32>(v)); }
    void write_bytes(const u8* data, size_t len) {
        for (size_t i = 0; i < len; ++i) buf_.push_back(data[i]);
    }
    const std::vector<u8>& data() const { return buf_; }
private:
    std::vector<u8> buf_;
};

class StateReader {
public:
    explicit StateReader(const std::vector<u8>& data) : data_(data.data()), size_(data.size()) {}
    StateReader(const u8* data, size_t size) : data_(data), size_(size) {}

    bool ok() const { return ok_; }
    size_t remaining() const { return pos_ <= size_ ? size_ - pos_ : 0; }

    u8 read_u8() {
        if (pos_ + 1 > size_) { ok_ = false; return 0; }
        return data_[pos_++];
    }
    bool read_bool() { return read_u8() != 0; }
    u16 read_u16() {
        u16 lo = read_u8();
        u16 hi = read_u8();
        return static_cast<u16>(lo | (hi << 8));
    }
    u32 read_u32() {
        u32 v = 0;
        for (int i = 0; i < 4; ++i)
            v |= static_cast<u32>(read_u8()) << (i * 8);
        return v;
    }
    i32 read_i32() { return static_cast<i32>(read_u32()); }
    void read_bytes(u8* dst, size_t len) {
        if (pos_ + len > size_) { ok_ = false; return; }
        for (size_t i = 0; i < len; ++i) dst[i] = data_[pos_ + i];
        pos_ += len;
    }
private:
    const u8* data_;
    size_t size_;
    size_t pos_ = 0;
    bool ok_ = true;
};

} // namespace coleco
