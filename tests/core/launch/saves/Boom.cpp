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

#include <filesystem>
#include <string>

#include <gtest/gtest.h>

#include "ttk/system/Env.h"

#include "PortSavesTest.h"
#include "core/launch/Dialect.h"
#include "core/launch/PortSaves.h"

#ifndef _WIN32
using namespace launch;

TEST_F(PortSavesTest, PrboomListsOnlyTheSavesItCanLoadBySlot) {
    on("/games/prboom-plus");

    const fs::path root = dataHome() / "prboom-plus";

    launch::write(root / "prboom-plus-savegame3.dsg", "x");
    launch::write(root / "demosav1.dsg", "x");
    launch::write(root / "prboom-plus-savegame.dsg", "x");

    EXPECT_EQ(PortSaves::folder(config), root);
    EXPECT_EQ(PortSaves::saves(config), (Strings{"prboom-plus-savegame3.dsg"}));
}

TEST_F(PortSavesTest, PrboomTakesAnOldFolderInTheHomeFirst) {
    on("/games/prboom-plus");
    fs::create_directories(home() / ".prboom-plus");

    EXPECT_EQ(PortSaves::folder(config), home() / ".prboom-plus");

    fs::remove_all(home() / ".prboom-plus");
}

TEST_F(PortSavesTest, PrboomPlusBefore2_6_66AlwaysKeepsItsHomeDotFolder) {
    on("/games/prboom-plus");
    config.engines.front().version = "2.6.2";

    EXPECT_EQ(PortSaves::folder(config), home() / ".prboom-plus");

    config.engines.front().version = "2.6.66";

    EXPECT_EQ(PortSaves::folder(config), dataHome() / "prboom-plus");
}

TEST_F(PortSavesTest, TheOriginalPrboomListsItsSavesInItsHomeDotFolder) {
    for (const char *file : {"/games/prboom", "/games/glboom"}) {
        on(file);

        const fs::path root = home() / ".prboom";

        launch::write(root / "prbmsav3.dsg", "x");
        launch::write(root / "prboom-plus-savegame4.dsg", "x");
        launch::write(root / "prbmsav.dsg", "x");

        EXPECT_EQ(PortSaves::folder(config), root) << file;
        EXPECT_EQ(PortSaves::saves(config), (Strings{"prbmsav3.dsg"})) << file;
        EXPECT_EQ(PortSaves::slotLabel(config, Dialect::of(config), "prbmsav3.dsg"), "Slot 3") << file;
    }
}

TEST_F(PortSavesTest, PrboomFollowsDoomsavedir) {
    on("/games/prboom-plus");
    ttk::Env::set("DOOMSAVEDIR", (games / "saves").string().c_str());

    EXPECT_EQ(PortSaves::folder(config), games / "saves");
}

TEST_F(PortSavesTest, ABoomPortLeavesAnAutosaveOut) {
    on("/games/prboom-plus");

    const fs::path folder = home() / ".prboom-plus";

    launch::write(folder / "prboom-plus-savegame0.dsg", "x");
    launch::write(folder / "autosave.dsg", "x");

    EXPECT_EQ(PortSaves::saves(config), (Strings{"prboom-plus-savegame0.dsg"}));
}
#endif
