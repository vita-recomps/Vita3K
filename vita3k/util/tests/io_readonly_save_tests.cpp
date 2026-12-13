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

#include <io/functions.h>
#include <io/io.h>
#include <io/state.h>
#include <io/types.h>
#include <util/fs.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

int failures = 0;

void expect(bool cond, const char *what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

void test_readonly_file_write_recovery(const fs::path &root) {
    IOState io{};
    io.device_paths.savedata0 = "user/00/savedata/PCSA00152";
    const fs::path save_dir = root / "ux0" / "user" / "00" / "savedata" / "PCSA00152";
    fs::create_directories(save_dir);

    const fs::path target = save_dir / "datag0001.bin";
    {
        fs::ofstream out(target, std::ios::binary | std::ios::trunc);
        const char initial[] = "ABCDEFGHIJKLMNOP";
        out.write(initial, 16);
    }

    boost::system::error_code ec;
    fs::permissions(target, fs::perms::remove_perms | fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write, ec);
    expect(!ec, "make target file read-only");

    // Partial write at a non-zero offset (same pattern as sceAppUtilSaveDataDataSave).
    const SceUID fd = open_file(io, "savedata0:datag0001.bin", SCE_O_WRONLY | SCE_O_CREAT, root, "test");
    expect(fd >= 0, "open_file succeeds on read-only file inside writable directory");
    if (fd >= 0) {
        expect(seek_file(fd, 4, SCE_SEEK_SET, io, "test") == 4, "seek_file returns new offset 4");
        const char patch[] = "1234";
        expect(write_file(fd, patch, 4, io, "test") == 4, "write_file writes 4 bytes");
        expect(truncate_file(fd, 12, io, "test") == 0, "truncate_file succeeds");
        close_file(io, fd, "test");
    }

    std::string contents;
    {
        fs::ifstream in(target, std::ios::binary);
        contents.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    expect(contents == "ABCD1234IJKL", "existing bytes preserved, patched range updated, truncated cleanly");
}

void test_null_file_pointer_guards(const fs::path &root) {
    const fs::path missing = root / "does_not_exist" / "file.bin";
    FileStats bad("savedata0:file.bin", "user/00/savedata/PCSA00152/file.bin", missing, SCE_O_WRONLY);
    expect(bad.get_file_pointer() == nullptr, "FileStats on missing path has null FILE*");
    const char buf[] = "test";
    expect(bad.write(buf, 1, 4) == -1, "FileStats::write returns -1 when FILE* is null");
    expect(bad.truncate(0) == -1, "FileStats::truncate returns -1 when FILE* is null");
}

} // namespace

int main() {
    const fs::path temp_root = fs::temp_directory_path() / "vita3k_io_readonly_save_tests";
    boost::system::error_code ec;
    fs::remove_all(temp_root, ec);
    fs::create_directories(temp_root, ec);

    test_readonly_file_write_recovery(temp_root);
    test_null_file_pointer_guards(temp_root);

    fs::remove_all(temp_root, ec);
    if (failures != 0)
        return 1;
    std::printf("io_readonly_save_tests: PASS\n");
    return 0;
}
