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

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

struct EmuEnvState;
namespace overlay {
struct image_info;
}

namespace game_frontend {

// The renderers key textures by image address. Reuse those addresses across
// menu opens within a session, while always refreshing progress from disk.
struct TrophyIcon {
    std::vector<uint8_t> bytes;
    std::shared_ptr<overlay::image_info> image; // accessed only on the render thread
};
using TrophyIconCache = std::map<std::string, std::shared_ptr<TrophyIcon>>;

// Detached from the writable NP context. Indices always refer to the full list.
struct TrophyViewer {
    enum class Status { Loading,
        Unavailable,
        Unreadable,
        Ready };
    enum class Filter { All,
        Earned,
        Locked };
    struct Entry {
        std::string name, detail, date;
        int grade;
        bool earned, hidden;
        std::shared_ptr<TrophyIcon> icon;
    };

    Status status = Status::Loading;
    Filter filter = Filter::All;
    std::vector<Entry> entries;
    std::array<int, 5> totals{}, earned{};
    int unlocked = 0;
    std::vector<size_t> rows;
    size_t cursor = 0;
    bool revealed = false;

    void select_filter(Filter next) {
        filter = next;
        cursor = 0;
        revealed = false;
        rows.clear();
        for (size_t i = 0; i < entries.size(); ++i)
            if (filter == Filter::All || entries[i].earned == (filter == Filter::Earned))
                rows.push_back(i);
    }

    void cycle_filter(int direction) {
        const int next = (static_cast<int>(filter) + (direction < 0 ? 2 : 1)) % 3;
        select_filter(static_cast<Filter>(next));
    }

    void move(int direction) {
        if (!rows.empty())
            cursor = (cursor + (direction < 0 ? rows.size() - 1 : 1)) % rows.size();
        revealed = false;
    }

    bool concealed(size_t index) const {
        return entries[index].hidden && !entries[index].earned
            && !(revealed && !rows.empty() && rows[cursor] == index);
    }
};

TrophyViewer load_trophies(EmuEnvState &emuenv, const std::string &title_id, TrophyIconCache &icons);

} // namespace game_frontend
