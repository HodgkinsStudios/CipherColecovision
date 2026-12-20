#pragma once

#include "types.h"
#include "core_export.h"

namespace coleco {

struct RomInfo {
    bool valid_header = false;
    bool skip_title_screen = false; // 0x55 0xAA skips BIOS splash; 0xAA 0x55 displays it
    u8   magic0 = 0;
    u8   magic1 = 0;
    u32  crc32  = 0;
    size_t size = 0;
    bool is_megacart = false;
    u8   num_banks = 0;
    std::string title;
    std::string author;
    std::string year;
};

// ColecoVision 64 KB Memory Map:
//   0x0000 - 0x1FFF : 8 KB OS7 BIOS ROM (or SGM 8 KB RAM when port 0x7F bit 1 == 0)
//   0x2000 - 0x5FFF : Expansion / unmapped (reads 0xFF, or SGM RAM when port 0x53 bit 0 == 1)
//   0x6000 - 0x7FFF : 1 KB SRAM mirrored every 1 KB (or SGM RAM when port 0x53 bit 0 == 1)
//   0x8000 - 0xFFFF : 32 KB Cartridge ROM (supports MegaCart banking > 32 KB)
class COLECO_API Memory {
public:
    static constexpr size_t BIOS_SIZE     = 8192;  // 8 KB
    static constexpr size_t RAM_SIZE      = 1024;  // 1 KB
    static constexpr size_t SGM_RAM_SIZE  = 32768; // 32 KB (Super Game Module)
    static constexpr size_t MAX_STD_CART  = 32768; // 32 KB
    static constexpr size_t BANK_SIZE     = 16384; // 16 KB (MegaCart)

    Memory();
    void reset();

    bool load_bios(const std::string& path, std::string& error_out);
    bool load_bios_data(const u8* data, size_t size);
    bool load_cart(const std::string& path, std::string& error_out);
    bool load_cart_data(const u8* data, size_t size);
    void unload_cart();

    // Super Game Module (SGM) banking control
    void set_sgm_low_ram(bool enabled) { sgm_low_ram_ = enabled; }   // Port 0x7F (bit 1 == 0 enables)
    void set_sgm_high_ram(bool enabled) { sgm_high_ram_ = enabled; } // Port 0x53 (bit 0 == 1 enables)
    bool sgm_low_ram() const  { return sgm_low_ram_; }
    bool sgm_high_ram() const { return sgm_high_ram_; }
    bool sgm_active() const   { return sgm_low_ram_ || sgm_high_ram_; }

    bool has_bios() const { return bios_loaded_; }
    bool has_cart() const { return !cart_.empty(); }
    bool is_megacart() const { return megacart_; }
    size_t cart_size() const { return cart_.size(); }
    u8 megacart_bank() const { return current_bank_; }
    u32 bios_crc32() const { return bios_crc32_; }
    const RomInfo& rom_info() const { return rom_info_; }

    static u32 compute_crc32(const u8* data, size_t size);

    u8   read(u16 addr);
    void write(u16 addr, u8 val);

    // Direct RAM inspection for testing
    u8 ram_at(u16 offset) const { return ram_[offset & (RAM_SIZE - 1)]; }

    void save_state(StateWriter& w) const;
    void load_state(StateReader& r);

private:
    std::array<u8, BIOS_SIZE>    bios_{};
    std::array<u8, RAM_SIZE>     ram_{};
    std::array<u8, SGM_RAM_SIZE> sgm_ram_{};
    std::vector<u8> cart_;
    bool bios_loaded_  = false;
    u32  bios_crc32_   = 0;
    bool megacart_     = false;
    u8   num_banks_    = 0;
    u8   current_bank_ = 0;
    bool sgm_low_ram_  = false;
    bool sgm_high_ram_ = false;
    RomInfo rom_info_;

    void parse_rom_info();
};

} // namespace coleco
