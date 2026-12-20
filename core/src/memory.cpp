#include "memory.h"
#include <fstream>
#include <algorithm>
#include <cctype>

namespace coleco {

namespace {
bool read_binary_file(const std::string& path, std::vector<u8>& out, std::string& err) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs) {
        err = "Failed to open file: " + path;
        return false;
    }
    auto end = ifs.tellg();
    if (end <= 0) {
        err = "File is empty: " + path;
        return false;
    }
    out.resize(static_cast<size_t>(end));
    ifs.seekg(0, std::ios::beg);
    if (!ifs.read(reinterpret_cast<char*>(out.data()), end)) {
        err = "Failed to read file: " + path;
        return false;
    }
    return true;
}

bool is_power_of_two(size_t n) {
    return n > 0 && (n & (n - 1)) == 0;
}

std::string sanitize_ascii(const u8* ptr, size_t max_len) {
    std::string s;
    for (size_t i = 0; i < max_len; ++i) {
        u8 c = ptr[i];
        if (c == 0 || c == '/') break;
        if (std::isprint(c)) s.push_back(static_cast<char>(c));
    }
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
}
} // namespace

u32 Memory::compute_crc32(const u8* data, size_t size) {
    u32 crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            u32 mask = -(crc & 1u);
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

Memory::Memory() {
    bios_.fill(0xFF);
    ram_.fill(0x00);
    sgm_ram_.fill(0x00);
}

void Memory::reset() {
    ram_.fill(0x00);
    sgm_ram_.fill(0x00);
    current_bank_ = 0;
    sgm_low_ram_  = false;
    sgm_high_ram_ = false;
}

bool Memory::load_bios(const std::string& path, std::string& error_out) {
    std::vector<u8> data;
    if (!read_binary_file(path, data, error_out)) return false;
    if (data.size() != BIOS_SIZE) {
        error_out = "Invalid BIOS size (expected 8192 bytes, got " +
                    std::to_string(data.size()) + ")";
        return false;
    }
    return load_bios_data(data.data(), data.size());
}

bool Memory::load_bios_data(const u8* data, size_t size) {
    if (!data || size != BIOS_SIZE) return false;
    std::copy(data, data + BIOS_SIZE, bios_.begin());
    bios_loaded_ = true;
    bios_crc32_ = compute_crc32(data, size);
    return true;
}

void Memory::parse_rom_info() {
    rom_info_ = RomInfo{};
    if (cart_.empty()) return;

    rom_info_.size        = cart_.size();
    rom_info_.crc32       = compute_crc32(cart_.data(), cart_.size());
    rom_info_.is_megacart = megacart_;
    rom_info_.num_banks   = num_banks_;

    // For MegaCart, header lives at start of fixed last bank
    const u8* hdr = cart_.data();
    size_t avail = cart_.size();
    if (megacart_ && num_banks_ > 0) {
        size_t base = static_cast<size_t>(num_banks_ - 1) * BANK_SIZE;
        hdr = cart_.data() + base;
        avail = BANK_SIZE;
    }

    if (avail >= 2) {
        rom_info_.magic0 = hdr[0];
        rom_info_.magic1 = hdr[1];
        if (hdr[0] == 0xAA && hdr[1] == 0x55) {
            rom_info_.valid_header = true;
            rom_info_.skip_title_screen = false;
        } else if (hdr[0] == 0x55 && hdr[1] == 0xAA) {
            rom_info_.valid_header = true;
            rom_info_.skip_title_screen = true;
        }
    }

    // ColecoVision title metadata at offset 0x24: "LINE1/LINE2/YEAR"
    if (rom_info_.valid_header && avail > 0x24) {
        size_t pos = 0x24;
        size_t end = std::min(avail, static_cast<size_t>(0x80));
        auto next_field = [&]() -> std::string {
            if (pos >= end) return "";
            std::string f = sanitize_ascii(hdr + pos, end - pos);
            while (pos < end && hdr[pos] != '/' && hdr[pos] != 0) ++pos;
            if (pos < end && hdr[pos] == '/') ++pos;
            return f;
        };
        rom_info_.title  = next_field();
        rom_info_.author = next_field();
        rom_info_.year   = next_field();
    }
}

bool Memory::load_cart(const std::string& path, std::string& error_out) {
    std::vector<u8> data;
    if (!read_binary_file(path, data, error_out)) return false;
    if (!load_cart_data(data.data(), data.size())) {
        error_out = "Unsupported cartridge size: " + std::to_string(data.size()) + " bytes";
        return false;
    }
    return true;
}

bool Memory::load_cart_data(const u8* data, size_t size) {
    if (!data || size == 0 || size > 1024 * 1024) return false;
    cart_.assign(data, data + size);
    if (size > MAX_STD_CART && (size % BANK_SIZE == 0)) {
        megacart_ = true;
        num_banks_ = static_cast<u8>(size / BANK_SIZE);
        current_bank_ = 0;
    } else {
        megacart_ = false;
        num_banks_ = 0;
        current_bank_ = 0;
    }
    parse_rom_info();
    return true;
}

void Memory::unload_cart() {
    cart_.clear();
    megacart_ = false;
    num_banks_ = 0;
    current_bank_ = 0;
    rom_info_ = RomInfo{};
}

u8 Memory::read(u16 addr) {
    if (addr < 0x2000) {
        if (sgm_low_ram_) return sgm_ram_[addr];
        return bios_loaded_ ? bios_[addr] : 0xFF;
    }
    if (addr < 0x6000) {
        if (sgm_high_ram_) return sgm_ram_[addr];
        return 0xFF; // Expansion / unmapped
    }
    if (addr < 0x8000) {
        if (sgm_high_ram_) return sgm_ram_[addr];
        return ram_[addr & (RAM_SIZE - 1)];
    }
    // Cartridge space: 0x8000 - 0xFFFF
    if (cart_.empty()) return 0xFF;

    if (megacart_) {
        // MegaCart bank switching: reading 0xFFC0 - 0xFFFF selects bank
        if (addr >= 0xFFC0) {
            current_bank_ = static_cast<u8>((addr - 0xFFC0) % num_banks_);
        }
        if (addr < 0xC000) {
            // Fixed bank (last 16 KB bank) at 0x8000 - 0xBFFF
            size_t base = static_cast<size_t>(num_banks_ - 1) * BANK_SIZE;
            return cart_[base + (addr - 0x8000)];
        } else {
            // Switchable 16 KB bank at 0xC000 - 0xFFFF
            size_t base = static_cast<size_t>(current_bank_) * BANK_SIZE;
            return cart_[base + (addr - 0xC000)];
        }
    }

    size_t offset = static_cast<size_t>(addr - 0x8000);
    if (offset < cart_.size()) {
        return cart_[offset];
    }
    // Mirror power-of-2 smaller cartridges (8 KB, 16 KB); return 0xFF for unpopulated tail of 24 KB carts
    if (is_power_of_two(cart_.size())) {
        return cart_[offset & (cart_.size() - 1)];
    }
    return 0xFF;
}

void Memory::write(u16 addr, u8 val) {
    if (addr < 0x2000) {
        if (sgm_low_ram_) sgm_ram_[addr] = val;
        return;
    }
    if (addr < 0x6000) {
        if (sgm_high_ram_) sgm_ram_[addr] = val;
        return;
    }
    if (addr < 0x8000) {
        if (sgm_high_ram_) sgm_ram_[addr] = val;
        else ram_[addr & (RAM_SIZE - 1)] = val;
        return;
    }
    // Cartridge ROM (0x8000 - 0xFFFF) is read-only
}

void Memory::save_state(StateWriter& w) const {
    w.write_bytes(ram_.data(), ram_.size());
    w.write_bytes(sgm_ram_.data(), sgm_ram_.size());
    w.write_bool(sgm_low_ram_);
    w.write_bool(sgm_high_ram_);
    w.write_u8(current_bank_);
}

void Memory::load_state(StateReader& r) {
    r.read_bytes(ram_.data(), ram_.size());
    r.read_bytes(sgm_ram_.data(), sgm_ram_.size());
    sgm_low_ram_  = r.read_bool();
    sgm_high_ram_ = r.read_bool();
    current_bank_ = r.read_u8();
    if (megacart_ && num_banks_ > 0) {
        current_bank_ %= num_banks_;
    } else {
        current_bank_ = 0;
    }
}

} // namespace coleco
