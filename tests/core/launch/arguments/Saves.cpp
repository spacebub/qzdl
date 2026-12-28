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
#include <string>
#include <utility>

#include <gtest/gtest.h>

#include "ArgumentsTest.h"
#include "core/launch/Arguments.h"
#include "core/launch/Storage.h"
#include "support/Sandbox.h"

using namespace launch;

TEST_F(ArgumentsOf, AZdoomPortLoadsASaveByName) {
    Config config = on("gzdoom");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).save = {.enabled = true, .file = "save3.zds"};
    savedInProfile("save3.zds");

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "save3.zds"}));
}

TEST_F(ArgumentsOf, ZdoomLoadsASaveByPath) {
    Config config = on("zdoom");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).save = {.enabled = true, .file = "save3.zds"};
    savedInProfile("save3.zds");

    EXPECT_TRUE(contains(Arguments::of(config),
                         {"-loadgame", (launch::profiles() / "alpha" / "saves" / "save3.zds").string()}));
}

TEST_F(ArgumentsOf, ABoomPortLoadsASaveBySlot) {
    Config config = on("prboom-plus");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).save = {.enabled = true, .file = "prboom-plus-savegame4.dsg"};
    savedInProfile("prboom-plus-savegame4.dsg");

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "4"}));
}

TEST_F(ArgumentsOf, ANuggetPeriodicAutosaveIsNotLoadedBySlot) {
    Config config = on("nugget-doom");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).save = {.enabled = true, .file = "autosav3.dsg"};
    savedInProfile("autosav3.dsg");

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
}

TEST_F(ArgumentsOf, WoofLoadsItsAutosaveAsSlot255) {
    Config config = on("woof");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).save = {.enabled = true, .file = "autosave.dsg"};
    savedInProfile("autosave.dsg");

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "255"}));
}

TEST_F(ArgumentsOf, ABoomPortDoesNotLoadAnAutosave) {
    Config config = on("prboom-plus");

    profile(config).save = {.enabled = true, .file = saved("autosave.dsg")};

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
}

TEST_F(ArgumentsOf, ASaveWithoutASlotNumberIsNotLoadedBySlot) {
    Config config = on("prboom-plus");

    profile(config).save = {.enabled = true, .file = saved("quick.dsg")};

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
}

TEST_F(ArgumentsOf, DsdaLoadsASaveBySlotUpTo118) {
    Config config = on("dsda-doom");

    profile(config).save = {.enabled = true, .file = saved("dsda-doom-savegame118.dsg")};

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "118"}));

    profile(config).save.file = saved("dsda-doom-savegame119.dsg");

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
}

TEST_F(ArgumentsOf, ThePrboomLineLoadsASaveBySlotUpTo255) {
    for (const auto &[file, prefix] :
         {std::pair{"prboom-plus", "prboom-plus-savegame"}, std::pair{"prboom", "prbmsav"}}) {
        Config config = on(file);

        profile(config).save = {.enabled = true, .file = saved(std::string(prefix) + "255.dsg")};

        EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "255"})) << file;

        profile(config).save.file = saved(std::string(prefix) + "256.dsg");

        EXPECT_FALSE(has(Arguments::of(config), "-loadgame")) << file << ": the slot would wrap to 0";
    }
}

TEST_F(ArgumentsOf, TheOriginalPrboomLoadsOnlyItsOwnSaves) {
    Config config = on("prboom");

    profile(config).save = {.enabled = true, .file = saved("prbmsav3.dsg")};

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "3"}));

    profile(config).save.file = saved("prboom-plus-savegame3.dsg");

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
}

TEST_F(ArgumentsOf, TheWoofLineLoadsASaveBySlotUpTo77) {
    for (const auto &[file, prefix] :
         {std::pair{"woof", "woofsav"}, std::pair{"nugget-doom", "nuggsav"}, std::pair{"cherry-doom", "chersav"}}) {
        Config config = on(file);

        profile(config).save = {.enabled = true, .file = saved(std::string(prefix) + "77.dsg")};

        EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "77"})) << file;

        profile(config).save.file = saved(std::string(prefix) + "78.dsg");

        EXPECT_FALSE(has(Arguments::of(config), "-loadgame")) << file;
    }
}

TEST_F(ArgumentsOf, WoofBefore15LoadsAnySlotAndNoAutosave) {
    Config config = on("woof");

    config.engines.front().version = "10.2.0";
    profile(config).save = {.enabled = true, .file = saved("woofsav78.dsg")};

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "78"}));

    profile(config).save.file = saved("autosave.dsg");

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));

    config.engines.front().version = "15.0.0";

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "255"}));
}

TEST_F(ArgumentsOf, CherryLoadsItsOwnSlotsAndItsAutosave) {
    Config config = on("cherry-doom");

    profile(config).save = {.enabled = true, .file = saved("chersav4.dsg")};

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "4"}));

    profile(config).save.file = saved("autosave.dsg");

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "255"}));

    for (const char *other : {"autosav3.dsg", "woofsav4.dsg"}) {
        profile(config).save.file = saved(other);

        EXPECT_FALSE(has(Arguments::of(config), "-loadgame")) << other;
    }
}

TEST_F(ArgumentsOf, DsdaIsHandedASaveOnlyByTheReleasesThatLoadOne) {
    Config config = on("dsda-doom");

    profile(config).save = {.enabled = true, .file = saved("dsda-doom-savegame4.dsg")};

    for (const char *version : {"", "0.30.0", "0.21.2", "0.21.1"}) {
        config.engines.front().version = version;

        EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "4"})) << version;
    }

    for (const char *version : {"0.28.0", "0.27.0", "0.26.0", "0.25.0", "0.22.3"}) {
        config.engines.front().version = version;

        EXPECT_FALSE(has(Arguments::of(config), "-loadgame")) << version;
    }
}

TEST_F(ArgumentsOf, ASaveStaysPickedForTheReleasesThatLoadNone) {
    Config config = on("dsda-doom");

    config.engines.front().version = "0.28.0";
    profile(config).save = {.enabled = true, .file = saved("dsda-doom-savegame4.dsg")};

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
    EXPECT_TRUE(profile(config).save.enabled);
    EXPECT_EQ(Storage::saveTrouble(config), "");

    config.engines.front().version = "0.30.0";

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "4"}));
}

TEST_F(ArgumentsOf, NyanDoomIsHandedASaveOnlyFrom1_6_1) {
    Config config = on("nyan-doom");

    profile(config).save = {.enabled = true, .file = saved("nyan-doom-savegame4.dsg")};

    for (const char *version : {"", "1.6.2", "1.6.1"}) {
        config.engines.front().version = version;

        EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "4"})) << version;
    }

    for (const char *version : {"1.6.0", "1.2.1", "1.1.0"}) {
        config.engines.front().version = version;

        EXPECT_FALSE(has(Arguments::of(config), "-loadgame")) << version;
    }
}

TEST_F(ArgumentsOf, NyanDoomLoadsBySlotLikeDsda) {
    Config config = on("nyan-doom");

    profile(config).save = {.enabled = true, .file = saved("nyan-doom-savegame3.dsg")};

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "3"}));
}

TEST_F(ArgumentsOf, DsdaRecordingLoadsNoSave) {
    Config config = on("dsda-doom");

    profile(config).config = "alpha.cfg";
    profile(config).save = {.enabled = true, .file = saved("dsda-doom-savegame1.dsg")};
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
}

TEST_F(ArgumentsOf, ADisabledSaveIsNotLoaded) {
    Config config = on("gzdoom");

    profile(config).save = {.enabled = false, .file = saved("save3.zds")};

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
}

TEST_F(ArgumentsOf, AMissingSaveInTheProfileFolderIsNotLoaded) {
    Config config = on("gzdoom");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).save = {.enabled = true, .file = "save3.zds"};

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
}

TEST_F(ArgumentsOf, AMissingAbsoluteSaveIsNotLoaded) {
    Config config = on("gzdoom");

    profile(config).save = {.enabled = true, .file = (tests::Sandbox::root() / "launch" / "gone.zds").string()};

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
}

TEST_F(ArgumentsOf, AMissingSaveBySlotIsNotLoaded) {
    Config config = on("prboom-plus");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).save = {.enabled = true, .file = "prboom-plus-savegame4.dsg"};

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
}

TEST_F(ArgumentsOf, AMissingSaveLeavesTheNetgameSaveToLoad) {
    Config config = on("uzdoom");

    profile(config).save = {.enabled = true, .file = (tests::Sandbox::root() / "launch" / "gone.zds").string()};
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.players = 2;
    profile(config).multiplayer.savegame = "net.zds";

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "net.zds"}));
}

TEST_F(ArgumentsOf, ADemoTakesThePlaceOfTheSave) {
    Config config = on("gzdoom");

    profile(config).save = {.enabled = true, .file = saved("save3.zds")};
    profile(config).replay = {.mode = ReplayMode::Play, .file = rooted("/demos/a.lmp")};

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
}

TEST_F(ArgumentsOf, TheNetgameFollowsTheSaveAndPrecedesAlwaysAdd) {
    Config config = on("gzdoom");

    config.general.alwaysAdd = "-nomusic";
    profile(config).save = {.enabled = true, .file = saved("save3.zds")};
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.players = 2;
    profile(config).multiplayer.savegame = "net.zds";

    const Strings args = Arguments::of(config);

    EXPECT_LT(at(args, "-loadgame"), at(args, "-host"));
    EXPECT_LT(at(args, "-host"), at(args, "-nomusic"));
    EXPECT_EQ(std::ranges::count(args, "-loadgame"), 1) << "only the first -loadgame is read";
}

TEST_F(ArgumentsOf, UzdoomHostingLoadsTheNetgameSaveInPlaceOfTheProfileSave) {
    Config config = on("uzdoom");

    profile(config).save = {.enabled = true, .file = saved("save3.zds")};
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.players = 2;
    profile(config).multiplayer.savegame = "net.zds";

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(contains(args, {"-loadgame", "net.zds"}));
    EXPECT_EQ(std::ranges::count(args, "-loadgame"), 1);
}

TEST_F(ArgumentsOf, UzdoomJoiningLoadsNoProfileSave) {
    Config config = on("uzdoom");

    profile(config).save = {.enabled = true, .file = saved("save3.zds")};
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.host = "10.0.0.9";

    EXPECT_FALSE(has(Arguments::of(config), "-loadgame"));
}

TEST_F(ArgumentsOf, UzdoomHostingForOneLoadsTheProfileSave) {
    Config config = on("uzdoom");

    profile(config).save = {.enabled = true, .file = saved("save3.zds")};
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.players = 1;

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "save3.zds"}));
}

TEST_F(ArgumentsOf, UzdoomJoiningNowhereLoadsTheProfileSave) {
    Config config = on("uzdoom");

    profile(config).save = {.enabled = true, .file = saved("save3.zds")};
    profile(config).multiplayer.gameType = GameType::Coop;

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "save3.zds"}));
}

TEST_F(ArgumentsOf, GzdoomHostingLoadsTheProfileSave) {
    Config config = on("gzdoom");

    profile(config).save = {.enabled = true, .file = saved("save3.zds")};
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.players = 2;
    profile(config).multiplayer.savegame = "net.zds";

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "save3.zds"}));
}

TEST_F(ArgumentsOf, UzdoomLoadsTheProfileSaveWhenPlayingAlone) {
    Config config = on("uzdoom");

    profile(config).save = {.enabled = true, .file = saved("save3.zds")};

    EXPECT_TRUE(contains(Arguments::of(config), {"-loadgame", "save3.zds"}));
}
