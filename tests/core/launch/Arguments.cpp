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

#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "Launch.h"
#include "arguments/ArgumentsTest.h"
#include "core/launch/Arguments.h"
#include "core/launch/Dialect.h"
#include "core/launch/KnownPorts.h"

using namespace launch;

TEST_F(ArgumentsOf, ABareProfileIsHandedOnlyTheGame) {
    EXPECT_EQ(Arguments::of(on("gzdoom")), (Strings{"-iwad", iwad()}));
}

TEST_F(ArgumentsOf, GroupsChangeNothingInTheLine) {
    Config config = on("gzdoom");

    files(config, {rooted("/m/a.wad"), rooted("/m/b.pk3"), rooted("/m/c.wad"), rooted("/m/d.pk3")});
    profile(config).files[2].enabled = false;

    const Strings plain = Arguments::of(config);

    ASSERT_TRUE(has(plain, "-file")) << testing::PrintToString(plain);

    profile(config).fileGroups = {
            {.id = 1, .name = "Maps", .collapsed = true},
            {.id = 2, .name = "Mods", .collapsed = false},
    };
    profile(config).files[0].group = 2;
    profile(config).files[1].group = 1;
    profile(config).files[3].group = 1;

    EXPECT_EQ(Arguments::of(config), plain);

    config.general.groupLibrary = true;
    config.general.groupAddons = true;
    config.profileGroups = {{.id = 1, .name = "Megawads", .collapsed = false}};
    config.gameGroups = {{.id = 1, .name = "Doom", .collapsed = true}};
    profile(config).slot = {.group = 1, .place = 1};

    for (GameEntry &game : config.iwads) {
        game.slot.group = 1;
    }

    EXPECT_EQ(Arguments::of(config), plain);
}

TEST_F(ArgumentsOf, AProfileWithNoGameIsHandedNothing) {
    Config config = on("gzdoom");

    profile(config).iwad.clear();

    EXPECT_TRUE(Arguments::of(config).empty());
}

TEST_F(ArgumentsOf, APortThatSearchesDoomwaddirIsHandedNoIwad) {
    EXPECT_FALSE(has(Arguments::of(on("doom2")), "-iwad"));
    EXPECT_FALSE(has(Arguments::of(on("doomlegacy")), "-iwad"));
}

TEST_F(ArgumentsOf, SkillIsPassedWhenSet) {
    Config config = on("gzdoom");

    profile(config).skill = 4;

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-skill", "4"}));
}

TEST_F(ArgumentsOf, ProfileConfigsOffKeepsThePortsOwnSettings) {
    Config config = on("gzdoom");

    profile(config).config = "alpha.cfg";

    EXPECT_FALSE(has(Arguments::of(config), "-config"));
}

TEST_F(ArgumentsOf, AProfileConfigComesFirstWithItsSaveFolder) {
    Config config = on("gzdoom");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";

    const fs::path own = launch::profiles() / "alpha";

    EXPECT_EQ(
            Arguments::of(config),
            (Strings{"-config", (own / "alpha.cfg").string(), "-savedir", (own / "saves").string(), "-iwad", iwad()}));
}

TEST_F(ArgumentsOf, ASharedConfigIsNotHandedOver) {
    Config config = on("gzdoom");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";
    profile(config).set(Switch::sharedConfig, true);

    EXPECT_FALSE(has(Arguments::of(config), "-config"));
}

TEST_F(ArgumentsOf, ChocolateIsHandedItsSecondConfig) {
    Config config = on("chocolate-doom");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";

    const fs::path own = launch::profiles() / "alpha";

    EXPECT_TRUE(contains(Arguments::of(config),
                         {"-config",
                          (own / "chocolate.cfg").string(),
                          "-extraconfig",
                          (own / "chocolate-extra.cfg").string(),
                          "-savedir",
                          (own / "saves").string()}));
}

TEST_F(ArgumentsOf, ABoomPortNamesItsSaveFolderWithSave) {
    Config config = on("prboom-plus");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";

    EXPECT_TRUE(contains(Arguments::of(config), {"-save", (launch::profiles() / "alpha" / "saves").string()}));
}

TEST_F(ArgumentsOf, APortWithoutASaveSwitchGetsNoSaveFolder) {
    Config config = on("doomlegacy");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";

    EXPECT_FALSE(has(Arguments::of(config), (launch::profiles() / "alpha" / "saves").string()));
}

TEST_F(ArgumentsOf, APortWithoutAConfigSwitchIsHandedNoConfig) {
    Config config = on("doomlegacy");

    config.general.profileConfigs = true;
    profile(config).config = "alpha.cfg";

    EXPECT_FALSE(has(Arguments::of(config), "-config"));
}

TEST_F(ArgumentsOf, AnAbsoluteProfileConfigIsUsedWhereItIs) {
    Config config = on("gzdoom");

    config.general.profileConfigs = true;
    profile(config).config = rooted("/configs/mine.cfg");

    EXPECT_TRUE(contains(
            Arguments::of(config),
            {"-config", rooted("/configs/mine.cfg"), "-savedir", (fs::path(rooted("/configs")) / "saves").string()}));
}

TEST_F(ArgumentsOf, AlwaysAddComesAfterTheGameAndExtraComesLast) {
    Config config = on("gzdoom");

    config.general.alwaysAdd = "-nomusic +vid_vsync 0";
    profile(config).extra = "-fast \"two words\"";
    profile(config).skill = 2;

    EXPECT_EQ(Arguments::of(config),
              (Strings{"-iwad", iwad(), "-skill", "2", "-nomusic", "+vid_vsync", "0", "-fast", "two words"}));
}

TEST_F(ArgumentsOf, ExtraArgumentsKeepDoubleQuotedSpaces) {
    Config config = on("gzdoom");

    profile(config).extra = R"(+name "Doom Guy")";

    EXPECT_TRUE(contains(Arguments::of(config), {"+name", "Doom Guy"}));
}

// Organized saves win over -save before DSDA-Doom 0.28.3 and Nyan Doom 1.2.1. With them off in the config, the port
// saves in the -save folder.
TEST_F(ArgumentsOf, DsdaAndNyanDoomAreHandedASaveFolderOnEveryRelease) {
    using Case = std::pair<const char *, const char *>;

    for (const auto &[file, version] : {
                 Case{"dsda-doom", ""},
                 Case{"dsda-doom", "0.28.3"},
                 Case{"dsda-doom", "0.28.2"},
                 Case{"dsda-doom", "0.21.1"},
                 Case{"nyan-doom", "1.2.1"},
                 Case{"nyan-doom", "1.2.0"},
                 Case{"nyan-doom", "1.1.0"},
         }) {
        Config config = on(file);

        config.general.profileConfigs = true;
        profile(config).config = "alpha.cfg";
        config.engines.front().version = version;

        const Strings args = Arguments::of(config);

        EXPECT_TRUE(contains(args, {"-save", (launch::profiles() / "alpha" / "saves").string()}))
                << file << " " << version;
        EXPECT_TRUE(has(args, "-config")) << file << " " << version;
    }
}

TEST_F(ArgumentsOf, ScreenshotsGoWhereTheProfileSays) {
    Config config = on("dsda-doom");

    profile(config).config = "alpha.cfg";

    EXPECT_FALSE(has(Arguments::of(config), "-shotdir"));

    profile(config).screenshots = Screenshots::Profile;

    EXPECT_TRUE(contains(Arguments::of(config), {"-shotdir", (launch::profiles() / "alpha" / "screenshots").string()}));

    profile(config).screenshots = Screenshots::Custom;

    EXPECT_FALSE(has(Arguments::of(config), "-shotdir"));

    profile(config).screenshotFolder = rooted("/shots");

    EXPECT_TRUE(contains(Arguments::of(config), {"-shotdir", rooted("/shots")}));

    config.engines.front().file = "/games/helion";

    EXPECT_FALSE(has(Arguments::of(config), "-shotdir"));
}

TEST_F(ArgumentsOf, ARelativeScreenshotFolderIsInTheProfileFolder) {
    Config config = on("dsda-doom");

    profile(config).config = "alpha.cfg";
    profile(config).screenshots = Screenshots::Custom;
    profile(config).screenshotFolder = "shots";

    EXPECT_TRUE(contains(Arguments::of(config), {"-shotdir", (launch::profiles() / "alpha" / "shots").string()}));
}

TEST_F(ArgumentsOf, OnlyACapturedZdoomLaunchOnWindowsAsksForStdout) {
    Config config = on("gzdoom");

    EXPECT_FALSE(Arguments::asksForStdout(config, true)) << "nothing captured";

    profile(config).set(Switch::captureOutput, true);

    EXPECT_TRUE(Arguments::asksForStdout(config, true));
    EXPECT_FALSE(Arguments::asksForStdout(config, false));

    for (const char *file : {"zdoom", "zandronum", "skulltag", "lzdoom"}) {
        config.engines.front().file = (fs::path("/games") / file).string();

        EXPECT_TRUE(Arguments::asksForStdout(config, true)) << file;
    }

    for (const char *file : {"uzdoom", "dsda-doom", "helion", "chocolate-doom"}) {
        config.engines.front().file = (fs::path("/games") / file).string();

        EXPECT_FALSE(Arguments::asksForStdout(config, true)) << file;
    }

    for (const char *file : {"mystery-engine", "doom_gog.exe"}) {
        config.engines.front().file = (fs::path("/games") / file).string();

        ASSERT_FALSE(Dialect::of(config).has(Dialect::Feature::recognised)) << file;
        EXPECT_FALSE(Arguments::asksForStdout(config, true)) << file << " is only guessed to be GZDoom";

        for (const Port::Port picked : {Port::Port::gzdoom, Port::Port::zdoom}) {
            const std::string_view id = Port::known(picked).id;

            config.engines.front().port = picked;

            EXPECT_TRUE(Dialect::of(config).has(Dialect::Feature::recognised)) << file << " picked as " << id;
            EXPECT_TRUE(Arguments::asksForStdout(config, true)) << file << " picked as " << id;
        }

        config.engines.front().port = Port::Port::unknown;
    }

    config.engines.front().file = "/games/gzdoom";
    config.general.autoClose = true;

    EXPECT_FALSE(Arguments::asksForStdout(config, true)) << "auto close captures nothing";

    config.general.autoClose = false;
    config.engines.front().file = "/games/DOOM2.EXE";
    config.engines.front().dosbox = true;
    config.engines.front().port = Port::Port::gzdoom;

    EXPECT_FALSE(Arguments::asksForStdout(config, true)) << "DOSBox captures nothing";
}

TEST_F(ArgumentsOf, TheLineAsksForStdoutExactlyWhenTheRuleSays) {
#ifdef _WIN32
    constexpr bool windows = true;
#else
    constexpr bool windows = false;
#endif

    Config config = on("gzdoom");

    profile(config).set(Switch::captureOutput, true);
    profile(config).extra = "-nomusic";

    const Strings args = Arguments::of(config);

    EXPECT_EQ(has(args, "-stdout"), windows);
    EXPECT_EQ(has(args, "-stdout"), Arguments::asksForStdout(config, windows));

    profile(config).set(Switch::captureOutput, false);

    EXPECT_FALSE(has(Arguments::of(config), "-stdout"));
}

TEST_F(ArgumentsOf, AServerTakesTheMapAndSkillButAClientDoesNot) {
    Config config = on("zandronum");

    profile(config).warp = "map07";
    profile(config).skill = 4;
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.players = 4;

    EXPECT_TRUE(contains(Arguments::of(config), {"-skill", "4"}));
    EXPECT_TRUE(contains(Arguments::of(config), {"-warp", "07"}));

    profile(config).multiplayer.players = 0;
    profile(config).multiplayer.host = "10.0.0.9";

    const Strings args = Arguments::of(config);

    EXPECT_FALSE(has(args, "-skill"));
    EXPECT_FALSE(has(args, "-warp"));
    EXPECT_FALSE(has(args, "+map"));
    EXPECT_TRUE(contains(args, {"-connect", "10.0.0.9"}));

    config.engines.front().file = "/games/gzdoom";

    EXPECT_TRUE(contains(Arguments::of(config), {"-skill", "4"}));
}
