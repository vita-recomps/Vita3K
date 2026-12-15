// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "../../game-frontend/menu_i18n.h"

#include <cstdint>

namespace re_nova {

const game_frontend::MenuTranslations &menu_translations();

// Set the localized Mods help after the archive source is known at startup.
// Returns the English help for the setting's fallback text.
std::string set_patch_notice(game_frontend::MenuTranslations &translations,
    std::uintmax_t archive_size, bool from_repatch, bool available);

} // namespace re_nova
