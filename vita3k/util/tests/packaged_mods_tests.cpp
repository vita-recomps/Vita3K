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

#include "packaged_mods.h"

#include <util/fs.h>

#include <miniz.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#define CHECK(expr)                                                                              \
    do {                                                                                         \
        if (!(expr)) {                                                                           \
            std::cerr << "FAIL (" << __FILE__ << ":" << __LINE__ << "): " << #expr << std::endl; \
            std::exit(1);                                                                        \
        }                                                                                        \
    } while (0)

namespace {

constexpr const char *TITLE = "PCSA00152";
constexpr const char *ARCHIVE = "resource/data/pack/mount/retail/archive_patch3";
constexpr const char *TABLE = "resource/boot/magic_eff_pack_param_ply.csv";

uint32_t path_hash(const std::string &path) {
    static const auto table = [] {
        std::array<uint32_t, 256> t{};
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i << 24;
            for (int k = 0; k < 8; k++)
                c = (c & 0x80000000) ? (c << 1) ^ 0x04C11DB7 : c << 1;
            t[i] = c;
        }
        return t;
    }();
    uint32_t c = 0xffffffff;
    for (const char ch : path) {
        const uint8_t b = static_cast<uint8_t>(std::tolower(static_cast<unsigned char>(ch)));
        c = (c << 8) ^ table[((c >> 24) ^ b) & 0xff];
    }
    return c ^ 0xffffffff;
}

uint32_t be32(const uint8_t *p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}

void put_be32(std::vector<uint8_t> &out, uint32_t v) {
    out.insert(out.end(), { uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v) });
}

fs::path with_ext(const fs::path &base, const char *ext) {
    fs::path p = base;
    p += ext;
    return p;
}

void write_text(const fs::path &path, const std::string &data) {
    boost::system::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    fs::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    CHECK(static_cast<bool>(out));
}

void write_lspk(const fs::path &base, const std::map<std::string, std::string> &members) {
    boost::system::error_code ec;
    fs::create_directories(base.parent_path(), ec);
    struct Rec {
        uint32_t hash, off, size, csize;
    };
    std::vector<Rec> recs;
    std::vector<uint8_t> pk;
    for (const auto &[name, content] : members) {
        while (pk.size() % 16)
            pk.push_back(0);
        const uint32_t off = static_cast<uint32_t>(pk.size());
        mz_ulong n = mz_compressBound(static_cast<mz_ulong>(content.size()));
        std::vector<uint8_t> packed(n);
        CHECK(mz_compress2(packed.data(), &n, reinterpret_cast<const uint8_t *>(content.data()),
                  static_cast<mz_ulong>(content.size()), 9)
            == MZ_OK);
        packed.resize(n);
        pk.insert(pk.end(), packed.begin(), packed.end());
        recs.push_back({ path_hash(name), off, static_cast<uint32_t>(content.size()), static_cast<uint32_t>(n) });
    }
    std::sort(recs.begin(), recs.end(), [](const Rec &a, const Rec &b) { return a.hash < b.hash; });
    std::vector<uint8_t> pkh;
    put_be32(pkh, static_cast<uint32_t>(recs.size()));
    for (const auto &r : recs) {
        put_be32(pkh, r.hash);
        put_be32(pkh, r.off);
        put_be32(pkh, r.size);
        put_be32(pkh, r.csize);
    }
    fs::ofstream pk_out(with_ext(base, ".pk"), std::ios::binary | std::ios::trunc);
    pk_out.write(reinterpret_cast<const char *>(pk.data()), static_cast<std::streamsize>(pk.size()));
    CHECK(static_cast<bool>(pk_out));
    fs::ofstream pkh_out(with_ext(base, ".pkh"), std::ios::binary | std::ios::trunc);
    pkh_out.write(reinterpret_cast<const char *>(pkh.data()), static_cast<std::streamsize>(pkh.size()));
    CHECK(static_cast<bool>(pkh_out));
}

std::optional<std::string> read_lspk_member(const fs::path &base, const std::string &member) {
    fs::ifstream pkh_in(with_ext(base, ".pkh"), std::ios::binary);
    if (!pkh_in)
        return std::nullopt;
    std::vector<uint8_t> pkh((std::istreambuf_iterator<char>(pkh_in)), std::istreambuf_iterator<char>());
    if (pkh.size() < 4)
        return std::nullopt;
    const uint32_t count = be32(pkh.data());
    const uint32_t h = path_hash(member);
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t *e = pkh.data() + 4 + 16 * i;
        if (be32(e) != h)
            continue;
        const uint32_t off = be32(e + 4), size = be32(e + 8), csize = be32(e + 12);
        fs::ifstream pk_in(with_ext(base, ".pk"), std::ios::binary);
        if (!pk_in)
            return std::nullopt;
        std::vector<uint8_t> raw(csize ? csize : size);
        pk_in.seekg(off);
        if (!raw.empty() && !pk_in.read(reinterpret_cast<char *>(raw.data()), raw.size()))
            return std::nullopt;
        if (!csize)
            return std::string(raw.begin(), raw.end());
        std::string out(size, '\0');
        mz_ulong n = size;
        if (mz_uncompress(reinterpret_cast<uint8_t *>(out.data()), &n, raw.data(), static_cast<mz_ulong>(raw.size())) != MZ_OK || n != size)
            return std::nullopt;
        return out;
    }
    return std::nullopt;
}

struct TempDir {
    fs::path path;
    explicit TempDir(const std::string &name)
        : path(fs::temp_directory_path() / ("vita3k_packaged_mods_test_" + name)) {
        boost::system::error_code ec;
        fs::remove_all(path, ec);
        fs::create_directories(path, ec);
    }
    ~TempDir() {
        boost::system::error_code ec;
        fs::remove_all(path, ec);
    }
};

void make_fake_install(const fs::path &vita_fs, const std::string &stock_table, const char *title = TITLE) {
    write_text(vita_fs / "ux0" / "app" / title / "eboot.bin", "ELF");
    write_lspk(vita_fs / "ux0" / "app" / title / ARCHIVE, {
                                                              { TABLE, stock_table },
                                                              { "resource/boot/other.csv", "header\r\nrow1\r\n" },
                                                          });
}

void make_mod_dir(const fs::path &dir, const std::string &id, const std::string &version,
    const std::string &table_lines, const std::string &conflict_id) {
    write_text(dir / "tables" / "magic.csv", table_lines);
    const std::string manifest = "{\n"
                                 " \"ss-delta-mod\": 1,\n"
                                 " \"id\": \""
        + id + "\",\n"
               " \"name\": \""
        + id + "\",\n"
               " \"version\": \""
        + version + "\",\n"
                    " \"titles\": [\"PCSA00152\", \"PCSD00079\"],\n"
                    " \"archive\": \""
        + ARCHIVE + "\",\n"
                    " \"append\": [\n"
                    "  {\"member\": \""
        + TABLE + "\", \"lines\": \"tables/magic.csv\", \"conflicts\": [\"" + conflict_id + "\"]}\n"
                                                                                            " ]\n"
                                                                                            "}\n";
    write_text(dir / "ss-delta-mod.json", manifest);
}

const std::string THROW_ROWS = ",ThrowPrep,0,0,0,0,0.9,0.22,0.5\r\n"
                               ",ThrowPrep,0,0,0,0.1,-0.7,-0.7,0.4\r\n"
                               ",ThrowPrep,0,0,0,0.2,-0.8,0.25,0.3\r\n"
                               ",ThrowPrep,0,0,0,0.3,0,0.55,0.4\r\n";

const std::string STOCK_TABLE = "ID,Name,Sys,MagicId\r\n"
                                "1121010,FireThrowM,3,12\r\n"
    + THROW_ROWS
    + "1122010,IceThrowM,3,12\r\n" + THROW_ROWS
    + "1124010,ThrowM4,3,12\r\n" + THROW_ROWS
    + "1125010,ThrowM5,3,12\r\n" + THROW_ROWS
    + ";1600400,SpiritsFlameArrow,3,12\r\n" + THROW_ROWS;

const std::string SPIRITS_LINES = "1600400,SpiritsFlameArrow,3,12\r\n" + THROW_ROWS;

// Simulates what the buggy v3 flat-set strip_lines produced in archive_patch3.
const std::string CORRUPTED_V3_TABLE = "ID,Name,Sys,MagicId\r\n"
                                       "1121010,FireThrowM,3,12\r\n"
                                       "1122010,IceThrowM,3,12\r\n"
                                       "1124010,ThrowM4,3,12\r\n"
                                       "1125010,ThrowM5,3,12\r\n"
                                       ";1600400,SpiritsFlameArrow,3,12\r\n"
    + SPIRITS_LINES;

void test_continuation_rows_preserved_on_install_upgrade_remove() {
    TempDir tmp("cont_rows");
    const fs::path vita_fs = tmp.path / "fs";
    const fs::path mod_v3 = tmp.path / "mod_v3";
    const fs::path mod_v4 = tmp.path / "mod_v4";
    const fs::path repatch_archive = vita_fs / "ux0" / "rePatch" / TITLE / ARCHIVE;

    make_fake_install(vita_fs, STOCK_TABLE);
    make_mod_dir(mod_v3, "spirits-offerings", "3", SPIRITS_LINES, "1600400,");
    make_mod_dir(mod_v4, "spirits-offerings", "4", SPIRITS_LINES, "1600400,");

    // 1. Fresh install must keep every single stock continuation row intact.
    auto res = game_frontend::install_packaged_mod(vita_fs, mod_v3, { TITLE });
    CHECK(res.has_value() && *res);
    auto merged = read_lspk_member(repatch_archive, TABLE);
    CHECK(merged.has_value());
    CHECK(*merged == STOCK_TABLE + SPIRITS_LINES);

    // 2. Upgrading must replace only the appended block, leaving stock rows intact.
    res = game_frontend::install_packaged_mod(vita_fs, mod_v4, { TITLE });
    CHECK(res.has_value() && *res);
    merged = read_lspk_member(repatch_archive, TABLE);
    CHECK(merged.has_value());
    CHECK(*merged == STOCK_TABLE + SPIRITS_LINES);

    // 3. Removing the mod must strip only the appended block and delete the now-stock rePatch archive.
    CHECK(game_frontend::remove_packaged_mod(vita_fs, "spirits-offerings", { TITLE }));
    CHECK(!fs::exists(with_ext(repatch_archive, ".pk")));
    CHECK(!fs::exists(with_ext(repatch_archive, ".pkh")));
}

void test_legacy_corrupted_archive_repaired_on_upgrade_and_removal() {
    // 1. Upgrade a v3 archive to v4, with and without a merge record.
    for (const char *title : { TITLE, "PCSD00079" }) {
        TempDir tmp("repair_upgrade_legacy");
        const fs::path vita_fs = tmp.path / "fs";
        const fs::path repatch_archive = vita_fs / "ux0" / "rePatch" / title / ARCHIVE;
        const fs::path installed_v3 = vita_fs / "ux0" / "rePatch" / title / game_frontend::PACKAGED_MODS_DIR / "spirits-offerings";
        const fs::path mod_v4 = tmp.path / "mod_v4";

        make_fake_install(vita_fs, STOCK_TABLE, title);
        make_mod_dir(installed_v3, "spirits-offerings", "3", SPIRITS_LINES, "1600400,");
        make_mod_dir(mod_v4, "spirits-offerings", "4", SPIRITS_LINES, "1600400,");
        write_lspk(repatch_archive, {
                                        { TABLE, CORRUPTED_V3_TABLE },
                                        { "resource/boot/other.csv", "header\r\ncustom_repatch_row\r\n" },
                                    });

        // v0.7.0 records the merged archive, unlike the earlier pre-.merged installs.
        if (std::string(title) == "PCSD00079") {
            const auto header = with_ext(repatch_archive, ".pkh");
            write_text(installed_v3.parent_path() / ".merged", std::string(ARCHIVE) + "\t" + std::to_string(fs::file_size(header)) + "\t" + std::to_string(fs::last_write_time(header)) + "\tspirits-offerings@3\n");
        }

        auto res = game_frontend::install_packaged_mod(vita_fs, mod_v4, { title });
        CHECK(res.has_value() && *res);
        auto merged = read_lspk_member(repatch_archive, TABLE);
        CHECK(merged.has_value());
        CHECK(*merged == STOCK_TABLE + SPIRITS_LINES);
        // Unrelated rePatch edits in the same archive must survive the repair.
        auto other = read_lspk_member(repatch_archive, "resource/boot/other.csv");
        CHECK(other.has_value() && *other == "header\r\ncustom_repatch_row\r\n");
    }

    // 2. Removal of corrupted v3 mod restores stock table and deletes rePatch archive.
    {
        TempDir tmp("repair_remove_legacy");
        const fs::path vita_fs = tmp.path / "fs";
        const fs::path repatch_archive = vita_fs / "ux0" / "rePatch" / TITLE / ARCHIVE;
        const fs::path installed_v3 = vita_fs / "ux0" / "rePatch" / TITLE / game_frontend::PACKAGED_MODS_DIR / "spirits-offerings";

        make_fake_install(vita_fs, STOCK_TABLE);
        make_mod_dir(installed_v3, "spirits-offerings", "3", SPIRITS_LINES, "1600400,");
        write_lspk(repatch_archive, {
                                        { TABLE, CORRUPTED_V3_TABLE },
                                        { "resource/boot/other.csv", "header\r\nrow1\r\n" },
                                    });

        CHECK(game_frontend::remove_packaged_mod(vita_fs, "spirits-offerings", { TITLE }));
        CHECK(!fs::exists(with_ext(repatch_archive, ".pk")));
        CHECK(!fs::exists(with_ext(repatch_archive, ".pkh")));
    }
}

void test_multiple_mods_and_conflict_detection() {
    TempDir tmp("multi_mod");
    const fs::path vita_fs = tmp.path / "fs";
    const fs::path mod_a = tmp.path / "mod_a";
    const fs::path mod_b = tmp.path / "mod_b";
    const fs::path mod_conflict = tmp.path / "mod_conflict";
    const fs::path repatch_archive = vita_fs / "ux0" / "rePatch" / TITLE / ARCHIVE;

    const std::string lines_b = "1700000,CustomThrow,3,12\r\n"
                                ",ThrowPrep,0,0,0,0,0.9,0.22,0.5\r\n"
                                ",ThrowPrep,0,0,0,0.1,-0.7,-0.7,0.4\r\n";

    make_fake_install(vita_fs, STOCK_TABLE);
    make_mod_dir(mod_a, "mod-a", "1", SPIRITS_LINES, "1600400,");
    make_mod_dir(mod_b, "mod-b", "1", lines_b, "1700000,");
    make_mod_dir(mod_conflict, "mod-conflict", "1", "1121010,FireThrowM,3,12\r\n", "1121010,");

    CHECK(game_frontend::install_packaged_mod(vita_fs, mod_a, { TITLE }).value_or(false));
    CHECK(game_frontend::install_packaged_mod(vita_fs, mod_b, { TITLE }).value_or(false));
    auto merged = read_lspk_member(repatch_archive, TABLE);
    CHECK(merged.has_value() && *merged == STOCK_TABLE + SPIRITS_LINES + lines_b);

    // Installing a conflicting mod must fail and must not strip the stock row.
    auto bad = game_frontend::install_packaged_mod(vita_fs, mod_conflict, { TITLE });
    CHECK(bad.has_value() && !*bad);
    merged = read_lspk_member(repatch_archive, TABLE);
    CHECK(merged.has_value() && *merged == STOCK_TABLE + SPIRITS_LINES + lines_b);

    // Removing mod-a leaves stock + mod-b intact.
    CHECK(game_frontend::remove_packaged_mod(vita_fs, "mod-a", { TITLE }));
    merged = read_lspk_member(repatch_archive, TABLE);
    CHECK(merged.has_value() && *merged == STOCK_TABLE + lines_b);

    // Removing mod-b restores stock and deletes the rePatch archive.
    CHECK(game_frontend::remove_packaged_mod(vita_fs, "mod-b", { TITLE }));
    CHECK(!fs::exists(with_ext(repatch_archive, ".pk")));
}

} // namespace

int main() {
    test_continuation_rows_preserved_on_install_upgrade_remove();
    test_legacy_corrupted_archive_repaired_on_upgrade_and_removal();
    test_multiple_mods_and_conflict_detection();
    std::cout << "packaged_mods_tests: all checks passed" << std::endl;
    return 0;
}
