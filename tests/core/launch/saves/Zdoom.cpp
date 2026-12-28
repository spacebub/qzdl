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
#include <utility>

#include <gtest/gtest.h>

#include "ttk/system/Env.h"

#include "PortSavesTest.h"
#include "core/launch/Arguments.h"
#include "core/launch/PortSaves.h"
#include "core/launch/Storage.h"

#ifdef __linux__
#include "support/FlatpakApp.h"
#endif

#ifndef _WIN32
using namespace launch;

TEST_F(PortSavesTest, GzdoomListsTheSavesOfThisGameFromEveryGameFolder) {
    const fs::path root = home() / ".config" / "gzdoom" / "savegames";

    zds(root / "doom.id.doom2.commercial" / "save00.zds", "DOOM2.WAD");
    zds(root / "doom.id.doom2.commercial" / "auto00.zds", "doom2.wad");
    zds(root / "doom.id.doom1.ultimate" / "save00.zds", "DOOM.WAD");
    zds(root / "loose.zds", "DOOM2.WAD");
    aged({
            root / "loose.zds",
            root / "doom.id.doom2.commercial" / "save00.zds",
            root / "doom.id.doom2.commercial" / "auto00.zds",
            root / "doom.id.doom1.ultimate" / "save00.zds",
    });

    EXPECT_EQ(PortSaves::folder(config), root);
    EXPECT_EQ(PortSaves::saves(config),
              (Strings{"doom.id.doom2.commercial/auto00.zds", "doom.id.doom2.commercial/save00.zds", "loose.zds"}));
}

TEST_F(PortSavesTest, UzdoomLeavesItsNetgameFolderOut) {
    on("/games/uzdoom");

    const fs::path root = dataHome() / "games" / "uzdoom" / "savegames";

    zds(root / "doom.id.doom2.commercial" / "save00.zds", "DOOM2.WAD");
    zds(root / "netgame" / "doom.id.doom2.commercial" / "coop.zds", "DOOM2.WAD");
    zds(root / "netgame" / "coop.zds", "DOOM2.WAD");

    EXPECT_EQ(PortSaves::folder(config), root);
    EXPECT_EQ(PortSaves::saves(config), (Strings{"doom.id.doom2.commercial/save00.zds"}));
}

#ifdef __linux__
TEST_F(PortSavesTest, AUzdoomFlatpakKeepsItsSavesInItsSandbox) {
    on("/var/lib/flatpak/exports/bin/org.zdoom.UZDoom");

    EXPECT_EQ(PortSaves::folder(config),
              home() / ".var" / "app" / "org.zdoom.UZDoom" / "data" / "games" / "uzdoom" / "savegames");
}
#endif

TEST_F(PortSavesTest, ASaveDirInTheIniMovesTheZdoomSaves) {
    on("/games/uzdoom");
    ttk::Env::set("DOOMSAVEDIR", "elsewhere");

    launch::write(configHome() / "uzdoom" / "uzdoom.ini", "[GlobalSettings]\nsave_dir=~/Saves/$DOOMSAVEDIR\n");

    EXPECT_EQ(PortSaves::folder(config), home() / "Saves" / "elsewhere");
}

TEST_F(PortSavesTest, ASaveDirTakesTheProgramFolderForProgdir) {
    on(games / "gzdoom");
    launch::write(home() / ".config" / "gzdoom" / "gzdoom.ini", "[GlobalSettings]\nsave_dir=$PROGDIR/saves$\n");

    EXPECT_EQ(PortSaves::folder(config), games / "saves$");
}

TEST_F(PortSavesTest, ASaveInAnotherGameFolderIsReachedFromThePortsOwn) {
    const fs::path root = home() / ".config" / "gzdoom" / "savegames";

    zds(root / "doom.id.doom2.unity" / "save00.zds", "DOOM2.WAD");
    zds(root / "loose.zds", "DOOM2.WAD");

    EXPECT_EQ(PortSaves::loadName(config, root / "doom.id.doom2.unity" / "save00.zds"),
              "../doom.id.doom2.unity/save00.zds");
    EXPECT_EQ(PortSaves::loadName(config, root / "loose.zds"), "");
    EXPECT_EQ(PortSaves::loadName(config, "/elsewhere/save.zds"), "");
}

TEST_F(PortSavesTest, ALaunchOnThePortsSettingsLoadsWithoutASaveFolder) {
    const fs::path root = home() / ".config" / "gzdoom" / "savegames";

    zds(root / "doom.id.doom2.commercial" / "save02.zds", "DOOM2.WAD");
    profile().save = {.enabled = true, .file = "doom.id.doom2.commercial/save02.zds"};

    const Strings args = Arguments::of(config);
    const auto loads = std::ranges::find(args, "-loadgame");

    ASSERT_NE(loads, args.end());
    ASSERT_NE(loads + 1, args.end());
    EXPECT_EQ(*(loads + 1), "../doom.id.doom2.commercial/save02.zds");
    EXPECT_EQ(std::ranges::find(args, "-savedir"), args.end());
}

TEST_F(PortSavesTest, GzdoomSavesInSavegamesFrom4_11AndInItsConfigFolderBefore) {
    const fs::path own = home() / ".config" / "gzdoom";

    for (const auto &[version, root] : {
                 std::pair{"", own / "savegames"},
                 std::pair{"4.12.1", own / "savegames"},
                 std::pair{"4.11.0", own / "savegames"},
                 std::pair{"4.9.0", own},
                 std::pair{"4.8.0", own},
                 std::pair{"4.4.0", own},
                 std::pair{"4.3.3", own},
         }) {
        config.engines.front().version = version;

        EXPECT_EQ(PortSaves::folder(config), root) << version;
    }
}

TEST_F(PortSavesTest, Gzdoom4_9KeepsAFolderPerGameInItsConfigFolder) {
    config.engines.front().version = "4.9.0";

    const fs::path root = home() / ".config" / "gzdoom";

    zds(root / "doom.id.doom2.commercial" / "save00.zds", "DOOM2.WAD");
    zds(root / "doom.id.doom1.ultimate" / "save00.zds", "DOOM.WAD");
    zds(root / "loose.zds", "DOOM2.WAD");
    aged({root / "loose.zds", root / "doom.id.doom2.commercial" / "save00.zds"});

    EXPECT_EQ(PortSaves::saves(config), (Strings{"doom.id.doom2.commercial/save00.zds", "loose.zds"}));
    EXPECT_EQ(PortSaves::loadName(config, root / "doom.id.doom2.commercial" / "save00.zds"),
              "../doom.id.doom2.commercial/save00.zds");
}

TEST_F(PortSavesTest, GzdoomBefore4_9KeepsSavesFlatAndLoadsThemByPath) {
    const fs::path root = home() / ".config" / "gzdoom";

    zds(root / "doom.id.doom2.commercial" / "save00.zds", "DOOM2.WAD");
    zds(root / "save01.zds", "DOOM2.WAD");
    profile().save = {.enabled = true, .file = "save01.zds"};

    for (const char *version : {"4.8.0", "4.4.0", "4.3.3"}) {
        config.engines.front().version = version;

        EXPECT_EQ(PortSaves::saves(config), (Strings{"save01.zds"})) << version;
        EXPECT_EQ(PortSaves::loadName(config, root / "doom.id.doom2.commercial" / "save00.zds"), "") << version;

        const Strings args = Arguments::of(config);
        const auto loads = std::ranges::find(args, "-loadgame");

        ASSERT_NE(loads, args.end()) << version;
        ASSERT_NE(loads + 1, args.end()) << version;
        EXPECT_EQ(*(loads + 1), (root / "save01.zds").string()) << version;
    }
}

TEST_F(PortSavesTest, Uzdoom4_14_3KeepsTheSaveRootButHasNoNetgameFolder) {
    on("/games/uzdoom");

    const fs::path root = dataHome() / "games" / "uzdoom" / "savegames";

    EXPECT_EQ(Storage::netgameSaveFolder(config), root / "netgame");

    config.engines.front().version = "4.14.3";

    zds(root / "doom.id.doom2.commercial" / "save00.zds", "DOOM2.WAD");

    EXPECT_EQ(PortSaves::folder(config), root);
    EXPECT_EQ(PortSaves::saves(config), (Strings{"doom.id.doom2.commercial/save00.zds"}));
    EXPECT_EQ(Storage::netgameSaveFolder(config), fs::path());
}

TEST_F(PortSavesTest, VkdoomSortsItsSavesByGameUnderItsConfigFolder) {
    on("/games/vkdoom");

    const fs::path root = home() / ".config" / "vkdoom" / "savegames";

    zds(root / "doom.id.doom2.commercial" / "save00.zds", "DOOM2.WAD");
    zds(root / "doom.id.doom1.ultimate" / "save00.zds", "DOOM.WAD");

    EXPECT_EQ(PortSaves::folder(config), root);
    EXPECT_EQ(PortSaves::saves(config), (Strings{"doom.id.doom2.commercial/save00.zds"}));
    EXPECT_EQ(PortSaves::loadName(config, root / "doom.id.doom2.commercial" / "save00.zds"),
              "../doom.id.doom2.commercial/save00.zds");
}

TEST_F(PortSavesTest, ASaveDirInTheVkdoomIniMovesItsSaves) {
    on("/games/vkdoom");
    launch::write(home() / ".config" / "vkdoom" / "vkdoom.ini", "[GlobalSettings]\nsave_dir=~/Saves\n");

    EXPECT_EQ(PortSaves::folder(config), home() / "Saves");
}

TEST_F(PortSavesTest, LzdoomAndQzdoomHaveNoFolder) {
    on("/games/lzdoom");

    EXPECT_EQ(PortSaves::folder(config), fs::path());

    on("/games/qzdoom");

    EXPECT_EQ(PortSaves::folder(config), fs::path());
}

TEST_F(PortSavesTest, ZdoomReadsTheGameFromThePngText) {
    on("/games/zdoom");

    const fs::path root = home() / ".config" / "zdoom";

    png(root / "save0.zds", "DOOM2.WAD");
    png(root / "save1.zds", "TNT.WAD");
    launch::write(root / "broken.zds", "not a png");

    EXPECT_EQ(PortSaves::folder(config), root);
    EXPECT_EQ(PortSaves::saves(config), (Strings{"save0.zds"}));
}

TEST_F(PortSavesTest, ZdoomBefore2_7_0SavesInItsHomeDotFolder) {
    on("/games/zdoom");

    for (const char *version : {"2.6.1", "2.6.0", "2.5.0"}) {
        config.engines.front().version = version;

        EXPECT_EQ(PortSaves::folder(config), home() / ".zdoom") << version;
    }

    for (const char *version : {"2.7.0", "2.7.1", "2.8.0", ""}) {
        config.engines.front().version = version;

        EXPECT_EQ(PortSaves::folder(config), home() / ".config" / "zdoom") << version;
    }
}

TEST_F(PortSavesTest, ZdoomReadsTheSaveDirFromTheIniItsReleaseKeeps) {
    on("/games/zdoom");
    launch::write(home() / ".zdoom" / "zdoom.ini", "[GlobalSettings]\nsave_dir=~/Saves/old\n");
    launch::write(home() / ".config" / "zdoom" / "zdoom.ini", "[GlobalSettings]\nsave_dir=~/Saves/new\n");

    config.engines.front().version = "2.6.1";

    EXPECT_EQ(PortSaves::folder(config), home() / "Saves" / "old");

    config.engines.front().version = "2.7.0";

    EXPECT_EQ(PortSaves::folder(config), home() / "Saves" / "new");
}

TEST_F(PortSavesTest, ZandronumKeepsItsSavesBesideItsIni) {
    on("/usr/bin/zandronum");

    EXPECT_EQ(PortSaves::folder(config), home() / ".config" / "zandronum");
}

#ifdef __linux__
TEST_F(PortSavesTest, TheGzdoomAndZandronumFlatpaksKeepSavesInTheSandbox) {
    const fs::path apps = home() / ".var" / "app";

    on("/var/lib/flatpak/exports/bin/org.zdoom.GZDoom");

    EXPECT_EQ(PortSaves::folder(config), apps / "org.zdoom.GZDoom" / ".config" / "gzdoom" / "savegames");

    on("/var/lib/flatpak/exports/bin/com.zandronum.Zandronum");

    EXPECT_EQ(PortSaves::folder(config), apps / "com.zandronum.Zandronum" / ".config" / "zandronum");
}

TEST_F(PortSavesTest, AZdoomFlatpakReadsTheIniInTheSandbox) {
    on("/var/lib/flatpak/exports/bin/com.zandronum.Zandronum");
    launch::write(home() / ".config" / "zandronum" / "zandronum.ini", "[GlobalSettings]\nsave_dir=/host\n");
    launch::write(home() / ".var" / "app" / "com.zandronum.Zandronum" / ".config" / "zandronum" / "zandronum.ini",
                  "[GlobalSettings]\nsave_dir=/sandboxed\n");

    EXPECT_EQ(PortSaves::folder(config), fs::path("/sandboxed"));
}
#endif

TEST_F(PortSavesTest, SkulltagSavesInATildeFolderWhereItRuns) {
    on(games / "skulltag");

    // A profile on the settings of the port still runs in its own folder.
    ASSERT_FALSE(Storage::profileDirectory(profile()).empty());

    const fs::path root = Storage::profileDirectory(profile()) / "~.skulltag";

    png(root / "save0.zds", "DOOM2.WAD");
    png(root / "save1.zds", "TNT.WAD");
    launch::write(home() / ".config" / "zandronum" / "zandronum.ini", "[GlobalSettings]\nsave_dir=/elsewhere\n");

    EXPECT_EQ(PortSaves::folder(config), root);
    EXPECT_EQ(PortSaves::saves(config), (Strings{"save0.zds"}));
}

TEST_F(PortSavesTest, ListingSkulltagSavesCreatesNoFolder) {
    on(games / "skulltag");

    const fs::path own = Storage::profileDirectory(profile());

    ASSERT_FALSE(own.empty());
    fs::remove_all(own);

    EXPECT_EQ(PortSaves::folder(config), own / "~.skulltag");
    EXPECT_TRUE(PortSaves::saves(config).empty());
    EXPECT_TRUE(Storage::saves(config).empty());
    EXPECT_FALSE(fs::exists(own));
}

TEST_F(PortSavesTest, SkulltagWithoutAProfileFolderSavesBesideItself) {
    on(games / "skulltag");
    profile().config.clear();

    ASSERT_TRUE(Storage::profileDirectory(profile()).empty());
    EXPECT_EQ(PortSaves::folder(config), games / "~.skulltag");
}

TEST_F(PortSavesTest, SkulltagBefore0_98cSavesInItsHomeDotFolder) {
    on(games / "skulltag");
    config.engines.front().version = "0.98a";

    const fs::path root = home() / ".skulltag";

    png(root / "save0.zds", "DOOM2.WAD");

    EXPECT_EQ(PortSaves::folder(config), root);
    EXPECT_EQ(PortSaves::saves(config), (Strings{"save0.zds"}));
}

TEST_F(PortSavesTest, ASaveDirInTheSkulltagIniMovesItsSaves) {
    on(games / "skulltag");
    launch::write(home() / ".skulltag" / "skulltag.ini", "[GlobalSettings]\nsave_dir=~/Saves\n");

    EXPECT_EQ(PortSaves::folder(config), home() / "Saves");
}

TEST_F(PortSavesTest, SkulltagBefore0_98cReadsNoSaveDir) {
    on(games / "skulltag");
    launch::write(home() / ".skulltag" / "skulltag.ini", "[GlobalSettings]\nsave_dir=~/Saves\n");

    for (const char *version : {"0.98a", "0.97d"}) {
        config.engines.front().version = version;

        EXPECT_EQ(PortSaves::folder(config), home() / ".skulltag") << version;
    }

    config.engines.front().version = "0.98c";

    EXPECT_EQ(PortSaves::folder(config), home() / "Saves");
}

TEST_F(PortSavesTest, SkulltagLoadsASaveByItsPath) {
    on(games / "skulltag");

    const fs::path root = Storage::profileDirectory(profile()) / "~.skulltag";

    png(root / "save3.zds", "DOOM2.WAD");
    profile().save = {.enabled = true, .file = "save3.zds"};

    const Strings args = Arguments::of(config);
    const auto loads = std::ranges::find(args, "-loadgame");

    ASSERT_NE(loads, args.end());
    ASSERT_NE(loads + 1, args.end());
    EXPECT_EQ(*(loads + 1), (root / "save3.zds").string());
}

TEST_F(PortSavesTest, VkdoomSavesInSavegamesFrom25_6_0AndInItsConfigFolderBefore) {
    on("/games/vkdoom");

    const fs::path own = home() / ".config" / "vkdoom";

    for (const auto &[version, root] : {
                 std::pair{"", own / "savegames"},
                 std::pair{"25.6.0", own / "savegames"},
                 std::pair{"0.9", own},
         }) {
        config.engines.front().version = version;

        EXPECT_EQ(PortSaves::folder(config), root) << version;
    }
}
#endif
