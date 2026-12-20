#pragma once

#include "types.h"
#include "core_export.h"

namespace coleco {

enum class ControllerType : u8 {
    Standard = 0,     // Standard ColecoVision hand controller (joystick + keypad + 2 fire)
    SuperAction = 1,  // Super Action Controller (extra buttons + spinner wheel)
    Roller = 2        // Roller Controller / Driving Wheel (quadrature spinner on bits 4-5)
};

enum class KeypadKey : u8 {
    Key0 = 0,
    Key1, Key2, Key3,
    Key4, Key5, Key6,
    Key7, Key8, Key9,
    Star, Hash,
    Count
};

struct ControllerState {
    bool up     = false;
    bool down   = false;
    bool left   = false;
    bool right  = false;
    bool fire1  = false; // Left trigger (joystick mode)
    bool fire2  = false; // Right trigger (keypad mode)
    bool fire3  = false; // Super Action Controller purple button (keypad code 0x04)
    bool fire4  = false; // Super Action Controller blue button (keypad code 0x08)
    i32  spinner_delta = 0; // Accumulated quadrature steps (+ right/CW, - left/CCW)
    std::array<bool, static_cast<size_t>(KeypadKey::Count)> keypad{};
};

class COLECO_API ControllerInput {
public:
    ControllerInput() = default;
    void reset();

    void set_type(ControllerType t) { type_ = t; }
    ControllerType type() const { return type_; }

    // Ports 0x80-0x9F: select keypad mode (false)
    // Ports 0xC0-0xDF: select joystick mode (true)
    void select_keypad()   { joystick_mode_ = false; }
    void select_joystick() { joystick_mode_ = true; }
    bool is_joystick_mode() const { return joystick_mode_; }

    // Advance spinner quadrature state by pending delta (called once per scanline/frame or on read)
    void add_spinner_delta(int player, i32 delta);
    void tick_spinner();

    // Read controller port (player 0 or 1), active-low ColecoVision encoding
    u8 read(int player) const;

    ControllerState& player(int idx) { return players_[idx & 1]; }
    const ControllerState& player(int idx) const { return players_[idx & 1]; }

    void save_state(StateWriter& w) const;
    void load_state(StateReader& r);

private:
    ControllerType type_ = ControllerType::Standard;
    bool joystick_mode_ = true;
    std::array<ControllerState, 2> players_{};
    std::array<u8, 2> quad_phase_{}; // 0..3 Gray-code quadrature phase for spinner
};

} // namespace coleco
