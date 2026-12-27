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

#pragma once

#include <config/config.h>

#include <util/fs.h>

#include <optional>

// The frontend that runs the emulator
enum class Frontend {
    // The full Qt interface
    qt,
    // A plain SDL window that runs the app given on the command line and quits with it
    sdl,
};

// Configuration File options
struct Config {
    // Optional config settings
    std::optional<fs::path> content_path;
    std::optional<std::string> run_app_path;
    std::optional<std::string> recompile_shader_path;
    std::optional<std::string> delete_title_id;
    std::optional<std::string> pkg_path;
    std::optional<std::string> pkg_zrif;
    std::optional<std::string> pup_path;
    std::optional<bool> system_music;

    // Setting not present in the YAML file
    fs::path config_path = {};
    std::string app_args;
    std::string self_path;
    bool overwrite_config = true;
    bool load_config = false;
    bool fullscreen = false;
    bool console = false;
    bool load_app_list = false;
    Frontend frontend = Frontend::qt;
    // no network at all, as on a Vita in flight mode (ss-delta): NetCtl reports disconnected, HTTP
    // and SSL use the HLE modules and every request fails; not saved in config.yml
    bool offline = false;
    // use the shader and pipeline caches without writing to them (ss-delta: a second copy of the
    // game beside the first); not saved in config.yml
    bool shader_cache_read_only = false;
    // shaders: a pack into 8- or 16-bit integers zeroes the lanes it leaves out of each 32-bit
    // register (FeatureState::vpck_zero_fill); set by a game's front end, not saved in config.yml
    bool vpck_zero_fill = false;
    // shaders: the USSE's EXP and LOG are base 2, as on the hardware, rather than base e
    // (FeatureState::exp_log_base2); set by a game's front end, not saved in config.yml
    bool exp_log_base2 = false;
    // shaders: the COLOR0 and COLOR1 vertex outputs are clamped to [0, 1], as Soul Sacrifice Delta's and
    // Shinobido 2's colours on the Vita show (FeatureState::clamp_color_varyings); per game until the others
    // are checked; set by a game's front end, not saved in config.yml
    bool clamp_color_varyings = false;
    // shaders: the register banks start at zero; reading a register before writing it is undefined in
    // SPIR-V, and a GPU compiler may let that spread into what is computed from it
    // (FeatureState::zero_init_registers); set by a game's front end, not saved in config.yml
    bool zero_init_registers = false;
    // depth: a scene that doesn't store its depth-stencil surface (force store off) leaves it as it was, as
    // on the hardware, where only a store writes it to memory (FeatureState::depth_store_scenes); set by a
    // game's front end, not saved in config.yml
    bool depth_store_scenes = false;
    // depth: clip fragments outside [0, 1] against the near/far planes instead of clamping them
    // (FeatureState::depth_clip); set by a game's front end, not saved in config.yml
    bool depth_clip = false;
    // pipelines: a draw whose pipeline is still being compiled in the background waits up to this many
    // milliseconds for it instead of being skipped, from a budget that refills at a quarter of the time
    // that passes (PipelineCache::pipeline_wait_ms); set by a game's front end, not saved in config.yml
    int pipeline_wait_ms = 0;

    fs::path get_vita_fs_path() const {
        return fs_utils::utf8_to_path(vita_fs_path);
    }

    void set_vita_fs_path(const fs::path &new_vita_fs_path) {
        vita_fs_path = fs_utils::path_to_utf8(new_vita_fs_path);
    }

    /**
     * @brief Config struct for per-app configurable settings
     *
     * All the settings that appear in this struct can be adjusted using app-specific custom config files.
     */
    struct CurrentConfig {
        bool cpu_opt = true;
        int modules_mode = ModulesMode::AUTOMATIC;
        std::vector<std::string> lle_modules = {};
        std::string audio_backend = "SDL";
        int audio_volume = 100;
        bool ngs_enable = true;
        bool pstv_mode = false;
        std::string backend_renderer = "Vulkan";
        int gpu_idx = 0;
#ifdef __ANDROID__
        std::string custom_driver_name{};
#endif
        bool high_accuracy = false;
        float resolution_multiplier = 1.0f;
        bool disable_surface_sync = false;
        std::string screen_filter = "Bilinear";
        std::string memory_mapping = "double-buffer";
        bool v_sync = true;
        int anisotropic_filtering = 1;
        bool async_pipeline_compilation = true;
        bool import_textures = false;
        bool export_textures = false;
        bool export_as_png = false;
        bool fps_hack = false;
        bool shader_cache = true;
        bool spirv_shader = false;
        bool texture_cache = true;
        bool stretch_the_display_area = false;
        bool fullscreen_hd_res_pixel_perfect = false;
        int file_loading_delay = 0;
        bool psn_signed_in = false;
        int sys_button = static_cast<int>(SCE_SYSTEM_PARAM_ENTER_BUTTON_CROSS);
        int sys_lang = static_cast<int>(SCE_SYSTEM_PARAM_LANG_ENGLISH_US);
        int sys_date_format = static_cast<int>(SCE_SYSTEM_PARAM_DATE_FORMAT_MMDDYYYY);
        int sys_time_format = static_cast<int>(SCE_SYSTEM_PARAM_TIME_FORMAT_12HOUR);
        std::vector<uint64_t> ime_langs = { 4 };
        bool log_active_shaders = false;
        bool log_uniforms = false;
        bool color_surface_debug = false;
        bool validation_layer = true;
        bool tracy_primitive_impl = false;
        std::vector<std::string> tracy_advanced_profiling_modules;
    };

    /**
     * @brief Config struct for per-app configurable settings
     *
     * All the settings that appear in this struct can be adjusted using app-specific custom config files.
     *
     * If no app-specific config file is loaded, the values of these settings will be exactly
     * the same values as the ones set on an app-agnostic level (global emulator settings). If an app-specific config
     * file is loaded, the values of these settings will match those of the loaded app-specific config file.
     */
    CurrentConfig current_config;

    Config() = default;
    Config(const Config &rhs) = delete;
    Config(Config &&rhs) = delete;

    Config &operator=(Config &&rhs) noexcept;
    Config &operator=(const Config &rhs) noexcept;

    // Generate members in the preprocessor with default values
#define CREATE_MEMBERS(option_type, option_name, option_default, member_name) \
    option_type member_name = option_default;

    CONFIG_LIST(CREATE_MEMBERS)
#undef CREATE_MEMBERS
};
