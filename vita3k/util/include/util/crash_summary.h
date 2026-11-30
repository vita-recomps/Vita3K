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

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace logging {

inline void append_crash_frame(char *buf, size_t buf_size, size_t &len, int frame_index, const char *module_short, uint64_t offset) noexcept {
    if (!buf || buf_size == 0 || len >= buf_size)
        return;

    const char *mod = (module_short && module_short[0]) ? module_short : "?";
    const size_t avail = buf_size - len;
    const int written = std::snprintf(
        buf + len,
        avail,
        "%s#%02d %s+0x%llx",
        len > 0 ? " " : "",
        frame_index,
        mod,
        static_cast<unsigned long long>(offset));
    if (written < 0 || static_cast<size_t>(written) >= avail) {
        buf[len] = '\0';
        return;
    }
    len += static_cast<size_t>(written);
}

inline void format_crash_summary(char *out, size_t out_size, const char *reason, const char *frames) noexcept {
    if (!out || out_size == 0)
        return;

    const char *r = (reason && reason[0]) ? reason : "unknown";
    if (frames && frames[0])
        std::snprintf(out, out_size, "Crash summary: %s | %s", r, frames);
    else
        std::snprintf(out, out_size, "Crash summary: %s", r);
    out[out_size - 1] = '\0';
}

} // namespace logging
