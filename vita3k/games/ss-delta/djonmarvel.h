#pragma once
#include "../../game-frontend/profile.h"

// nullopt for unrelated inputs; an empty string on success or a player-facing failure reason.
std::optional<std::string> install_djonmarvel(game_frontend::Context &ctx, const fs::path &path, bool confirm, std::map<std::string, std::string> &selected_languages);
