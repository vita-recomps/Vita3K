// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <renderer/game_aspect.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace ss_delta::quest_aspect {
enum class Placement { Centered,
    Balanced,
    Edges };
inline Placement placement = Placement::Balanced;
inline Placement parse_placement(std::string_view value) {
    if (value == "edges")
        return Placement::Edges;
    return value == "centered" ? Placement::Centered : Placement::Balanced;
}

// The renderer fits a 960x544 rectangle and distributes the remaining
// width according to the pivot. Use the same offset for both sides.
inline float edge_offset(float aspect, Placement mode) {
    constexpr float base = 960.f / 544.f;
    if (mode == Placement::Centered || !(aspect > 16.f / 9.f))
        return 0.f;
    const float width = mode == Placement::Balanced ? std::min(aspect, 21.f / 9.f) : aspect;
    return 0.5f * (width - base) / (aspect - base);
}

inline float counter_inset(float aspect) {
    // When the left gutter cannot contain the performance graph, clear
    // the life gauge. Keep the counter at the top on wider gutters.
    const float gutter = (0.5f - edge_offset(aspect, placement)) * (aspect * 544.f - 960.f);
    return gutter < 215.f ? 166.f / 544.f : 0.f;
}

// Ally names use eight outline quads and one face quad per glyph.
// The game already projected the name onto the expanded camera. Fit the
// lettering around its own center, leaving other text on the HUD rectangle.
inline bool label_anchor(const uint8_t *vertices, uint32_t count, float &x, float &y, float offset = 0.f) {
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
        && std::abs(std::remainder(top - 225.5f, 30.f)) < 0.1f) {
        x = 0.5f + (left < 46.f ? -offset : offset);
        return offset != 0.f;
    }
    if (left >= right || top >= bottom || right < 0.f || bottom < 0.f || left > 960.f || top > 544.f)
        return false;
    x = std::clamp((left + right) / 1920.f, 0.f, 1.f);
    y = std::clamp((top + bottom) / 1088.f, 0.f, 1.f);
    return true;
}

inline bool is_snapshot(const uint8_t *fragment, const uint8_t *quad) {
    // Sepia quest image. The page slides horizontally during the zoom out.
    uint64_t prefix = 0;
    for (unsigned i = 0; i < 8; ++i)
        prefix = (prefix << 8) | fragment[i];
    if (prefix != 0xd68345ed6181a6ceULL && prefix != 0xa58520d08a691c0cULL && prefix != 0x8650397e2961f63cULL)
        return false;
    for (unsigned i = 0; i < 4; ++i) {
        float uv[2];
        std::memcpy(uv, quad + i * 24 + 16, sizeof(uv));
        if (uv[0] != (i & 1) || uv[1] != (i >> 1))
            return false;
    }
    return true;
}

inline bool hand_sprite(float left, float top, float right, float bottom) {
    // Both hands slide in before settling partly outside the Vita frame.
    return std::abs(right - left - 406.f) < 0.1f && (left < 0 || right > 960) && top >= 150 && top <= 160 && bottom >= 555 && bottom <= 570;
}

inline bool hud_anchor(const uint8_t *vertices, uint32_t count, uint32_t stride, float aspect, float &x, float &y) {
    const float offset = edge_offset(aspect, placement);
    if (!vertices || count < 4 || renderer::game_aspect::centered_ui)
        return false;

    // Both the sprite and parchment formats begin with XY. Only move
    // complete batches in known HUD regions. Leave central banners,
    // mixed batches, full-screen effects and the Black Rite touch icon fitted.
    float left = 960.f, top = 544.f, right = 0.f, bottom = 0.f;
    for (uint32_t i = 0; i < count; ++i) {
        float xy[2];
        std::memcpy(xy, vertices + i * stride, sizeof(xy));
        if (!std::isfinite(xy[0]) || !std::isfinite(xy[1]))
            return false;
        left = std::min(left, xy[0]);
        right = std::max(right, xy[0]);
        top = std::min(top, xy[1]);
        bottom = std::max(bottom, xy[1]);
    }
    // The pause frame starts with its left parchment strip. All later
    // draws, including outlined text and offerings, belong to the menu.
    if (stride == 32 && count == 4 && left == 0 && top == 0 && right == 120 && bottom == 544) {
        renderer::game_aspect::centered_ui = true;
        return false;
    }
    if (count == 4 && stride == 24 && aspect > 16.f / 9.f && hand_sprite(left, top, right, bottom))
        return true;
    // Life and Magic labels underneath the hands, including their counters.
    if (top >= 435 && bottom <= 485 && left >= 730 && right <= 907 && (top == 447 || top == 435.5f || std::abs(top - 448.5f) < 0.25f))
        return false;
    // Transformed spells draw a cancel hint and three action rows. The
    // hint uses the same outlined font as projected ally names.
    const bool action = left >= 480 && right <= 960 && ((top >= 277 && bottom <= 337 && right >= 850) || (right >= 770 && (top == 352 || top == 417 || top == 482 || top == 361 || top == 426 || top == 491)));
    if (!action && stride == 24 && count % 36 == 0 && label_anchor(vertices, count, x, y, offset))
        return false;
    if (!offset)
        return false;
    const bool compass = left >= 800 && bottom <= 160;
    const bool offerings = left >= 700 && top >= 320;
    const bool gauge = (right <= 180 && bottom <= 175)
        || (left >= 70 && left <= 360 && left + right <= 720 && right <= 600 && bottom <= 58);
    const bool arrow = count == 4 && top >= 160 && bottom <= 370
        && right - left <= 45 && bottom - top <= 45;
    if (compass || offerings || action || (arrow && left >= 915))
        x += offset;
    else if (gauge || (arrow && right <= 45))
        x -= offset;
    return false;
}

inline renderer::game_aspect::Framing screen_framing(const uint8_t *hash, const uint8_t *quad, uint32_t stride) {
    using renderer::game_aspect::Framing;
    if (!quad)
        return Framing::Camera;
    uint64_t prefix = 0;
    for (int i = 0; i < 8; ++i)
        prefix = (prefix << 8) | hash[i];
    // A one-frame camera initialization occurs behind the loading book.
    // Its 961x545 background scales by up to 20% while the center
    // moves from (480,272) to (478.8,269.2). Initialization can occur
    // at a different point in this animation at each frame rate.
    if (stride == 24 && (prefix == 0xfd8e9c7b025c887bULL || prefix == 0xf1719325d55f689bULL || prefix == 0x1782d254a4440321ULL)) {
        float right;
        std::memcpy(&right, quad, sizeof(right));
        const float t = (right - 960.5f) / 94.9f;
        if (!(t >= 0.f && t <= 1.001f))
            return Framing::Camera;
        for (unsigned i = 0; i < 4; ++i) {
            float xy[2];
            std::memcpy(xy, quad + i * stride, sizeof(xy));
            const float x = i % 2 ? -0.5f - 97.3f * t : right;
            const float y = i < 2 ? 544.5f + 51.7f * t : -0.5f - 57.3f * t;
            if (!(std::abs(xy[0] - x) < 0.05f && std::abs(xy[1] - y) < 0.05f))
                return Framing::Camera;
        }
        return Framing::Fitted;
    }
    // The rotating burst starts before the first quest shot.
    if (stride != 32 || (prefix != 0xf13403754d1fe1c7ULL && prefix != 0x89ec6d31b9b6a0e5ULL && prefix != 0x38b4c6bf118010d8ULL))
        return Framing::Camera;
    float sum_x = 0.f, sum_y = 0.f, min_radius_sq = 1e9f;
    for (unsigned i = 0; i < 4; ++i) {
        float xy[2];
        std::memcpy(xy, quad + i * stride, sizeof(xy));
        const float dx = xy[0] - 478.8f, dy = xy[1] - 269.2f;
        min_radius_sq = std::min(min_radius_sq, dx * dx + dy * dy);
        sum_x += xy[0];
        sum_y += xy[1];
    }
    const float x = sum_x * 0.25f, y = sum_y * 0.25f;
    // The two loading layers loop independently and shrink to a point.
    // Either may be the only layer submitted on a given frame.
    const bool burst = (std::abs(x - 479.2f) < 0.1f && std::abs(y - 262.2f) < 0.1f)
        || (std::abs(x - 469.f) < 0.1f && std::abs(y - 226.5f) < 0.1f)
        || (min_radius_sq >= 600.f * 600.f && std::abs(x - 478.8f) < 0.1f && std::abs(y - 269.2f) < 0.1f);
    return burst ? Framing::Expanded : Framing::Camera;
}

inline bool quad_rotated(const uint8_t *quad, uint32_t stride, float &min_side_sq) {
    float xy[4][2];
    for (int i = 0; i < 4; ++i) {
        std::memcpy(xy[i], quad + i * stride, sizeof(xy[i]));
        if (!std::isfinite(xy[i][0]) || !std::isfinite(xy[i][1]))
            return false;
    }
    const float e1x = xy[1][0] - xy[0][0], e1y = xy[1][1] - xy[0][1];
    const float e2x = xy[2][0] - xy[0][0], e2y = xy[2][1] - xy[0][1];
    min_side_sq = std::min(e1x * e1x + e1y * e1y, e2x * e2x + e2y * e2y);
    return (std::abs(e1x) > 0.5f && std::abs(e1y) > 0.5f)
        || (std::abs(e2x) > 0.5f && std::abs(e2y) > 0.5f);
}

inline bool is_ui(const uint8_t *hash, const uint8_t *quad, uint32_t vertices = 4, uint32_t stride = 24) {
    // Same Vulkan programs, different guest hashes per region.
    uint64_t prefix = 0;
    for (int i = 0; i < 8; ++i)
        prefix = (prefix << 8) | hash[i];
    switch (prefix) {
    case 0xf13403754d1fe1c7ULL: // text / 2D screen effects US
    case 0x89ec6d31b9b6a0e5ULL: // EU
    case 0x38b4c6bf118010d8ULL: // Asia
        if (quad && stride == 32 && vertices == 4) {
            float min_side_sq = 0.f;
            if (quad_rotated(quad, stride, min_side_sq))
                return false;
            float left = 960.f, top = 544.f, right = 0.f, bottom = 0.f;
            for (int i = 0; i < 4; ++i) {
                float xy[2];
                std::memcpy(xy, quad + i * stride, sizeof(xy));
                if (!std::isfinite(xy[0]) || !std::isfinite(xy[1]))
                    return true;
                left = std::min(left, xy[0]);
                right = std::max(right, xy[0]);
                top = std::min(top, xy[1]);
                bottom = std::max(bottom, xy[1]);
            }
            // Full-screen flashes and wide edge-overhanging loading/combat clouds
            // share this shader with parchment and text, which stay axis-aligned
            // and smaller than 300 px wide when overhanging a HUD corner.
            if (left <= 0.f && right >= 960.f && top <= 0.f && bottom >= 544.f)
                return false;
            if ((left < 0.f || right > 960.f) && bottom > 0.f && top < 544.f
                && right - left >= 300.f && bottom - top >= 150.f)
                return false;
        }
        return true;
    case 0xfd8e9c7b025c887bULL: // sprites US
    case 0xf1719325d55f689bULL: // EU
    case 0x1782d254a4440321ULL: // Asia
        break;
    default:
        return false;
    }
    if (renderer::game_aspect::framing == renderer::game_aspect::Framing::Expanded) {
        // Loading tips and the button prompt use the sprite program.
        // Rotating burst layers overhang the screen and must stay wide.
        if (!quad || !vertices)
            return false;
        for (uint32_t i = 0; i < vertices; ++i) {
            float xy[2];
            std::memcpy(xy, quad + i * 24, sizeof(xy));
            if (!(xy[0] >= -1 && xy[0] <= 961 && xy[1] >= -1 && xy[1] <= 545))
                return false;
        }
        return true;
    }
    // Mind's Eye, blood splatters, and fades use the sprite program too.
    // Leave full-screen and camera-lens effects on the world viewport.
    unsigned corners = 0;
    if (quad && stride == 24 && vertices == 8) {
        // Mind's Eye opens with mirrored, zooming black halves. The
        // seam stays at mid-height even as the outer edges move.
        bool mirrored_black = true;
        for (int i = 0; i < 8; ++i) {
            float xy[2];
            uint32_t color;
            std::memcpy(xy, quad + i * 24, sizeof(xy));
            std::memcpy(&color, quad + i * 24 + 12, sizeof(color));
            const bool right = (i & 1) != (i >> 2);
            if ((color & 0x00ffffff) || !std::isfinite(xy[0]) || !std::isfinite(xy[1])
                || (right ? xy[0] < 960.f : xy[0] > 0.f)
                || ((i & 2) ? (i < 4 ? xy[1] < 544.f : xy[1] > 0.f) : std::abs(xy[1] - 272.f) > 0.01f)) {
                mirrored_black = false;
                break;
            }
        }
        if (mirrored_black)
            return false;
    }
    if (quad && stride == 24 && vertices >= 4 && vertices % 4 == 0) {
        // Hit blood splatters are batches of large rotated white-tinted quads
        // that overhang the screen edges and fade out one by one.
        bool splatter = true;
        for (uint32_t q = 0; q < vertices; q += 4) {
            float min_side_sq = 0.f;
            if (!quad_rotated(quad + q * 24, 24, min_side_sq) || min_side_sq < 200.f * 200.f) {
                splatter = false;
                break;
            }
            for (uint32_t i = 0; i < 4; ++i) {
                uint32_t color;
                std::memcpy(&color, quad + (q + i) * 24 + 12, sizeof(color));
                if ((color & 0x00ffffffu) != 0x00ffffffu) {
                    splatter = false;
                    break;
                }
            }
            if (!splatter)
                break;
        }
        if (splatter)
            return false;
    }
    if (quad && stride == 24 && vertices == 4) {
        for (int i = 0; i < 4; ++i) {
            float xy[2];
            std::memcpy(xy, quad + i * 24, sizeof(xy));
            if (std::isfinite(xy[0]) && std::isfinite(xy[1])
                && (xy[0] <= 0.f || xy[0] >= 960.f) && (xy[1] <= 0.f || xy[1] >= 544.f))
                corners |= 1u << ((xy[0] > 0.f) + 2 * (xy[1] > 0.f));
        }
    }
    return corners != 15;
}
} // namespace ss_delta::quest_aspect
