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

#include <iostream>

using game_frontend::TrophyViewer;
using Filter = TrophyViewer::Filter;

int main() {
    int failures = 0;
    const auto check = [&](bool ok, const char *description) {
        if (!ok) {
            std::cerr << "Failed: " << description << '\n';
            ++failures;
        }
    };
    TrophyViewer view;
    view.entries = {
        { "First", {}, {}, 1, false, false, {} },
        { "Secret", {}, {}, 4, false, true, {} },
        { "Known", {}, {}, 3, true, true, {} },
    };
    view.select_filter(Filter::All);
    check(view.rows.size() == 3 && view.concealed(1) && !view.concealed(2), "hidden until earned");
    view.move(-1);
    check(view.cursor == 2, "wrap up");
    view.move(1);
    check(view.cursor == 0, "wrap down");
    view.move(1);
    view.revealed = true;
    check(!view.concealed(1), "explicit reveal");
    view.move(1);
    check(view.concealed(1), "moving restores secrecy");
    view.cycle_filter(1);
    check(view.rows == std::vector<size_t>{ 2 } && view.cursor == 0, "unlocked only");
    view.cycle_filter(1);
    check(view.rows == std::vector<size_t>{ 0, 1 }, "locked only");
    view.move(1);
    view.revealed = true;
    view.cycle_filter(1);
    check(view.filter == Filter::All && !view.revealed, "filter resets reveal");
    view.cycle_filter(-1);
    check(view.filter == Filter::Locked, "reverse cycle");
    view.entries.clear();
    view.select_filter(Filter::Earned);
    view.move(-1);
    check(view.rows.empty() && view.cursor == 0, "empty list navigation");
    return failures != 0;
}
