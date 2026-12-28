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

#include <gtest/gtest.h>

#include "PortSavesTest.h"
#include "core/launch/Arguments.h"
#include "core/launch/PortSaves.h"
#include "core/launch/Storage.h"

#ifndef _WIN32
using namespace launch;

TEST_F(PortSavesTest, HelionReadsTheGameFromTheSaveJson) {
    on("/games/Helion-1.1.0.0-x86_64.AppImage");

    const fs::path root = configHome() / "Helion";

    hsg(root / "savegame0.hsg", "doom2.wad");
    hsg(root / "savegame1.hsg", "plutonia.wad");

    EXPECT_EQ(PortSaves::folder(config), root);
    EXPECT_EQ(PortSaves::saves(config), (Strings{"savegame0.hsg"}));
}

TEST_F(PortSavesTest, HelionPrefersALowercaseFolderThatIsThere) {
    on("/games/helion");
    fs::create_directories(configHome() / "helion");

    EXPECT_EQ(PortSaves::folder(config), configHome() / "helion");
}

TEST_F(PortSavesTest, APortableHelionKeepsEverythingBesideItself) {
    on(games / "helion");
    launch::write(games / "config.ini", "");

    EXPECT_EQ(PortSaves::folder(config), games);
}

TEST_F(PortSavesTest, HelionBefore0_9_7_0SavesBesideItself) {
    on(games / "helion");

    for (const char *version : {"0.9.6.1", "0.9.4.0", "0.9.0.0"}) {
        config.engines.front().version = version;

        EXPECT_EQ(PortSaves::folder(config), games) << version;
    }

    config.engines.front().version = "";

    EXPECT_EQ(PortSaves::folder(config), configHome() / "Helion");

    // 0.9.7.0 and 0.9.8.0 make a lowercase folder on their first run.
    fs::create_directories(configHome() / "helion");

    for (const char *version : {"0.9.8.0", "0.9.7.0"}) {
        config.engines.front().version = version;

        EXPECT_EQ(PortSaves::folder(config), configHome() / "helion") << version;
    }
}

TEST_F(PortSavesTest, HelionWithoutASaveFolderLoadsASaveBesideItselfByName) {
    on(games / "helion");
    config.engines.front().version = "0.9.2.8";
    profile().set(Switch::sharedConfig, false);
    hsg(games / "savegame0.hsg", "doom2.wad");
    profile().save = {.enabled = true, .file = "savegame0.hsg"};

    const Strings args = Arguments::of(config);

    EXPECT_EQ(Storage::saveFolder(config), games);
    EXPECT_EQ(Storage::saves(config), (Strings{"savegame0.hsg"}));
    EXPECT_FALSE(std::ranges::search(args, Strings{"-loadgame", "savegame0.hsg"}).empty());
    EXPECT_EQ(std::ranges::find(args, "-savedir"), args.end());

    config.engines.front().version = "0.9.2.9";

    const Strings handed = Arguments::of(config);

    EXPECT_EQ(Storage::saveFolder(config), Storage::saveDirectory(config));
    EXPECT_NE(std::ranges::find(handed, "-savedir"), handed.end());
}
#endif
