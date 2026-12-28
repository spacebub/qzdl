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
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <system_error>

#include "ttk/system/Env.h"
#include "ttk/system/Text.h"

#include "core/launch/Arguments.h"
#include "core/launch/Storage.h"
#include "core/launch/saves/Lumps.h"
#include "core/launch/saves/Saves.h"
#include "core/ports/Flatpak.h"
#include "core/util/FileCache.h"

using namespace ttk;

namespace PortSaves {

namespace {

enum class Holds : std::uint8_t {
    noFolder,
    fewer,
    asMany,
};

// Eternity counts the entries in the folder that match one of the names in any case. The folder passes when the
// count reaches the number of names.
Holds holdsAsMany(FileCache<Holds, std::filesystem::path> &seen,
                  const std::filesystem::path &folder,
                  const std::span<const std::string_view> names) {
    return seen.get(folder, [&folder, names] {
        std::error_code code;
        std::filesystem::directory_iterator walk(folder, code);

        if (code == std::errc::no_such_file_or_directory) {
            return Holds::noFolder;
        }

        std::size_t found = 0;

        for (const std::filesystem::directory_iterator end; walk != end && !code; walk.increment(code)) {
            const std::string name = Text::lower(walk->path().filename().string());

            found += std::ranges::count(names, std::string_view(name));
        }

        return found >= names.size() ? Holds::asMany : Holds::fewer;
    });
}

constexpr std::array<std::string_view, 3> ETERNITY_BASE_ENTRIES = {"startup.wad", "root.edf", "doom"};
constexpr std::array<std::string_view, 2> ETERNITY_USER_ENTRIES = {"doom", "shots"};

bool isEternityBase(const std::filesystem::path &folder) {
    static FileCache<Holds, std::filesystem::path> seen;

    return holdsAsMany(seen, folder, ETERNITY_BASE_ENTRIES) == Holds::asMany;
}

Holds eternityUserHolds(const std::filesystem::path &folder) {
    static FileCache<Holds, std::filesystem::path> seen;

    return holdsAsMany(seen, folder, ETERNITY_USER_ENTRIES);
}

bool isEternityUser(const std::filesystem::path &folder) {
    return eternityUserHolds(folder) == Holds::asMany;
}

// The base folder an install of Eternity reads. Empty where the release looks in none.
std::filesystem::path eternityInstallBase(const Dialect::Traits &traits, const std::filesystem::path &file) {
#ifdef __linux__
    if (!traits.has(Dialect::Feature::installedBaseFolder)) {
        return {};
    }

    if (Flatpak::exported(file)) {
        const std::filesystem::path commit = Flatpak::deploy(file).folder;

        return commit.empty() ? commit : commit / "files" / "share" / "eternity" / "base";
    }

    // The port takes the /usr/local folder whenever it is there, even when it is no base folder.
    const std::filesystem::path local = "/usr/local/share/eternity/base";
    std::error_code code;

    return std::filesystem::is_directory(local, code) ? local : std::filesystem::path("/usr/share/eternity/base");
#else
    (void)traits;
    (void)file;

    return {};
#endif
}

// The folder Eternity reads the data it comes with from. Empty where the port would stop.
std::filesystem::path
eternityBaseFolder(const Config &config, const Dialect::Traits &traits, const std::filesystem::path &file) {
    if (std::string set = Env::get("ETERNITYBASE"); !set.empty() && isEternityBase(set)) {
        return set;
    }

    if (std::filesystem::path installed = eternityInstallBase(traits, file);
        !installed.empty() && isEternityBase(installed)) {
        return installed;
    }

    const std::filesystem::path beside = file.parent_path();

    for (const std::filesystem::path &each : {beside, Storage::plannedRunDirectory(config, beside)}) {
        if (isEternityBase(each / "base")) {
            return each / "base";
        }
    }

    return {};
}

// The first user folder Eternity accepts, or else its base folder.
std::filesystem::path
eternityUserFolder(const Config &config, const Dialect::Traits &traits, const std::filesystem::path &file) {
    if (std::string set = Env::get("ETERNITYUSER"); !set.empty() && isEternityUser(set)) {
        return set;
    }

#ifdef __linux__
    // The port makes this folder with the ones it needs, unless a folder is already there.
    if (traits.has(Dialect::Feature::userFolderInConfigHome)) {
        const std::filesystem::path own = configHome(file) / "eternity" / "user";

        if (eternityUserHolds(own) != Holds::fewer) {
            return own;
        }
    }
#endif

    const std::filesystem::path beside = file.parent_path();

    for (const std::filesystem::path &each : {beside, Storage::plannedRunDirectory(config, beside)}) {
        if (isEternityUser(each / "user")) {
            return each / "user";
        }
    }

    std::filesystem::path base = eternityBaseFolder(config, traits, file);

    // Through a symbolic link the parent of the base folder is the parent of the target.
    if (const std::filesystem::path above = base / ".." / "user"; !base.empty() && isEternityUser(above)) {
        return above;
    }

    return base;
}

// What a game archive names in its gameversion.txt, and the folder Eternity saves that game in.
struct ZipGame {
    std::string_view named;
    std::string_view folder;
};

constexpr std::array ZIP_GAMES = {
        ZipGame{.named = "doom retail", .folder = "doom"},
        ZipGame{.named = "doom registered", .folder = "doom"},
        ZipGame{.named = "doom shareware", .folder = "doom"},
        ZipGame{.named = "doom2 commercial", .folder = "doom2"},
        ZipGame{.named = "doom2 tnt", .folder = "tnt"},
        ZipGame{.named = "doom2 plutonia", .folder = "plutonia"},
        ZipGame{.named = "doom2 hacx", .folder = "hacx"},
        ZipGame{.named = "doom2 bfg", .folder = "doom2"},
        ZipGame{.named = "doom2 psx", .folder = "doom2"},
        ZipGame{.named = "heretic sosr", .folder = "heretic"},
        ZipGame{.named = "heretic registered", .folder = "heretic"},
        ZipGame{.named = "heretic shareware", .folder = "heretic"},
        ZipGame{.named = "heretic beta", .folder = "heretic"},
};

// What Eternity counts in the lump names of an IWAD to tell its game. It tests the names in this order and in exact
// case. From ADVISOR on, a name matches by its start.
struct EternityLumps {
    int secondOrThird{0};
    int numbered{0};
    int caverns{0};
    int mcLumps{0};
    int raven{0};
    int bfg{0};
    bool freedoom{false};
    bool hacx{false};

    void add(const std::string_view name) {
        const auto startsWithAny = [name](const std::initializer_list<std::string_view> starts) {
            return std::ranges::any_of(starts,
                                       [name](const std::string_view start) { return name.starts_with(start); });
        };

        if (name.size() >= 3 && name.size() <= 4 && name[0] == 'E' && name[2] == 'M') {
            secondOrThird += name[1] == '2' || name[1] == '3' ? 1 : 0;
        } else if (name.starts_with("MAP") && name.size() <= 5) {
            ++numbered;
        } else if (name.starts_with("CAV") && name.size() <= 7) {
            ++caverns;
        } else if (name.starts_with("MC") && name.size() <= 3) {
            ++mcLumps;
        } else if (startsWithAny({"ADVISOR", "TINTTAB", "SNDCURVE"})) {
            ++raven;
        } else if (name.starts_with("FREEDOOM")) {
            freedoom = true;
        } else if (name.starts_with("HACX-R")) {
            hacx = true;
        } else if (startsWithAny({"M_ACPT", "M_CAN", "M_EXITO", "M_CHG", "DMENUPIC"})) {
            ++bfg;
        }
    }

    [[nodiscard]] std::string_view game() const {
        static constexpr int RAVEN_LUMPS = 3;
        static constexpr int FULL_SET = 30;
        static constexpr int BFG_LUMPS = 5;
        static constexpr int TNT_CAVERNS = 4;
        static constexpr int PLUTONIA_MC_LUMPS = 8;

        if (raven == RAVEN_LUMPS) {
            return "heretic";
        }

        if (numbered < FULL_SET && (numbered == 0 || secondOrThird > 0)) {
            return "doom";
        }

        if (freedoom || bfg >= BFG_LUMPS) {
            return "doom2";
        }

        if (caverns >= TNT_CAVERNS) {
            return "tnt";
        }

        if (mcLumps >= PLUTONIA_MC_LUMPS) {
            return "plutonia";
        }

        return hacx ? "hacx" : "doom2";
    }
};

std::string_view zipGame(const std::filesystem::path &archive) {
    const std::string named = zipEntry(archive, "gameversion.txt");
    // NOLINTNEXTLINE(readability-qualified-auto): the MSVC array iterator is a class, not a pointer.
    const auto game =
            std::ranges::find_if(ZIP_GAMES, [&named](const ZipGame &each) { return Text::iequals(each.named, named); });

    return game == ZIP_GAMES.end() ? "doom" : game->folder;
}

// The game folder Eternity picks from what the IWAD holds, never from its file name. Empty for a file that is neither
// a WAD nor a zip.
std::string_view eternityGame(const std::filesystem::path &iwad) {
    static FileCache<std::string_view, std::filesystem::path> seen;

    return seen.get(iwad, [&iwad] {
        std::ifstream in(iwad, std::ios::binary);

        // A whole WAD header, so a file too short for one gives no folder, zip magic or not.
        std::array<char, 12> head{};

        if (!in.read(head.data(), head.size())) {
            return std::string_view();
        }

        if (std::string_view(head.data(), 4) == std::string_view("PK\x03\x04", 4)) {
            return zipGame(iwad);
        }

        EternityLumps lumps;

        in.seekg(0);

        return eachLump(in, [&lumps](const std::string_view name) { lumps.add(name); }) ? lumps.game()
                                                                                        : std::string_view();
    });
}

}

std::filesystem::path
eternityFolder(const Config &config, const Dialect::Traits &traits, const std::filesystem::path &file) {
    const std::string iwad = Arguments::beside(config.activeIwadFile(), file.parent_path());
    const std::string_view game = iwad.empty() ? std::string_view() : eternityGame(iwad);

    if (game.empty()) {
        return {};
    }

    const std::filesystem::path root = traits.has(Dialect::Feature::userFolder)
                                               ? eternityUserFolder(config, traits, file)
                                               : eternityBaseFolder(config, traits, file);

    return root.empty() ? root : root / game;
}

}
