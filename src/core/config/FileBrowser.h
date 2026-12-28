/*
 * This file is part of qZDL
 * Copyright (C) 2026  spacebub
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
#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <stop_token>
#include <string>
#include <string_view>
#include <vector>

#include "core/config/Profile.h"
#include "core/launch/Addons.h"

namespace FileBrowser {

struct Entry {
    std::string path;

    // The hash of the key, made with the entry, so the picks are matched without making the key.
    std::size_t hash = 0;

    // How many folders down from the folder listed.
    std::uint32_t depth = 0;
    Addons::Type type{Addons::Type::none};
    bool folder = false;

    [[nodiscard]] std::string_view name() const { return std::string_view(path).substr(path.rfind('/') + 1); }

    [[nodiscard]] std::string key() const { return fileKey(path); }
};

using Wanted = std::function<bool(std::string_view name)>;

// The most rows one folder lists, so a folder of a million add-ons cannot flood the band.
inline constexpr std::size_t LIST_CAP = 20000;

// What `folder` holds: the folders, then the files `wanted` takes, each in natural order by name. Hidden folders and
// links to folders are left out. Stops after `cap` rows. A folder that cannot be read lists nothing.
[[nodiscard]] std::vector<Entry>
list(const std::filesystem::path &folder, const Wanted &wanted, std::size_t cap = LIST_CAP);

// A search stops after this many matches or this long, whichever comes first.
inline constexpr std::size_t SEARCH_MATCHES = 2000;
inline constexpr std::chrono::seconds SEARCH_TIME{10};

// Finds the files below `folder` that `wanted` takes and whose name holds `needle` in any case, level by level, the
// folders in `first` before the rest. Leaves out /proc and /sys and ends once `stop` is asked. Now and then `found` gets
// every match so far with the folders above it, in display order. True when a limit cut the search short.
bool search(const std::filesystem::path &folder,
            std::string_view needle,
            const Wanted &wanted,
            const std::vector<std::string> &first,
            const std::stop_token &stop,
            const std::function<void(std::vector<Entry> found)> &found,
            std::size_t matches = SEARCH_MATCHES);

// `rows` holds the fileKey of each picked row. Makes `picks` the files of the list among the rows. Kept picks stay in place
// and the other rows go. New picks follow the last pick in load order and join its group, so a swap lands where the
// old pick was. With no pick they go to the top ungrouped. True on a change.
bool pick(std::vector<FileEntry> &files, const std::vector<std::string> &rows, const std::vector<std::string> &picks);

}
