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

#include "saves.h"

#include <emuenv/app_util.h>
#include <util/log.h>
#include <util/string_utils.h>

#include <fmt/ranges.h>
#include <miniz.h>

#include <cctype>
#include <cstring>
#include <ctime>
#include <iterator>
#include <map>
#include <vector>

#include "../../game-frontend/profile.h"
#include <SDL3/SDL_messagebox.h>
#include <util/fs.h>
#include <charconv>
#include <stdexcept>

namespace re_nova {
namespace {
constexpr int slots = 20;
constexpr size_t data_size = 569108;
static_assert(sizeof(SceAppUtilSaveDataSlotParam) == 844);
using Bytes = std::vector<uint8_t>;
using Files = std::map<std::string, Bytes>;

std::string data(int n) { return fmt::format("savedata{}.bin", n); }
std::string param(int n) { return fmt::format("SlotParam_{}.bin", n); }

size_t size_of(const std::string &name) {
    if (name == "system.bin")
        return 384;
    if (name == "slotparam_255.bin")
        return 844;
    for (int i = 0; i < slots; ++i) {
        if (name == data(i))
            return data_size;
        if (name == string_utils::tolower(param(i)))
            return 844;
    }
    return 0;
}

void require(bool ok, const std::string &reason) {
    if (!ok)
        throw std::runtime_error(reason);
}

struct Reader {
    Files files;
    std::optional<std::string> folder;

    template <class Read>
    void accept(const std::string &path, uint64_t size, Read read) {
        const auto pos = path.find_last_of("/\\") + 1;
        auto name = string_utils::tolower(path.substr(pos));
        const auto expected = size_of(name);
        if (!expected)
            return;
        require(size == expected, "Wrong size or encrypted save: " + name);
        const auto parent = path.substr(0, pos);
        require(!folder || *folder == parent, "Select a single save folder.");
        folder = parent;
        if (name.starts_with("slotparam_"))
            name.replace(0, 9, "SlotParam");
        require(!files.contains(name), "Duplicate file: " + name);
        auto &bytes = files[name];
        bytes.resize(expected);
        require(read(bytes), "Cannot read " + name);
        if (expected == data_size) {
            uint32_t header, count;
            std::memcpy(&header, bytes.data(), 4);
            std::memcpy(&count, bytes.data() + 0x408b4, 4);
            require((header & 0xfffff) == 569116 && count <= 300,
                "Invalid Nova save header or quest count. Decrypt the save first.");
        }
    }

    void load(const fs::path &path, bool recursive) {
        if (fs::is_directory(path)) {
            for (fs::recursive_directory_iterator it(path), end; it != end; ++it) {
                if (!recursive)
                    it.disable_recursion_pending();
                if (it->is_symlink() || !it->is_regular_file())
                    continue;
                accept(fs_utils::path_to_utf8(it->path()), fs::file_size(it->path()), [&](Bytes &b) {
                    fs::ifstream in(it->path(), std::ios::binary);
                    return static_cast<bool>(in.read(reinterpret_cast<char *>(b.data()), b.size()));
                });
            }
        } else {
            mz_zip_archive zip{};
            require(mz_zip_reader_init_file(&zip, fs_utils::path_to_utf8(path).c_str(), 0),
                "Expected a decrypted Nova folder or ZIP. Encrypted CMA backups are unsupported.");
            struct Close {
                mz_zip_archive *zip;
                ~Close() { mz_zip_reader_end(zip); }
            } close{ &zip };
            for (mz_uint i = 0; i < mz_zip_reader_get_num_files(&zip); ++i) {
                mz_zip_archive_file_stat stat{};
                require(mz_zip_reader_file_stat(&zip, i, &stat), "Invalid ZIP directory.");
                if (!stat.m_is_directory)
                    accept(stat.m_filename, stat.m_uncomp_size, [&](Bytes &b) {
                        return mz_zip_reader_extract_to_mem(&zip, i, b.data(), b.size(), 0);
                    });
            }
        }
    }
};

std::tm local_now() {
    const auto t = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    return local;
}

std::string timestamp() {
    const std::tm local = local_now();
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y%m%d-%H%M%S", &local);
    return buf;
}

// a slot record for a save from a Vita: the game writes its own (play time, day) at the next save
SceAppUtilSaveDataSlotParam slot_param() {
    SceAppUtilSaveDataSlotParam param{};
    std::strncpy(param.title, "PHANTASY STAR NOVA", sizeof(param.title) - 1);
    std::strncpy(param.subTitle, "Imported", sizeof(param.subTitle) - 1);
    param.sizeKiB = static_cast<SceSize>((data_size + 1023) / 1024);
    const std::tm local = local_now();
    param.modifiedTime.year = static_cast<unsigned short>(local.tm_year + 1900);
    param.modifiedTime.month = static_cast<unsigned short>(local.tm_mon + 1);
    param.modifiedTime.day = static_cast<unsigned short>(local.tm_mday);
    param.modifiedTime.hour = static_cast<unsigned short>(local.tm_hour);
    param.modifiedTime.minute = static_cast<unsigned short>(local.tm_min);
    param.modifiedTime.second = static_cast<unsigned short>(local.tm_sec);
    return param;
}


void select_files(Files &files, int slot, bool importing) {
    Files selected;
    for (int i = 0; i < slots; ++i) {
        if ((slot >= 0 && slot != i) || !files.contains(data(i)))
            continue;
        selected[data(i)] = std::move(files.at(data(i)));
        if (files.contains(param(i)))
            selected[param(i)] = std::move(files.at(param(i)));
        else if (importing) {
            const auto record = slot_param();
            auto &bytes = selected[param(i)];
            bytes.resize(sizeof(record));
            std::memcpy(bytes.data(), &record, bytes.size());
        }
    }
    require(!selected.empty(), "No matching decrypted Nova save slot found.");
    if (slot < 0 && files.contains("system.bin")) {
        selected["system.bin"] = std::move(files.at("system.bin"));
        if (files.contains(param(255)))
            selected[param(255)] = std::move(files.at(param(255)));
    }
    files = std::move(selected);
}

void write_files(const Files &files, const fs::path &dir) {
    for (const auto &[name, bytes] : files) {
        fs::ofstream out(dir / name, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
        out.close();
        require(!out.fail(), "Cannot write " + name);
    }
}

fs::path unique_dir(const fs::path &parent) {
    fs::create_directories(parent);
    const auto stamp = timestamp();
    for (int i = 0; i < 1000; ++i) {
        auto dir = parent / (i ? fmt::format("{}-{}", stamp, i) : stamp);
        if (fs::create_directory(dir))
            return dir;
    }
    throw std::runtime_error("Cannot create unique backup directory.");
}

void install(const Files &files, const fs::path &dir, const fs::path &backups) {
    fs::create_directories(dir.parent_path());
    const bool exists = fs::exists(dir);
    if (exists) {
        require(!fs::is_symlink(dir) && fs::is_directory(dir), "Expected a regular save directory.");
        for (const auto &entry : fs::recursive_directory_iterator(dir))
            require(!entry.is_symlink(), "Refusing linked save contents.");
        fs::copy(dir, unique_dir(backups), fs::copy_options::recursive);
    }
    // Stage alongside the original so the rename also works across storage volumes.
    auto stage = unique_dir(dir.parent_path());
    const auto old = stage / "old";
    const auto next = stage / "next";
    fs::create_directory(next);
    if (exists)
        fs::copy(dir, next, fs::copy_options::recursive);
    write_files(files, next);
    if (exists)
        fs::rename(dir, old);
    try {
        fs::rename(next, dir);
    } catch (...) {
        if (exists)
            fs::rename(old, dir);
        throw;
    }
    boost::system::error_code ec;
    fs::remove_all(stage, ec);
}
} // namespace

bool SaveCommand::parse(game_frontend::Context &, const std::vector<std::string> &args, size_t &i) {
    const auto &arg = args[i];
    if (arg == "--quiet") {
        quiet = true;
        return true;
    }
    if (arg != "--import-save" && arg != "--export-save" && arg != "--slot")
        return false;
    if (i + 1 >= args.size() || args[i + 1].empty() || args[i + 1].starts_with("--")) {
        error = "Missing value for " + arg;
        return true;
    }
    const auto &value = args[++i];
    if (arg == "--slot") {
        const auto end = value.data() + value.size();
        auto result = std::from_chars(value.data(), end, slot);
        if (result.ec != std::errc{} || result.ptr != end || slot < 0 || slot >= slots)
            error = "Expected a slot number from 0 to 19.";
    } else if (!source.empty() || !destination.empty())
        error = "Select only one save operation.";
    else
        (arg == "--import-save" ? source : destination) = value;
    return true;
}

std::optional<int> SaveCommand::run(game_frontend::Context &ctx) const {
    if (source.empty() && destination.empty() && slot < 0 && error.empty())
        return std::nullopt;
    std::string message;
    bool ok = false;
    try {
        require(error.empty(), error);
        const auto dir = ctx.settings->vita_fs / "ux0" / "user" / ctx.user_id / "savedata" / "PCSG00351";
        Reader reader;
        if (!source.empty()) {
            reader.load(fs_utils::utf8_to_path(source), true);
            select_files(reader.files, slot, true);
            install(reader.files, dir, ctx.data_dir / "save-backups");
            message = "Imported Nova saves.";
        } else {
            require(!destination.empty(), "Choose --import-save or --export-save with --slot.");
            const auto dest = fs_utils::utf8_to_path(destination);
            const auto relative = fs::weakly_canonical(fs::absolute(dest)).lexically_relative(fs::weakly_canonical(fs::absolute(ctx.settings->vita_fs)));
            require(relative.empty() || *relative.begin() == "..", "Export outside the Vita file system.");
            reader.load(dir, false);
            select_files(reader.files, slot, false);
            fs::create_directories(dest);
            require(fs::is_empty(dest), "Choose an empty export directory.");
            write_files(reader.files, dest);
            message = "Exported Nova saves.";
        }
        ok = true;
        LOG_INFO("Save: {}", message);
    } catch (const std::exception &e) {
        message = e.what();
        LOG_ERROR("Save: {}", message);
        fmt::print(stderr, "Save: {}\n", message);
    }
    if (!quiet)
        SDL_ShowSimpleMessageBox(ok ? SDL_MESSAGEBOX_INFORMATION : SDL_MESSAGEBOX_ERROR, ctx.window_name.c_str(), message.c_str(), nullptr);
    return ok ? 0 : 1;
}
} // namespace re_nova
