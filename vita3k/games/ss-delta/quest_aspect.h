// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstdint>
#include <cstring>

namespace ss_delta::quest_aspect {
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
