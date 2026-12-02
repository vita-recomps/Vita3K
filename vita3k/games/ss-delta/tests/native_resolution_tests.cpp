#include "native_resolution.h"

#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace ss_delta::native_resolution;

namespace {

constexpr uint32_t retail_x = 0x3f7a6f4e;
constexpr uint32_t retail_y = 0x3f7b13b2;

void check(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

void write_word(uint8_t *bytes, size_t offset, uint32_t value) {
    std::memcpy(bytes + offset, &value, sizeof(value));
}

uint32_t read_word(const uint8_t *bytes, size_t offset) {
    uint32_t value;
    std::memcpy(&value, bytes + offset, sizeof(value));
    return value;
}

void check_mode(int id, Mode expected) {
    const auto mode = mode_for(id);
    check(mode.width == expected.width && mode.height == expected.height, "native dimensions");
    check(mode.padded_width() % 32 == 0 && mode.padded_height() % 32 == 0, "padding");
    check(mode.uv_x() > 0 && mode.uv_x() <= 1 && mode.uv_y() > 0 && mode.uv_y() <= 1, "UV domain");

    std::array<uint8_t, 160> bytes;
    bytes.fill(0x7b);
    write_word(bytes.data(), 4, retail_x);
    write_word(bytes.data(), 12, retail_y);
    write_word(bytes.data(), 52, retail_x);
    write_word(bytes.data(), 60, retail_y);
    auto expected_bytes = bytes;
    if (id != 1) {
        write_word(expected_bytes.data(), 52, std::bit_cast<uint32_t>(mode.uv_x()));
        write_word(expected_bytes.data(), 60, std::bit_cast<uint32_t>(mode.uv_y()));
    }

    const auto changed = patch_literals(bytes.data(), bytes.size(), 32, 8, mode);
    check(changed == (id == 1 ? 0u : 1u), "recognized literal pair");
    check(bytes == expected_bytes, "unexpected literal or byte change");
    const float x = std::bit_cast<float>(read_word(bytes.data(), 52));
    const float y = std::bit_cast<float>(read_word(bytes.data(), 60));
    check(std::abs(x - mode.uv_x()) < 0.000001f && std::abs(y - mode.uv_y()) < 0.000001f, "wrong UV ratio");
    check(patch_literals(bytes.data(), bytes.size(), 32, 8, mode) == 0, "not idempotent");
}

}

int main() {
    check(setting_mode("true") == 0 && setting_mode("false") == 1 && setting_mode("640x368") == 2 && setting_mode("half") == 3, "display choices");
    constexpr std::array expected = { Mode{ 960, 544 }, Mode{ 720, 408 }, Mode{ 640, 368 }, Mode{ 480, 272 } };
    for (size_t i = 0; i < expected.size(); ++i)
        check_mode(static_cast<int>(i), expected[i]);
    check(mode_for(4).width == 960 && mode_for(99).height == 544, "game fallback mode");
    check(std::abs(mode_for(3).uv_y() - 272.0f / 288) < 0.000001f, "half-depth padding");

    std::array<uint8_t, 192> data;
    data.fill(0x55);
    const auto original = data;
    const std::array counts = { size_t{ 0 }, size_t{ 1 }, size_t{ 2 }, size_t{ 8 }, std::numeric_limits<size_t>::max() };
    size_t cases = 0;
    for (size_t size = 0; size <= 128; ++size) {
        for (size_t offset = 0; offset <= 140; ++offset) {
            for (const auto count : counts) {
                check(patch_literals(data.data(), size, offset, count, mode_for(3)) == 0, "invalid or unmatched data changed");
                check(data == original, "bounds violation");
                ++cases;
            }
        }
    }
    check(patch_literals(nullptr, 128, 0, 8, mode_for(3)) == 0, "null input");
    std::cout << "PASS native modes, display choices, per-mode depth UVs, table-only changes, idempotency and " << cases << " bounds cases\n";
}
