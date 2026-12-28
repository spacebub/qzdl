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

#include "core/launch/dialects/Dialects.h"

namespace Dialect::dialects {

namespace {

// -loadgame keeps the slot in a byte, so 256 loads slot 0.
constexpr int LAST_BYTE_SLOT = 255;

// -1 first, the port's own.
constexpr std::array PRBOOM_LEVELS = {-1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, MBF, 12, 13, 14, 15, 16, 17};
constexpr std::array DSDA_LEVELS = {-1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, MBF, 12, 13, 14, 15, 16, 17, MBF21};

// -longtics changes only the Doom 1.9 demo header, which is written up to Boom compatibility.
constexpr int LAST_DOOM_HEADER = 7;

// NOLINTBEGIN(readability-trailing-comma): a change is one row, with its description inside it
constexpr std::array PRBOOM_OWN = std::to_array<Spelling>({
        {saveFolder, {"-save"}},
        {noAutoload, {"-noload"}},
        {fullscreen, {"-nowindow"}},
        {joins, {"-net"}},
        {longtics, {"-longtics", {}, {}, Range{}, 0, Levels{.from = 0, .to = LAST_DOOM_HEADER, .onLine = false}}},
        {dogs,
         {"-dogs",
          "How many helper dogs join a single player game, from 0 to 3. Left out below the MBF complevel, where the "
          "port has none.",
          {},
          Range{.least = 0, .most = 3},
          0,
          Levels{.from = MBF, .to = AND_UP, .onLine = false}}},
});

constexpr std::array PRBOOM_CHANGES = join(TURBO_TO_400, PRBOOM_OWN);

constexpr std::array DSDA_CHANGES = std::to_array<Spelling>({
        {saveFolder, {"-save"}},
        {gameSpeed,
         {"-game_speed",
          "Game speed in percent, from 10 to 10000. Strict mode keeps it at 100.",
          {},
          Range{.least = 10, .most = 10000}}},
});
// NOLINTEND(readability-trailing-comma)

constexpr std::array ETERNITY_OWN = std::to_array<Spelling>({
        {saveFolder, {"-save"}},
        {noAutoload, {"-noload"}},
        {map, {"-warp"}},
        {dmflags, {"-dmflags"}},
});

constexpr std::array ETERNITY_CHANGES = join(TURBO_TO_400, ETERNITY_OWN);

// A file of any other extension stops DSDA-Doom, a .pk3 too.
constexpr Addons::Type DSDA_ADDONS = BOOM_ADDONS | Addons::Type::zip;

// Eternity tells a WAD and a ZIP by the content.
constexpr Addons::Type ETERNITY_ADDONS = BOOM_ADDONS | Addons::WADS | Addons::ZIPS | Addons::Type::folder;

// -loadgame is read from 0.30.0.
constexpr Era DSDA_0_28_3{.lacks = loadgame};

// -save wins over organized saves from 0.28.3.
constexpr Era DSDA_0_28{.lacks = DSDA_0_28_3.lacks, .gains = organizedSavesWin};

// From 0.28.0 -recordfromto needs no -skill. The dot folder in the home is used only when it is there.
constexpr Era DSDA_0_27{.lacks = DSDA_0_28.lacks, .gains = DSDA_0_28.gains | continuesWithSkill | homeDotFolder};

// -record stops without -skill from 0.27.0.
constexpr Era DSDA_0_26{.lacks = DSDA_0_27.lacks | recordsWithSkill, .gains = DSDA_0_28.gains | homeDotFolder};

// -chain_episodes, -game_speed and ZIP files are read from 0.26.0. The data root stops taking a folder slot there.
constexpr Era DSDA_0_25{
        .lacks = DSDA_0_26.lacks | chainEpisodes | gameSpeed,
        .gains = DSDA_0_26.gains | dataRootTakesSlot,
        .addons = BOOM_ADDONS,
};

// -record stops without -complevel from 0.25.0.
constexpr Era DSDA_0_22_3 = older(DSDA_0_25, {.lacks = recordsWithComplevel});

// -loadgame is ignored from 0.22.3 on.
constexpr Era DSDA_0_21_2{
        .lacks = DSDA_0_22_3.lacks & ~Features(loadgame),
        .gains = DSDA_0_22_3.gains,
        .addons = DSDA_0_22_3.addons,
};

// -pistolstart is read from 0.21.2.
constexpr Era DSDA_0_19 = older(DSDA_0_21_2, {.lacks = pistolStart});

// From 0.19.0 the default settings give a demo already there a numbered name beside it.
constexpr Era DSDA_0_18 = older(DSDA_0_19, {.lacks = numbersTakenDemo});

// From 2.6.66 the dot folder in the home is used only when it is there.
constexpr Era PRBOOM_PLUS_2_6_1{.gains = homeDotFolder};

// -pistolstart and -coop_spawns are read from 2.6.1um.
constexpr Era PRBOOM_PLUS_2_6 = older(PRBOOM_PLUS_2_6_1, {.lacks = pistolStart | coopSpawns});

// -stroller is read from 2.6um.
constexpr Era PRBOOM_PLUS_2_5_1_4 = older(PRBOOM_PLUS_2_6, {.lacks = stroller});

// From 2.5.1.4 demo_overwriteexisting is on by default. -record then writes over a demo it cannot go on from.
// Before 2.5.1.4 it stops there.
constexpr Era PRBOOM_PLUS_2_5_0_8 = older(PRBOOM_PLUS_2_5_1_4, {.gains = stopsOnVanillaDemo | stopsWithoutSave});

// -shotdir is read from 2.5.0.8.
constexpr Era PRBOOM_PLUS_2_5_0_4 = older(PRBOOM_PLUS_2_5_0_8, {.lacks = shotdir});

// -nocheats is read from 2.5.0.4.
constexpr Era PRBOOM_PLUS_2_5_0_3 = older(PRBOOM_PLUS_2_5_0_4, {.lacks = noCheats});

// From 2.5.0.3 demo_overwriteexisting decides a vanilla demo too. Before it a vanilla demo is always written over.
constexpr Era PRBOOM_PLUS_2_4_8_2{
        .lacks = PRBOOM_PLUS_2_5_0_3.lacks,
        .gains = PRBOOM_PLUS_2_5_0_3.gains & ~Features(stopsOnVanillaDemo),
};

// -recordfromto continues a demo of any complevel from 2.4.8.2. Before it the switch ignores all but vanilla demos.
constexpr Era PRBOOM_PLUS_2_4_6_1 = older(PRBOOM_PLUS_2_4_8_2, {.lacks = continues});

// -solo-net is read from 2.4.6.1.
constexpr Era PRBOOM_PLUS_2_4_3_1 = older(PRBOOM_PLUS_2_4_6_1, {.lacks = soloNet});

// Heretic patches load from Nyan Doom 1.4.2.
constexpr Era NYAN_1_2_1 = older(DSDA_0_28_3, {.addons = DSDA_ADDONS});
constexpr Era NYAN_1_1_8 = older(DSDA_0_28, {.addons = DSDA_ADDONS});

// -recordfromto stops without -skill from Nyan Doom 1.1.5 to 1.1.7.
constexpr Era NYAN_1_1_5 = older(DSDA_0_27, {.addons = DSDA_ADDONS});
constexpr Era NYAN_1_1_1{.lacks = DSDA_0_28.lacks, .gains = DSDA_0_26.gains, .addons = DSDA_ADDONS};

// -lr is read from Nyan Doom 1.1.1.
constexpr Era NYAN_1_1{.lacks = NYAN_1_1_1.lacks | limitRemoving, .gains = NYAN_1_1_1.gains, .addons = DSDA_ADDONS};

// -fullscreen and -window are read up to 4.01.00. The port does not save the choice.
constexpr Era ETERNITY_4_01{.gains = fullscreen | windowed};

// From 4.01.00 -warp takes a map name and -recordfromto is read.
constexpr Era ETERNITY_4_00 = older(ETERNITY_4_01, {.lacks = map | continues});

// Folders load from 3.42.02.
constexpr Era ETERNITY_3_40_46 = older(ETERNITY_4_00, {.addons = ETERNITY_ADDONS & ~Addons::Type::folder});

// From 3.40.46 on Linux the user folder sits in the XDG config folder. The search for the base folder tries the
// install folder before the folder beside the program.
constexpr Era ETERNITY_3_40_30 = older(ETERNITY_3_40_46, {.lacks = userFolderInConfigHome | installedBaseFolder});

// ZIP files load from 3.40.30. Before it the extension decides, not the content.
constexpr Era ETERNITY_3_40_25 = older(ETERNITY_3_40_30, {.addons = BOOM_ADDONS});

// From 3.40.25 saves go in a user folder.
constexpr Era ETERNITY_3_40_20 = older(ETERNITY_3_40_25, {.lacks = userFolder});

// From 3.40.10 -vanilla sets the compatibility options before the game starts.
constexpr Era ETERNITY_3_40_00 = older(ETERNITY_3_40_20, {.lacks = vanillaMode});

}

constexpr Traits PRBOOM_PLUS_TRAITS = defined({
        .features = COMMON | recognised | iwad | configFile | saveFolder | noAutoload | nosfx | fullscreen | windowed
                    | respawn | longWarp | loadgame | replays | timedemo | fastdemo | longtics | soloNet
                    | continuesTakenDemo | restartsVanillaDemo | continues | levelstat | pistolStart | nomusic | shotdir
                    | coopSpawns | noCheats | stroller | turbo | dogs,
        .saveExt = ".dsg",
        .configName = "prboom",
        .changes = PRBOOM_CHANGES,
        .addons = BOOM_ADDONS,
        .lastSlot = LAST_BYTE_SLOT,
        .dialect = Dialect::prboom,
        .loads = SaveNames::slot,
        .netgame = Netgames::prboom,
        .complevel = Complevels::prboom,
        .line = PortLine::prboom,
});

// GLBoom and Rude keep configs of their own.
constexpr Traits GLBOOM_PLUS_TRAITS = withConfig(PRBOOM_PLUS_TRAITS, "glboom");
constexpr Traits RUDE_TRAITS = [] {
    Traits rude = withConfig(PRBOOM_PLUS_TRAITS, "rude");
    rude.addons = BOOM_ADDONS | Addons::WADS;

    return defined(rude);
}();

// The original PrBoom always keeps its settings and saves in ~/.prboom off Windows. It goes on from the last save in
// a demo already there at every complevel.
constexpr Traits PRBOOM_TRAITS = [] {
    Traits prboom = PRBOOM_PLUS_TRAITS;
    prboom.features &=
            ~(levelstat | pistolStart | coopSpawns | stroller | noCheats | shotdir | continues | restartsVanillaDemo);
    prboom.features |= homeDotFolder | stopsWithoutSave;

    return defined(prboom);
}();

constexpr Traits GLBOOM_TRAITS = withConfig(PRBOOM_TRAITS, "glboom");

constexpr Traits DSDA_TRAITS = defined({
        .features = COMMON | recognised | iwad | configFile | saveFolder | noAutoload | nosfx | fullscreen | windowed
                    | respawn | longWarp | loadgame | replays | timedemo | fastdemo | recordsWithComplevel
                    | recordsWithSkill | longtics | soloNet | numbersTakenDemo | continues | continueComplevel
                    | levelstat | pistolStart | nomusic | shotdir | coopSpawns | chainEpisodes | noCheats | stroller
                    | turbo | gameSpeed,
        .saveExt = ".dsg",
        .configName = "dsda",
        .changes = DSDA_CHANGES,
        .addons = DSDA_ADDONS,
        .lastSlot = 118,
        .dialect = Dialect::dsda,
        .loads = SaveNames::slot,
        .netgame = Netgames::none,
        .complevel = Complevels::dsda,
        .line = PortLine::dsda,
});

// A DSDA-Doom fork with its own config.
constexpr Traits NYAN_TRAITS = [] {
    Traits nyan = DSDA_TRAITS;
    nyan.features |= limitRemoving;
    nyan.configName = "nyan";
    nyan.addons = DSDA_ADDONS | Addons::Type::hhe;
    nyan.line = PortLine::nyan;

    return defined(nyan);
}();

constexpr Traits ETERNITY_TRAITS = defined({
        .features = COMMON | recognised | iwad | configFile | saveFolder | noAutoload | nosfx | respawn | map | longWarp
                    | loadgame | replays | timedemo | fastdemo | soloNet | continues | nomusic | vanillaMode | turbo
                    | gameSpeed | dogs | dmflags | userFolder | userFolderInConfigHome | installedBaseFolder,
        .saveExt = ".dsg",
        .configName = "eternity",
        .changes = ETERNITY_CHANGES,
        .addons = ETERNITY_ADDONS,
        .dialect = Dialect::eternity,
        .loads = SaveNames::slot,
        .netgame = Netgames::none,
        .line = PortLine::eternity,
});

// Each row starts at the first release it describes. An older release runs as the oldest row. That row is named by
// its last release, since nothing opens it from below.
constexpr std::array DSDA_RANGES = std::to_array<VersionRange>({
        row("0.30.0", "0.30.0 and later", NEWEST),
        row("0.28.3", "0.28.3 to 0.29.4", DSDA_0_28_3),
        row("0.28.0", "0.28.0 to 0.28.2", DSDA_0_28),
        row("0.27.0", "0.27.0 to 0.27.5", DSDA_0_27),
        row("0.26.0", "0.26.0 to 0.26.2", DSDA_0_26),
        row("0.25.0", "0.25.0 to 0.25.6", DSDA_0_25),
        row("0.22.3", "0.22.3 to 0.24.3", DSDA_0_22_3),
        row("0.21.2", "0.21.2 to 0.22.2", DSDA_0_21_2),
        row("0.19.0", "0.19.0 to 0.21.1", DSDA_0_19),
        row("0.18.0", "0.18.0 and earlier", DSDA_0_18),
});

constexpr Releases<DSDA_RANGES.size()> DSDA_RELEASES(DSDA_TRAITS, DSDA_RANGES);

// Nyan Doom stops on any switch it does not know, so an older release must get none of the newer ones.
constexpr std::array NYAN_RANGES = std::to_array<VersionRange>({
        row("1.6.1", "1.6.1 and later", NEWEST),
        row("1.4.2", "1.4.2 to 1.6.0", DSDA_0_28_3),
        row("1.2.1", "1.2.1 to 1.4.1", NYAN_1_2_1),
        row("1.1.8", "1.1.8 to 1.2.0", NYAN_1_1_8),
        row("1.1.5", "1.1.5 to 1.1.7", NYAN_1_1_5),
        row("1.1.1", "1.1.1 to 1.1.4", NYAN_1_1_1),
        row("1.1.0", "1.1.0", NYAN_1_1),
});

constexpr Releases<NYAN_RANGES.size()> NYAN_RELEASES(NYAN_TRAITS, NYAN_RANGES);

// PrBoom+ ignores a switch it does not know. The rows keep the options it would ignore out of view.
constexpr std::array PRBOOM_PLUS_RANGES = std::to_array<VersionRange>({
        row("2.6.66", "2.6.66 and later", NEWEST),
        row("2.6.1", "2.6.1um to 2.6.2", PRBOOM_PLUS_2_6_1),
        row("2.6", "2.6um", PRBOOM_PLUS_2_6),
        row("2.5.1.4", "2.5.1.4 to 2.5.1.7", PRBOOM_PLUS_2_5_1_4),
        row("2.5.0.8", "2.5.0.8 to 2.5.1.3", PRBOOM_PLUS_2_5_0_8),
        row("2.5.0.4", "2.5.0.4 to 2.5.0.7", PRBOOM_PLUS_2_5_0_4),
        row("2.5.0.3", "2.5.0.3", PRBOOM_PLUS_2_5_0_3),
        row("2.4.8.2", "2.4.8.2 to 2.5.0.2", PRBOOM_PLUS_2_4_8_2),
        row("2.4.6.1", "2.4.6.1 to 2.4.8.1", PRBOOM_PLUS_2_4_6_1),
        row("2.4.3.1", "2.4.3.1 and earlier", PRBOOM_PLUS_2_4_3_1),
});

constexpr Releases<PRBOOM_PLUS_RANGES.size()> PRBOOM_PLUS_RELEASES(PRBOOM_PLUS_TRAITS, PRBOOM_PLUS_RANGES);

// Eternity ignores a switch it does not know. The rows keep the options it would ignore out of view.
constexpr std::array ETERNITY_RANGES = std::to_array<VersionRange>({
        row("4.02.00", "4.02.00 and later", NEWEST),
        row("4.01.00", "4.01.00", ETERNITY_4_01),
        row("3.42.02", "3.42.02 to 4.00.00", ETERNITY_4_00),
        row("3.40.46", "3.40.46", ETERNITY_3_40_46),
        row("3.40.30", "3.40.30 to 3.40.37", ETERNITY_3_40_30),
        row("3.40.25", "3.40.25", ETERNITY_3_40_25),
        row("3.40.10", "3.40.10 to 3.40.20", ETERNITY_3_40_20),
        row("3.40.00", "3.40.00", ETERNITY_3_40_00),
});

constexpr Releases<ETERNITY_RANGES.size()> ETERNITY_RELEASES(ETERNITY_TRAITS, ETERNITY_RANGES);

constexpr Numbering PRBOOM_NUMBERING{.levels = PRBOOM_LEVELS, .levelWord = nullptr};

constexpr Numbering DSDA_NUMBERING{.levels = DSDA_LEVELS, .levelWord = nullptr};

}
