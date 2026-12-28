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
#include <cctype>
#include <cstddef>
#include <filesystem>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "ttk/system/Text.h"

#include "core/launch/Launcher.h"
#include "core/launch/Storage.h"
#include "core/launch/arguments/Line.h"
#include "core/wad/HexenMapInfo.h"
#include "core/wad/MapFile.h"
#include "core/wad/Skills.h"

using namespace ttk;

namespace Arguments {

using Dialect::Feature;

namespace {

bool digit(const char letter) {
    return letter >= '0' && letter <= '9';
}

bool letterIs(const char letter, const char wanted) {
    return std::tolower(static_cast<unsigned char>(letter)) == wanted;
}

bool warpsByWarpTrans(const Dialect::Traits &traits) {
    return traits.warpNumber == Dialect::WarpNumber::warpTrans;
}

// What a picked map asks of the files, read before any argument is written.
struct Warp {
    // Kept on the command line.
    bool offered{false};
    // An iwad is named, so the map can go as -warp numbers.
    bool numbers{false};
    bool mapxx{false};

    // For a port whose -warp takes the warptrans number of the map.
    int warpTrans{0};
};

std::vector<std::string> warpArguments(const Warp &warp, const std::string &map, const Dialect::Traits &traits) {
    if (!warp.numbers) {
        return {};
    }

    if (warpsByWarpTrans(traits)) {
        return {std::to_string(warp.warpTrans)};
    }

    if (warp.mapxx) {
        // MAPxx
        if (map.size() == 5 && letterIs(map[0], 'm') && letterIs(map[1], 'a') && letterIs(map[2], 'p') && digit(map[3])
            && digit(map[4])) {
            return {map.substr(3, 2)};
        }

        return {};
    }

    // ExMy, and ExMyy for the ports that take it
    if ((map.size() == 4 || (map.size() == 5 && traits.has(Feature::longWarp))) && letterIs(map[0], 'e')
        && digit(map[1]) && letterIs(map[2], 'm') && map[3] >= '1' && map[3] <= '9'
        && (map.size() == 4 || digit(map[4]))) {
        return {map.substr(1, 1), map.substr(3)};
    }

    return {};
}

bool typesFiles(const std::vector<std::string> &arguments) {
    return std::ranges::any_of(arguments, [](const std::string &argument) {
        return Text::iequals(argument, "-file") || Text::iequals(argument, "-merge");
    });
}

// The file in the first folder that holds it, or the name as typed.
std::string foundIn(const std::string &file, const std::span<const std::filesystem::path> folders) {
    for (const std::filesystem::path &folder : folders) {
        if (std::string found = beside(file, folder); found != file) {
            return found;
        }
    }

    return file;
}

// The first -merge group and the first -file group, as M_CheckParmWithArgs finds them. A group runs to the next word
// that starts with a dash.
struct FileGroups {
    std::vector<std::string> merged;
    std::vector<std::string> filed;
    bool mergeSeen{false};
    bool fileSeen{false};

    void read(const std::vector<std::string> &words, const std::span<const std::filesystem::path> folders) {
        for (size_t at = 0; at < words.size(); ++at) {
            const bool merge = Text::iequals(words[at], "-merge");

            if (!merge && !Text::iequals(words[at], "-file")) {
                continue;
            }

            bool &seen = merge ? mergeSeen : fileSeen;

            // A switch that ends the line is not found.
            if (seen || at + 1 == words.size()) {
                continue;
            }

            seen = true;

            while (at + 1 < words.size() && !words[at + 1].starts_with('-')) {
                (merge ? merged : filed).push_back(foundIn(words[++at], folders));
            }
        }
    }
};

// The files Hexen loads in order, as W_ParseCommandLine reads the line: the IWAD, the merged files, then the -file
// group. Autoload folders are not read. A bare typed word that would run on from the group of the add-ons is not
// counted.
std::vector<std::string> hexenLoads(const Launch &launch) {
    std::vector<std::string> own;
    std::vector<std::string> typed = launch.always;
    FileGroups groups;

    if (!launch.files.pwads.empty() && Dialect::add(own, launch.traits, Feature::pwads)) {
        append(own, launch.files.pwads);
    }

    append(typed, launch.extra);
    groups.read(own, launch.typedFolders);
    groups.read(typed, launch.typedFolders);

    std::vector<std::string> files;

    if (!launch.iwad.empty()) {
        files.push_back(launch.iwad);
    }

    append(files, std::move(groups.merged));
    append(files, std::move(groups.filed));

    return files;
}

// A map whose add-on is now off or gone stops most ports at startup. The choice is
// trusted unless every file that could hold maps was read and none of them does.
// A port that warps by warptrans goes only to a map the files list.
Warp warpOf(const std::string &map, const Launch &launch) {
    if (map.empty()) {
        return {};
    }

    if (warpsByWarpTrans(launch.traits)) {
        const auto number = static_cast<size_t>(HexenMapInfo::mapNumber(map));

        if (number == 0) {
            return {};
        }

        const HexenMapInfo::Warps warps = HexenMapInfo::warps(hexenLoads(launch));

        if (!warps.reached.test(number)) {
            return {};
        }

        return Warp{.offered = true, .numbers = true, .mapxx = false, .warpTrans = warps.warpTrans.at(number)};
    }

    if (launch.iwad.empty()) {
        return Warp{.offered = true, .numbers = false, .mapxx = false, .warpTrans = 0};
    }

    // An unread file may hold the map, which settles the answer without reading the rest.
    const auto lists = [&map](const MapFile::Maps &maps) {
        return !maps.opened
               || std::ranges::any_of(maps.names, [&map](const std::string &name) { return Text::iequals(name, map); });
    };

    // Taken before the add-ons are read, which may drop the iwad from the cache.
    const MapFile::Maps &game = MapFile::maps(launch.iwad);
    const bool mapxx = game.mapxx;
    const bool listed = lists(game);

    const auto pwadLists = [&lists](const std::string &file) { return lists(MapFile::maps(file)); };
    const bool offered = listed || std::ranges::any_of(launch.files.pwads, pwadLists) || typesFiles(launch.always)
                         || typesFiles(launch.extra);

    return Warp{.offered = offered, .numbers = true, .mapxx = mapxx, .warpTrans = 0};
}

}

std::vector<std::string> mapArguments(const std::string &map, const Launch &launch) {
    const Dialect::Traits &traits = launch.traits;
    const Warp warp = warpOf(map, launch);
    std::vector<std::string> words;

    if (!warp.offered) {
        return words;
    }

    if (std::vector<std::string> numbers = warpArguments(warp, map, traits);
        !numbers.empty() && Dialect::add(words, traits, Feature::warp)) {
        append(words, std::move(numbers));
    } else {
        Dialect::add(words, traits, Feature::map, map);
    }

    return words;
}

bool takesMap(const Dialect::Traits &traits) {
    return traits.has(Feature::warp) || traits.has(Feature::map);
}

std::vector<std::string> maps(const Config &config) {
    std::vector<std::string> names;
    const Profile &profile = config.activeProfile();
    const Dialect::Traits traits = Dialect::of(config);

    if (warpsByWarpTrans(traits)) {
        const HexenMapInfo::Warps warps =
                HexenMapInfo::warps(hexenLoads(launchOf(config, Launcher::portPath(config).directory)));

        for (int map = 1; map <= HexenMapInfo::LAST_WARPED; ++map) {
            if (warps.reached.test(static_cast<size_t>(map))) {
                names.push_back(HexenMapInfo::lumpOf(map));
            }
        }

        return names;
    }

    if (const std::string iwad = config.activeIwadFile(); !iwad.empty()) {
        append(names, MapFile::maps(iwad).names);
    }

    for (const FileEntry &entry : profile.files) {
        if (Dialect::loads(traits, entry)) {
            append(names, MapFile::maps(entry.file).names);
        }
    }

    std::ranges::sort(names, Text::natural_less);
    names.erase(std::ranges::unique(names).begin(), names.end());

    return names;
}

std::vector<std::string> skills(const Config &config) {
    const Dialect::Traits traits = Dialect::of(config);
    const std::string iwad = config.activeIwadFile();
    const MapFile::Maps *game = iwad.empty() ? nullptr : &MapFile::maps(iwad);
    std::vector<Skills::Edit> list = Skills::ofGame(game == nullptr ? Skills::Game::unknown : game->game);

    if (!traits.has(Feature::mapinfoSkills)) {
        return Skills::shown(list);
    }

    // Before the next maps() call, which ends the answer for the game.
    if (game != nullptr) {
        Skills::apply(list, game->skills);
    }

    for (const FileEntry &entry : config.activeProfile().files) {
        if (Dialect::loads(traits, entry)) {
            Skills::apply(list, MapFile::maps(entry.file).skills);
        }
    }

    // The port reads only the first digit of -skill.
    list.resize(std::min<size_t>(list.size(), 9));

    return Skills::shown(list);
}

std::string mapsKey(const Config &config) {
    const Profile &profile = config.activeProfile();
    const Dialect::Traits traits = Dialect::of(config);
    std::string key = config.activeIwadFile();

    key += traits.has(Feature::mapinfoSkills) ? '1' : '0';

    for (const FileEntry &entry : profile.files) {
        if (Dialect::loads(traits, entry)) {
            key += '\0';
            key += entry.file;
        }
    }

    if (warpsByWarpTrans(traits)) {
        const std::filesystem::path portDirectory = Launcher::portPath(config).directory;

        // Hexen also loads the files typed on the line, and finds them where it runs.
        for (const std::string &part : {
                     std::string(Dialect::arg(traits, Feature::pwads).name),
                     config.general.alwaysAdd,
                     profile.extra,
                     portDirectory.string(),
                     Storage::plannedRunDirectory(config, portDirectory).string(),
             }) {
            key += '\0';
            key += part;
        }
    }

    return key;
}

}
