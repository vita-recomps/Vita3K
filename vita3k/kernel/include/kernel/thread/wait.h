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

#include <kernel/types.h>
#include <rtc/rtc.h>

#include <algorithm>
#include <chrono>
#include <expected>
#include <limits>

// Returned instead of a result when the waiting thread exits or is being deleted. The guest never sees it.
struct ThreadExiting {};

// Result of a wait: a guest return code, or ThreadExiting.
using WaitResult = std::expected<SceInt32, ThreadExiting>;

using Deadline = std::chrono::steady_clock::time_point;

// What a waiting thread is blocked on, as sceKernelGetThreadInfo reports it.
struct WaitTarget {
    // One of SCE_KERNEL_WAITTYPE_*, or 0 if not waiting
    SceUInt32 type = 0;
    // UID of the object waited on, or 0 if there is none
    SceUID id = 0;
};

// Converts a guest timeout in microseconds into a deadline. A null timeout waits forever.
inline Deadline deadline_from(const SceUInt32 *timeout) {
    if (!timeout)
        return Deadline::max();
    return std::chrono::steady_clock::now() + std::chrono::microseconds(rtc_scale_wait_us(*timeout));
}

// Writes the time left before the deadline back to a guest timeout.
inline void writeback_timeout(SceUInt32 *timeout, Deadline deadline) {
    if (!timeout || deadline == Deadline::max())
        return;
    const auto left = std::chrono::duration_cast<std::chrono::microseconds>(deadline - std::chrono::steady_clock::now()).count();
    if (left <= 0) {
        *timeout = 0;
        return;
    }
    const auto scaled = static_cast<uint64_t>(left) * static_cast<uint64_t>(rtc_time_scale());
    *timeout = static_cast<SceUInt32>(std::min<uint64_t>(scaled, std::numeric_limits<SceUInt32>::max()));
}

// Turns a wait result into the value returned to the guest.
// ThreadExiting becomes SCE_KERNEL_OK, which the guest never sees: after the HLE call returns,
// run_loop sees the exit or delete request and stops the thread before the next guest instruction.
inline SceInt32 guest_result(WaitResult r) {
    return r.value_or(SCE_KERNEL_OK);
}
