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

#include <util/fs.h>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace renderer::cache_io {

constexpr uint32_t pipeline_cache_magic = 0xBEEF4321;

struct PipelineCacheData {
    std::vector<uint64_t> hashes;
    std::vector<char> blob;
};

enum class CacheReadStatus {
    NotFound,
    Ok,
    Corrupted,
};

inline bool write_file_atomic(const fs::path &path, const std::function<bool(fs::ofstream &)> &writer) {
    boost::system::error_code ec;
    if (!path.parent_path().empty())
        fs::create_directories(path.parent_path(), ec);

    const fs::path tmp = fs::path(path).concat(".tmp");
    {
        fs::ofstream out(tmp, std::ios::out | std::ios::binary | std::ios::trunc);
        if (!out.is_open())
            return false;

        const bool ok = writer(out);
        if (!ok || !out.good()) {
            out.close();
            fs::remove(tmp, ec);
            return false;
        }
        out.close();
        if (!out.good()) {
            fs::remove(tmp, ec);
            return false;
        }
    }

    fs::rename(tmp, path, ec);
    if (ec) {
        fs::remove(tmp, ec);
        return false;
    }
    return true;
}

inline CacheReadStatus read_pipeline_cache_file(const fs::path &path, PipelineCacheData &out) {
    out.hashes.clear();
    out.blob.clear();

    fs::ifstream file(path, std::ios::in | std::ios::binary);
    if (!file.is_open())
        return CacheReadStatus::NotFound;

    file.seekg(0, fs::ifstream::end);
    const auto end_pos = file.tellg();
    if (end_pos < 0)
        return CacheReadStatus::Corrupted;

    const size_t file_size = static_cast<size_t>(end_pos);
    file.seekg(0, fs::ifstream::beg);

    constexpr size_t header_size = sizeof(uint32_t) + sizeof(size_t);
    if (file_size < header_size)
        return CacheReadStatus::Corrupted;

    uint32_t magic_number = 0;
    size_t nb_hashes = 0;
    file.read(reinterpret_cast<char *>(&magic_number), sizeof(magic_number));
    if (!file.good() || static_cast<size_t>(file.gcount()) != sizeof(magic_number))
        return CacheReadStatus::Corrupted;

    file.read(reinterpret_cast<char *>(&nb_hashes), sizeof(nb_hashes));
    if (!file.good() || static_cast<size_t>(file.gcount()) != sizeof(nb_hashes))
        return CacheReadStatus::Corrupted;

    if (magic_number != pipeline_cache_magic)
        return CacheReadStatus::Corrupted;

    const size_t remaining = file_size - header_size;
    if (nb_hashes > remaining / sizeof(uint64_t))
        return CacheReadStatus::Corrupted;

    const size_t hashes_bytes = nb_hashes * sizeof(uint64_t);
    const size_t blob_size = remaining - hashes_bytes;
    if (blob_size == 0)
        return CacheReadStatus::Corrupted;

    std::vector<uint64_t> hashes(nb_hashes);
    if (hashes_bytes > 0) {
        file.read(reinterpret_cast<char *>(hashes.data()), static_cast<std::streamsize>(hashes_bytes));
        if (!file.good() || static_cast<size_t>(file.gcount()) != hashes_bytes)
            return CacheReadStatus::Corrupted;
    }

    std::vector<char> blob(blob_size);
    file.read(blob.data(), static_cast<std::streamsize>(blob_size));
    if (!file.good() || static_cast<size_t>(file.gcount()) != blob_size)
        return CacheReadStatus::Corrupted;

    file.close();
    out.hashes = std::move(hashes);
    out.blob = std::move(blob);
    return CacheReadStatus::Ok;
}

template <typename CreateFn, typename DestroyFn>
inline bool load_pipeline_cache_from_disk(const fs::path &path, bool read_only, std::vector<uint64_t> &hashes_out, CreateFn &&create_fn, DestroyFn &&destroy_old_and_commit, std::string &error_out) {
    hashes_out.clear();
    error_out.clear();

    PipelineCacheData data;
    const CacheReadStatus status = read_pipeline_cache_file(path, data);
    if (status == CacheReadStatus::NotFound)
        return false;

    if (status == CacheReadStatus::Corrupted) {
        error_out = "Pipeline cache is corrupted";
        if (!read_only) {
            boost::system::error_code ec;
            fs::remove(path, ec);
        }
        return false;
    }

    try {
        auto new_cache = create_fn(data.blob.data(), data.blob.size());
        destroy_old_and_commit(new_cache);
    } catch (const std::exception &e) {
        error_out = e.what();
        if (!read_only) {
            boost::system::error_code ec;
            fs::remove(path, ec);
        }
        return false;
    }

    hashes_out = std::move(data.hashes);
    return true;
}

inline bool validate_shader_hashes_body_size(size_t file_size, size_t header_size, size_t count, size_t pair_size) {
    if (file_size < header_size || pair_size == 0)
        return false;
    const size_t remaining = file_size - header_size;
    if (count > remaining / pair_size)
        return false;
    return count * pair_size == remaining;
}

} // namespace renderer::cache_io
