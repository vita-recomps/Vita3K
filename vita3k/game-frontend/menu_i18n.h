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

// Localization for the in-game settings menu (settings_menu.h).
//
// Translations are keyed by language code ("english", "french", "spanish", "german", "italian",
// "portuguese", "chinese_t", "chinese_s", "korean") and stable dotted string IDs:
//   "ui.<name>"                             — chrome, headers, prompts, hints, notes
//   "page.<section>"                        — page tab titles ("display", "audio", "exit", ...)
//   "button.<name>"                         — Vita button names on Controls ("cross", "analog_up", ...)
//   "touch.<name>"                          — touch binding display titles ("black_rite", ...)
//   "setting.<section>.<key>.title" / ".help"
//   "choice.<section>.<key>.<choice_lower>" — localized choice label (omitted when native/technical)
//   "android.<action>.title" / ".help"
//
// Shared frontend strings live in frontend_menu_translations(); each game supplies its own
// game-specific strings through Profile::menu_translations. Lookup checks the game table first,
// then the shared frontend table, and falls back to English when a key is absent.

#include <initializer_list>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace game_frontend {

using TranslationTable = std::map<std::string, std::string, std::less<>>;
using MenuTranslations = std::map<std::string, TranslationTable, std::less<>>;

// The built-in menu languages, in display order ("english" first).
const std::vector<std::string> &menu_languages();
// Native display label for each entry in menu_languages() (same order), so a player can always
// recognize their own language regardless of the active menu language.
const std::vector<std::string> &menu_language_native_labels();
bool is_menu_language(std::string_view lang);

// Resolves [game] menu_language ("auto" or a language code) against [game] language.
// Unknown values (such as a third-party language pack without built-in menu strings) fall back to "english".
std::string resolve_menu_language(std::string_view menu_setting, std::string_view game_language);

// SceSystemParamLang code for overlay font selection (11 TC, 10 SC, 9 KR, 1 EN default).
int menu_language_font_hint(std::string_view lang);

// Shared frontend translations (all 8 non-English languages).
const MenuTranslations &frontend_menu_translations();

// Looks up `key` for `lang` in `game_translations` first, then `frontend_menu_translations()`.
// Returns empty string_view for "english" or missing keys (caller uses its English fallback).
std::string_view lookup_menu_string(const MenuTranslations &game_translations, std::string_view lang, std::string_view key);

// Replaces `{name}` placeholders in `tmpl` with `args`. Unknown placeholders stay as-is; never throws.
std::string format_menu_string(std::string_view tmpl, std::initializer_list<std::pair<std::string_view, std::string_view>> args);

// Removes the last UTF-8 codepoint from `s` without splitting multi-byte sequences.
void pop_utf8_codepoint(std::string &s);

} // namespace game_frontend
