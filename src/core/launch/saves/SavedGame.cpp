/*
 * This file is part of qZDL
 * Copyright (C) 2007-2010  Cody Harris
 * Copyright (C) 2018-2019  Lcferrum
 * Copyright (C) 2023-2026  spacebub
 *
 * qZDL is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <string>
#include <string_view>

#include "ttk/system/Json.h"

#include "core/launch/saves/Saves.h"
#include "external/miniz/miniz.h"

using namespace ttk;

namespace PortSaves {

namespace {

std::uint32_t bigEndian(const std::array<char, 4> &bytes) {
    std::uint32_t out = 0;

    for (const char each : bytes) {
        out = (out << 8U) | static_cast<unsigned char>(each);
    }

    return out;
}

// A ZDoom 2.8 or Zandronum save is a PNG that names its game in a text chunk.
std::string pngText(const std::filesystem::path &file, const std::string_view key) {
    static constexpr std::string_view SIGNATURE = "\x89PNG\r\n\x1a\n";
    static constexpr std::uint32_t TEXT_LIMIT = 1U << 16U;

    std::ifstream in(file, std::ios::binary);
    std::array<char, 8> head{};

    if (!in.read(head.data(), head.size()) || std::string_view(head.data(), head.size()) != SIGNATURE) {
        return {};
    }

    std::array<char, 4> length{};
    std::array<char, 4> type{};

    while (in.read(length.data(), length.size()) && in.read(type.data(), type.size())) {
        const std::uint32_t size = bigEndian(length);
        const std::string_view kind(type.data(), type.size());

        if (kind == "IEND") {
            break;
        }

        if (kind == "tEXt" && size < TEXT_LIMIT) {
            std::string data(size, '\0');

            if (!in.read(data.data(), size)) {
                break;
            }

            if (const size_t split = data.find('\0'); split != std::string::npos && data.substr(0, split) == key) {
                return data.substr(split + 1);
            }

            in.seekg(4, std::ios::cur);
        } else {
            in.seekg(static_cast<std::streamoff>(size) + 4, std::ios::cur);
        }
    }

    return {};
}

std::string jsonPath(const std::string &text, const std::initializer_list<const char *> keys) {
    const Json::Doc doc = Json::read_data(text);

    if (!doc.valid()) {
        return {};
    }

    const yyjson_val *at = doc.root();

    for (const char *key : keys) {
        at = Json::obj_get(at, key);
    }

    return at == nullptr ? std::string() : Json::as_string(at);
}

}

std::string zipEntry(const std::filesystem::path &archive, const char *name) {
    mz_zip_archive zip{};

    if (mz_zip_reader_init_file(&zip, archive.string().c_str(), 0) == 0) {
        return {};
    }

    size_t size = 0;
    void *data = mz_zip_reader_extract_file_to_heap(&zip, name, &size, 0);
    std::string out = data == nullptr ? std::string() : std::string(static_cast<const char *>(data), size);

    mz_free(data);
    mz_zip_reader_end(&zip);

    return out;
}

// The IWAD a save names as its game, the way the port reads it back.
std::string savedGame(const Dialect::Dialect dialect, const std::filesystem::path &save) {
    switch (dialect) {
        case Dialect::Dialect::gzdoom:
        case Dialect::Dialect::uzdoom:
            return jsonPath(zipEntry(save, "info.json"), {"Game WAD"});
        case Dialect::Dialect::zdoom:
        case Dialect::Dialect::zandronum:
            return pngText(save, "Game WAD");
        case Dialect::Dialect::helion:
            return jsonPath(zipEntry(save, "save.json"), {"Files", "IWad", "FileName"});
        default:
            return {};
    }
}

}
