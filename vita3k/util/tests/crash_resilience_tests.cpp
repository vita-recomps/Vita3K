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

#include <renderer/cache_io.h>
#include <util/crash_summary.h>

#include <chrono>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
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

struct TempDir {
    fs::path path;

    TempDir() {
        const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
        path = fs::temp_directory_path() / fmt::format("vita3k-crash-resilience-{}", tick);
        boost::system::error_code ec;
        fs::remove_all(path, ec);
        fs::create_directories(path, ec);
    }

    ~TempDir() {
        boost::system::error_code ec;
        fs::remove_all(path, ec);
    }
};

std::string read_bytes(const fs::path &p) {
    fs::ifstream in(p, std::ios::in | std::ios::binary);
    CHECK(in.is_open());
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void write_raw_pipeline_file(const fs::path &p, uint32_t magic, size_t count, const std::vector<uint64_t> &hashes, const std::string &blob) {
    fs::ofstream out(p, std::ios::out | std::ios::binary | std::ios::trunc);
    CHECK(out.is_open());
    out.write(reinterpret_cast<const char *>(&magic), sizeof(magic));
    out.write(reinterpret_cast<const char *>(&count), sizeof(count));
    if (!hashes.empty())
        out.write(reinterpret_cast<const char *>(hashes.data()), static_cast<std::streamsize>(hashes.size() * sizeof(uint64_t)));
    if (!blob.empty())
        out.write(blob.data(), static_cast<std::streamsize>(blob.size()));
    out.close();
    CHECK(out.good());
}

void test_write_file_atomic(const fs::path &dir) {
    const fs::path target = dir / "nested" / "atomic.dat";
    const fs::path tmp = fs::path(target).concat(".tmp");

    const bool ok1 = renderer::cache_io::write_file_atomic(target, [](fs::ofstream &out) {
        out << "version-1";
        return true;
    });
    CHECK(ok1);
    CHECK(fs::exists(target));
    CHECK(!fs::exists(tmp));
    CHECK(read_bytes(target) == "version-1");

    const bool ok2 = renderer::cache_io::write_file_atomic(target, [](fs::ofstream &out) {
        out << "version-2";
        return true;
    });
    CHECK(ok2);
    CHECK(!fs::exists(tmp));
    CHECK(read_bytes(target) == "version-2");

    // Failed writer must preserve existing target and remove .tmp
    const bool ok3 = renderer::cache_io::write_file_atomic(target, [](fs::ofstream &out) {
        out << "corrupted-partial";
        return false;
    });
    CHECK(!ok3);
    CHECK(!fs::exists(tmp));
    CHECK(read_bytes(target) == "version-2");
}

void test_read_pipeline_cache_file(const fs::path &dir) {
    using renderer::cache_io::CacheReadStatus;
    using renderer::cache_io::PipelineCacheData;

    PipelineCacheData out;

    // Missing file
    CHECK(renderer::cache_io::read_pipeline_cache_file(dir / "missing.dat", out) == CacheReadStatus::NotFound);

    // Valid round-trip
    const fs::path valid_path = dir / "valid.dat";
    const std::vector<uint64_t> expected_hashes = { 0x1122334455667788ULL, 0xAABBCCDDEEFF0011ULL };
    const std::string expected_blob = "VULKAN_CACHE_BLOB";
    write_raw_pipeline_file(valid_path, renderer::cache_io::pipeline_cache_magic, expected_hashes.size(), expected_hashes, expected_blob);
    CHECK(renderer::cache_io::read_pipeline_cache_file(valid_path, out) == CacheReadStatus::Ok);
    CHECK(out.hashes == expected_hashes);
    CHECK(std::string(out.blob.begin(), out.blob.end()) == expected_blob);

    // Empty file
    const fs::path empty_path = dir / "empty.dat";
    {
        fs::ofstream f(empty_path, std::ios::out | std::ios::binary | std::ios::trunc);
    }
    CHECK(renderer::cache_io::read_pipeline_cache_file(empty_path, out) == CacheReadStatus::Corrupted);

    // Truncated header
    const fs::path short_hdr = dir / "short_hdr.dat";
    {
        fs::ofstream f(short_hdr, std::ios::out | std::ios::binary | std::ios::trunc);
        const uint32_t magic = renderer::cache_io::pipeline_cache_magic;
        f.write(reinterpret_cast<const char *>(&magic), sizeof(magic));
    }
    CHECK(renderer::cache_io::read_pipeline_cache_file(short_hdr, out) == CacheReadStatus::Corrupted);

    // Bad magic
    const fs::path bad_magic = dir / "bad_magic.dat";
    write_raw_pipeline_file(bad_magic, 0x12345678u, expected_hashes.size(), expected_hashes, expected_blob);
    CHECK(renderer::cache_io::read_pipeline_cache_file(bad_magic, out) == CacheReadStatus::Corrupted);

    // Overflowing nb_hashes (SIZE_MAX and SIZE_MAX / sizeof(uint64_t) + 1)
    const fs::path overflow_max = dir / "overflow_max.dat";
    write_raw_pipeline_file(overflow_max, renderer::cache_io::pipeline_cache_magic, std::numeric_limits<size_t>::max(), {}, expected_blob);
    CHECK(renderer::cache_io::read_pipeline_cache_file(overflow_max, out) == CacheReadStatus::Corrupted);

    const fs::path overflow_div = dir / "overflow_div.dat";
    write_raw_pipeline_file(overflow_div, renderer::cache_io::pipeline_cache_magic, std::numeric_limits<size_t>::max() / sizeof(uint64_t) + 1, {}, expected_blob);
    CHECK(renderer::cache_io::read_pipeline_cache_file(overflow_div, out) == CacheReadStatus::Corrupted);

    // Truncated hash array (count says 10, only 2 hashes present)
    const fs::path trunc_hashes = dir / "trunc_hashes.dat";
    write_raw_pipeline_file(trunc_hashes, renderer::cache_io::pipeline_cache_magic, 10, expected_hashes, "");
    CHECK(renderer::cache_io::read_pipeline_cache_file(trunc_hashes, out) == CacheReadStatus::Corrupted);

    // Zero-byte Vulkan blob (truncated right after hashes)
    const fs::path zero_blob = dir / "zero_blob.dat";
    write_raw_pipeline_file(zero_blob, renderer::cache_io::pipeline_cache_magic, expected_hashes.size(), expected_hashes, "");
    CHECK(renderer::cache_io::read_pipeline_cache_file(zero_blob, out) == CacheReadStatus::Corrupted);
}

void test_load_pipeline_cache_from_disk(const fs::path &dir) {
    const std::vector<uint64_t> expected_hashes = { 1, 2, 3 };
    const std::string expected_blob = "GOOD_BLOB";

    // Valid load commits new cache and destroys old one
    {
        const fs::path p = dir / "good_load.dat";
        write_raw_pipeline_file(p, renderer::cache_io::pipeline_cache_magic, expected_hashes.size(), expected_hashes, expected_blob);
        int active_handle = 100;
        int destroyed_handle = 0;
        std::vector<uint64_t> hashes;
        std::string err;
        const bool ok = renderer::cache_io::load_pipeline_cache_from_disk(
            p,
            false,
            hashes,
            [&](const char *data, size_t size) {
                CHECK(size == expected_blob.size());
                CHECK(std::memcmp(data, expected_blob.data(), size) == 0);
                return 200;
            },
            [&](int next) {
                destroyed_handle = active_handle;
                active_handle = next;
            },
            err);
        CHECK(ok);
        CHECK(err.empty());
        CHECK(active_handle == 200);
        CHECK(destroyed_handle == 100);
        CHECK(hashes == expected_hashes);
        CHECK(fs::exists(p));
    }

    // Throwing create_fn (simulates vk::Device::createPipelineCache throwing vk::SystemError)
    // Writable mode: preserves old cache, clears hashes, deletes corrupt file
    {
        const fs::path p = dir / "throw_writable.dat";
        write_raw_pipeline_file(p, renderer::cache_io::pipeline_cache_magic, expected_hashes.size(), expected_hashes, "BAD_BLOB");
        int active_handle = 100;
        bool commit_called = false;
        std::vector<uint64_t> hashes = { 999 };
        std::string err;
        const bool ok = renderer::cache_io::load_pipeline_cache_from_disk(
            p,
            false,
            hashes,
            [&](const char *, size_t) -> int {
                throw std::runtime_error("vk::Device::createPipelineCache: ErrorInitializationFailed");
            },
            [&](int) {
                commit_called = true;
                active_handle = 0;
            },
            err);
        CHECK(!ok);
        CHECK(!commit_called);
        CHECK(active_handle == 100);
        CHECK(hashes.empty());
        CHECK(err.find("createPipelineCache") != std::string::npos);
        CHECK(!fs::exists(p));
    }

    // Throwing create_fn in read-only mode: keeps file on disk
    {
        const fs::path p = dir / "throw_readonly.dat";
        write_raw_pipeline_file(p, renderer::cache_io::pipeline_cache_magic, expected_hashes.size(), expected_hashes, "BAD_BLOB");
        std::vector<uint64_t> hashes;
        std::string err;
        const bool ok = renderer::cache_io::load_pipeline_cache_from_disk(
            p,
            true,
            hashes,
            [&](const char *, size_t) -> int {
                throw std::runtime_error("vk::SystemError");
            },
            [&](int) {},
            err);
        CHECK(!ok);
        CHECK(!err.empty());
        CHECK(fs::exists(p));
    }

    // Corrupt header/body: deleted in writable mode, kept in read-only mode
    {
        const fs::path p_rw = dir / "corrupt_rw.dat";
        const fs::path p_ro = dir / "corrupt_ro.dat";
        write_raw_pipeline_file(p_rw, 0xBAD00000u, 1, { 42 }, "X");
        write_raw_pipeline_file(p_ro, 0xBAD00000u, 1, { 42 }, "X");
        std::vector<uint64_t> hashes;
        std::string err;
        CHECK(!renderer::cache_io::load_pipeline_cache_from_disk(
            p_rw, false, hashes, [&](const char *, size_t) { return 1; }, [&](int) {}, err));
        CHECK(!err.empty());
        CHECK(!fs::exists(p_rw));

        err.clear();
        CHECK(!renderer::cache_io::load_pipeline_cache_from_disk(
            p_ro, true, hashes, [&](const char *, size_t) { return 1; }, [&](int) {}, err));
        CHECK(!err.empty());
        CHECK(fs::exists(p_ro));
    }
}

void test_validate_shader_hashes_body_size() {
    constexpr size_t hdr = sizeof(size_t) + 2 * sizeof(uint32_t);
    constexpr size_t pair = 64;

    CHECK(renderer::cache_io::validate_shader_hashes_body_size(hdr, hdr, 0, pair));
    CHECK(renderer::cache_io::validate_shader_hashes_body_size(hdr + 3 * pair, hdr, 3, pair));

    CHECK(!renderer::cache_io::validate_shader_hashes_body_size(hdr - 1, hdr, 0, pair));
    CHECK(!renderer::cache_io::validate_shader_hashes_body_size(hdr + 2 * pair, hdr, 3, pair));
    CHECK(!renderer::cache_io::validate_shader_hashes_body_size(hdr + 3 * pair + 1, hdr, 3, pair));
    CHECK(!renderer::cache_io::validate_shader_hashes_body_size(hdr + pair, hdr, std::numeric_limits<size_t>::max(), pair));
    CHECK(!renderer::cache_io::validate_shader_hashes_body_size(hdr + pair, hdr, std::numeric_limits<size_t>::max() / pair + 1, pair));
}

void test_crash_summary_formatting() {
    char frames[48]{};
    size_t len = 0;

    logging::append_crash_frame(frames, sizeof(frames), len, 0, "ss-delta.exe", 0x191c99c);
    CHECK(std::string(frames) == "#00 ss-delta.exe+0x191c99c");

    // Second frame does not fit in remaining 23 bytes: must not overflow or leave a partial frame
    logging::append_crash_frame(frames, sizeof(frames), len, 1, "ssd_aot_eboot.dll", 0x12a0a60);
    CHECK(std::string(frames) == "#00 ss-delta.exe+0x191c99c");

    char large_frames[256]{};
    size_t large_len = 0;
    logging::append_crash_frame(large_frames, sizeof(large_frames), large_len, 0, "VCRUNTIME140.dll", 0x55f2);
    logging::append_crash_frame(large_frames, sizeof(large_frames), large_len, 1, nullptr, 0x1234);

    char summary[256]{};
    logging::format_crash_summary(summary, sizeof(summary), "Unhandled C++ exception: bad cache", large_frames);
    CHECK(std::string(summary) == "Crash summary: Unhandled C++ exception: bad cache | #00 VCRUNTIME140.dll+0x55f2 #01 ?+0x1234");

    // Empty frames (e.g., stack overflow)
    logging::format_crash_summary(summary, sizeof(summary), "STACK_OVERFLOW", "");
    CHECK(std::string(summary) == "Crash summary: STACK_OVERFLOW");
}

} // namespace

int main() {
    TempDir dir;
    test_write_file_atomic(dir.path);
    test_read_pipeline_cache_file(dir.path);
    test_load_pipeline_cache_from_disk(dir.path);
    test_validate_shader_hashes_body_size();
    test_crash_summary_formatting();
    std::cout << "All crash_resilience tests passed." << std::endl;
    return 0;
}
