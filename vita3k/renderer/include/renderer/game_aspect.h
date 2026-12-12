// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <atomic>
#include <cstdint>

namespace renderer::game_aspect {
// Optional single-game frontend. Keep the camera decision with the queued
// scenes and presentation, even when the guest is several frames ahead.
inline std::atomic<float> drawable{ 0 };
inline std::atomic<float> pending{ 0 };
inline std::atomic<bool> enabled{ false };
inline bool (*is_ui)(const uint8_t *, const uint8_t *) = nullptr;
// Optional normalized pivot for world-space labels rendered as HUD text.
inline bool (*label_anchor)(const uint8_t *, uint32_t, float &, float &) = nullptr;
inline thread_local float scene = 0;
inline std::atomic<float> presented{ 0 };

inline float begin_camera() {
    const float a = drawable.load();
    pending = a;
    return a;
}
} // namespace renderer::game_aspect
