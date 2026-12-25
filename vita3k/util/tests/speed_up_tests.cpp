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

#include "speed_up.h"
#include <rtc/rtc.h>

#include <cstdio>
#include <cstdlib>

namespace {

int failures = 0;

void check(bool cond, const char *what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

void test_scaled_clock_monotonic_and_continuous() {
    RtcScaledClock clk;
    check(clk.now(1000) == 1000, "initial real time");
    check(clk.now(2000) == 2000, "1x advances 1:1");

    // Switch to 3x at real=2000 (virt=2000): no jump at boundary
    check(clk.set_scale(3, 2000) == 3, "set_scale 3x");
    check(clk.now(2000) == 2000, "continuous on 1x -> 3x");
    check(clk.now(2500) == 3500, "3x advances 3:1 (500us real -> 1500us virt)");

    // Switch to 4x at real=2500 (virt=3500)
    check(clk.set_scale(4, 2500) == 4, "set_scale 4x");
    check(clk.now(2500) == 3500, "continuous on 3x -> 4x");
    check(clk.now(2600) == 3900, "4x advances 4:1 (100us real -> 400us virt)");

    // Return to 1x at real=2600 (virt=3900): never goes backwards
    check(clk.set_scale(1, 2600) == 1, "set_scale 1x");
    check(clk.now(2600) == 3900, "continuous on 4x -> 1x");
    check(clk.now(3600) == 4900, "1x resumes 1:1 after speed-up");

    // Clamping bounds
    check(clk.set_scale(0, 3600) == 1, "clamp below 1 to 1");
    check(clk.set_scale(-5, 3600) == 1, "clamp negative to 1");
    check(clk.set_scale(10, 3600) == 4, "clamp above 4 to 4");
}

void test_global_wait_scaling() {
    rtc_set_time_scale(1);
    check(rtc_time_scale() == 1, "global scale default 1");
    check(rtc_scale_wait_us(0) == 0, "wait 0 stays 0");
    check(rtc_scale_wait_us(16000) == 16000, "wait 1x unchanged");

    rtc_set_time_scale(4);
    check(rtc_time_scale() == 4, "global scale 4");
    check(rtc_scale_wait_us(16000) == 4000, "wait 4x divides by 4");
    check(rtc_scale_wait_us(2) == 1, "tiny nonzero wait clamps to 1us");
    check(rtc_scale_wait_us(0) == 0, "wait 0 stays 0 at 4x");

    rtc_set_time_scale(1);
    check(rtc_time_scale() == 1, "global scale restored to 1");
}

void test_frontend_speed_up_helpers() {
    using namespace game_frontend;
    check(parse_speed_up_factor("2") == 2, "parse 2");
    check(parse_speed_up_factor("3") == 3, "parse 3");
    check(parse_speed_up_factor("4") == 4, "parse 4");
    check(parse_speed_up_factor("1") == 2, "clamp 1 to 2");
    check(parse_speed_up_factor("8") == 4, "clamp 8 to 4");
    check(parse_speed_up_factor("bad") == 2, "invalid defaults to 2");
    check(parse_speed_up_factor("") == 2, "empty defaults to 2");

    check(effective_speed_up_scale(false, 4, false) == 1, "unheld -> 1x");
    check(effective_speed_up_scale(true, 4, true) == 1, "blocked -> 1x");
    check(effective_speed_up_scale(true, 3, false) == 3, "held & unblocked -> 3x");
    check(effective_speed_up_scale(true, 9, false) == 4, "held clamps factor to 4x");
}

} // namespace

int main() {
    test_scaled_clock_monotonic_and_continuous();
    test_global_wait_scaling();
    test_frontend_speed_up_helpers();
    return failures == 0 ? 0 : 1;
}
