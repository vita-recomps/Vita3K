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

#include <util/fs.h>

#include <cstdint>
#include <string>

namespace game_frontend {

enum class NativeBuildStatus {
    NoManifest,  // setup/native-build.json absent or unreadable (dev build / legacy setup)
    UpToDate,    // build.json matches manifest hash, ABI, and every module file's size
    NeedsUpdate, // build.json missing, incomplete, stale hash/ABI, or missing/truncated module
};

NativeBuildStatus check_native_build(const fs::path &game_dir, const std::string &profile_id, uint32_t expected_abi);

} // namespace game_frontend
