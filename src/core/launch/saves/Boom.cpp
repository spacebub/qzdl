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

#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <system_error>

#include "ttk/system/Env.h"
#include "ttk/system/Text.h"

#include "core/launch/saves/Saves.h"
#include "core/util/FileCache.h"

using namespace ttk;

namespace PortSaves {

// The value of a key in a Boom style cfg, where each line is a name and a value. Quotes are dropped.
std::string cfgValue(const std::filesystem::path &cfg, const std::string_view key) {
    // One cache for each key asked, so a whole cfg is never kept.
    static std::map<std::string, FileCache<std::string, std::filesystem::path>, std::less<>> byKey;

    return byKey.try_emplace(std::string(key)).first->second.get(cfg, [&cfg, key] {
        std::ifstream in(cfg);

        for (std::string line; std::getline(in, line);) {
            const std::string trimmed = Text::trim(line);
            const size_t gap = trimmed.find_first_of(" \t");

            if (gap == std::string::npos || !Text::iequals(std::string_view(trimmed).substr(0, gap), key)) {
                continue;
            }

            std::string value = Text::trim(trimmed.substr(gap));

            return value.size() >= 2 && value.front() == '"' && value.back() == '"' ? value.substr(1, value.size() - 2)
                                                                                    : value;
        }

        return std::string();
    });
}

std::filesystem::path boomPrefs(const Port::Known &known, const std::filesystem::path &file) {
#ifdef _WIN32
    (void)known;

    return file.parent_path();
#else
    return dataHome(file) / known.dataName;
#endif
}

// PrBoom+ and DSDA-Doom keep to a dot folder in the home while one is there. With homeDotFolder they make it.
std::filesystem::path
dotFolderOrPrefs(const Dialect::Traits &traits, const Port::Known &known, const std::filesystem::path &file) {
#ifdef _WIN32
    (void)traits;
#else
    std::filesystem::path dot = homeOf(file) / ("." + std::string(known.dataName));

    if (std::error_code code; traits.has(Dialect::Feature::homeDotFolder) || std::filesystem::is_directory(dot, code)) {
        return dot;
    }
#endif

    return boomPrefs(known, file);
}

std::filesystem::path
prboomFolder(const Dialect::Traits &traits, const Port::Known &known, const std::filesystem::path &file) {
    const std::string moved = Env::get("DOOMSAVEDIR");

    return moved.empty() ? dotFolderOrPrefs(traits, known, file) : std::filesystem::path(moved);
}

}
