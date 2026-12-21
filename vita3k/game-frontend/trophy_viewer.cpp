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

#include "trophy_viewer.h"

#include <config/state.h>
#include <emuenv/state.h>
#include <io/state.h>
#include <np/trophy/collection.h>
#include <util/fs.h>
#include <util/log.h>

#include <ctime>

namespace game_frontend {

TrophyViewer load_trophies(EmuEnvState &emuenv, const std::string &title_id, TrophyIconCache &icons) {
    TrophyViewer viewer;
    viewer.status = TrophyViewer::Status::Unavailable;
    try {
        // Only use this title's TRP. Never guess from the user's other collections.
        const auto root = emuenv.vita_fs_path / "ux0/app" / title_id / "sce_sys/trophy";
        if (!fs::is_directory(root))
            return viewer;
        std::string id;
        for (const auto &dir : fs::directory_iterator(root)) {
            if (!dir.is_directory() || !fs::is_regular_file(dir.path() / "TROPHY.TRP"))
                continue;
            if (!id.empty()) {
                LOG_WARN("Multiple trophy sets for {}", title_id);
                return viewer;
            }
            id = fs_utils::path_to_utf8(dir.path().filename());
        }
        if (id.empty())
            return viewer;

        const np::trophy::CollectionSource source{ &emuenv.io, emuenv.vita_fs_path,
            emuenv.io.user_id, static_cast<uint32_t>(emuenv.cfg.sys_lang) };
        np::trophy::CollectionSnapshot snapshot;
        if (!np::trophy::load_collection(source, id, snapshot) || snapshot.trophies.empty())
            return viewer;
        if (snapshot.progress != np::trophy::ProgressStatus::Loaded) {
            if (snapshot.progress == np::trophy::ProgressStatus::Unreadable)
                viewer.status = TrophyViewer::Status::Unreadable;
            return viewer;
        }

        viewer.unlocked = snapshot.unlocked;
        viewer.earned = snapshot.grade_unlocked;
        for (const auto &t : snapshot.trophies) {
            TrophyViewer::Entry row{ t.name, t.detail, {}, t.grade, t.earned, t.hidden, {} };
            if (t.grade > 0 && static_cast<size_t>(t.grade) < viewer.totals.size())
                ++viewer.totals[t.grade];
            if (t.earned && t.timestamp) {
                const auto time = static_cast<std::time_t>(t.timestamp);
                std::tm local{};
#ifdef _WIN32
                const bool valid = localtime_s(&local, &time) == 0;
#else
                const bool valid = localtime_r(&time, &local) != nullptr;
#endif
                char date[32]{};
                if (valid && std::strftime(date, sizeof(date), "%Y-%m-%d %H:%M", &local))
                    row.date = date;
            }
            // Read compressed bytes on the main thread. Decode only visible icons.
            auto &icon = icons[t.icon_path];
            if (!icon) {
                icon = std::make_shared<TrophyIcon>();
                fs_utils::read_data(fs_utils::utf8_to_path(t.icon_path), icon->bytes);
            }
            row.icon = icon;
            viewer.entries.push_back(std::move(row));
        }
        viewer.select_filter(TrophyViewer::Filter::All);
        viewer.status = TrophyViewer::Status::Ready;
        LOG_INFO("Trophy collection {}: {}/{} unlocked", id, viewer.unlocked, viewer.entries.size());
    } catch (const std::exception &e) {
        LOG_WARN("Cannot load trophies for {}: {}", title_id, e.what());
    }
    return viewer;
}

} // namespace game_frontend
