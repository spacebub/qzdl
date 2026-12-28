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
#include <filesystem>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "PortSavesTest.h"
#include "core/launch/Arguments.h"
#include "core/launch/Dialect.h"
#include "core/launch/PortSaves.h"
#include "core/launch/Storage.h"
#include "core/ports/Zip.h"

#ifndef _WIN32
using namespace launch;

TEST_F(PortSavesTest, WoofFilesSavesUnderTheGame) {
    on("/games/woof");

    const fs::path folder = dataHome() / "woof" / "savegames" / "DOOM2.WAD";

    launch::write(folder / "woofsav15.dsg", "x");

    EXPECT_EQ(PortSaves::folder(config), folder);
    EXPECT_EQ(PortSaves::saves(config), (Strings{"woofsav15.dsg"}));
}

TEST_F(PortSavesTest, WoofListsItsAutosaveAmongTheSlotsNewestFirst) {
    on("/games/woof");

    const fs::path folder = dataHome() / "woof" / "savegames" / "DOOM2.WAD";

    launch::write(folder / "woofsav1.dsg", "x");
    launch::write(folder / "autosave.dsg", "x");
    launch::write(folder / "woofsav2.dsg", "x");
    aged({folder / "woofsav1.dsg", folder / "autosave.dsg", folder / "woofsav2.dsg"});

    EXPECT_EQ(PortSaves::saves(config), (Strings{"woofsav2.dsg", "autosave.dsg", "woofsav1.dsg"}));
}

TEST_F(PortSavesTest, NuggetListsItsAutosaveButNotThePeriodicOnes) {
    on("/games/nugget-doom");

    const fs::path folder = dataHome() / "nugget-doom" / "savegames" / "DOOM2.WAD";

    launch::write(folder / "nuggsav1.dsg", "x");
    launch::write(folder / "autosav1.dsg", "x");
    launch::write(folder / "autosave.dsg", "x");
    aged({folder / "nuggsav1.dsg", folder / "autosav1.dsg", folder / "autosave.dsg"});

    EXPECT_EQ(PortSaves::saves(config), (Strings{"autosave.dsg", "nuggsav1.dsg"}));
}

TEST_F(PortSavesTest, AWoofLaunchOnThePortsSettingsLoadsTheAutosaveAsSlot255) {
    on("/games/woof");

    launch::write(dataHome() / "woof" / "savegames" / "DOOM2.WAD" / "autosave.dsg", "x");
    profile().save = {.enabled = true, .file = "autosave.dsg"};

    const Strings args = Arguments::of(config);
    const auto loads = std::ranges::find(args, "-loadgame");

    ASSERT_NE(loads, args.end());
    ASSERT_NE(loads + 1, args.end());
    EXPECT_EQ(*(loads + 1), "255");
    EXPECT_EQ(Storage::saveTrouble(config), "");
}

TEST_F(PortSavesTest, WoofFilesSavesUnderTheFirstAddOnWithMapsForTheGame) {
    on("/games/woof");
    addOn(launch::wad(games / "music.wad", "PWAD", {}));
    addOn(launch::wad(games / "Off.wad", "PWAD", {"MAP02"}), false);
    addOn(launch::wad(games / "Sigil.WAD", "PWAD", {"E5M1"}));
    addOn(launch::wad(games / "Later.wad", "PWAD", {"MAP03"}));

    EXPECT_EQ(PortSaves::folder(config), dataHome() / "woof" / "savegames" / "Later.wad");
}

TEST_F(PortSavesTest, WoofSkipsAnAddOnWhoseMapsALaterOneReplaces) {
    on("/games/woof");
    addOn(launch::wad(games / "first.wad", "PWAD", {"MAP01"}));
    addOn(launch::wad(games / "second.wad", "PWAD", {"MAP01"}));

    EXPECT_EQ(PortSaves::folder(config), dataHome() / "woof" / "savegames" / "second.wad");

    addOn(launch::wad(games / "third.wad", "PWAD", {"MAP02"}));
    profile().files.front() = {.file = launch::wad(games / "first.wad", "PWAD", {"MAP01", "MAP05"}).string()};

    EXPECT_EQ(PortSaves::folder(config), dataHome() / "woof" / "savegames" / "first.wad");
}

TEST_F(PortSavesTest, WoofFilesSavesUnderAWadInsideAZip) {
    on("/games/woof");

    const std::string inner = launch::slurp(launch::wad(games / "inner.wad", "PWAD", {"MAP01"}));

    launch::write(games / "pack.zip",
                  ports::zip({
                          {.name = "readme.txt", .bytes = "x"},
                          {.name = "sub/deep.wad", .bytes = inner},
                          {.name = "MYMAPS.WAD", .bytes = inner},
                  }));
    addOn(games / "pack.zip");

    EXPECT_EQ(PortSaves::folder(config), dataHome() / "woof" / "savegames" / "MYMAPS.WAD");
}

TEST_F(PortSavesTest, WoofKeepsSavesFlatWhenSomeAreAlreadyThere) {
    on("/games/woof");
    launch::write(dataHome() / "woof" / "WOOFSAV0.DSG", "x");

    EXPECT_EQ(PortSaves::folder(config), dataHome() / "woof");
    EXPECT_EQ(PortSaves::saves(config), (Strings{"WOOFSAV0.DSG"}));
}

TEST_F(PortSavesTest, WoofFollowsOrganizeSavefilesInItsCfg) {
    on("/games/woof");
    launch::write(dataHome() / "woof" / "woofsav0.dsg", "x");
    launch::write(dataHome() / "woof" / "woof.cfg", "screenblocks 10\norganize_savefiles   1\n");

    EXPECT_EQ(PortSaves::folder(config), dataHome() / "woof" / "savegames" / "DOOM2.WAD");

    launch::write(dataHome() / "woof" / "woof.cfg", "organize_savefiles 0\n");
    fs::remove(dataHome() / "woof" / "woofsav0.dsg");

    EXPECT_EQ(PortSaves::folder(config), dataHome() / "woof");
}

TEST_F(PortSavesTest, NuggetFollowsSavegameDirInItsCfg) {
    on("/games/nugget-doom");
    launch::write(dataHome() / "nugget-doom" / "nugget-doom.cfg",
                  "savegame_dir \"" + (games / "nugget").string() + "\"\n");
    launch::write(games / "nugget" / "DOOM2.WAD" / "nuggsav3.dsg", "x");

    EXPECT_EQ(PortSaves::folder(config), games / "nugget" / "DOOM2.WAD");
    EXPECT_EQ(PortSaves::saves(config), (Strings{"nuggsav3.dsg"}));
}

TEST_F(PortSavesTest, CherryListsItsSlotsAndAutosaveButNotThePeriodicOnes) {
    on("/games/cherry-doom");

    const fs::path folder = dataHome() / "cherry-doom" / "savegames" / "DOOM2.WAD";

    launch::write(folder / "chersav1.dsg", "x");
    launch::write(folder / "autosav1.dsg", "x");
    launch::write(folder / "autosave.dsg", "x");
    launch::write(folder / "woofsav2.dsg", "x");
    aged({folder / "chersav1.dsg", folder / "autosav1.dsg", folder / "autosave.dsg", folder / "woofsav2.dsg"});

    EXPECT_EQ(PortSaves::folder(config), folder);
    EXPECT_EQ(PortSaves::saves(config), (Strings{"autosave.dsg", "chersav1.dsg"}));
}

TEST_F(PortSavesTest, CherryFollowsSavegameDirInItsCfg) {
    on("/games/cherry-doom");
    launch::write(dataHome() / "cherry-doom" / "cherry-doom.cfg",
                  "savegame_dir \"" + (games / "cherry").string() + "\"\n");
    launch::write(games / "cherry" / "DOOM2.WAD" / "chersav3.dsg", "x");

    EXPECT_EQ(PortSaves::folder(config), games / "cherry" / "DOOM2.WAD");
    EXPECT_EQ(PortSaves::saves(config), (Strings{"chersav3.dsg"}));
}

TEST_F(PortSavesTest, WoofReadsNoSavegameDir) {
    on("/games/woof");
    launch::write(dataHome() / "woof" / "woof.cfg", "savegame_dir \"" + (games / "woof").string() + "\"\n");

    EXPECT_EQ(PortSaves::folder(config), dataHome() / "woof" / "savegames" / "DOOM2.WAD");
}

TEST_F(PortSavesTest, WoofLabelsItsAutosaveAndItsSlots) {
    on("/games/woof");

    EXPECT_EQ(PortSaves::slotLabel(config, Dialect::of(config), "autosave.dsg"), "Auto Save");
    EXPECT_EQ(PortSaves::slotLabel(config, Dialect::of(config), "woofsav3.dsg"), "Slot 3");
}

TEST_F(PortSavesTest, WoofLeavesOutASavePastItsLastSlotAndKeepsTheAutosave) {
    on("/games/woof");

    const Dialect::Traits traits = Dialect::of(config);
    const std::string past = "woofsav" + std::to_string(traits.lastSlot + 1) + ".dsg";
    const std::string last = "woofsav" + std::to_string(traits.lastSlot) + ".dsg";
    const auto put = [&past, &last](const fs::path &folder) {
        const std::vector<fs::path> files = {folder / last, folder / past, folder / "autosave.dsg"};

        for (const fs::path &file : files) {
            launch::write(file, "x");
        }

        aged(files);
    };

    ASSERT_LT(traits.lastSlot, Dialect::Traits{}.lastSlot);
    put(dataHome() / "woof" / "savegames" / "DOOM2.WAD");

    EXPECT_TRUE(Storage::savesFromPort(config));
    EXPECT_EQ(Storage::saves(config), (Strings{"autosave.dsg", last}));

    profile().set(Switch::sharedConfig, false);
    put(Storage::saveDirectory(config));

    EXPECT_FALSE(Storage::savesFromPort(config));
    EXPECT_EQ(Storage::saves(config), (Strings{"autosave.dsg", last}));
}
#endif
