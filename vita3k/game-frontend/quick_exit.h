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

#include <chrono>
#include <cstdint>

namespace game_frontend {

class QuickExitHold {
    using Clock = std::chrono::steady_clock;
    uint32_t controller = 0;
    Clock::time_point since{};
    bool consumed = false;

public:
    // Only a complete chord on one controller counts. A chord held across
    // cancellation or started inside settings must be released first.
    bool update(uint32_t held, Clock::time_point now, bool enabled) {
        if (held != controller) {
            controller = held;
            since = now;
            consumed = false;
        }
        if (!enabled)
            consumed = true;
        if (!held || consumed || now - since < std::chrono::seconds(1))
            return false;
        consumed = true;
        return true;
    }
};

} // namespace game_frontend
