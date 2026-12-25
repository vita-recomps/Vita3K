#include "native_resolution.h"
#include "quest_aspect.h"
#include <renderer/game_aspect.h>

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

void check_frame_aspects() {
    renderer::game_aspect::FrameAspects frames;
    constexpr float wide = 32.f / 9.f;
    constexpr float tall = 16.f / 10.f;
    check(frames.for_scene() == 0, "book starts fitted");
    frames.camera(wide);
    check(frames.for_scene() == 0 && frames.finish() == 0, "late camera cannot expand a book frame");
    check(frames.for_scene() == wide, "quest begins wide");
    frames.camera(tall);
    check(frames.for_scene() == wide && frames.finish() == wide, "resize between world and HUD");
    check(frames.for_scene() == tall && frames.finish() == tall, "resized camera survives previous flip");

    // Two camera updates between submissions, followed by none.
    for (int i = 0; i < 1000; ++i) {
        frames.camera(wide);
        frames.camera(wide);
        for (int j = 0; j < 2; ++j)
            check(frames.for_scene() == wide && frames.finish() == wide, "lost queued quest camera");
    }
    check(frames.for_scene() == 0 && frames.finish() == 0, "journal immediately returns to fitted");
    frames.camera(0);
    frames.camera(tall);
    check(frames.for_scene() == 0 && frames.finish() == 0, "unsupported drawable preserves ordering");
    check(frames.finish() == tall && frames.finish() == 0, "submission without scenes");

    frames.camera(wide);
    for (int i = 0; i < 3; ++i)
        frames.camera(tall);
    for (int i = 0; i < 3; ++i)
        check(frames.for_scene() == tall && frames.finish() == tall, "discard oldest on overflow");
    check(frames.finish() == 0, "bounded backlog drained");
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

} // namespace

int main() {
    check_frame_aspects();
    using ss_delta::quest_aspect::is_ui;
    using ss_delta::quest_aspect::label_anchor;
    std::array<uint8_t, 36 * 24> label{};
    const auto set_label = [&](float left, float top) {
        for (int i = 0; i < 36; ++i) {
            const float xy[] = { left + (i % 2) * 20.f, top + (i / 2 % 2) * 23.f };
            const uint32_t color = i < 32 ? 0xffd2dce1 : 0xff000014;
            std::memcpy(label.data() + i * 24, xy, sizeof(xy));
            std::memcpy(label.data() + i * 24 + 12, &color, sizeof(color));
        }
    };
    float x = 0.5f, y = 0.5f;
    set_label(710.f, 124.5f);
    check(label_anchor(label.data(), 36, x, y) && x == 0.75f && y == 0.25f, "ally name pivot");
    check(!label_anchor(label.data(), 35, x, y), "partial glyph");
    label[35 * 24 + 12] = 0;
    check(!label_anchor(label.data(), 36, x, y), "different glyph face");
    set_label(43.f, 225.5f);
    check(!label_anchor(label.data(), 36, x, y), "left arrow");
    set_label(896.5f, 195.5f);
    check(!label_anchor(label.data(), 36, x, y), "right arrow");
    set_label(std::numeric_limits<float>::quiet_NaN(), 10.f);
    check(!label_anchor(label.data(), 36, x, y), "invalid glyph");
    set_label(500.f, 260.f);
    label[12] = 0;
    check(!label_anchor(label.data(), 36, x, y), "different outline");
    using namespace ss_delta::quest_aspect;
    constexpr float wide = 32.f / 9.f;
    check(parse_placement("centered") == Placement::Centered && parse_placement("edges") == Placement::Edges
            && parse_placement("") == Placement::Balanced && parse_placement("invalid") == Placement::Balanced,
        "placement options and fallback");
    check(edge_offset(wide, Placement::Centered) == 0.f && edge_offset(16.f / 9.f, Placement::Edges) == 0.f
            && edge_offset(1.6f, Placement::Balanced) == 0.f,
        "normal and centered layouts");
    check(edge_offset(21.f / 9.f, Placement::Balanced) == 0.5f && edge_offset(wide, Placement::Edges) == 0.5f,
        "full available width");
    check(std::abs(edge_offset(wide, Placement::Balanced) * (wide - 960.f / 544.f)
              - (21.f / 9.f - 960.f / 544.f) / 2.f)
            < 0.0001f,
        "balanced width cap");
    placement = Placement::Edges;
    set_label(43.f, 225.5f);
    x = y = 0.5f;
    hud_anchor(label.data(), 36, 24, wide, x, y);
    check(x == 0.f && y == 0.5f, "left arrow label follows HUD");
    set_label(710.f, 124.5f);
    hud_anchor(label.data(), 36, 24, wide, x, y);
    check(x == 0.75f && y == 0.25f, "world label ignores HUD placement");
    const auto pivot = [&](float left, float top, float right, float bottom, unsigned stride = 24) {
        std::array<uint8_t, 128> batch{};
        for (int i = 0; i < 4; ++i) {
            const float xy[] = { i % 2 ? right : left, i < 2 ? top : bottom };
            std::memcpy(batch.data() + i * stride, xy, sizeof(xy));
        }
        x = y = 0.5f;
        hud_anchor(batch.data(), 4, stride, wide, x, y);
        return x;
    };
    check(pivot(5, 5, 165, 165) == 0 && pivot(118, 0, 482, 38) == 0, "life and health");
    check(pivot(828, -12, 972, 132) == 1 && pivot(708, 346, 968, 544, 32) == 1, "compass and parchment");
    check(pivot(360, 12, 600, 45) == 0.5f && pivot(0, 0, 960, 544) == 0.5f
            && pivot(5, 400, 140, 540) == 0.5f,
        "center prompt, fade and touch control");
    check(pivot(698.6f, 352, 911, 392, 32) == 1 && pivot(692, 491, 789, 513) == 1
            && pivot(881, 277, 941, 337) == 1,
        "spell rows, text and cancel prompt move together");
    check(hand_sprite(-53, 154, 353, 560) && hand_sprite(603, 151.5f, 1009, 562.5f)
            && !hand_sprite(0, 0, 960, 544),
        "only hand art can overhang the fitted frame");
    check(pivot(760, 447, 890, 477, 32) == 0.5f && pivot(769, 448.6f, 835, 475) == 0.5f,
        "Magic label stays below the hand");
    pivot(0, 0, 120, 544, 32);
    check(pivot(876, 358, 948, 430) == 0.5f && pivot(86, 140, 122, 176, 32) == 0.5f,
        "pause offerings and selection stay inside the frame");
    renderer::game_aspect::centered_ui = false;
    check(pivot(876, 358, 948, 430) == 1, "gameplay resumes after pause");
    placement = Placement::Balanced;
    std::array<uint8_t, 96> quad{};
    const auto set_xy = [&](int index, float x, float y) {
        std::memcpy(quad.data() + index * 24, &x, sizeof(x));
        std::memcpy(quad.data() + index * 24 + 4, &y, sizeof(y));
    };
    set_xy(1, 960.f, 0.f);
    set_xy(2, 0.f, 544.f);
    set_xy(3, 960.f, 544.f);
    const auto hash = [](uint64_t prefix) {
        std::array<uint8_t, 8> bytes{};
        for (int i = 0; i < 8; ++i)
            bytes[i] = static_cast<uint8_t>(prefix >> (56 - 8 * i));
        return bytes;
    };
    using renderer::game_aspect::Framing;
    for (auto prefix : { 0xd68345ed6181a6ceULL, 0xa58520d08a691c0cULL, 0x8650397e2961f63cULL }) {
        const auto sepia = hash(prefix);
        auto page = quad;
        for (int i = 0; i < 4; ++i) {
            const float uv[] = { float(i & 1), float(i >> 1) };
            std::memcpy(page.data() + i * 24 + 16, uv, sizeof(uv));
        }
        check(is_snapshot(sepia.data(), page.data()), "full quest snapshot");
        check(!is_snapshot(sepia.data(), quad.data()) && !is_snapshot(hash(0).data(), page.data()),
            "leave other book textures alone");
    }
    for (auto prefix : { 0xfd8e9c7b025c887bULL, 0xf1719325d55f689bULL, 0x1782d254a4440321ULL }) {
        const auto sprite = hash(prefix);
        renderer::game_aspect::framing = Framing::Expanded;
        auto tip = quad;
        for (int i = 0; i < 4; ++i) {
            const float xy[] = { i % 2 ? 752.f : 212.f, i < 2 ? 0.f : 512.f };
            std::memcpy(tip.data() + i * 24, xy, sizeof(xy));
        }
        check(is_ui(sprite.data(), tip.data()), "loading tip is fitted");
        const float overhang = -289.2f;
        std::memcpy(tip.data(), &overhang, sizeof(overhang));
        check(!is_ui(sprite.data(), tip.data()), "loading burst stays full width");
        renderer::game_aspect::framing = Framing::Camera;
        std::array<uint8_t, 96> background{};
        for (int i = 0; i < 4; ++i) {
            const float xy[] = { i % 2 ? -0.5f : 960.5f, i < 2 ? 544.5f : -0.5f };
            std::memcpy(background.data() + i * 24, xy, sizeof(xy));
        }
        check(screen_framing(sprite.data(), background.data(), 24) == Framing::Fitted, "loading book hides camera initialization");
        for (int i = 0; i < 4; ++i) {
            const float xy[] = { i % 2 ? -10.23f : 969.99f, i < 2 ? 549.67f : -6.23f };
            std::memcpy(background.data() + i * 24, xy, sizeof(xy));
        }
        check(screen_framing(sprite.data(), background.data(), 24) == Framing::Fitted, "zooming loading book");
        check(screen_framing(sprite.data(), quad.data(), 24) == Framing::Camera, "regular fullscreen draw keeps its camera");
        std::array<uint8_t, 192> halves{};
        constexpr float zoom[8][2] = { { -528, 272 }, { 1488, 272 }, { -528, 843 }, { 1488, 843 },
            { 1488, 272 }, { -528, 272 }, { 1488, -299 }, { -528, -299 } };
        for (int i = 0; i < 8; ++i)
            std::memcpy(halves.data() + i * 24, zoom[i], sizeof(zoom[i]));
        check(!is_ui(sprite.data(), halves.data(), 8), "Mind's Eye mirrored fade");
        const float seam = 272.00003f;
        std::memcpy(halves.data() + 4, &seam, sizeof(seam));
        check(!is_ui(sprite.data(), halves.data(), 8), "rounded seam");
        check(is_ui(sprite.data(), halves.data(), 4), "single half stays fitted");
        halves[12] = 1;
        check(is_ui(sprite.data(), halves.data(), 8), "unrelated paired sprites");
        check(is_ui(sprite.data(), nullptr), "regional sprite");
        check(!is_ui(sprite.data(), quad.data()), "full-frame effect");
        set_xy(3, 1152.f, 652.8f);
        check(!is_ui(sprite.data(), quad.data()), "oversized darkening layer");
        const uint32_t white_tint = 0x80ffffffu;
        for (int i = 0; i < 4; ++i)
            std::memcpy(quad.data() + i * 24 + 12, &white_tint, sizeof(white_tint));
        check(!is_ui(sprite.data(), quad.data()), "oversized colored full-screen flash");
        set_xy(3, 960.f, 0.f);
        check(is_ui(sprite.data(), quad.data()), "duplicate corner is not a full frame");
        set_xy(3, 960.f, 544.f);
        std::array<uint8_t, 8 * 24> splatters{};
        constexpr float splat_xy[8][2] = {
            { 629.5f, -509.4f }, { 893.5f, -279.6f }, { 399.7f, -245.4f }, { 663.7f, -15.6f },
            { 511.9f, 119.5f }, { 183.3f, 427.0f }, { 204.4f, -209.0f }, { -124.2f, 98.4f }
        };
        for (int i = 0; i < 8; ++i) {
            std::memcpy(splatters.data() + i * 24, splat_xy[i], sizeof(splat_xy[i]));
            std::memcpy(splatters.data() + i * 24 + 12, &white_tint, sizeof(white_tint));
        }
        check(!is_ui(sprite.data(), splatters.data(), 8, 24), "multi-quad blood splatters stay full width");
        check(!is_ui(sprite.data(), splatters.data(), 4, 24), "single fading blood splatter stays full width");
        std::array<uint8_t, 4 * 24> compass{};
        constexpr float compass_xy[4][2] = { { 971.8f, 50.8f }, { 909.2f, 131.8f }, { 890.8f, -11.8f }, { 828.2f, 69.2f } };
        for (int i = 0; i < 4; ++i) {
            std::memcpy(compass.data() + i * 24, compass_xy[i], sizeof(compass_xy[i]));
            std::memcpy(compass.data() + i * 24 + 12, &white_tint, sizeof(white_tint));
        }
        check(is_ui(sprite.data(), compass.data(), 4, 24), "small rotated compass needle stays UI");
    }
    for (auto prefix : { 0xf13403754d1fe1c7ULL, 0x89ec6d31b9b6a0e5ULL, 0x38b4c6bf118010d8ULL }) {
        const auto text = hash(prefix);
        check(is_ui(text.data(), quad.data()), "regional text");
        std::array<uint8_t, 4 * 32> s32{};
        const auto set32 = [&](const float pts[4][2]) {
            for (int i = 0; i < 4; ++i)
                std::memcpy(s32.data() + i * 32, pts[i], sizeof(pts[i]));
        };
        constexpr float parchment[4][2] = { { 968.5f, 543.5f }, { 707.5f, 543.5f }, { 968.5f, 346.5f }, { 707.5f, 346.5f } };
        set32(parchment);
        check(is_ui(text.data(), s32.data(), 4, 32), "offering parchment stays UI");
        constexpr float offer_flash[4][2] = { { 1008.7f, 584.7f }, { 738.7f, 584.7f }, { 1008.7f, 314.7f }, { 738.7f, 314.7f } };
        set32(offer_flash);
        check(is_ui(text.data(), s32.data(), 4, 32), "offering corner flash stays UI");
        constexpr float load_mist[4][2] = { { 61.4f, 644.2f }, { -866.7f, 725.4f }, { 19.6f, 166.5f }, { -908.5f, 247.7f } };
        set32(load_mist);
        check(!is_ui(text.data(), s32.data(), 4, 32), "rotated loading mist stays full width");
        constexpr float combat_flash[4][2] = { { 1037.9f, -316.4f }, { 1037.9f, 803.6f }, { -82.1f, -316.4f }, { -82.1f, 803.6f } };
        set32(combat_flash);
        check(!is_ui(text.data(), s32.data(), 4, 32), "full-screen combat flash stays full width");
        constexpr float edge_cloud[4][2] = { { 593.4f, 367.1f }, { 982.0f, 367.1f }, { 593.4f, 167.1f }, { 982.0f, 167.1f } };
        set32(edge_cloud);
        check(!is_ui(text.data(), s32.data(), 4, 32), "wide edge-overhanging loading cloud stays full width");
    }
    for (auto prefix : { 0xf13403754d1fe1c7ULL, 0x89ec6d31b9b6a0e5ULL, 0x38b4c6bf118010d8ULL }) {
        constexpr unsigned stride = 32;
        std::array<uint8_t, 128> flash{};
        constexpr float xy[4][2] = { { 1054.8f, 595.6f }, { -97.2f, 595.6f },
            { 1054.8f, -57.2f }, { -97.2f, -57.2f } };
        for (int i = 0; i < 4; ++i)
            std::memcpy(flash.data() + i * stride, xy[i], sizeof(xy[i]));
        const auto program = hash(prefix);
        check(screen_framing(program.data(), flash.data(), stride) == Framing::Expanded, "intro burst uses expanded viewport");
        const float displaced = 850.f;
        std::memcpy(flash.data(), &displaced, sizeof(displaced));
        check(screen_framing(program.data(), flash.data(), stride) == Framing::Camera, "off-center sprite stays fitted");
        for (int i = 0; i < 4; ++i) {
            const float burst[] = { i % 2 ? 319.2f : 639.2f, i < 2 ? 422.2f : 102.2f };
            std::memcpy(flash.data() + i * stride, burst, sizeof(burst));
        }
        check(screen_framing(program.data(), flash.data(), stride) == Framing::Expanded, "burst before the first camera");
        check(screen_framing(program.data(), flash.data(), 24) == Framing::Camera, "unrelated sprite stream");
        for (const auto &pivot : { std::array{ 479.2f, 262.2f }, std::array{ 469.f, 226.5f } }) {
            for (int i = 0; i < 4; ++i) {
                const float small[] = { pivot[0] + (i % 2 ? -1.f : 1.f), pivot[1] + (i < 2 ? -1.f : 1.f) };
                std::memcpy(flash.data() + i * stride, small, sizeof(small));
            }
            check(screen_framing(program.data(), flash.data(), stride) == Framing::Expanded, "shrinking burst layer keeps the full viewport");
        }
    }
    check(!is_ui(hash(0).data(), nullptr), "unknown shader");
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

    // graphics_pool fallback: mode 0 (960x544) falls back to retail mode 1 (720x408) when absent
    check(effective_mode(0, true) == 0, "mode 0 kept with graphics_pool");
    check(effective_mode(0, false) == 1, "mode 0 falls back to mode 1 without graphics_pool");
    check(effective_mode(1, true) == 1 && effective_mode(1, false) == 1, "mode 1 unchanged");
    check(effective_mode(2, true) == 2 && effective_mode(2, false) == 2, "mode 2 unchanged");
    check(effective_mode(3, true) == 3 && effective_mode(3, false) == 3, "mode 3 unchanged");

    // feature list parsing and missing eboot feature detection
    check(!feature_list_has("", "graphics_pool"), "empty feature list");
    check(!feature_list_has("graphics_pool", ""), "empty query");
    check(!feature_list_has("graphics_pool_extra my_graphics_pool", "graphics_pool"), "exact token match only");
    check(feature_list_has("blitz_frame_time\tgraphics_pool\n", "graphics_pool"), "whitespace delimiters");
    check(missing_eboot_features("").size() == expected_eboot_features.size(), "stale pre-features eboot misses all");
    const auto partial_missing = missing_eboot_features("blitz_frame_time loading_race");
    check(partial_missing.size() == 7 && partial_missing[0] == "short_teleport_frame_time"
            && partial_missing[1] == "graphics_pool" && partial_missing[2] == "high_fps_physics_and_result" && partial_missing[3] == "quest_aspect"
            && partial_missing[4] == "quest_intro_aspect" && partial_missing[5] == "damage_fall" && partial_missing[6] == "slash_hit_timing",
        "partial missing features");
    const auto previous = missing_eboot_features("blitz_frame_time short_teleport_frame_time loading_race graphics_pool high_fps_physics_and_result quest_aspect quest_intro_aspect");
    check(previous.size() == 2 && previous[0] == "damage_fall" && previous[1] == "slash_hit_timing", "0.8.2 eboot needs both combat fixes");
    const auto after_fall = missing_eboot_features("blitz_frame_time short_teleport_frame_time loading_race graphics_pool high_fps_physics_and_result quest_aspect quest_intro_aspect damage_fall");
    check(after_fall.size() == 1 && after_fall[0] == "slash_hit_timing", "damage fall build still needs slash timing");
    check(missing_eboot_features("blitz_frame_time short_teleport_frame_time loading_race graphics_pool high_fps_physics_and_result quest_aspect quest_intro_aspect damage_fall slash_hit_timing").empty(),
        "up-to-date eboot has no missing features");

    std::cout << "PASS native modes, display choices, graphics_pool fallback, eboot features, per-mode depth UVs, table-only changes, idempotency and " << cases << " bounds cases\n";
}
