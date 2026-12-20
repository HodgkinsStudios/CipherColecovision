#pragma once

#include "types.h"
#include "core_export.h"
#include "z80.h"
#include "tms9918a.h"
#include "sn76489.h"
#include "ay8910.h"
#include "controller.h"
#include "memory.h"

namespace coleco {

// Top-level ColecoVision console coordinating CPU, Memory (incl. SGM & MegaCart),
// TMS9918A/TMS9929A VDP, SN76489A PSG, SGM AY-3-8910 PSG, and Controllers.
class COLECO_API ColecoVision {
public:
    ColecoVision();

    void reset();
    void set_video_standard(VideoStandard std);
    VideoStandard video_standard() const { return standard_; }
    int target_fps() const { return standard_ == VideoStandard::NTSC ? NTSC_FPS : PAL_FPS; }

    bool load_bios(const std::string& path, std::string& error_out);
    bool load_bios_data(const u8* data, size_t size);
    bool load_rom(const std::string& path, std::string& error_out);
    bool load_rom_data(const u8* data, size_t size);
    void unload_rom();

    bool has_bios() const { return mem_.has_bios(); }
    bool has_rom() const  { return mem_.has_cart(); }

    // Execute one full video frame (262 scanlines NTSC / 313 scanlines PAL)
    void run_frame();

    // Mixed audio output (SN76489A + SGM AY-3-8910 when active)
    size_t read_audio_samples(i16* dst, size_t max_samples);
    void set_audio_sample_rate(int rate);
    void set_audio_volume(float vol);
    void set_audio_muted(bool muted);
    void set_audio_lpf_enabled(bool enabled) { audio_lpf_ = enabled; }
    bool audio_lpf_enabled() const { return audio_lpf_; }

    // Save/load binary state to memory or file
    std::vector<u8> save_state() const;
    bool load_state(const std::vector<u8>& data);
    bool save_state_file(const std::string& path, std::string& error_out) const;
    bool load_state_file(const std::string& path, std::string& error_out);

    // Dump current 256x192 framebuffer as binary PPM (P6)
    bool save_screenshot_ppm(const std::string& path, std::string& error_out) const;

    // Component accessors
    Z80&             cpu()        { return cpu_; }
    const Z80&       cpu() const  { return cpu_; }
    TMS9918A&        vdp()        { return vdp_; }
    const TMS9918A&  vdp() const  { return vdp_; }
    SN76489&         psg()        { return psg_; }
    const SN76489&   psg() const  { return psg_; }
    AY8910&          ay()         { return ay_; }
    const AY8910&    ay() const   { return ay_; }
    ControllerInput& input()      { return input_; }
    const ControllerInput& input() const { return input_; }
    Memory&          memory()     { return mem_; }
    const Memory&    memory() const { return mem_; }

    const u32* framebuffer() const { return vdp_.framebuffer(); }
    u64 frame_count() const { return frame_count_; }

private:
    VideoStandard   standard_ = VideoStandard::NTSC;
    Z80             cpu_;
    TMS9918A        vdp_;
    SN76489         psg_;
    AY8910          ay_;
    ControllerInput input_;
    Memory          mem_;
    bool            prev_nmi_line_ = false;
    bool            audio_lpf_     = true;
    float           lpf_state_     = 0.0f;
    float           dc_prev_in_    = 0.0f;
    float           dc_prev_out_   = 0.0f;
    u64             frame_count_   = 0;

    u8   io_read(u16 port);
    void io_write(u16 port, u8 val);
    void check_nmi();
};

} // namespace coleco
