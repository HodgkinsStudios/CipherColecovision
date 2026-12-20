#pragma once

#include "colecovision.h"
#include "desktop_ui.hpp"
#include <zlib.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#if !defined(_WIN32)
#include <unistd.h>
#endif

namespace cvui {

namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

inline Bytes readFile(const fs::path& p, size_t limit = 64 * 1024 * 1024) {
    std::error_code ec;
    auto n = fs::file_size(p, ec);
    if (ec || !n || n > limit) return {};
    Bytes b(static_cast<size_t>(n));
    std::ifstream f(p, std::ios::binary);
    if (!f.read(reinterpret_cast<char*>(b.data()), static_cast<std::streamsize>(b.size()))) return {};
    return b;
}

inline bool atomicWrite(const fs::path& p, const Bytes& b) {
    std::error_code ec;
    if (!p.parent_path().empty()) {
        fs::create_directories(p.parent_path(), ec);
        if (ec) return false;
    }
#if defined(_WIN32)
    std::string tmp = p.string() + ".tmp";
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
    if (!f.write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(b.size()))) {
        fs::remove(tmp, ec);
        return false;
    }
    f.close();
    fs::rename(tmp, p, ec);
    if (ec) { fs::remove(tmp, ec); return false; }
    return true;
#else
    std::string tmp = p.string() + ".tmp-XXXXXX";
    int fd = mkstemp(tmp.data());
    if (fd < 0) return false;
    FILE* f = fdopen(fd, "wb");
    bool ok = false;
    if (f) {
        bool written = fwrite(b.data(), 1, b.size(), f) == b.size();
        bool flushed = fflush(f) == 0;
        bool closed = fclose(f) == 0;
        ok = written && flushed && closed;
    } else {
        close(fd);
    }
    if (ok) {
        fs::rename(tmp, p, ec);
        ok = !ec;
    }
    if (!ok) fs::remove(tmp, ec);
    return ok;
#endif
}

inline bool atomicText(const fs::path& p, const std::string& t) {
    return atomicWrite(p, Bytes(t.begin(), t.end()));
}

inline std::string hex(unsigned x, int width) {
    std::ostringstream o;
    o << std::hex << std::uppercase << std::setw(width) << std::setfill('0') << x;
    return o.str();
}

inline std::string safeName(std::string s) {
    for (char& c : s) {
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_') c = '_';
    }
    if (s.size() > 96) s.resize(96);
    return s.empty() ? "CV" : s;
}

inline void put32le(Bytes& b, uint32_t v) {
    for (int i = 0; i < 4; ++i) b.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
}

inline uint32_t get32le(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

inline void put32be(Bytes& b, uint32_t v) {
    b.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
    b.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    b.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    b.push_back(static_cast<uint8_t>(v & 0xFF));
}

inline void pngChunk(Bytes& out, const char tag[4], const Bytes& data) {
    put32be(out, static_cast<uint32_t>(data.size()));
    size_t start = out.size();
    out.insert(out.end(), tag, tag + 4);
    out.insert(out.end(), data.begin(), data.end());
    uint32_t c = static_cast<uint32_t>(::crc32(0, out.data() + start, static_cast<uInt>(out.size() - start)));
    put32be(out, c);
}

// Writes an ARGB8888 pixel buffer to a valid PNG file using zlib.
inline bool writePng(const fs::path& path, const uint32_t* argb, int width, int height) {
    if (!argb || width <= 0 || height <= 0) return false;
    Bytes raw;
    raw.reserve(static_cast<size_t>(height) * (1 + static_cast<size_t>(width) * 4));
    for (int y = 0; y < height; ++y) {
        raw.push_back(0); // filter type None
        for (int x = 0; x < width; ++x) {
            uint32_t p = argb[static_cast<size_t>(y) * width + x];
            raw.push_back(static_cast<uint8_t>((p >> 16) & 0xFF)); // R
            raw.push_back(static_cast<uint8_t>((p >> 8) & 0xFF));  // G
            raw.push_back(static_cast<uint8_t>(p & 0xFF));         // B
            raw.push_back(255);                                    // A
        }
    }
    uLongf zcap = ::compressBound(static_cast<uLong>(raw.size()));
    Bytes zdata(zcap);
    if (::compress2(zdata.data(), &zcap, raw.data(), static_cast<uLong>(raw.size()), 6) != Z_OK) {
        return false;
    }
    zdata.resize(zcap);

    Bytes png{0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    Bytes ihdr;
    put32be(ihdr, static_cast<uint32_t>(width));
    put32be(ihdr, static_cast<uint32_t>(height));
    ihdr.push_back(8); // bit depth
    ihdr.push_back(6); // RGBA
    ihdr.push_back(0); // compression
    ihdr.push_back(0); // filter
    ihdr.push_back(0); // interlace
    pngChunk(png, "IHDR", ihdr);
    pngChunk(png, "IDAT", zdata);
    pngChunk(png, "IEND", {});
    return atomicWrite(path, png);
}

// Rewind ring buffer storing zlib-compressed core save states + PCM chunks.
struct HistoryEntry {
    Bytes state;
    size_t rawSize = 0;
    size_t cursor = 0;
    std::vector<int16_t> pcm;
};

class History {
    std::deque<HistoryEntry> q_;
    size_t bytes_ = 0;
    static constexpr size_t kMaxEntries = 600;
    static constexpr size_t kMaxBytes = 64 * 1024 * 1024;
    static size_t cost(const HistoryEntry& e) {
        return e.state.size() + e.pcm.size() * 2 + sizeof(HistoryEntry);
    }

public:
    size_t size() const { return q_.size(); }
    void clear() { q_.clear(); bytes_ = 0; }

    void push(const coleco::ColecoVision& cv, const std::vector<int16_t>& pcm, size_t cursor) {
        auto raw = cv.save_state();
        if (raw.empty()) return;
        HistoryEntry e;
        e.rawSize = raw.size();
        e.cursor = cursor;
        e.pcm = pcm;
        uLongf cap = ::compressBound(static_cast<uLong>(raw.size()));
        e.state.resize(cap);
        if (::compress2(e.state.data(), &cap, raw.data(), static_cast<uLong>(raw.size()), 1) != Z_OK) return;
        e.state.resize(cap);
        e.state.shrink_to_fit();
        bytes_ += cost(e);
        q_.push_back(std::move(e));
        while (q_.size() > kMaxEntries || bytes_ > kMaxBytes) {
            bytes_ -= cost(q_.front());
            q_.pop_front();
        }
    }

    bool pop(coleco::ColecoVision& cv, size_t& cursor, std::vector<int16_t>& pcm) {
        if (q_.size() < 2) return false;
        const auto& e = q_[q_.size() - 2];
        Bytes raw(e.rawSize);
        uLongf n = static_cast<uLongf>(e.rawSize);
        if (::uncompress(raw.data(), &n, e.state.data(), static_cast<uLong>(e.state.size())) != Z_OK ||
            n != e.rawSize || !cv.load_state(raw)) {
            clear();
            return false;
        }
        pcm = q_.back().pcm;
        std::reverse(pcm.begin(), pcm.end());
        cursor = e.cursor;
        bytes_ -= cost(q_.back());
        q_.pop_back();
        return true;
    }
};

// Lightweight TAS movie format for ColecoVision (captures start state + P1/P2 frames).
struct MovieFrame {
    uint8_t up = 0, down = 0, left = 0, right = 0;
    uint8_t fire1 = 0, fire2 = 0, fire3 = 0, fire4 = 0;
    int8_t keypad = -1;
    int8_t spinner = 0;
};

struct Movie {
    Bytes startState;
    std::vector<MovieFrame> frames;
};

inline Bytes encodeMovie(const Movie& m) {
    Bytes b{'C', 'C', 'V', 'T', 'A', 'S', '1', 0};
    put32le(b, static_cast<uint32_t>(m.startState.size()));
    put32le(b, static_cast<uint32_t>(m.frames.size()));
    b.insert(b.end(), m.startState.begin(), m.startState.end());
    for (const auto& f : m.frames) {
        uint8_t bits = static_cast<uint8_t>(
            (f.up ? 1 : 0) | (f.down ? 2 : 0) | (f.left ? 4 : 0) | (f.right ? 8 : 0) |
            (f.fire1 ? 16 : 0) | (f.fire2 ? 32 : 0) | (f.fire3 ? 64 : 0) | (f.fire4 ? 128 : 0));
        b.push_back(bits);
        b.push_back(static_cast<uint8_t>(f.keypad));
        b.push_back(static_cast<uint8_t>(f.spinner));
    }
    uint32_t c = static_cast<uint32_t>(::crc32(0, b.data(), static_cast<uInt>(b.size())));
    put32le(b, c);
    return b;
}

inline bool decodeMovie(const Bytes& b, Movie& out) {
    if (b.size() < 20 || std::string(reinterpret_cast<const char*>(b.data()), 7) != "CCVTAS1") return false;
    uint32_t n = get32le(b.data() + 8);
    uint32_t fcount = get32le(b.data() + 12);
    if (!n || n > 4 * 1024 * 1024 || fcount > 1000000) return false;
    if (uint64_t(n) + uint64_t(fcount) * 3 + 20 != b.size()) return false;
    uint32_t expected = get32le(b.data() + b.size() - 4);
    uint32_t actual = static_cast<uint32_t>(::crc32(0, b.data(), static_cast<uInt>(b.size() - 4)));
    if (expected != actual) return false;

    Movie m;
    m.startState.assign(b.begin() + 16, b.begin() + 16 + n);
    m.frames.reserve(fcount);
    size_t pos = 16 + n;
    for (uint32_t i = 0; i < fcount; ++i, pos += 3) {
        MovieFrame f;
        uint8_t bits = b[pos];
        f.up = (bits & 1) != 0;
        f.down = (bits & 2) != 0;
        f.left = (bits & 4) != 0;
        f.right = (bits & 8) != 0;
        f.fire1 = (bits & 16) != 0;
        f.fire2 = (bits & 32) != 0;
        f.fire3 = (bits & 64) != 0;
        f.fire4 = (bits & 128) != 0;
        f.keypad = static_cast<int8_t>(b[pos + 1]);
        f.spinner = static_cast<int8_t>(b[pos + 2]);
        m.frames.push_back(f);
    }
    out = std::move(m);
    return true;
}

inline std::string scancodeName(int sc) {
    if (sc <= 0) return "None";
    if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) return std::string(1, static_cast<char>('A' + (sc - SDL_SCANCODE_A)));
    if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) return std::string(1, static_cast<char>('1' + (sc - SDL_SCANCODE_1)));
    switch (sc) {
        case SDL_SCANCODE_0: return "0";
        case SDL_SCANCODE_RETURN: return "Enter";
        case SDL_SCANCODE_ESCAPE: return "Esc";
        case SDL_SCANCODE_BACKSPACE: return "Backsp";
        case SDL_SCANCODE_TAB: return "Tab";
        case SDL_SCANCODE_SPACE: return "Space";
        case SDL_SCANCODE_MINUS: return "-";
        case SDL_SCANCODE_EQUALS: return "=";
        case 47: return "[";
        case 48: return "]";
        case SDL_SCANCODE_RIGHT: return "Right";
        case SDL_SCANCODE_LEFT: return "Left";
        case SDL_SCANCODE_DOWN: return "Down";
        case SDL_SCANCODE_UP: return "Up";
        case SDL_SCANCODE_LCTRL: return "LCtrl";
        case SDL_SCANCODE_RCTRL: return "RCtrl";
        case SDL_SCANCODE_LSHIFT: return "LShift";
        case SDL_SCANCODE_RSHIFT: return "RShift";
        case SDL_SCANCODE_F1: return "F1";
        case SDL_SCANCODE_F2: return "F2";
        case SDL_SCANCODE_F3: return "F3";
        case SDL_SCANCODE_F5: return "F5";
        case SDL_SCANCODE_F6: return "F6";
        case SDL_SCANCODE_F7: return "F7";
        case SDL_SCANCODE_F8: return "F8";
        case SDL_SCANCODE_F9: return "F9";
        case SDL_SCANCODE_F10: return "F10";
        case SDL_SCANCODE_F11: return "F11";
        case SDL_SCANCODE_F12: return "F12";
        default: return "Key " + std::to_string(sc);
    }
}

inline std::string padBindingName(const desktop::PadBinding& b) {
    switch (b.kind) {
        case desktop::PAD_BIND_GAMEPAD_BUTTON: return "Btn " + std::to_string(b.control);
        case desktop::PAD_BIND_GAMEPAD_AXIS: return "Axis " + std::to_string(b.control) + (b.direction < 0 ? "-" : "+");
        case desktop::PAD_BIND_JOYSTICK_BUTTON: return "JBtn " + std::to_string(b.control);
        case desktop::PAD_BIND_JOYSTICK_AXIS: return "JAx " + std::to_string(b.control) + (b.direction < 0 ? "-" : "+");
        case desktop::PAD_BIND_JOYSTICK_HAT: return "Hat " + std::to_string(b.control);
        default: return "None";
    }
}

} // namespace cvui
