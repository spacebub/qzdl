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

#include <algorithm>
#include <array>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>

#include <sys/stat.h>

#include "ttk/util/Format.h"

#include "World.h"
#include "core/config/Schema.h"
#include "support/Corpus.h"
#include "support/Fixtures.h"
#include "support/Sandbox.h"

namespace fs = std::filesystem;

namespace {

struct Game {
    std::string_view name;
    std::string_view file;
};

// Index 1 is the one game kept as a PK3.
constexpr std::array GAMES = std::to_array<Game>({
        {"Doom", "doom.wad"},
        {"Sigil", "sigil.pk3"},
        {"Doom II", "doom2.wad"},
        {"TNT: Evilution", "tnt.wad"},
        {"The Plutonia Experiment", "plutonia.wad"},
        {"Heretic", "heretic.wad"},
        {"Hexen", "hexen.wad"},
        {"Strife", "strife1.wad"},
        {"Freedoom: Phase 1", "freedoom1.wad"},
        {"Freedoom: Phase 2", "freedoom2.wad"},
        {"Chex Quest", "chex.wad"},
        {"HacX", "hacx.wad"},
});

struct Mod {
    std::string_view file;
    int maps;
};

// A WAD holds `maps` maps. A PK3 is the corpus zip.
constexpr std::array MODS = std::to_array<Mod>({
        {"maps/scythe.wad", 32},
        {"maps/sunlust.wad", 32},
        {"maps/valiant.wad", 32},
        {"maps/episodes/btsx-e1.wad", 9},
        {"maps/episodes/eviternity-e2.wad", 9},
        {"maps/singles/the-crypt.wad", 1},
        {"maps/singles/outpost.wad", 1},
        {"maps/singles/refinery.wad", 1},
        {"gameplay/smooth-weapons.pk3", 0},
        {"gameplay/nashgore.pk3", 0},
        {"gameplay/autoaim-off.wad", 1},
        {"music/metal-midi.wad", 1},
        {"music/sc55.pk3", 0},
        {"hud.pk3", 0},
        {"brightmaps.pk3", 0},
        {"widescreen.wad", 1},
});

struct Stub {
    std::string_view name;
    std::string_view directory;
    std::string_view file;
    bool dos;
};

constexpr std::array ENGINES = std::to_array<Stub>({
        {"GZDoom", "gzdoom", "gzdoom", false},
        {"PrBoom+", "prboom", "prboom-plus", false},
        {"DSDA-Doom", "dsda", "dsda-doom", false},
        {"Chocolate Doom", "chocolate", "chocolate-doom", false},
        {"Woof", "woof", "woof", false},
        {"Crispy Doom", "crispy", "crispy-doom", false},
        {"Zandronum", "zandronum", "zandronum", false},
        {"Doom II (DOS)", "dos", "DOOM2.EXE", true},
});

void write(const fs::path &path, const std::string &bytes) {
    fs::create_directories(path.parent_path());

    std::ofstream out(path, std::ios::binary | std::ios::trunc);

    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

std::string slurp(const fs::path &path) {
    std::ifstream in(path, std::ios::binary);

    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

void script(const fs::path &path, const std::string_view body) {
    write(path, "#!/bin/sh\n" + std::string(body));
    fs::permissions(path, fs::perms::owner_all);
}

// What a port prints while it starts: coloured lines, a status bar redrawn at the
// bottom row and a progress line rewritten in place, as the ANSI filter sees them.
constexpr std::string_view chatter() {
    return R"(printf 'Startup: %s\n' "$0"
for each in "$@"; do printf 'arg %s\n' "$each"; done
i=0
while [ $i -lt 48 ]; do
    printf '\0337\033[24;0H\033[2K[====....]\0338\033[38;2;223;223;223mInit: subsystem %d ready\033[0m\r\n' $i
    i=$((i+1))
done
printf 'loading 10%%\rloading 100%%\n'
exit 0
)";
}

}

namespace pgo {

World::World() {
    const fs::path &root = tests::Sandbox::root();

    _gamesDirectory = root / "games";
    _modsDirectory = root / "mods";

    // Copies rather than links, so each game is a file of its own to the readers and
    // the art cache.
    const std::string wad = slurp(tests::Corpus::iwad());
    const std::string pk3 = slurp(tests::Corpus::pk3());

    for (const Game &game : GAMES) {
        const fs::path file = _gamesDirectory / game.file;

        write(file, game.file.ends_with(".pk3") ? pk3 : wad);

        _games.push_back({.name = std::string(game.name), .file = ttk::Format::from_path(file)});
    }

    for (const Mod &mod : MODS) {
        const fs::path file = _modsDirectory / mod.file;

        write(file, mod.file.ends_with(".pk3") ? pk3 : slurp(tests::Corpus::pwad(mod.maps)));

        _addons.push_back(ttk::Format::from_path(file));
    }

    // Left out of the rows, as the browser shows only what a port loads.
    write(_modsDirectory / "maps" / "readme.txt", "Doom maps");

    for (const Stub &engine : ENGINES) {
        const fs::path file = root / "ports" / engine.directory / engine.file;

        if (engine.dos) {
            write(file, "MZ");
        } else if (engine.name == ENGINES[WAITING].name) {
            const fs::path hold = file.parent_path() / "hold";

            fs::create_directories(hold.parent_path());
            ::mkfifo(hold.c_str(), 0600);

            script(file, "read x < '" + hold.string() + "'\n");
        } else {
            script(file, chatter());
        }

        _engines.push_back({
                .name = std::string(engine.name),
                .file = ttk::Format::from_path(file),
                .dosbox = engine.dos,
                .port = {},
                .managed = false,
                .detected = false,
                .version = {},
        });
    }

    // On the sandbox PATH: what a DOS launch runs in, and a port for detection to find.
    script(root / "bin" / "dosbox", chatter());
    script(root / "bin" / "woof", chatter());
}

Config World::config(const int profiles, const int filesPerProfile) const {
    Config made;

    made.general.showPaths = true;
    made.general.profileConfigs = true;
    made.general.theme = ThemeMode::DARK;
    made.general.startView = StartView::Profiles;

    if (profiles == 0) {
        return made;
    }

    made.iwads = _games;
    made.engines = _engines;
    made.general.gameEngine = _engines.front().name;

    for (int at = 0; at < profiles; ++at) {
        const auto seed = static_cast<unsigned>(at);
        Profile profile;

        profile.id = "pgo-" + std::to_string(at);
        profile.name = tests::Fixtures::words(2 + (at % 2), 11U + seed);
        profile.iwad = _games[static_cast<size_t>(at) % _games.size()].name;
        profile.engine = _engines[static_cast<size_t>(at) % _engines.size()].name;
        profile.skill = 1 + (at % 5);
        profile.monsters = at % 3;
        profile.warp = at % 4 == 0 ? "MAP" + std::string(at % 32 < 9 ? "0" : "") + std::to_string(1 + (at % 32)) : "";
        profile.extra = at % 5 == 0 ? "-nomonsters" : "";
        profile.config = "profile" + std::to_string(at) + ".ini";
        profile.set(Switch::captureOutput, at % 3 == 0);

        // A DOS port loads a few maps from one folder, as DOSBox mounts only so many.
        const int files = profile.engine == ENGINES[DOS].name ? std::min(filesPerProfile, 3) : filesPerProfile;

        for (int file = 0; file < files && std::cmp_less(file, _addons.size()); ++file) {
            profile.files.push_back({.file = _addons[static_cast<size_t>(file)], .enabled = file % 12 != 0});
        }

        if (at == 3) {
            profile.replay.mode = ReplayMode::Record;
            profile.replay.file = "first-run";
        }

        if (at == 4) {
            profile.multiplayer.gameType = GameType::Coop;
            profile.multiplayer.players = 2;
            profile.multiplayer.host = "10.0.0.2";
            profile.multiplayer.port = "5029";
        }

        made.profiles.push_back(std::move(profile));
    }

    made.activeProfileId = made.profiles.front().id;

    return made;
}

}
