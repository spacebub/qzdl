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

#include <algorithm>
#include <array>
#include <filesystem>
#include <map>
#include <span>
#include <spanstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "ttk/system/Text.h"

#include "core/launch/Addons.h"
#include "core/launch/saves/Lumps.h"
#include "core/launch/saves/Saves.h"
#include "core/util/FileCache.h"
#include "core/wad/MapFile.h"
#include "external/miniz/miniz.h"

using namespace ttk;

namespace PortSaves {

namespace {

bool holdsDsg(const std::filesystem::path &folder) {
    static FileCache<bool, std::filesystem::path> seen;

    return seen.get(folder, [&folder] {
        std::error_code code;

        for (std::filesystem::directory_iterator walk(folder, code), end; walk != end && !code; walk.increment(code)) {
            if (Text::iends_with(walk->path().filename().string(), ".dsg")) {
                return true;
            }
        }

        return false;
    });
}

bool mapFor(const std::string_view name, const bool commercial) {
    const auto digit = [&name](const size_t at, const char low, const char high) {
        return name[at] >= low && name[at] <= high;
    };

    if (commercial) {
        return name.size() == 5 && name.starts_with("MAP") && digit(3, '0', '3') && digit(4, '0', '9')
               && name != "MAP00" && (name[3] != '3' || name[4] <= '4');
    }

    return name.size() == 4 && name[0] == 'E' && digit(1, '1', '4') && name[2] == 'M' && digit(3, '1', '9');
}

struct Loaded {
    std::string name;
    std::vector<std::string> lumps;
};

// The .wad files Woof loads from the add-ons, in order. A zip or pk3 adds each .wad at its root.
std::vector<Loaded> loadedWads(const Config &config) {
    const Dialect::Traits traits = Dialect::of(config);
    std::vector<Loaded> out;

    for (const FileEntry &entry : config.activeProfile().files) {
        if (!Dialect::loads(traits, entry)) {
            continue;
        }

        const Addons::Type type = Addons::typeOf(entry.file, entry.folder);

        if (type == Addons::Type::wad) {
            const MapFile::Maps &maps = MapFile::maps(entry.file);

            out.push_back({.name = std::filesystem::path(entry.file).filename().string(), .lumps = maps.names});

            continue;
        }

        if (!Addons::has(Addons::Type::zip | Addons::Type::pk3, type)) {
            continue;
        }

        mz_zip_archive zip{};

        if (mz_zip_reader_init_file(&zip, entry.file.c_str(), 0) == 0) {
            continue;
        }

        for (mz_uint at = 0; at < mz_zip_reader_get_num_files(&zip); at++) {
            std::array<char, 512> named{};

            mz_zip_reader_get_filename(&zip, at, named.data(), static_cast<mz_uint>(named.size()));

            const std::string_view inner(named.data());

            if (inner.contains('/') || !Text::iends_with(inner, ".wad")) {
                continue;
            }

            size_t size = 0;
            void *data = mz_zip_reader_extract_to_heap(&zip, at, &size, 0);

            if (data != nullptr) {
                std::ispanstream bytes(std::span(static_cast<char *>(data), size));
                Loaded wad{.name = std::string(inner), .lumps = {}};

                eachLump(bytes, [&wad](const std::string_view name) { wad.lumps.push_back(Text::upper(name)); });
                out.push_back(std::move(wad));
            }

            mz_free(data);
        }

        mz_zip_reader_end(&zip);
    }

    return out;
}

// Woof files saves under the first .wad that holds a map that wins, which a later file can take
// over. Without one it uses the game.
std::string mapWad(const Config &config) {
    const std::string iwad = config.activeIwadFile();
    const bool commercial = !iwad.empty() && MapFile::maps(iwad).mapxx;
    const std::vector<Loaded> wads = loadedWads(config);
    std::map<std::string, size_t> winner;

    for (size_t at = 0; at < wads.size(); at++) {
        for (const std::string &lump : wads[at].lumps) {
            if (mapFor(lump, commercial)) {
                winner[lump] = at;
            }
        }
    }

    for (size_t at = 0; at < wads.size(); at++) {
        if (std::ranges::any_of(winner, [at](const auto &each) { return each.second == at; })) {
            return wads[at].name;
        }
    }

    return std::filesystem::path(iwad).filename().string();
}

}

std::filesystem::path woofFolder(const Config &config,
                                 const Dialect::Traits &traits,
                                 const Port::Known &known,
                                 const std::filesystem::path &file) {
    const std::filesystem::path prefs = boomPrefs(known, file);
    const std::filesystem::path cfg = prefs / (std::string(known.dataName) + ".cfg");
    std::filesystem::path base = prefs;
    std::filesystem::path sorted = prefs / "savegames";

    if (traits.has(Dialect::Feature::savegameDir)) {
        if (const std::string moved = cfgValue(cfg, "savegame_dir"); !moved.empty()) {
            base = moved;
            sorted = moved;
        }
    }

    const std::string organize = cfgValue(cfg, "organize_savefiles");
    const bool flat = organize == "0" || (organize != "1" && holdsDsg(base));

    if (flat) {
        return base;
    }

    const std::string wad = mapWad(config);

    return wad.empty() ? std::filesystem::path() : sorted / wad;
}

}
