#include "controller.h"

namespace coleco {

void ControllerInput::reset() {
    joystick_mode_ = true;
    players_[0] = ControllerState{};
    players_[1] = ControllerState{};
    quad_phase_[0] = 0;
    quad_phase_[1] = 0;
}

void ControllerInput::add_spinner_delta(int player, i32 delta) {
    players_[player & 1].spinner_delta += delta;
}

void ControllerInput::tick_spinner() {
    for (int i = 0; i < 2; ++i) {
        if (players_[i].spinner_delta > 0) {
            quad_phase_[i] = static_cast<u8>((quad_phase_[i] + 1) & 3);
            --players_[i].spinner_delta;
        } else if (players_[i].spinner_delta < 0) {
            quad_phase_[i] = static_cast<u8>((quad_phase_[i] + 3) & 3);
            ++players_[i].spinner_delta;
        }
    }
}

u8 ControllerInput::read(int player) const {
    const int idx = player & 1;
    const ControllerState& p = players_[idx];

    if (joystick_mode_) {
        // Active-low joystick & left fire button:
        // Bit 0: Up, Bit 1: Right, Bit 2: Down, Bit 3: Left
        // Bits 4-5: 1 (idle) or quadrature spinner bits for SAC/Roller
        // Bit 6: Fire 1, Bit 7: 0
        u8 val = 0x7F;
        if (p.up)    val &= ~0x01;
        if (p.right) val &= ~0x02;
        if (p.down)  val &= ~0x04;
        if (p.left)  val &= ~0x08;
        if (p.fire1) val &= ~0x40;

        if (type_ == ControllerType::Roller || type_ == ControllerType::SuperAction) {
            // Gray-code quadrature on bits 4 (0x10) and 5 (0x20)
            static constexpr u8 QUAD_TABLE[4] = { 0x30, 0x20, 0x00, 0x10 };
            val = static_cast<u8>((val & ~0x30) | QUAD_TABLE[quad_phase_[idx] & 3]);
        }
        return val;
    } else {
        // Active-low keypad matrix (verified against hardware / MAME coleco.cpp):
        //   0 -> 0x0A, 1 -> 0x0D, 2 -> 0x07, 3 -> 0x0C,
        //   4 -> 0x02, 5 -> 0x03, 6 -> 0x0E, 7 -> 0x05,
        //   8 -> 0x01, 9 -> 0x0B, * -> 0x09, # -> 0x06,
        //   SAC Fire3 (purple) -> 0x04, SAC Fire4 (blue) -> 0x08, none -> 0x0F
        static constexpr u8 KEYPAD_CODES[static_cast<size_t>(KeypadKey::Count)] = {
            0x0A, // 0
            0x0D, // 1
            0x07, // 2
            0x0C, // 3
            0x02, // 4
            0x03, // 5
            0x0E, // 6
            0x05, // 7
            0x01, // 8
            0x0B, // 9
            0x09, // *
            0x06  // #
        };
        u8 val = 0x7F;
        u8 kp = 0x0F;
        for (size_t i = 0; i < static_cast<size_t>(KeypadKey::Count); ++i) {
            if (p.keypad[i]) kp &= KEYPAD_CODES[i];
        }
        if (type_ == ControllerType::SuperAction) {
            if (p.fire3) kp &= 0x04;
            if (p.fire4) kp &= 0x08;
        }
        val = static_cast<u8>((val & 0xF0) | kp);
        if (p.fire2) val &= ~0x40;
        return val;
    }
}

void ControllerInput::save_state(StateWriter& w) const {
    w.write_bool(joystick_mode_);
    w.write_u8(static_cast<u8>(type_));
    w.write_u8(quad_phase_[0]);
    w.write_u8(quad_phase_[1]);
}

void ControllerInput::load_state(StateReader& r) {
    joystick_mode_ = r.read_bool();
    type_ = static_cast<ControllerType>(r.read_u8() % 3);
    quad_phase_[0] = r.read_u8() & 3;
    quad_phase_[1] = r.read_u8() & 3;
}

} // namespace coleco
