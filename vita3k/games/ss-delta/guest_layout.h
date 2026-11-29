#pragma once

#include <cstdint>

namespace ss_delta {

constexpr uint32_t SAVE_IMAGE_HOLDER = 0x81c9a160;
constexpr uint32_t SAVE_IMAGE_SIZE = 0xef0e0;
constexpr uint32_t SAVE_IMAGE_CHECKSUM = 0x1c;

// These 1.30 class markers moved by 0x80 bytes in the AS eboot.
constexpr bool matches_class(uint32_t actual, uint32_t western_address) {
    return actual == western_address || actual == western_address - 0x80;
}

} // namespace ss_delta
