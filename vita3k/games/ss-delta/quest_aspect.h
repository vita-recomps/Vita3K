// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace ss_delta::quest_aspect {
// Ally names use eight outline quads and one face quad per glyph.
// The game already projected the name onto the expanded camera. Fit the
// lettering around its own center, leaving other text on the HUD rectangle.
inline bool label_anchor(const uint8_t *vertices, uint32_t count, float &x, float &y) {
    if (!vertices || !count || count % 36 != 0)
        return false;
    float left = 960.f, top = 544.f, right = 0.f, bottom = 0.f;
    const uint32_t outline = count / 9 * 8;
    for (uint32_t i = 0; i < count; ++i) {
        const auto *v = vertices + i * 24;
        uint32_t color;
        std::memcpy(&color, v + 12, sizeof(color));
        if ((color & 0x00ffffffu) != (i < outline ? 0x00d2dce1u : 0x00000014u))
            return false;
        float xy[2];
        std::memcpy(xy, v, sizeof(xy));
        if (!std::isfinite(xy[0]) || !std::isfinite(xy[1]))
            return false;
        left = std::min(left, xy[0]);
        right = std::max(right, xy[0]);
        top = std::min(top, xy[1]);
        bottom = std::max(bottom, xy[1]);
    }
    // Names beside off-screen arrows are laid out in fixed rows at
    // the HUD edges. Keep the names and arrows together.
    if ((std::abs(left - 43.f) < 3.f || std::abs(right - 917.f) < 3.f)
        && std::abs(std::remainder(top - 225.5f, 30.f)) < 0.1f)
        return false;
    if (left >= right || top >= bottom || right < 0.f || bottom < 0.f || left > 960.f || top > 544.f)
        return false;
    x = std::clamp((left + right) / 1920.f, 0.f, 1.f);
    y = std::clamp((top + bottom) / 1088.f, 0.f, 1.f);
    return true;
}

inline bool is_ui(const uint8_t *hash, const uint8_t *quad) {
    // Same Vulkan programs, different guest hashes per region.
    uint64_t prefix = 0;
    for (int i = 0; i < 8; ++i)
        prefix = (prefix << 8) | hash[i];
    switch (prefix) {
    case 0xf13403754d1fe1c7ULL: // text US
    case 0x89ec6d31b9b6a0e5ULL: // EU
    case 0x38b4c6bf118010d8ULL: // Asia
        return true;
    case 0xfd8e9c7b025c887bULL: // sprites US
    case 0xf1719325d55f689bULL: // EU
    case 0x1782d254a4440321ULL: // Asia
        break;
    default:
        return false;
    }
    // Mind's Eye and fades use the sprite program too. Leave
    // a full-screen quad on the same viewport as the world.
    unsigned corners = 0;
    if (quad) {
        for (int i = 0; i < 4; ++i) {
            float xy[2];
            std::memcpy(xy, quad + i * 24, sizeof(xy));
            if ((xy[0] == 0.f || xy[0] == 960.f) && (xy[1] == 0.f || xy[1] == 544.f))
                corners |= 1u << ((xy[0] != 0.f) + 2 * (xy[1] != 0.f));
        }
    }
    return corners != 15;
}
} // namespace ss_delta::quest_aspect
