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
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "ttk/system/Env.h"
#include "ttk/system/Text.h"

#include "core/launch/Addons.h"
#include "core/launch/PortSaves.h"
#include "core/launch/Storage.h"
#include "core/launch/saves/Saves.h"
#include "core/util/FileCache.h"
#include "external/miniz/miniz.h"

using namespace ttk;

namespace PortSaves {

namespace {

// The folder name DSDA-Doom makes from a .wad file: lowercase, without the extension.
std::string dsdaStem(const std::string_view file) {
    const std::string name = Text::lower(std::filesystem::path(file).filename().string());

    return name.size() > 4 && name.ends_with(".wad") ? name.substr(0, name.size() - 4) : std::string();
}

// DSDA-Doom unpacks a zip flat, and loads the .wad files in it sorted by name. Valid until the next call.
const std::vector<std::string> &zippedWads(const std::string &archive) {
    static FileCache<std::vector<std::string>> seen;

    return seen.get(archive, [&archive] {
        mz_zip_archive zip{};
        std::vector<std::string> names;

        if (mz_zip_reader_init_file(&zip, archive.c_str(), 0) == 0) {
            return names;
        }

        for (mz_uint at = 0; at < mz_zip_reader_get_num_files(&zip); at++) {
            std::array<char, 512> named{};

            mz_zip_reader_get_filename(&zip, at, named.data(), static_cast<mz_uint>(named.size()));

            if (std::string file = Text::lower(std::filesystem::path(named.data()).filename().string());
                file.ends_with(".wad")) {
                names.push_back(std::move(file));
            }
        }

        mz_zip_reader_end(&zip);
        std::ranges::sort(names);

        return names;
    });
}

// The folders DSDA-Doom nests under its data root: the game, then add-on WADs in load order, eight at most or seven
// with dataRootTakesSlot. It stops on a PK3, so only .wad files and the .wad files in a .zip count.
std::filesystem::path dsdaDataFolder(const Config &config, const Dialect::Traits &traits) {
    const size_t addOns = traits.has(Dialect::Feature::dataRootTakesSlot) ? 7 : 8;

    std::filesystem::path out = dsdaStem(config.activeIwadFile());
    size_t added = 0;

    const auto add = [&out, &added, addOns](const std::string &stem) {
        if (!stem.empty() && added < addOns) {
            out /= stem;
            added++;
        }
    };

    for (const FileEntry &entry : config.activeProfile().files) {
        if (!Dialect::loads(traits, entry)) {
            continue;
        }

        const Addons::Type type = Addons::typeOf(entry.file, entry.folder);

        if (type == Addons::Type::zip) {
            for (const std::string &inner : zippedWads(entry.file)) {
                add(dsdaStem(inner));
            }
        } else if (type == Addons::Type::wad) {
            add(dsdaStem(entry.file));
        }
    }

    return out;
}

}

bool organizesSaves(const std::filesystem::path &cfg) {
    return cfgValue(cfg, "dsda_organized_saves") != "0";
}

std::filesystem::path dsdaFolder(const Config &config,
                                 const Dialect::Traits &traits,
                                 const Port::Known &known,
                                 const std::filesystem::path &file) {
    const std::filesystem::path base = dotFolderOrPrefs(traits, known, file);

    // The port reads the config the launch hands it in place of its own. The launch first adopts an older one.
    const bool own = traits.has(Dialect::Feature::configFile) && !Storage::configFile(config).empty();
    const std::filesystem::path handed =
            own ? Storage::writtenPortConfig(config, config.activeProfile()) : std::filesystem::path();
    const std::filesystem::path cfg = handed.empty() ? base / (std::string(known.dataName) + ".cfg") : handed;

    if (!organizesSaves(cfg)) {
        const std::string moved = Env::get("DOOMSAVEDIR");

        return moved.empty() ? base : std::filesystem::path(moved);
    }

    if (config.activeIwadFile().empty()) {
        return {};
    }

    const std::string moved = Env::get("DOOMDATADIR");

    // Named for the port, such as dsda_doom_data.
    std::string data = std::string(known.dataName) + "_data";
    std::ranges::replace(data, '-', '_');

    return (moved.empty() ? base : std::filesystem::path(moved)) / data / dsdaDataFolder(config, traits);
}

}
