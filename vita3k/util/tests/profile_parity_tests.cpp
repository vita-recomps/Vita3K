// Guards shared game-frontend Profile defaults and cross-game parity.
// Shared capabilities (such as the local trophy viewer) default to opt-out so every sibling
// project inherits them automatically on submodule update rather than silently missing them.

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read_file(const std::filesystem::path &path) {
    std::ifstream in(path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

} // namespace

int main() {
    // 1. Shared frontend capabilities in profile.h must default to opt-out.
    const std::filesystem::path profile_h(VITA3K_PROFILE_H);
    if (!std::filesystem::is_regular_file(profile_h)) {
        std::cerr << "FAIL: VITA3K_PROFILE_H not found: " << profile_h << "\n";
        return 1;
    }
    const std::string profile_src = read_file(profile_h);
    const std::regex show_trophies_default_re(R"(\bbool\s+show_trophies\s*=\s*true\s*;)");
    if (!std::regex_search(profile_src, show_trophies_default_re)) {
        std::cerr << "FAIL: game_frontend::Profile::show_trophies must default to true (opt-out) in "
                  << profile_h << "\n";
        return 2;
    }

    // 2. Scan every game profile under vita3k/games/*/main.cpp.
    const std::filesystem::path games_dir(VITA3K_GAMES_DIR);
    if (!std::filesystem::is_directory(games_dir)) {
        std::cerr << "FAIL: VITA3K_GAMES_DIR is not a directory: " << games_dir << "\n";
        return 3;
    }

    // Games intentionally opting out of show_trophies must be listed here with a reason.
    const std::set<std::string> trophy_opt_out_allowlist = {};
    const std::regex disable_trophies_re(R"(\.\s*show_trophies\s*=\s*false\b)");

    std::vector<std::string> games;
    for (const auto &entry : std::filesystem::directory_iterator(games_dir)) {
        if (!entry.is_directory())
            continue;
        const auto main_cpp = entry.path() / "main.cpp";
        if (!std::filesystem::is_regular_file(main_cpp))
            continue;
        const std::string game_id = entry.path().filename().string();
        games.push_back(game_id);

        const std::string src = read_file(main_cpp);
        if (src.find("game_frontend::Profile") == std::string::npos
            || src.find("game_frontend::run(") == std::string::npos) {
            std::cerr << "FAIL: " << game_id << "/main.cpp does not use game_frontend::Profile + run()\n";
            return 4;
        }
        if (std::regex_search(src, disable_trophies_re) && !trophy_opt_out_allowlist.contains(game_id)) {
            std::cerr << "FAIL: " << game_id
                      << "/main.cpp disables show_trophies without being listed in trophy_opt_out_allowlist\n";
            return 5;
        }
    }

    if (games.size() < 3) {
        std::cerr << "FAIL: expected at least 3 game profiles in " << games_dir
                  << ", found " << games.size() << "\n";
        return 6;
    }

    std::sort(games.begin(), games.end());
    std::cout << "profile_parity: checked " << games.size() << " games (";
    for (size_t i = 0; i < games.size(); ++i)
        std::cout << (i ? ", " : "") << games[i];
    std::cout << ")\n";
    return 0;
}
