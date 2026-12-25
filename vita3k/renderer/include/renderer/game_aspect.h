// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>

namespace renderer::game_aspect {
// Optional single-game frontend. Keep the camera decision with the queued
// scenes and presentation, even when the guest is several frames ahead.
inline std::atomic<float> drawable{ 0 };
inline std::atomic<bool> enabled{ false };
inline bool (*is_ui)(const uint8_t *, const uint8_t *, uint32_t, uint32_t) = nullptr;
// Optional normalized pivot for a complete HUD batch, in guest coordinates.
// Return true for a sprite that must be fitted before GPU clipping.
inline bool (*hud_anchor)(const uint8_t *, uint32_t, uint32_t, float, float &, float &) = nullptr;
// Optional vertical inset for the diagnostic overlay, in viewport heights.
inline float (*counter_inset)(float) = nullptr;
// Full-screen art can precede its camera or cover a camera being initialized.
// These overrides belong to a single presented frame.
enum class Framing { Camera,
    Fitted,
    Expanded };
inline Framing (*screen_framing)(const uint8_t *, const uint8_t *, uint32_t) = nullptr;
inline thread_local Framing framing = Framing::Camera;
inline thread_local bool loading_before_camera = false;
// A modal HUD can claim the remaining UI batches of this frame.
inline thread_local bool centered_ui = false;
// A captured world image can be drawn on subsequent fixed-aspect pages.
inline bool (*is_snapshot)(const uint8_t *, const uint8_t *) = nullptr;
inline thread_local float snapshot_aspect = 0;
inline thread_local bool drew_snapshot = false;
inline thread_local float scene = 0;
inline std::atomic<float> presented{ 0 };

// Guest camera updates can run ahead of scene submission. Keep one decision
// per update, including zero for an unsupported drawable. A camera arriving
// after the first scene belongs to a later frame, even during HUD submission.
class FrameAspects {
    std::mutex mutex;
    // At 120 Hz we observed up to two updates ahead of the current frame.
    // Bound the backlog so abandoned frames cannot accumulate indefinitely.
    std::array<float, 3> pending{};
    unsigned count = 0;
    float current = 0;
    bool started = false;

    float take() {
        if (!count)
            return 0;
        const float aspect = pending[0];
        for (unsigned i = 1; i < count; ++i)
            pending[i - 1] = pending[i];
        --count;
        return aspect;
    }

public:
    void camera(float aspect) {
        const std::lock_guard lock(mutex);
        if (count == pending.size())
            take();
        pending[count++] = aspect;
    }

    float for_scene() {
        const std::lock_guard lock(mutex);
        if (!started) {
            current = take();
            started = true;
        }
        return current;
    }

    float finish() {
        const std::lock_guard lock(mutex);
        const float aspect = started ? current : take();
        started = false;
        return aspect;
    }
};

inline FrameAspects frames;

inline float begin_camera() {
    const float a = drawable.load();
    frames.camera(a);
    return a;
}
} // namespace renderer::game_aspect
