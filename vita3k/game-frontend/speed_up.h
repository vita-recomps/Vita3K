// Vita3K emulator project
// Copyright (C) 2026 Vita3K team
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

#pragma once

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>

namespace game_frontend {

constexpr int SPEED_UP_MIN_FACTOR = 2;
constexpr int SPEED_UP_MAX_FACTOR = 4;

inline int parse_speed_up_factor(std::string_view value) {
    int parsed = SPEED_UP_MIN_FACTOR;
    const auto [ptr, ec] = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (ec != std::errc{} || ptr != value.data() + value.size())
        return SPEED_UP_MIN_FACTOR;
    return std::clamp(parsed, SPEED_UP_MIN_FACTOR, SPEED_UP_MAX_FACTOR);
}

// A single gamepad input (button or trigger) for hold-to-speed-up.
struct SpeedUpPadInput {
    int button = -1; // SDL_GamepadButton, or -1 if trigger/none
    int axis = -1; // SDL_GAMEPAD_AXIS_LEFT_TRIGGER / RIGHT_TRIGGER, or -1

    bool valid() const {
        return button >= 0 || axis >= 0;
    }

    bool operator==(const SpeedUpPadInput &o) const {
        return button == o.button && axis == o.axis;
    }
};

struct SpeedUpPadBinding {
    SpeedUpPadInput first;
    SpeedUpPadInput second; // optional chord partner

    bool enabled() const {
        return first.valid();
    }
};

// Computes the effective virtual-clock scale (1 when inactive or blocked by menu/dialog/multiplayer).
inline int effective_speed_up_scale(bool held, int factor, bool blocked) {
    if (!held || blocked)
        return 1;
    return std::clamp(factor, SPEED_UP_MIN_FACTOR, SPEED_UP_MAX_FACTOR);
}

} // namespace game_frontend
