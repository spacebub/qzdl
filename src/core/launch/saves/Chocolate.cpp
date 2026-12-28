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
#include <memory>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "ttk/system/Text.h"

#include "core/launch/Addons.h"
#include "core/launch/Arguments.h"
#include "core/launch/Storage.h"
#include "core/launch/saves/Saves.h"
#include "core/util/FileCache.h"
#include "core/wad/MapFile.h"

using namespace ttk;

namespace PortSaves {

#ifndef _WIN32
namespace {

// What Chocolate and Crispy read from the lumps of the IWAD. FREEDOOM and FREEDM mark the Freedoom games. The first
// MAP01 or E1M1 picks the mission when the port does not know the file name.
struct IwadMarks {
    bool freedoom{false};
    bool freedm{false};
    std::string_view firstMission;

    static IwadMarks of(const std::filesystem::path &iwad) {
        static FileCache<IwadMarks, std::filesystem::path> seen;

        return seen.get(iwad, [&iwad] {
            const std::unique_ptr<MapFile> opened = MapFile::open(iwad);
            const std::vector<std::string> names = opened == nullptr ? std::vector<std::string>() : opened->lumpNames();
            const auto first = std::ranges::find_if(
                    names, [](const std::string &name) { return name == "MAP01" || name == "E1M1"; });

            return IwadMarks{
                    .freedoom = std::ranges::contains(names, "FREEDOOM"),
                    .freedm = std::ranges::contains(names, "FREEDM"),
                    .firstMission =
                            first == names.end() ? std::string_view() : (*first == "MAP01" ? "doom2.wad" : "doom.wad"),
            };
        });
    }
};

// The mission of each IWAD name the ports know. The variant and the game version can still change the folder.
std::string_view namedMission(const std::filesystem::path &iwad) {
    struct Named {
        std::string_view file;
        std::string_view mission;
    };

    static constexpr std::array NAMED = {
            Named{.file = "doom.wad", .mission = "doom.wad"},
            Named{.file = "doom1.wad", .mission = "doom.wad"},
            Named{.file = "doom2.wad", .mission = "doom2.wad"},
            Named{.file = "doom2f.wad", .mission = "doom2.wad"},
            Named{.file = "plutonia.wad", .mission = "plutonia.wad"},
            Named{.file = "tnt.wad", .mission = "tnt.wad"},
            Named{.file = "chex.wad", .mission = "chex.wad"},
            Named{.file = "hacx.wad", .mission = "hacx.wad"},
            Named{.file = "freedoom1.wad", .mission = "doom.wad"},
            Named{.file = "freedoom2.wad", .mission = "doom2.wad"},
            Named{.file = "freedm.wad", .mission = "doom2.wad"},
            Named{.file = "rekkrsa.wad", .mission = "doom.wad"},
            Named{.file = "rekkrsl.wad", .mission = "doom.wad"},
    };

    const std::string name = Text::lower(iwad.filename().string());
    // NOLINTNEXTLINE(readability-qualified-auto): the MSVC array iterator is a class, not a pointer.
    const auto found = std::ranges::find(NAMED, std::string_view(name), &Named::file);

    return found == NAMED.end() ? std::string_view() : found->mission;
}

bool onLine(const Config &config, const std::string_view word) {
    for (const std::string *line : {&config.general.alwaysAdd, &config.activeProfile().extra}) {
        if (std::ranges::any_of(Text::parse_arguments(*line),
                                [word](const std::string &each) { return Text::iequals(each, word); })) {
            return true;
        }
    }

    return false;
}

// Playing a demo back stops the PWAD expansions. Recording one stops them only where the release says so.
bool demoStopsExpansions(const Config &config, const Dialect::Traits &traits) {
    // The profile demo takes the place of any demo among the add-ons.
    if (Arguments::replayOf(config, traits).leftOut == Arguments::ReplayLeftOut::none) {
        return config.activeProfile().replay.mode != ReplayMode::Record
               || traits.has(Dialect::Feature::recordingStopsExpansions);
    }

    return std::ranges::any_of(config.activeProfile().files, [&traits](const FileEntry &entry) {
        return Addons::typeOf(entry.file, entry.folder) == Addons::Type::demo && Dialect::loads(traits, entry);
    });
}

// Whether the path ends in a file of this name, in any case.
bool fileNamed(const std::string_view path, const std::string_view name) {
    if (!Text::iends_with(path, name)) {
        return false;
    }

    const std::size_t at = path.size() - name.size();

    return at == 0 || path[at - 1] == '/';
}

// Crispy names the WAD that gives the last lump of a name. Only a PWAD called NERVE.WAD or MASTERLEVELS.WAD can win,
// so the maps are read only when one is enabled.
bool playsPwadExpansion(const Config &config, const Dialect::Traits &traits) {
    static constexpr std::string_view NERVE = "nerve.wad";
    static constexpr std::string_view MASTER_LEVELS = "masterlevels.wad";

    const std::vector<FileEntry> &files = config.activeProfile().files;
    const auto loaded = [&traits](const FileEntry &entry) {
        return Addons::typeOf(entry.file, entry.folder) == Addons::Type::wad && Dialect::loads(traits, entry);
    };

    if (std::ranges::none_of(files, [&loaded](const FileEntry &entry) {
            return loaded(entry) && (fileNamed(entry.file, NERVE) || fileNamed(entry.file, MASTER_LEVELS));
        })) {
        return false;
    }

    if (onLine(config, "-nosideload") || demoStopsExpansions(config, traits)) {
        return false;
    }

    const FileEntry *map01 = nullptr;
    const FileEntry *map09 = nullptr;
    const FileEntry *map21 = nullptr;

    for (const FileEntry &entry : files | std::views::filter(loaded)) {
        const std::vector<std::string> &maps = MapFile::maps(entry.file).names;

        for (const auto &[map, last] :
             {std::pair{"MAP01", &map01}, std::pair{"MAP09", &map09}, std::pair{"MAP21", &map21}}) {
            if (std::ranges::any_of(maps, [map](const std::string &each) { return Text::iequals(each, map); })) {
                *last = &entry;
            }
        }
    }

    const auto from = [](const FileEntry *entry, const std::string_view name) {
        return entry != nullptr && fileNamed(entry->file, name);
    };

    return (from(map01, NERVE) && from(map09, NERVE)) || (from(map01, MASTER_LEVELS) && from(map21, MASTER_LEVELS));
}

// Chocolate and Crispy name the folder after the mission, never after the file that was loaded.
std::string missionWad(const Config &config, const Dialect::Traits &traits, const std::filesystem::path &iwad) {
    const std::string_view named = namedMission(iwad);
    const bool freedoomApart = traits.has(Dialect::Feature::freedoomFolders);
    const IwadMarks marks = named.empty() || freedoomApart ? IwadMarks::of(iwad) : IwadMarks{};
    std::string_view mission = named.empty() ? marks.firstMission : named;

    if (mission.empty()) {
        return "unknown.wad";
    }

    // A game version older than Final Doom plays the Final Doom IWADs as Doom II.
    if ((mission == "plutonia.wad" || mission == "tnt.wad")
        && Dialect::beforeFinalDoom(Dialect::pickedLevel(traits.complevel, config.activeProfile().complevel))) {
        mission = "doom2.wad";
    }

    if (mission == "doom2.wad" && traits.has(Dialect::Feature::pwadExpansions) && playsPwadExpansion(config, traits)) {
        return "unknown.wad";
    }

    if (freedoomApart && marks.freedoom) {
        if (marks.freedm) {
            return mission == "doom2.wad" ? "freedm.wad" : std::string(mission);
        }

        if (mission == "doom.wad" || mission == "doom2.wad") {
            return mission == "doom.wad" ? "freedoom1.wad" : "freedoom2.wad";
        }
    }

    return std::string(mission);
}

}
#endif

std::filesystem::path chocolateFolder(const Config &config,
                                      const Dialect::Traits &traits,
                                      const Port::Known &known,
                                      const std::filesystem::path &file) {
#ifdef _WIN32
    (void)known;
    (void)file;

    // Saves land where the port runs, and a profile runs in its own folder.
    const std::filesystem::path own = Storage::profileDirectory(config.activeProfile());
    const Engine *engine = config.findEngine(config.activeProfile().engine);
    const std::filesystem::path run =
            own.empty() && engine != nullptr ? std::filesystem::path(engine->file).parent_path() : own;

    // Hexen keeps hexndata there, as the original does. The savedir key of hexen.cfg can name another folder.
    return run.empty() || traits.saveLayout != Dialect::SaveLayout::hub ? run : run / "hexndata";
#else
    const std::filesystem::path root = traits.has(Dialect::Feature::homeDotFolder)
                                               ? homeOf(file) / ("." + std::string(known.dataName))
                                               : dataHome(file) / known.dataName;

    if (!known.savesFolder.empty()) {
        return root / "savegames" / known.savesFolder;
    }

    const std::string iwad = config.activeIwadFile();

    return iwad.empty() ? std::filesystem::path() : root / "savegames" / missionWad(config, traits, iwad);
#endif
}

}
