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

#include "native_build_check.h"

#include <yaml-cpp/yaml.h>

namespace game_frontend {

namespace {

bool load_json_file(const fs::path &path, YAML::Node &out) {
    boost::system::error_code ec;
    if (!fs::is_regular_file(path, ec) || ec)
        return false;
    try {
        fs::ifstream in(path);
        if (!in)
            return false;
        out = YAML::Load(in);
        return out.IsMap();
    } catch (...) {
        return false;
    }
}

} // namespace

NativeBuildStatus check_native_build(const fs::path &game_dir, const std::string &profile_id, uint32_t expected_abi) {
    YAML::Node manifest;
    if (!load_json_file(game_dir / "setup" / "native-build.json", manifest))
        return NativeBuildStatus::NoManifest;

    const std::string expected_sha = manifest["native_build_sha256"] ? manifest["native_build_sha256"].as<std::string>("") : "";
    const YAML::Node manifest_modules = manifest["modules"];
    if (expected_sha.empty() || !manifest_modules || !manifest_modules.IsMap() || manifest_modules.size() == 0)
        return NativeBuildStatus::NoManifest;

    const uint32_t manifest_abi = manifest["abi"] ? manifest["abi"].as<uint32_t>(0) : 0;
    if (manifest_abi != expected_abi)
        return NativeBuildStatus::NeedsUpdate;

    YAML::Node record;
    if (!load_json_file(game_dir / fs_utils::utf8_to_path(profile_id) / "build.json", record))
        return NativeBuildStatus::NeedsUpdate;

    if (record["incomplete"] && record["incomplete"].as<bool>(false))
        return NativeBuildStatus::NeedsUpdate;

    const uint32_t record_abi = record["abi"] ? record["abi"].as<uint32_t>(0) : 0;
    if (record_abi != expected_abi)
        return NativeBuildStatus::NeedsUpdate;

    const std::string record_sha = record["native_build_sha256"] ? record["native_build_sha256"].as<std::string>("") : "";
    if (record_sha != expected_sha)
        return NativeBuildStatus::NeedsUpdate;

    const YAML::Node record_modules = record["modules"];
    if (!record_modules || !record_modules.IsMap())
        return NativeBuildStatus::NeedsUpdate;

    for (const auto &it : manifest_modules) {
        const YAML::Node info = it.second;
        if (!info.IsMap())
            return NativeBuildStatus::NeedsUpdate;
        const std::string filename = info["filename"] ? info["filename"].as<std::string>("") : "";
        const std::string mod_sha = info["sha256"] ? info["sha256"].as<std::string>("") : "";
        if (filename.empty() || mod_sha.empty())
            return NativeBuildStatus::NeedsUpdate;

        const YAML::Node rec = record_modules[filename];
        if (!rec || !rec.IsMap())
            return NativeBuildStatus::NeedsUpdate;
        const std::string rec_sha = rec["input_sha256"] ? rec["input_sha256"].as<std::string>("") : "";
        const uint64_t rec_size = rec["size"] ? rec["size"].as<uint64_t>(0) : 0;
        if (rec_sha != mod_sha || rec_size == 0)
            return NativeBuildStatus::NeedsUpdate;

        boost::system::error_code ec;
        const fs::path mod_path = game_dir / fs_utils::utf8_to_path(filename);
        if (!fs::is_regular_file(mod_path, ec) || ec)
            return NativeBuildStatus::NeedsUpdate;
        const auto actual_size = fs::file_size(mod_path, ec);
        if (ec || actual_size != rec_size)
            return NativeBuildStatus::NeedsUpdate;
    }

    return NativeBuildStatus::UpToDate;
}

} // namespace game_frontend
