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

#include "../../games/shinobido2/menu_translations.h"
#include "../../games/ss-delta/menu_translations.h"
#include "menu_i18n.h"

#include <util/system.h>

#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include <string_view>

namespace {

int failures = 0;

void expect(bool cond, const std::string &msg) {
    if (!cond) {
        std::cerr << "FAIL: " << msg << "\n";
        failures++;
    }
}

bool is_valid_utf8(std::string_view s) {
    size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            i += 1;
        } else if ((c & 0xE0) == 0xC0) {
            if (i + 1 >= s.size() || (static_cast<unsigned char>(s[i + 1]) & 0xC0) != 0x80 || c < 0xC2)
                return false;
            i += 2;
        } else if ((c & 0xF0) == 0xE0) {
            if (i + 2 >= s.size()
                || (static_cast<unsigned char>(s[i + 1]) & 0xC0) != 0x80
                || (static_cast<unsigned char>(s[i + 2]) & 0xC0) != 0x80)
                return false;
            i += 3;
        } else if ((c & 0xF8) == 0xF0) {
            if (i + 3 >= s.size()
                || (static_cast<unsigned char>(s[i + 1]) & 0xC0) != 0x80
                || (static_cast<unsigned char>(s[i + 2]) & 0xC0) != 0x80
                || (static_cast<unsigned char>(s[i + 3]) & 0xC0) != 0x80)
                return false;
            i += 4;
        } else {
            return false;
        }
    }
    return true;
}

std::set<std::string> extract_placeholders(std::string_view s) {
    std::set<std::string> out;
    size_t i = 0;
    while (i < s.size()) {
        if (s[i] == '{') {
            const size_t close = s.find('}', i + 1);
            if (close != std::string_view::npos) {
                out.emplace(s.substr(i + 1, close - i - 1));
                i = close + 1;
                continue;
            }
        }
        i++;
    }
    return out;
}

void audit_catalog(const char *name, const game_frontend::MenuTranslations &catalog) {
    const auto &langs = game_frontend::menu_languages();
    std::set<std::string> all_keys;
    for (const auto &lang : langs) {
        if (lang == "english")
            continue;
        const auto it = catalog.find(lang);
        expect(it != catalog.end(), std::string(name) + ": missing language table '" + lang + "'");
        if (it == catalog.end())
            continue;
        for (const auto &[k, v] : it->second) {
            all_keys.insert(k);
            expect(!v.empty(), std::string(name) + "[" + lang + "][" + k + "] is empty");
            expect(is_valid_utf8(v), std::string(name) + "[" + lang + "][" + k + "] is invalid UTF-8");
        }
    }
    const auto ref_it = catalog.find("french");
    for (const auto &lang : langs) {
        if (lang == "english")
            continue;
        const auto it = catalog.find(lang);
        if (it == catalog.end())
            continue;
        for (const auto &k : all_keys) {
            const auto found = it->second.find(k);
            expect(found != it->second.end(), std::string(name) + "[" + lang + "] missing key '" + k + "'");
            if (found != it->second.end() && ref_it != catalog.end()) {
                const auto ref_str = ref_it->second.find(k);
                if (ref_str != ref_it->second.end()) {
                    const auto ref_ph = extract_placeholders(ref_str->second);
                    const auto cur_ph = extract_placeholders(found->second);
                    expect(ref_ph == cur_ph, std::string(name) + "[" + lang + "][" + k + "] placeholder mismatch");
                }
            }
        }
    }
}

} // namespace

int main() {
    using namespace game_frontend;

    // 1. Language list & native labels alignment
    expect(menu_languages().size() == 11, "expected 11 built-in languages");
    expect(menu_languages().size() == menu_language_native_labels().size(), "native labels count mismatch");
    for (const auto &label : menu_language_native_labels())
        expect(is_valid_utf8(label) && !label.empty(), "invalid native language label");

    // 2. Language resolution
    expect(resolve_menu_language("auto", "french") == "french", "auto should follow french");
    expect(resolve_menu_language("auto", "CHINESE_T") == "chinese_t", "auto should handle case-insensitive game language");
    expect(resolve_menu_language("auto", "russian") == "russian", "auto follows Russian game content");
    expect(resolve_menu_language("russian", "english") == "russian", "Russian menu is independent of installed game content");
    expect(resolve_menu_language("japanese", "english") == "japanese", "Japanese menu with English game content");
    expect(resolve_menu_language("auto", "unknown_pack") == "english", "unknown pack uses English menu");
    expect(resolve_menu_language("", "korean") == "korean", "empty menu_language should behave like auto");
    expect(resolve_menu_language("german", "korean") == "german", "explicit override should win over game language");
    expect(resolve_menu_language("english", "chinese_s") == "english", "explicit english override should win");
    expect(resolve_menu_language("unknown", "italian") == "italian", "invalid override should fall back to game language");

    // 3. Font hints
    expect(menu_language_font_hint("chinese_t") == SCE_SYSTEM_PARAM_LANG_CHINESE_T, "chinese_t font hint");
    expect(menu_language_font_hint("chinese_s") == SCE_SYSTEM_PARAM_LANG_CHINESE_S, "chinese_s font hint");
    expect(menu_language_font_hint("korean") == SCE_SYSTEM_PARAM_LANG_KOREAN, "korean font hint");
    expect(menu_language_font_hint("english") == SCE_SYSTEM_PARAM_LANG_ENGLISH_US, "english font hint");
    expect(menu_language_font_hint("russian") == SCE_SYSTEM_PARAM_LANG_RUSSIAN, "Russian font hint");
    expect(menu_language_font_hint("japanese") == SCE_SYSTEM_PARAM_LANG_JAPANESE, "Japanese font hint");

    // 4. UTF-8 codepoint pop
    {
        std::string s = "Aé繁한";
        pop_utf8_codepoint(s);
        expect(s == "Aé繁", "pop 3-byte hangul");
        pop_utf8_codepoint(s);
        expect(s == "Aé", "pop 3-byte CJK");
        pop_utf8_codepoint(s);
        expect(s == "A", "pop 2-byte latin");
        pop_utf8_codepoint(s);
        expect(s.empty(), "pop 1-byte ASCII");
        pop_utf8_codepoint(s);
        expect(s.empty(), "pop empty");
    }

    // 5. Placeholder formatting (including reordered args and unknown placeholders)
    expect(format_menu_string("{other} <- {input} ({old})", { { "input", "X" }, { "other", "Cross" }, { "old", "Z" } }) == "Cross <- X (Z)",
        "reordered placeholders");
    expect(format_menu_string("{unknown} {a}", { { "a", "1" } }) == "{unknown} 1", "preserve unknown placeholders");

    // 6. Lookup priority (game table -> frontend table -> empty for english)
    const auto &game_tr = ss_delta::menu_translations();
    expect(lookup_menu_string(game_tr, "english", "ui.settings").empty(), "english returns empty for fallback");
    expect(lookup_menu_string(game_tr, "french", "ui.settings") == "Paramètres", "frontend lookup french");
    expect(lookup_menu_string(game_tr, "korean", "setting.cheats.invincible.title") == "무적", "game lookup korean");
    expect(lookup_menu_string(game_tr, "chinese_t", "choice.game.language.english").empty(), "language choices stay native");
    expect(lookup_menu_string(game_tr, "chinese_s", "choice.game.menu_language.korean").empty(), "menu_language choices stay native");
    expect(!lookup_menu_string(game_tr, "chinese_s", "choice.game.menu_language.auto").empty(), "menu_language auto is localized");

    // 7. Full catalog completeness & placeholder parity audit across all non-English languages
    audit_catalog("frontend", frontend_menu_translations());
    audit_catalog("ss-delta", game_tr);
    const auto &shinobi = shinobido2::menu_translations();
    audit_catalog("shinobido2", shinobi);
    for (const auto &lang : menu_languages()) {
        if (lang == "english")
            continue;
        for (const auto *key : { "audio.effects", "display.frame_rate", "game.language", "game.skip_intro",
                 "game.left_stick_sensitivity", "game.right_stick_sensitivity", "cheats.infinite_health",
                 "cheats.infinite_tools", "cheats.one_hit_kills", "cheats.max_money", "cheats.max_stats" }) {
            for (const auto *suffix : { ".title", ".help" }) {
                const auto id = std::string("setting.") + key + suffix;
                expect(!lookup_menu_string(shinobi, lang, id).empty(), "shinobido2 " + lang + " missing " + id);
            }
        }
        expect(!lookup_menu_string(shinobi, lang, "touch.caution").empty(), "shinobido2 " + lang + " missing caution");
    }

    if (failures > 0) {
        std::cerr << failures << " test(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "menu_i18n_tests: all checks passed.\n";
    return EXIT_SUCCESS;
}
