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

#include "Launch.h"
#include "core/launch/Dialect.h"
#include "core/launch/KnownPorts.h"
#include "core/launch/PortSaves.h"
#include "core/launch/Storage.h"
#include "saves/PortSavesTest.h"

#ifdef __linux__
#include "support/FlatpakApp.h"
#endif

#ifndef _WIN32
using namespace launch;

#ifdef __linux__
TEST_F(PortSavesTest, AFlatpakLooksForTheDotFolderInTheSandbox) {
    const fs::path app = home() / ".var" / "app" / "io.github.kraflab.dsda-doom";

    on("/var/lib/flatpak/exports/bin/io.github.kraflab.dsda-doom");
    fs::create_directories(home() / ".dsda-doom");

    EXPECT_EQ(PortSaves::folder(config), app / "data" / "dsda-doom" / "dsda_doom_data" / "doom2");

    fs::create_directories(app / ".dsda-doom");

    EXPECT_EQ(PortSaves::folder(config), app / ".dsda-doom" / "dsda_doom_data" / "doom2");
}

TEST_F(PortSavesTest, AFlatpakExportListsTheSavesOfItsPort) {
    on("/var/lib/flatpak/exports/bin/io.github.fabiangreffrath.woof");

    EXPECT_EQ(PortSaves::folder(config),
              home() / ".var" / "app" / "io.github.fabiangreffrath.woof" / "data" / "woof" / "savegames" / "DOOM2.WAD");
}
#endif

TEST_F(PortSavesTest, AnUnknownPortOrAnUnknownProgramUnderDosboxHasNoFolder) {
    on("/games/mystery-engine");

    EXPECT_EQ(PortSaves::folder(config), fs::path());

    on("/games/woof");
    config.engines.front().dosbox = true;

    EXPECT_EQ(PortSaves::folder(config), fs::path());

    config.engines.front().port = Port::Port::boom;

    EXPECT_NE(PortSaves::folder(config), fs::path()) << "a known DOS port saves where it runs";
}

TEST_F(PortSavesTest, AGzdoomFileWithDsdaPickedListsTheSavesOfDsdaDoom) {
    on("/games/gzdoom");
    config.engines.front().port = Port::Port::dsda;

    const fs::path folder = dataHome() / "dsda-doom" / "dsda_doom_data" / "doom2";

    launch::write(folder / "dsda-doom-savegame3.dsg", "x");
    launch::write(folder / "doomsav2.dsg", "x");

    EXPECT_EQ(PortSaves::folder(config), folder);
    EXPECT_EQ(PortSaves::saves(config), (Strings{"dsda-doom-savegame3.dsg"}));
    EXPECT_EQ(PortSaves::loadSlot(config, Dialect::of(config), "dsda-doom-savegame3.dsg"), 3);
    EXPECT_EQ(PortSaves::loadSlot(config, Dialect::of(config), "doomsav2.dsg"), -1);
}

TEST_F(PortSavesTest, ASlotPortLabelsASaveByItsSlot) {
    on("/games/prboom-plus");

    EXPECT_EQ(PortSaves::slotLabel(config, Dialect::of(config), "prboom-plus-savegame3.dsg"), "Slot 3");
    EXPECT_EQ(PortSaves::slotLabel(config, Dialect::of(config), "quick.dsg"), "");
}

TEST_F(PortSavesTest, APortThatLoadsByNameLabelsNoSave) {
    on("/games/gzdoom");

    EXPECT_EQ(PortSaves::slotLabel(config, Dialect::of(config), "save7.zds"), "");
}

TEST_F(PortSavesTest, APickForAnUnknownNameListsTheSavesOfThePickedPort) {
    on("/games/mystery-engine");
    config.engines.front().port = Port::Port::prboomPlus;

    EXPECT_EQ(PortSaves::folder(config), dataHome() / "prboom-plus");

    config.engines.front().port = Port::Port::eternity;

    EXPECT_EQ(PortSaves::folder(config), configHome() / "eternity" / "user" / "doom2");

    config.engines.front().port = Port::Port::boom;

    EXPECT_EQ(PortSaves::folder(config), fs::path());
}

TEST_F(PortSavesTest, APickedPortListsItsOwnSaves) {
    on("/games/nugget-doom");
    config.engines.front().port = Port::Port::woof;

    EXPECT_EQ(PortSaves::folder(config), dataHome() / "woof" / "savegames" / "DOOM2.WAD");

    on("/games/woof");
    config.engines.front().port = Port::Port::cherry;

    EXPECT_EQ(PortSaves::folder(config), dataHome() / "cherry-doom" / "savegames" / "DOOM2.WAD");
}

TEST_F(PortSavesTest, NyanDoomPickedForAnUnknownNameListsNyanSaves) {
    on("/games/mystery-engine");
    config.engines.front().port = Port::Port::nyan;

    const fs::path folder = dataHome() / "nyan-doom" / "nyan_doom_data" / "doom2";

    launch::write(folder / "nyan-doom-savegame2.dsg", "x");
    launch::write(folder / "dsda-doom-savegame3.dsg", "x");

    EXPECT_EQ(PortSaves::folder(config), folder);
    EXPECT_EQ(PortSaves::saves(config), (Strings{"nyan-doom-savegame2.dsg"}));
}

TEST_F(PortSavesTest, AProfileOnThePortsSettingsListsThePortsSaves) {
    const fs::path root = home() / ".config" / "gzdoom" / "savegames";

    zds(root / "doom.id.doom2.commercial" / "save02.zds", "DOOM2.WAD");
    profile().save.file = "doom.id.doom2.commercial/save02.zds";

    EXPECT_EQ(Storage::saveFolder(config), root);
    EXPECT_EQ(Storage::saves(config), (Strings{"doom.id.doom2.commercial/save02.zds"}));
    EXPECT_EQ(Storage::saveFile(config), root / "doom.id.doom2.commercial" / "save02.zds");
    EXPECT_EQ(Storage::loadName(Storage::saveFile(config), Dialect::SaveNames::name), "save02.zds");
    EXPECT_EQ(Storage::saveTrouble(config), "");
}

TEST_F(PortSavesTest, ProfileConfigsOffListsThePortsSavesToo) {
    profile().set(Switch::sharedConfig, false);
    config.general.profileConfigs = false;

    EXPECT_EQ(Storage::saveFolder(config), home() / ".config" / "gzdoom" / "savegames");
}

TEST_F(PortSavesTest, AProfileWithItsOwnSettingsKeepsItsOwnFolder) {
    profile().set(Switch::sharedConfig, false);

    EXPECT_EQ(Storage::saveFolder(config), Storage::saveDirectory(config));
    EXPECT_NE(Storage::saveFolder(config), home() / ".config" / "gzdoom" / "savegames");
}
#endif
