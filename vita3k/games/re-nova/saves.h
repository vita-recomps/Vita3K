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

#include <optional>
#include <string>
#include <vector>

namespace game_frontend {
struct Context;
}
namespace re_nova {
struct SaveCommand {
    std::string source, destination, error;
    int slot = -1;
    bool quiet = false;
    bool parse(game_frontend::Context &, const std::vector<std::string> &args, size_t &i);
    std::optional<int> run(game_frontend::Context &ctx) const;
};
} // namespace re_nova
