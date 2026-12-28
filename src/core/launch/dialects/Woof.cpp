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
#include <span>

#include "core/launch/dialects/Dialects.h"

namespace Dialect::dialects {

namespace {

// -1 first, the port's own.
constexpr std::array WOOF_LEVELS = {-1, 2, 3, 4, 9, MBF, MBF21, ID24};

// NOLINTBEGIN(readability-trailing-comma): a change is one row, with its description inside it
constexpr std::array WOOF_OWN = std::to_array<Spelling>({
        {saveFolder, {"-save"}},
        {gameSpeed,
         {"-speed",
          "Game speed in percent, from 10 to 1000. Strict mode and netgames keep it at 100.",
          {},
          Range{.least = 10, .most = 1000}}},
        {dogs,
         {"-dogs",
          "How many helper dogs join a single player game, from 0 to 3. Left out below the MBF complevel, since the "
          "port stops there.",
          {},
          Range{.least = 0, .most = 3},
          PLAYBACK,
          Levels{.from = MBF, .to = AND_UP, .onLine = false}}},
});
// NOLINTEND(readability-trailing-comma)

constexpr std::array WOOF_CHANGES = join(CHOCOLATE_LINE_CHANGES, WOOF_OWN);

// The port stops on a recording without a complevel or a skill.
constexpr Features RECORDING_RULES = recordsWithComplevel | recordsWithSkill | continueComplevel;

// -loadgame takes a page and a slot as two digits.
constexpr int LAST_PAGED_SLOT = 77;

constexpr void beforeId24(Traits &traits) {
    traits.complevel = Complevels::woofToMbf21;
}

constexpr void withoutAutosave(Traits &traits) {
    traits.autosave = {};
    traits.lastSlot = Traits{}.lastSlot;
}

constexpr void beforeAutosave(Traits &traits) {
    beforeId24(traits);
    withoutAutosave(traits);
}

constexpr void beforeChocolateNetgame(Traits &traits) {
    beforeAutosave(traits);
    traits.netgame = Netgames::none;
    traits.features &= ~NETGAME_CHOCOLATE;
}

// id24 and the recording rules are read from 16.0.0.
constexpr Era WOOF_15{.lacks = RECORDING_RULES, .special = beforeId24};

// From 15.0.0 -loadgame takes the autosave as slot 255 and no slot above 77. A ZIP file of any extension and a folder
// load from it too.
constexpr Era WOOF_14 =
        older(WOOF_15, {.addons = BOOM_ADDONS | Addons::Type::zip | Addons::Type::pk3, .special = beforeAutosave});

// .pk3 is read from 14.0.0.
constexpr Era WOOF_10_2 = older(WOOF_14, {.addons = BOOM_ADDONS | Addons::Type::zip});

// -recordfromto is read from 10.2.0. Before it the numbered name for a demo already there is built from the name as
// given, so a name with .lmp would give x.lmp-00000.lmp.
constexpr Era WOOF_10_1 = older(WOOF_10_2, {.lacks = continues, .gains = recordsBareName});

// .zip is read from 10.1.0.
constexpr Era WOOF_10 = older(WOOF_10_1, {.addons = BOOM_ADDONS});

// -dm3 and -shotdir are read from 10.0.0.
constexpr Era WOOF_9 = older(WOOF_10, {.lacks = deathmatch3 | shotdir});

// The Chocolate netgame, -coop_spawns and -solo-net are read from 9.0.0.
constexpr Era WOOF_8_1 = older(WOOF_9, {.lacks = coopSpawns | soloNet, .special = beforeChocolateNetgame});

// -noautoload is read from 8.1.0.
constexpr Era WOOF_7 = older(WOOF_8_1, {.lacks = noAutoload});

// From 7.0.0 a demo already there gets a numbered name beside it. Before it -record writes over the demo.
constexpr Era WOOF_6_1{
        .lacks = WOOF_7.lacks | numbersTakenDemo,
        .addons = WOOF_7.addons,
        .special = beforeChocolateNetgame,
};

// -loadgame takes the autosave as slot 255 and no slot above 77 from Cherry Doom 2.1.0.
constexpr Era CHERRY_2{.addons = WOOF_14.addons, .special = withoutAutosave};
constexpr Era CHERRY_1 = older(CHERRY_2, {.addons = WOOF_10_2.addons});

}

constexpr Traits WOOF_TRAITS = defined({
        .features = COMMON | recognised | iwad | configFile | saveFolder | noAutoload | nosfx | fullscreen | windowed
                    | deathmatch3 | respawn | longWarp | loadgame | replays | timedemo | fastdemo | RECORDING_RULES
                    | longtics | soloNet | numbersTakenDemo | continues | levelstat | pistolStart | nomusic
                    | displayKept | shotdir | coopSpawns | noCheats | noOptions | mbfBeta | turbo | gameSpeed | dogs
                    | NETGAME_CHOCOLATE_OWN,
        .saveExt = ".dsg",
        .autosave = "autosave.dsg",
        .configName = "woof",
        .changes = WOOF_CHANGES,
        .addons = BOOM_ADDONS | Addons::ZIPS | Addons::Type::folder,
        .lastSlot = LAST_PAGED_SLOT,
        .unrecordable = ID24,
        .dialect = Dialect::woof,
        .loads = SaveNames::slot,
        .netgame = Netgames::chocolate,
        .complevel = Complevels::woof,
        .line = PortLine::woof,
});

// Nugget and Cherry write settings that Woof would drop.
constexpr Traits NUGGET_TRAITS = [] {
    Traits nugget = withConfig(WOOF_TRAITS, "nugget");
    nugget.features |= savegameDir;

    return nugget;
}();

// Cherry Doom offers no id24 and sets no rules for recording.
constexpr Traits CHERRY_TRAITS = [] {
    Traits cherry = withConfig(NUGGET_TRAITS, "cherry");
    cherry.features &= ~RECORDING_RULES;
    beforeId24(cherry);

    return cherry;
}();

// Each row starts at the first release it describes. An older release runs as the oldest row.
constexpr std::array WOOF_RANGES = std::to_array<VersionRange>({
        row("16.0.0", "16.0.0 and later", NEWEST),
        row("15.0.0", "15.0.0 to 15.3.0", WOOF_15),
        row("14.0.0", "14.0.0 to 14.5.0", WOOF_14),
        row("10.2.0", "10.2.0 to 12.0.2", WOOF_10_2),
        row("10.1.0", "10.1.0", WOOF_10_1),
        row("10.0.0", "10.0.0 to 10.0.3", WOOF_10),
        row("9.0.0", "9.0.0", WOOF_9),
        row("8.1.0", "8.1.0", WOOF_8_1),
        row("7.0.0", "7.0.0 to 8.0.0", WOOF_7),
        row("6.1.0", "6.1.0 to 6.3.1", WOOF_6_1),
});

constexpr Releases<WOOF_RANGES.size()> WOOF_RELEASES(WOOF_TRAITS, WOOF_RANGES);

constexpr std::array NUGGET_RANGES = std::to_array<VersionRange>({
        row("6.0.0", "6.0.0 and later", NEWEST),
        row("4.0.0", "4.0.0 to 5.1.0", WOOF_15),
        row("3.0.0", "3.0.0 to 3.3.0", WOOF_14),
        row("1.10.0", "1.10.0 to 2.3.1", WOOF_10_2),
        row("1.9.0", "1.9.0 to 1.9.1", WOOF_10),
        row("1.8.0", "1.8.0", WOOF_9),
        row("1.6.1", "1.6.1 to 1.7.0", WOOF_8_1),
        row("1.3.0", "1.3.0 to 1.6.0", WOOF_7),
        row("1.0.0", "1.0.0 to 1.2.0", WOOF_6_1),
});

constexpr Releases<NUGGET_RANGES.size()> NUGGET_RELEASES(NUGGET_TRAITS, NUGGET_RANGES);

constexpr std::array CHERRY_RANGES = std::to_array<VersionRange>({
        row("2.1.0", "2.1.0 and later", NEWEST),
        row("2.0.0", "2.0.0", CHERRY_2),
        row("1.0.0", "1.0.0 to 1.0.1", CHERRY_1),
});

constexpr Releases<CHERRY_RANGES.size()> CHERRY_RELEASES(CHERRY_TRAITS, CHERRY_RANGES);

static_assert(WOOF_LEVELS.back() == ID24, "the levels up to MBF21 leave out the last");

constexpr Numbering WOOF_NUMBERING{.levels = WOOF_LEVELS, .levelWord = nullptr};

constexpr Numbering WOOF_TO_MBF21_NUMBERING{
        .levels = std::span(WOOF_LEVELS).first(WOOF_LEVELS.size() - 1),
        .levelWord = nullptr,
};

}
