#include "djonmarvel.h"
#include "../../game-frontend/packaged_mods.h"

#include <SDL3/SDL.h>
#include <miniz.h>
#include <util/hash.h>
#include <util/log.h>
#include <util/string_utils.h>
#include <yaml-cpp/yaml.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <span>

namespace {
constexpr char title[] = "PCSF00532";
constexpr char retail[] = "rePatch/PCSF00532/resource/data/pack/mount/retail/";
constexpr char manifest[] = R"({"ss-delta-mod":1,"id":"djonmarvel-ru","name":"DjonMarvel Russian translation","version":"2024-05","titles":["PCSF00532"],"archive":"resource/data/pack/mount/retail/archive_patch3","language":"russian","language_label":"Русский","base_language":"english"})";

struct Member {
    bool patch;
    uint32_t offset, size, compressed;
    const char *path, *digest;
};
constexpr Member members[] = {
#include "djonmarvel_members.inc"
};

struct Part {
    const char *name;
    uint32_t size, crc;
};
constexpr Part archives[] = {
    { "archive.pk", 1674164315, 0xecc0c1cc },
    { "archive_patch3.pk", 72061603, 0x298f0e86 },
    { "archive.pkh", 813140, 0x7bdd41e5 },
    { "archive_patch3.pkh", 48420, 0x94e7af4d },
    { "archive.pfs", 1283915, 0xe47592d4 },
    { "archive_patch3.pfs", 81993, 0x70e91169 },
};

struct Zip {
    mz_zip_archive reader{};
    FILE *file;
    explicit Zip(const fs::path &path)
        : file(FOPEN(path.c_str(), "rb")) {}
    ~Zip() {
        if (reader.m_pState)
            mz_zip_reader_end(&reader);
        if (file)
            fclose(file);
    }
};

struct Scratch {
    fs::path dir;
    ~Scratch() {
        boost::system::error_code ec;
        fs::remove_all(dir, ec);
    }
};

bool eu_130(const fs::path &app) {
    fs::ifstream in(app / "eboot.bin", std::ios::binary | std::ios::ate);
    if (!in || in.tellg() <= 0 || in.tellg() > 32 * 1024 * 1024)
        return false;
    std::vector<char> data(static_cast<size_t>(in.tellg()));
    in.seekg(0);
    if (!in.read(data.data(), data.size()))
        return false;
    const auto hash = hex_string(sha256(data.data(), data.size()));
    return hash == "a1055b12371c4fa7cb2f153d19729ccfae577de582d0cf9e731be83805d27197"
        || hash == "1730d04bf05e36d04875a8a6d3a24dcfe00ffda54dd362cc91578f42c4248a28";
}

bool save_member(const fs::path &dir, const Member &m, std::string data) {
    const auto digest = hex_string(sha256(data.data(), data.size()));
    const bool item_names = std::string_view(m.path) == "resource/boot/ue/item_param_text_ue.msgt";
    if (digest == m.digest && item_names) {
        // The raw release and the earliest converter leave the restored offering named "test".
        constexpr std::u16string_view from = u"\r\n601800\ttest\t", to = u"\r\n601800\tСоколиное перо духов\t";
        const auto pos = data.find(reinterpret_cast<const char *>(from.data()), 0, from.size() * 2);
        if (pos == std::string::npos)
            return false;
        data.replace(pos, from.size() * 2, reinterpret_cast<const char *>(to.data()), to.size() * 2);
    } else if (digest != m.digest && !(item_names && digest == "274afce78f26ce5e8fd96ce2ccebe8ffbd90ffc003047ed59d9e71ae4430ff0e"))
        return false;

    const fs::path dest = dir / "files" / m.path;
    fs::create_directories(dest.parent_path());
    fs::ofstream out(dest, std::ios::binary);
    out.write(data.data(), data.size());
    out.close();
    return !!out;
}

// Entries are sorted in source order. miniz streams either stored or deflated ZIPs;
// keep only the current LSPK member, including when a ZIP chunk ends inside it.
struct ArchiveStream {
    const fs::path &dir;
    std::span<const Member> pending;
    std::string raw;
};
size_t consume(void *opaque, mz_uint64 offset, const void *buf, size_t count) {
    auto &s = *static_cast<ArchiveStream *>(opaque);
    while (!s.pending.empty()) {
        const auto &m = s.pending.front();
        const size_t stored = m.compressed ? m.compressed : m.size;
        const auto first = m.offset + s.raw.size();
        if (first >= offset + count)
            break;
        if (first < offset)
            return 0;
        const size_t src = static_cast<size_t>(first - offset);
        s.raw.append(static_cast<const char *>(buf) + src, std::min(stored - s.raw.size(), count - src));
        if (s.raw.size() < stored)
            break;
        if (m.compressed) {
            std::string decoded(m.size, '\0');
            mz_ulong length = m.size;
            if (mz_uncompress(reinterpret_cast<unsigned char *>(decoded.data()), &length,
                    reinterpret_cast<const unsigned char *>(s.raw.data()), m.compressed)
                    != MZ_OK
                || length != m.size)
                return 0;
            s.raw.swap(decoded);
        }
        if (!save_member(s.dir, m, std::move(s.raw)))
            return 0;
        s.raw.clear();
        s.pending = s.pending.subspan(1);
    }
    return count;
}

bool converted_manifest(mz_zip_archive &zip, const mz_zip_archive_file_stat &stat) {
    if (stat.m_uncomp_size > 16384)
        return false;
    std::string text(static_cast<size_t>(stat.m_uncomp_size), '\0');
    if (!mz_zip_reader_extract_to_mem(&zip, stat.m_file_index, text.data(), text.size(), 0))
        return false;
    try {
        return YAML::Load(text)["id"].as<std::string>("") == "djonmarvel-ru";
    } catch (const YAML::Exception &) {
        return false;
    }
}

bool unpack_converted(mz_zip_archive &zip, const std::string &prefix, const fs::path &dir) {
    for (const Member &m : members) {
        const auto name = prefix + "files/" + m.path;
        const int index = mz_zip_reader_locate_file(&zip, name.c_str(), nullptr, MZ_ZIP_FLAG_CASE_SENSITIVE);
        mz_zip_archive_file_stat stat;
        if (index < 0 || !mz_zip_reader_file_stat(&zip, index, &stat) || stat.m_uncomp_size > m.size + 128ull)
            return false;
        std::string data(static_cast<size_t>(stat.m_uncomp_size), '\0');
        if (!mz_zip_reader_extract_to_mem(&zip, index, data.data(), data.size(), 0) || !save_member(dir, m, std::move(data)))
            return false;
    }
    return true;
}

struct ImportText {
    std::string_view language;

    const char *operator()(const char *english, const char *russian, const char *japanese) const {
        if (language == "ja")
            return japanese;
        if (language == "ru")
            return russian;
        return english;
    }
};

bool confirm_install(ImportText tr) {
    const SDL_MessageBoxButtonData buttons[] = {
        { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, tr("Cancel", "Отмена", "キャンセル") },
        { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, tr("Install and select Russian", "Установить и выбрать русский язык", "インストールしてロシア語に切り替える") }
    };
    SDL_MessageBoxData dialog{ SDL_MESSAGEBOX_INFORMATION, nullptr, "Soul Sacrifice Delta",
        tr("Install the DjonMarvel Russian translation for Soul Sacrifice Delta (EU)?", "Установить русский перевод DjonMarvel для европейской версии Soul Sacrifice Delta?", "欧州版『ソウル・サクリファイス デルタ』にDjonMarvelのロシア語訳をインストールしますか？"), 2, buttons, nullptr };
    int button = -1;
    return SDL_ShowMessageBox(&dialog, &button) && button == 1;
}
} // namespace

std::optional<std::string> install_djonmarvel(game_frontend::Context &ctx, const fs::path &path, bool confirm, std::map<std::string, std::string> &selected_languages) {
    if (string_utils::tolower(fs_utils::path_to_utf8(path.extension())) != ".zip")
        return std::nullopt;
    Zip z(path);
    auto &zip = z.reader;
    if (!z.file || !mz_zip_reader_init_cfile(&zip, z.file, 0, 0))
        return std::nullopt;
    std::optional<std::string> converted;
    std::array<int, std::size(archives)> indices;
    indices.fill(-1);
    bool raw = false, duplicate = false;
    for (mz_uint i = 0; i < mz_zip_reader_get_num_files(&zip); ++i) {
        mz_zip_archive_file_stat stat;
        if (!mz_zip_reader_file_stat(&zip, i, &stat))
            continue;
        const std::string name = stat.m_filename;
        if ((name == "ss-delta-mod.json" || name.ends_with("/ss-delta-mod.json")) && converted_manifest(zip, stat))
            converted = name.substr(0, name.size() - strlen("ss-delta-mod.json"));
        for (size_t j = 0; j < indices.size(); ++j) {
            const auto &p = archives[j];
            if (name != std::string(retail) + p.name || stat.m_uncomp_size != p.size || stat.m_crc32 != p.crc)
                continue;
            duplicate |= indices[j] >= 0;
            indices[j] = static_cast<int>(i);
            // The name trees alone are identical to the stock game and other rePatch mods.
            if (j < 4)
                raw = true;
        }
    }
    if (!raw && !converted)
        return std::nullopt;
    const ImportText tr{ ctx.setup_language };
    const auto &fs_root = ctx.settings->vita_fs;
    if (!eu_130(fs_root / "ux0/app" / title))
        return tr("This Russian translation requires the European game (PCSF00532), update 1.30.", "Для русского перевода нужна европейская версия игры (PCSF00532) с обновлением 1.30.", "このロシア語訳には欧州版（PCSF00532）のバージョン1.30が必要です。");
    if (raw && (duplicate || converted || std::find(indices.begin(), indices.end(), -1) != indices.end()))
        return tr("The DjonMarvel rePatch ZIP is incomplete or differs from the May 2024 EU release.", "Архив rePatch неполон или отличается от европейского выпуска перевода DjonMarvel за май 2024 года.", "rePatchのZIPに不足があるか、内容が2024年5月公開の欧州版ロシア語訳と一致しません。");
    if (confirm && !confirm_install(tr))
        return tr("Russian translation installation cancelled.", "Установка русского перевода отменена.", "ロシア語訳のインストールをキャンセルしました。");

    try {
        Scratch work{ ctx.data_dir / fs::unique_path("djonmarvel-%%%%-%%%%-%%%%") };
        fs::create_directories(work.dir);
        if (converted) {
            if (!unpack_converted(zip, *converted, work.dir))
                return tr("The converted Russian pack is incomplete or contains unsupported files.", "В преобразованном пакете перевода отсутствуют нужные файлы или найдены неподдерживаемые файлы.", "変換済みのロシア語パックに必要なファイルが足りないか、非対応のファイルが含まれています。");
        } else {
            const Member *split = std::find_if(std::begin(members), std::end(members), [](const Member &m) { return m.patch; });
            for (int i = 0; i < 2; ++i) {
                ArchiveStream stream{ work.dir, { i ? split : std::begin(members), i ? std::end(members) : split }, {} };
                if (!mz_zip_reader_extract_to_callback(&zip, indices[i], consume, &stream, 0) || !stream.pending.empty())
                    return tr("Could not read the verified Russian assets from the rePatch ZIP.", "Не удалось прочитать и проверить файлы перевода в архиве rePatch.", "rePatchのZIPからロシア語訳のファイルを正常に読み込めませんでした。");
            }
        }
        fs::ofstream meta(work.dir / "ss-delta-mod.json", std::ios::binary);
        meta << manifest;
        meta.close();
        if (!meta || !game_frontend::install_packaged_mod(fs_root, work.dir, { title }).value_or(false))
            return tr("Could not install the Russian translation. Check free space and remove any other Russian language pack.", "Не удалось установить перевод. Проверьте свободное место и удалите другие пакеты русского языка.", "ロシア語訳をインストールできませんでした。空き容量を確認し、ほかのロシア語パックがあれば削除してください。");
    } catch (const std::exception &e) {
        return e.what();
    }
    const auto ini = game_frontend::settings_file(ctx.exe_dir, "ss-delta", ctx.player);
    std::string error;
    if (!game_frontend::save_setting(ini, "paths", "preferred_title", title, error)
        || !game_frontend::save_setting(ini, "game", "repatch", "true", error)
        || !game_frontend::save_setting(ini, "game", "language", "russian", error))
        return tr("Russian translation installed, but could not save its settings: ", "Перевод установлен, но не удалось сохранить настройки: ", "ロシア語訳をインストールしましたが、設定を保存できませんでした：") + error;
    selected_languages[title] = "russian";
    LOG_INFO("DjonMarvel Russian translation installed and selected for EU 1.30 ({} assets)", std::size(members));
    return std::string{};
}
