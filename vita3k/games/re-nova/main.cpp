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

// re-nova.exe: Phantasy Star Nova (PCSG00351, update 1.05) on the shared single-game frontend
// (game-frontend/profile.h). The re-nova project's docs describe the port.
//
#include "../../game-frontend/button_labels.h"
#include "../../game-frontend/profile.h"
#include "menu_translations.h"
#include "saves.h"
#include <cmath>

#include <config/state.h>
#include <cpu/aot.h>
#include <ctrl/state.h>
#include <emuenv/state.h>
#include <io/functions.h>
#include <mem/ptr.h>
#include <packages/sfo.h>
#include <renderer/state.h>
#include <util/log.h>
#include <util/net_utils.h>

#include <algorithm>
#include <cstdlib>
#include <map>
#include <tuple>

#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_locale.h>
// provides WinMain for the windowed executable, which calls main below
#include <SDL3/SDL_main.h>

namespace {

namespace layout = game_frontend::layout;

constexpr const char *TITLE_ID = "PCSG00351";
constexpr const char *PATCH_CPK = "NOVA_FileList_Vita_patch.cpk";
constexpr Address PAD_CONVERSION = 0x81b1c959; // Thumb entry on update 1.05

constexpr Address FRAME_CLOCK_PTR = 0x82474314;
constexpr Address FRAME_RATE_OFFSET = 0xcc;
constexpr Address PHYSICS_STEP = 0x82474334;
constexpr float VITA_PHYSICS_STEP = 1.0f / 31.0f;
constexpr float PHYSICS_STEP_60 = 0.016f;

void apply_confirm_button(game_frontend::Context &ctx) {
    auto &emuenv = *ctx.emuenv;
    const bool requested_cross = ctx.settings->values.get("game.confirm_button") == "cross";
    const bool cross = requested_cross && emuenv.app_info.app_version == "1.05"
        && aot_lookup(PAD_CONVERSION) && aot_module_has_feature("eboot", "confirm_button");
    aot_set_host_flags(cross ? AOT_HOST_CONFIRM_CROSS : 0);
    if (requested_cross && !cross)
        LOG_WARN("confirm_button: Cross requires a 1.05 eboot built with the confirm override. Using Circle.");

    const auto button = cross ? SCE_SYSTEM_PARAM_ENTER_BUTTON_CROSS : SCE_SYSTEM_PARAM_ENTER_BUTTON_CIRCLE;
    emuenv.cfg.sys_button = button;
    emuenv.cfg.current_config.sys_button = button;
    emuenv.renderer->sys_button = button;
    LOG_INFO("confirm_button: {}", cross ? "Cross" : "Circle");
}

bool apply_frame_rate(EmuEnvState &emuenv, int current, int requested) {
    auto &mem = emuenv.mem;
    const Ptr<Address> clock_ptr(FRAME_CLOCK_PTR);
    const Ptr<float> step_ptr(PHYSICS_STEP);
    if (emuenv.app_info.app_version != "1.05" || !clock_ptr.valid(mem) || !step_ptr.valid(mem))
        return false;

    const Address clock = *clock_ptr.get(mem);
    const Ptr<uint32_t> rate_ptr(clock + FRAME_RATE_OFFSET);
    if (!clock || clock % alignof(uint32_t) || rate_ptr.address() < clock || !rate_ptr.valid(mem))
        return false;

    uint32_t &rate = *rate_ptr.get(mem);
    float &step = *step_ptr.get(mem);
    // Startup sets both values in 1.05. Wait for that initialization and for the pair we expect.
    if (rate != static_cast<uint32_t>(current) || step != (current == 30 ? VITA_PHYSICS_STEP : PHYSICS_STEP_60))
        return false;

    if (requested == 60 && !aot_module_has_feature("eboot", "camera_vblank_step")) {
        static const bool warned = [] {
            LOG_WARN("frame_rate: 60 FPS requires an eboot module built with the camera timing override");
            return true;
        }();
        (void)warned;
        return false;
    }

    // The limiter waits 60 / rate vblanks. Physics uses a separate fixed step.
    step = requested == 30 ? VITA_PHYSICS_STEP : PHYSICS_STEP_60;
    rate = requested;
    LOG_INFO("frame_rate: {} FPS (physics step {})", requested, step);
    return true;
}

// The update's archive, which the English patch replaces (whole: it holds 1.05's files too), by size.
// Sizes are enough to tell the builds apart and cost nothing at start; the project's hashes.md has
// their SHA-1s.
const char *patch_build(uintmax_t size) {
    switch (size) {
    case 154735600: return "Japanese (no English patch)";
    case 239715792: return "Arks-Layer v1.1.0";
    case 233072176: return "Arks-Layer 1.0 (v1.0.1 download)";
    case 232657896: return "Arks-Layer August 2024 (update recommended)";
    default: return "Unknown archive build";
    }
}

std::string patch_notice(const EmuEnvState &emuenv, game_frontend::MenuTranslations &translations) {
    const fs::path installed = emuenv.vita_fs_path / "ux0" / "app" / TITLE_ID / PATCH_CPK;
    const auto &overrides = emuenv.io.read_overrides;
    const auto mod = overrides.find(read_override_key(installed));
    const bool from_repatch = mod != overrides.end();
    const fs::path &file = from_repatch ? mod->second : installed;
    boost::system::error_code ec;
    const uintmax_t size = fs::file_size(file, ec);
    if (ec) {
        LOG_WARN("English patch: could not read the size of {} ({})", file, ec.message());
        return re_nova::set_patch_notice(translations, 0, false, false);
    }
    const char *source = from_repatch ? "rePatch" : "the installed game";
    const std::string notice = fmt::format("{} from {} at launch.", patch_build(size), source);
    LOG_INFO("English patch: {} ({} bytes)", notice, size);
    return re_nova::set_patch_notice(translations, size, from_repatch, true);
}

game_frontend::IniSection cheat_settings() {
    using Kind = game_frontend::SettingSpec::Kind;
    game_frontend::IniSection section{ "cheats", "Experimental. Update 1.05, local network mode only. Back up your save.",
        { { "infinite_hp", Kind::Bool, "false", 0, 0, {}, "Refill HP while alive. Does not prevent lethal hits or stagger." },
            { "infinite_gp", Kind::Bool, "false", 0, 0, {}, "Refill GP after using arts or techniques." },
            { "invincible", Kind::Bool, "false", 0, 0, {}, "Prevent HP loss. Hit reactions still apply. Requires a rebuilt game module." },
            { "one_hit_kills", Kind::Bool, "false", 0, 0, {}, "Reduce supported enemies to 1 HP. Any hit can defeat them." },
            { "unlimited_healing_items", Kind::Bool, "false", 0, 0, {}, "Refill existing mate and atomizer stacks to ten. Saving keeps the change." },
            { "max_gran_energy", Kind::Bool, "false", 0, 0, {}, "Keep Gran Energy at 100,000,000. Saving makes the balance permanent." } } };
    for (auto &setting : section.settings)
        setting.live = true;
    section.settings[0].title = "Infinite HP";
    section.settings[1].title = "Infinite GP";
    section.settings[3].title = "One-hit kills";
    section.settings[5].title = "Max Gran Energy";
    return section;
}

struct CheatState {
    Address protected_player = 0;
    // Identity only. Never dereference a cached guest address.
    using Identity = std::tuple<Address, Address, uint32_t, uint32_t>;
    std::map<Identity, uint32_t> targets;
};

void apply_cheats(game_frontend::Context &ctx, CheatState &state) {
    auto &env = *ctx.emuenv;
    const auto &values = ctx.settings->values;
    state.protected_player = 0;
    const bool hp = values.get_bool("cheats.infinite_hp");
    const bool gp = values.get_bool("cheats.infinite_gp");
    const bool energy = values.get_bool("cheats.max_gran_energy");
    const bool invincible = values.get_bool("cheats.invincible");
    const bool kill = values.get_bool("cheats.one_hit_kills");
    const bool healing = values.get_bool("cheats.unlimited_healing_items");
    if ((!hp && !gp && !energy && !invincible && !kill && !healing && state.targets.empty())
        || env.app_info.app_version != "1.05"
        || values.get("multiplayer.network") != "local")
        return;

    // Resolve every tick. Never write through a cached pointer.
    const auto word = [&](Address base, Address offset = 0) -> uint32_t * {
        const Ptr<uint32_t> p(base + offset);
        return base && !(base & 3) && p.address() >= base && p.valid(env.mem) ? p.get(env.mem) : nullptr;
    };
    const auto read = [&](Address base, Address offset = 0) -> uint32_t {
        const auto *p = word(base, offset);
        return p ? *p : 0;
    };
    const Address manager = read(read(0x82493fbc), 0x3278);
    if (read(manager) != 0x824170c0) {
        state = {};
        return;
    }
    const Address actor = read(manager, 0x3c);
    if (read(actor) != 0x8241768c) {
        state = {};
        return;
    }
    const auto max_hp = read(actor, 0x1b0);
    auto *health = word(actor, 0x1b4);
    if (!health || !*health || *health > max_hp || max_hp > 99999 || read(read(0x82493f9c), 0x714) != max_hp)
        return;
    if (invincible) {
        if (aot_module_has_feature("eboot", "player_protection")) {
            state.protected_player = actor;
        } else {
            static const bool warned = [] {
                LOG_WARN("Invincible requires the player protection override. Rebuild the 1.05 game module.");
                return true;
            }();
            (void)warned;
        }
    }
    if (kill || !state.targets.empty()) {
        const Address pool = read(0x82493fbc);
        decltype(state.targets) next;
        // The player and companions use a different vtable. Only touch confirmed enemy types.
        for (Address offset = 0x3284; offset < 0x4000; offset += 12) {
            const Address slot = read(pool, offset);
            if (read(slot) != 0x824170c0)
                continue;
            const Address target = read(slot, 0x3c);
            const auto type = read(target);
            if (type != 0x82417448 && type != 0x823de1c4)
                continue;
            auto *life = word(target, 0x1b4);
            const auto limit = read(target, 0x1b0);
            if (!life || !*life || *life > limit || limit > 100000000)
                continue;
            const CheatState::Identity id{ slot, target, read(pool, offset - 4), limit };
            if (kill && *life > 1) {
                next[id] = *life;
                *life = 1;
            } else if (*life == 1) {
                auto it = state.targets.find(id);
                if (it != state.targets.end() && it->second <= limit) {
                    if (kill)
                        next.insert(*it);
                    else
                        *life = it->second;
                }
            }
        }
        state.targets.swap(next);
    }

    if (hp && *health < max_hp)
        *health = max_hp;
    if (gp) {
        const auto max_gp = read(actor, 0x1b8);
        auto *points = word(actor, 0x1bc);
        auto *scaled = word(actor, 0x1c4);
        if (max_gp && max_gp <= 9999 && read(actor, 0x1c0) == max_gp * 100
            && points && *points <= max_gp && scaled && *scaled <= max_gp * 100) {
            *scaled = max_gp * 100;
            *points = max_gp;
        }
    }
    if (energy || healing) {
        const Address save = read(0x82493eac);
        auto *balance = word(save, 0x4442c);
        const auto *quests = word(save, 0x408b4);
        if ((read(save) & 0xfffff) != 569116 || !quests || *quests > 300)
            return;
        if (energy && balance && *balance < 100000000)
            *balance = 100000000;
        const auto inventory = read(save, 0x2290);
        if (healing && (inventory & 0xffff) == 200 && (inventory >> 16) <= 200) {
            for (Address offset = 0x30; offset < 0x2290; offset += 44) {
                if (!read(save, offset) || read(save, offset + 4) != 0x10003)
                    continue;
                const auto item = read(save, offset + 8) >> 16;
                if (item < 1 || item > 6)
                    continue;
                // Only the quantity inside a populated 44-byte record, never the stack identity.
                const Ptr<uint16_t> count(save + offset + 14);
                if (count.valid(env.mem) && *count.get(env.mem) && *count.get(env.mem) < 10)
                    *count.get(env.mem) = 10;
            }
        }
    }
}

game_frontend::IniSection multiplayer_settings() {
    using game_frontend::SettingSpec;
    using Kind = SettingSpec::Kind;
#ifdef _WIN32
    constexpr auto network_default = "local";
#else
    constexpr auto network_default = "lan";
#endif
    SettingSpec network{ "network", Kind::Choice, network_default, 0, 0, { "local", "lan" },
        "Play from the Multiplayer Room. Local uses copies on this computer. LAN uses one copy on each\n"
        "computer. Start additional local copies with --player 2, --player 3 or --player 4.\n"
        "Each copy has its own Vita user, saves and log. Changes apply after restart." };
    network.desktop_only = true;
    SettingSpec adapter{ "adapter", Kind::Choice, "auto", 0, 0, { "auto" },
        "Choose the network adapter for LAN play. Auto uses the route to the first configured peer,\n"
        "or the default network route. Changes apply after restart." };
    adapter.title = "Network adapter";
    adapter.choice_labels = { "Auto" };
    const auto addresses = net_utils::get_all_assigned_addrs();
    for (size_t i = 0; i < addresses.size(); ++i) {
        adapter.choices.push_back(std::to_string(i));
        const auto &entry = addresses[i];
        adapter.choice_labels.push_back(entry.name.empty() ? entry.addr : entry.addr + " - " + entry.name);
    }
    SettingSpec peers{ "peers", Kind::Text, "", 0, 0, {},
        "For LAN connections without broadcasts, enter the host address or a comma-separated list of peers." };
    peers.title = "Peers (host address)";
    peers.live = true;
    peers.text_entry = true;
    peers.text_chars = "0123456789.,abcdefghijklmnopqrstuvwxyz-";
    SettingSpec gamepad{ "gamepad", Kind::Int, "0", 0, 4, {},
        "0 uses any gamepad in the focused window. 1â€“4 assigns one gamepad to this copy, even in the\n"
        "background. Set this in re-nova-player<N>.ini for each additional copy." };
    gamepad.desktop_only = true;
    return { "multiplayer", "", { network, adapter, peers, gamepad } };
}

std::string preferred_language(std::string locale) {
    if (locale.empty()) {
        auto **locales = SDL_GetPreferredLocales(nullptr);
        if (locales && locales[0]) {
            locale = locales[0]->language;
            if (locales[0]->country)
                locale += std::string("-") + locales[0]->country;
        }
        SDL_free(locales);
    }
    const auto code = locale.substr(0, locale.find_first_of("-_"));
    if (code == "zh")
        return locale.find("Hant") != std::string::npos || locale.ends_with("TW") || locale.ends_with("HK") || locale.ends_with("MO")
            ? "chinese_t"
            : "chinese_s";
    static const std::map<std::string, std::string> names{
        { "fr", "french" }, { "es", "spanish" }, { "de", "german" }, { "it", "italian" },
        { "pt", "portuguese" }, { "ko", "korean" }, { "ru", "russian" }, { "ja", "japanese" }
    };
    const auto it = names.find(code);
    return it != names.end() ? it->second : "english";
}

game_frontend::IniLayout ini_layout() {
    using Kind = game_frontend::SettingSpec::Kind;
    const std::string id = "re-nova", exe = id + game_frontend::executable_suffix;
    game_frontend::SettingSpec frame_rate{ "frame_rate", Kind::Choice, "30", 0, 0, { "30", "60" },
        "30 FPS as on the Vita, or experimental 60 FPS on update 1.05." };
    frame_rate.title = "Frame rate";
    frame_rate.live = true;
    game_frontend::SettingSpec mapping{ "memory_mapping", Kind::Choice, "double-buffer", 0, 0,
        { "double-buffer", "external-host", "page-table", "native-buffer" },
        "How the game's memory is shared with the graphics card (Vita3K's memory mapping). Read\n"
        "when the game starts." };
    mapping.title = "Memory mapping";
    game_frontend::SettingSpec confirm_button{ "confirm_button", Kind::Choice, "circle", 0, 0,
        { "circle", "cross" },
        "Confirm with Circle or Cross in Nova and Vita dialogs. Swaps their actions in gameplay too.\n"
        "In-game prompts keep their original icons. Changes apply after restart." };
    confirm_button.title = "Confirm button";
    confirm_button.choice_labels = { "Circle", "Cross" };
    return {
        "Re:NOVA settings. Lines starting with ; are comments; delete the ; to use a line.",
        {
            layout::paths(TITLE_ID, id, exe),
            { "display", "",
                { layout::scale(), frame_rate, layout::window_scale(), layout::fullscreen(id, exe), layout::vsync(),
                    layout::filter(), layout::fps_counter(), layout::mipmaps(true), layout::custom_textures(), mapping } },
            layout::audio(),
            { "controls", "",
                { { "pstv_mode", Kind::Bool, "false", 0, 0, {},
                    "Enable Nova's PS TV controls. L2 selects a sub-palette slot and R2 activates it.\n"
                    "L3 cycles the map and R3 toggles free aim. Changes apply after restart." } } },
            { "game", "", { layout::menu_language(), layout::repatch(), confirm_button, game_frontend::button_labels_setting() } },
            multiplayer_settings(),
            cheat_settings(),
            layout::recompiled(id),
            layout::debug(id),
            layout::keyboard("With [controls] pstv_mode = true, l3 cycles the area map and r3 toggles free aim.",
                /*stick_clicks=*/true),
            layout::gamepad(),
            layout::mouse(),
            layout::touch("; None yet.\n"),
        },
    };
}

} // namespace

int main(int argc, char *argv[]) {
    game_frontend::Profile profile;
    profile.title_id = TITLE_ID;
    profile.name = "Re:NOVA";
    profile.id = "re-nova";
    profile.multiplayer = true;
    profile.show_trophies = true;
    re_nova::SaveCommand save;
    profile.usage = "  --import-save <folder|zip>  import decrypted Nova saves with backups\n"
                    "  --export-save <folder>      export to an empty folder\n"
                    "  --slot <0-19>               select one slot without system data\n"
                    "  --quiet                     suppress save command dialogs\n";
    profile.hooks.parse_arg = [&](auto &ctx, const auto &args, size_t &i) { return save.parse(ctx, args, i); };
    profile.hooks.before_init = [&](auto &ctx) { return save.run(ctx); };
    profile.smooth_mip_sampling = true;
    profile.ini = ini_layout();
    profile.menu_translations = re_nova::menu_translations();
    // Nova's field camera removes the first quarter of stick travel. Its turn limits are 200
    // degrees per second horizontally and 110 vertically (with the default in-game sensitivity).
    profile.stick_response.points = { { 0.25f, 0.0f }, { 1.0f, 200.0f } };
    profile.stick_response_y = game_frontend::StickResponse{ { { 0.25f, 0.0f }, { 1.0f, 110.0f } } };
    CheatState cheats;
    bool local_network = false;
    profile.hooks.configure = [&local_network](game_frontend::Context &ctx, Config &cfg) {
        const auto &values = ctx.settings->values;
        const bool lan = values.get("multiplayer.network") == "lan";
        if (lan) {
            const auto cheats_page = cheat_settings();
            for (const auto &spec : cheats_page.settings) {
                if (values.get_bool("cheats." + spec.key)) {
                    LOG_WARN("Cheats disabled in LAN mode.");
                    break;
                }
            }
        }
        local_network = !lan;
        net_utils::set_local_adhoc(lan ? 0 : ctx.player);
        const auto adapter = values.get("multiplayer.adapter");
        cfg.adhoc_addr = adapter == "auto" ? -1 : std::atoi(adapter.c_str());
        if (lan)
            net_utils::set_lan_peers_text(values.get("multiplayer.peers"));
        cfg.shader_cache_read_only = ctx.player > 1;
        if (values.get_int("multiplayer.gamepad") > 0)
            SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        // a PS TV: pads on the external ports, the PS TV model (SceCtrl, SceSysmem)
        cfg.pstv_mode = ctx.settings->values.get_bool("controls.pstv_mode");
        cfg.memory_mapping = ctx.settings->values.get("display.memory_mapping");
        // RENOVA_MEMORY_MAPPING (debug): overrides the setting for a run
        if (const char *mapping = std::getenv("RENOVA_MEMORY_MAPPING"); mapping && *mapping)
            cfg.memory_mapping = mapping;
        LOG_INFO("memory mapping: {}", cfg.memory_mapping);
        // Nova's environment textures ship with truncated mip chains (1-5 levels) and -1..-2 LOD
        // bias, causing heavy ground shimmer in motion. When [display] mipmaps is on, pair full
        // mip chains and clamped LOD bias with 16x anisotropic filtering so oblique ground stays
        // sharp without aliasing.
        if (ctx.settings->values.get_bool("display.mipmaps"))
            cfg.anisotropic_filtering = 16;
        // Nova's quarter-resolution post-process uses USSE's base-2 exponentials.
        cfg.exp_log_base2 = true;
        // Close-up bridge cutscenes place the camera inside or behind console/chair geometry that
        // the Vita clips at the near plane; depth clamping draws those polygons at z=0 over actors.
        cfg.depth_clip = true;
        // a draw whose pipeline is still compiling waits for it (up to 2000 ms, from a budget that refills
        // at a quarter of the time passing) rather than being skipped: cutscenes, mostly seen once,
        // showed characters or assets missing on cold shader caches when a burst of 14-20 new pipelines
        // exceeded the old 250 ms budget on mid-range CPUs/GPUs (RADV Polaris, Ryzen Z1 Extreme).
        cfg.pipeline_wait_ms = 2000;
    };
    profile.hooks.before_run = [&profile](game_frontend::Context &ctx) {
        ctx.emuenv->ctrl.only_gamepad = ctx.settings->values.get_int("multiplayer.gamepad");
        profile.ini.menu_language_fallback = preferred_language(ctx.setup_language);
        const auto game = std::ranges::find(profile.ini.sections, "game", &game_frontend::IniSection::name);
        const auto repatch = std::ranges::find(game->settings, "repatch", &game_frontend::SettingSpec::key);
        repatch->help = patch_notice(*ctx.emuenv, profile.menu_translations);
    };
    using Symbol = game_frontend::ButtonSymbol;
    game_frontend::ButtonLabels labels({
#include "button_atlases.inc"
    });
    bool swap_confirm = false;
    profile.hooks.before_app_start = [&](game_frontend::Context &ctx) {
        apply_confirm_button(ctx);
        if (ctx.emuenv->app_info.app_version == "1.05" && aot_module_has_feature("eboot", "player_protection"))
            aot_set_live_flags_entry(0x81375319); // Thumb stat setter
        swap_confirm = ctx.emuenv->cfg.sys_button == SCE_SYSTEM_PARAM_ENTER_BUTTON_CROSS;
    };
    profile.hooks.on_tick = [&, current = 30](game_frontend::Context &ctx) mutable {
        if (local_network) {
            apply_cheats(ctx, cheats);
            // The local actor is word aligned. Keep bit zero for the confirm override.
            const uint32_t flags = (aot_host_flags() & AOT_HOST_CONFIRM_CROSS)
                | (cheats.protected_player ? (cheats.protected_player | 2u) : 0u);
            if (flags != aot_host_flags())
                aot_set_host_flags(flags);
        }
        if (auto *cache = ctx.emuenv->renderer ? ctx.emuenv->renderer->get_texture_cache() : nullptr) {
            auto style = ctx.settings->values.get("game.button_labels");
            std::map<std::string, std::string> face;
            if (style == "auto")
                style = game_frontend::auto_button_style(ctx.emuenv->ctrl, face, ctx.last_input);
            const bool changed = labels.configure(style, ctx.settings->gamepad,
                static_cast<int>(std::lround(ctx.settings->scale)), face, ctx.settings->keyboard, swap_confirm);
            if (cache->texture_override.load() != &labels || changed) {
                cache->texture_override = &labels;
                cache->refresh_texture_override();
            }
        }
        const int requested = ctx.settings->values.get("display.frame_rate") == "60" ? 60 : 30;
        if (requested != current && apply_frame_rate(*ctx.emuenv, current, requested))
            current = requested;
    };
    return game_frontend::run(profile, argc, argv);
}
