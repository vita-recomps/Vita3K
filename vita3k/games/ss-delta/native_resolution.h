// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace ss_delta::native_resolution {
struct Mode {
    uint32_t width;
    uint32_t height;

    constexpr uint32_t padded_width() const { return (width + 31u) & ~31u; }
    constexpr uint32_t padded_height() const { return (height + 31u) & ~31u; }
    constexpr float uv_x() const { return static_cast<float>(width) / padded_width(); }
    constexpr float uv_y() const { return static_cast<float>(height) / padded_height(); }
};

constexpr Mode mode_for(int mode) {
    switch (mode) {
    case 1: return { 720, 408 };
    case 2: return { 640, 368 };
    case 3: return { 480, 272 };
    default: return { 960, 544 };
    }
}

// The settings reader canonicalizes legacy Boolean spellings.
constexpr int setting_mode(std::string_view value) {
    if (value == "half")
        return 3;
    if (value == "640x368")
        return 2;
    return value == "false" ? 1 : 0;
}

inline size_t patch_literals(uint8_t *bytes, size_t size, size_t table, size_t count, Mode mode) {
    constexpr size_t record_size = 2 * sizeof(uint32_t); // register, value
    if (!bytes || table > size || count < 2 || count > (size - table) / record_size)
        return 0;
    // Preserve the retail bits. Its stored Y ratio differs from the computed one by one ULP.
    if (mode.width == 720 && mode.height == 408)
        return 0;
    constexpr uint32_t original_x = 0x3f7a6f4e;
    constexpr uint32_t original_y = 0x3f7b13b2;
    const float ratio_x = mode.uv_x(), ratio_y = mode.uv_y();
    uint32_t bits_x, bits_y;
    std::memcpy(&bits_x, &ratio_x, sizeof(bits_x));
    std::memcpy(&bits_y, &ratio_y, sizeof(bits_y));
    if (bits_x == original_x && bits_y == original_y)
        return 0;

    size_t changed = 0;
    for (size_t i = 0; i + 1 < count; ++i) {
        auto *x = bytes + table + i * record_size + sizeof(uint32_t);
        auto *y = x + record_size;
        uint32_t before_x, before_y;
        std::memcpy(&before_x, x, sizeof(before_x));
        std::memcpy(&before_y, y, sizeof(before_y));
        if (before_x != original_x || before_y != original_y)
            continue;
        std::memcpy(x, &bits_x, sizeof(bits_x));
        std::memcpy(y, &bits_y, sizeof(bits_y));
        ++changed;
    }
    return changed;
}
}
