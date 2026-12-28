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

#include <gtest/gtest.h>

#include "ArgumentsTest.h"
#include "core/launch/Arguments.h"
#include "core/launch/Dialect.h"
#include "core/launch/Flags.h"

using namespace launch;

TEST_F(ArgumentsOf, LevelstatIsAskedOnlyOfAPortThatWritesIt) {
    Config dsda = on("dsda-doom");
    Config gzdoom = on("gzdoom");

    profile(dsda).setOption(Dialect::Feature::levelstat, true);
    profile(gzdoom).setOption(Dialect::Feature::levelstat, true);

    EXPECT_TRUE(has(Arguments::of(dsda), "-levelstat"));
    EXPECT_FALSE(has(Arguments::of(gzdoom), "-levelstat"));
}

TEST_F(ArgumentsOf, DsdaTakesChainEpisodesAndGameSpeedFrom0_26_0) {
    Config config = on("dsda-doom");

    profile(config).setOption(Dialect::Feature::chainEpisodes, true);
    profile(config).setNumber(Dialect::Feature::gameSpeed, "200");

    for (const char *version : {"", "0.30.0", "0.28.0", "0.27.0", "0.26.0"}) {
        config.engines.front().version = version;

        EXPECT_TRUE(contains(Arguments::of(config), {"-chain_episodes"})) << version;
        EXPECT_TRUE(contains(Arguments::of(config), {"-game_speed", "200"})) << version;
    }

    for (const char *version : {"0.25.0", "0.22.3", "0.21.2", "0.21.1"}) {
        config.engines.front().version = version;

        EXPECT_FALSE(has(Arguments::of(config), "-chain_episodes")) << version;
        EXPECT_FALSE(has(Arguments::of(config), "-game_speed")) << version;
    }
}

TEST_F(ArgumentsOf, AnOlderDsdaStillTakesTheRulesItHas) {
    Config config = on("dsda-doom");

    config.engines.front().version = "0.21.1";
    profile(config).setOption(Dialect::Feature::coopSpawns, true);
    profile(config).setOption(Dialect::Feature::stroller, true);
    profile(config).setOption(Dialect::Feature::noCheats, true);
    profile(config).setNumber(Dialect::Feature::turbo, "150");

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(has(args, "-coop_spawns"));
    EXPECT_TRUE(has(args, "-stroller"));
    EXPECT_TRUE(has(args, "-nocheats"));
    EXPECT_TRUE(contains(args, {"-turbo", "150"}));
}

TEST_F(ArgumentsOf, DsdaTakesPistolStartFrom0_21_2) {
    Config config = on("dsda-doom");

    profile(config).setOption(Dialect::Feature::pistolStart, true);

    for (const char *version : {"", "0.30.0", "0.22.3", "0.21.2"}) {
        config.engines.front().version = version;

        EXPECT_TRUE(has(Arguments::of(config), "-pistolstart")) << version;
    }

    config.engines.front().version = "0.21.1";

    EXPECT_FALSE(has(Arguments::of(config), "-pistolstart"));
}

TEST_F(ArgumentsOf, NyanDoomIsHandedLimitRemovingFrom1_1_1) {
    Config config = on("nyan-doom");

    profile(config).setOption(Dialect::Feature::limitRemoving, true);
    profile(config).setOption(Dialect::Feature::chainEpisodes, true);
    profile(config).setOption(Dialect::Feature::pistolStart, true);

    for (const char *version : {"", "1.6.0", "1.1.1"}) {
        config.engines.front().version = version;

        EXPECT_TRUE(has(Arguments::of(config), "-lr")) << version;
    }

    config.engines.front().version = "1.1.0";

    const Strings oldest = Arguments::of(config);

    EXPECT_FALSE(has(oldest, "-lr"));
    EXPECT_TRUE(has(oldest, "-chain_episodes"));
    EXPECT_TRUE(has(oldest, "-pistolstart"));
}

TEST_F(ArgumentsOf, PistolStartIsACvarForZdoomAndASwitchElsewhere) {
    Config config = on("gzdoom");

    profile(config).setOption(Dialect::Feature::pistolStart, true);

    EXPECT_TRUE(contains(Arguments::of(config), {"+sv_pistolstart", "1"}));

    config.engines.front().file = "/games/woof";

    EXPECT_TRUE(has(Arguments::of(config), "-pistolstart"));

    config.engines.front().file = "/games/zdoom";

    EXPECT_FALSE(has(Arguments::of(config), "+sv_pistolstart"));
    EXPECT_FALSE(has(Arguments::of(config), "-pistolstart"));

    config.engines.front().file = "/games/chocolate-doom";

    EXPECT_FALSE(has(Arguments::of(config), "-pistolstart"));
}

TEST_F(ArgumentsOf, ThePistolStartOptionStaysOutOfDemosAndNetgames) {
    Config config = on("crispy-doom");

    profile(config).config = "alpha.cfg";
    profile(config).setOption(Dialect::Feature::pistolStart, true);

    ASSERT_TRUE(has(Arguments::of(config), "-pistolstart"));

    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

    EXPECT_FALSE(has(Arguments::of(config), "-pistolstart"));

    profile(config).replay = {};
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.players = 2;

    EXPECT_FALSE(has(Arguments::of(config), "-pistolstart"));
}

TEST_F(ArgumentsOf, SkipAutoloadUsesTheSwitchOfEachPort) {
    Config config = on("gzdoom");

    EXPECT_FALSE(has(Arguments::of(config), "-noautoload"));

    profile(config).setOption(Dialect::Feature::noAutoload, true);

    EXPECT_TRUE(has(Arguments::of(config), "-noautoload"));

    config.engines.front().file = "/games/prboom-plus";

    EXPECT_TRUE(has(Arguments::of(config), "-noload"));
    EXPECT_FALSE(has(Arguments::of(config), "-noautoload"));

    config.engines.front().file = "/games/eternity";

    EXPECT_TRUE(has(Arguments::of(config), "-noload"));
    EXPECT_FALSE(has(Arguments::of(config), "-noautoload"));

    config.engines.front().file = "/games/helion";

    EXPECT_FALSE(has(Arguments::of(config), "-noautoload"));
    EXPECT_FALSE(has(Arguments::of(config), "-noload"));
}

TEST_F(ArgumentsOf, MusicAndSoundEffectsOffPassTheirSwitches) {
    Config config = on("gzdoom");

    EXPECT_FALSE(has(Arguments::of(config), "-nomusic"));
    EXPECT_FALSE(has(Arguments::of(config), "-nosfx"));

    profile(config).setOption(Dialect::Feature::nomusic, true);
    profile(config).setOption(Dialect::Feature::nosfx, true);

    EXPECT_TRUE(has(Arguments::of(config), "-nomusic"));
    EXPECT_TRUE(has(Arguments::of(config), "-nosfx"));

    profile(config).setOption(Dialect::Feature::nosfx, false);

    EXPECT_TRUE(has(Arguments::of(config), "-nomusic"));
    EXPECT_FALSE(has(Arguments::of(config), "-nosfx"));

    profile(config).setOption(Dialect::Feature::nosfx, true);
    config.engines.front().file = "/games/helion";

    EXPECT_TRUE(has(Arguments::of(config), "-nomusic"));
    EXPECT_FALSE(has(Arguments::of(config), "-nosfx"));
}

TEST_F(ArgumentsOf, DisplayIsPassedTheWayEachPortTakesIt) {
    Config config = on("gzdoom");

    profile(config).display = Display::Window;

    EXPECT_TRUE(contains(Arguments::of(config), {"+vid_fullscreen", "0"}));

    profile(config).display = Display::Fullscreen;
    config.engines.front().file = "/games/zandronum";

    EXPECT_TRUE(contains(Arguments::of(config), {"+fullscreen", "1"}));

    config.engines.front().file = "/games/prboom-plus";

    // -fullscreen would be saved into its config, and -nowindow is not.
    EXPECT_TRUE(has(Arguments::of(config), "-nowindow"));
    EXPECT_FALSE(has(Arguments::of(config), "-fullscreen"));

    profile(config).display = Display::Window;

    EXPECT_TRUE(has(Arguments::of(config), "-window"));
    EXPECT_FALSE(has(Arguments::of(config), "-nofullscreen"));

    profile(config).display = Display::Fullscreen;

    config.engines.front().file = "/games/dsda-doom";

    EXPECT_TRUE(has(Arguments::of(config), "-fullscreen"));

    profile(config).display = Display::Window;
    config.engines.front().file = "/games/woof";

    EXPECT_TRUE(has(Arguments::of(config), "-window"));

    config.engines.front().file = "/games/eternity";

    EXPECT_FALSE(has(Arguments::of(config), "-window"));

    profile(config).display = Display::Port;
    config.engines.front().file = "/games/gzdoom";

    EXPECT_FALSE(has(Arguments::of(config), "+vid_fullscreen"));
}

TEST_F(ArgumentsOf, CheatsAreACvarOnlyTheZdoomFamilyTakes) {
    Config config = on("zandronum");

    profile(config).setOption(Dialect::Feature::cheats, true);

    EXPECT_TRUE(contains(Arguments::of(config), {"+sv_cheats", "1"}));

    config.engines.front().file = "/games/dsda-doom";

    EXPECT_FALSE(has(Arguments::of(config), "+sv_cheats"));
}

TEST_F(ArgumentsOf, PistolStartStaysWhenNoNetgameLaunches) {
    Config config = on("dsda-doom");

    profile(config).setOption(Dialect::Feature::pistolStart, true);
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.players = 2;

    EXPECT_TRUE(has(Arguments::of(config), "-pistolstart")) << "DSDA-Doom has no netgame to leave it out of";

    config.engines.front().file = "/games/woof";
    profile(config).multiplayer.players = 0;

    EXPECT_TRUE(has(Arguments::of(config), "-pistolstart")) << "a join with no address launches alone";
}

TEST_F(ArgumentsOf, PistolStartStaysOutOfAnAddOnDemo) {
    Config config = on("crispy-doom");

    profile(config).setOption(Dialect::Feature::pistolStart, true);
    files(config, {"/demos/other.lmp"});

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(has(args, "-playdemo"));
    EXPECT_FALSE(has(args, "-pistolstart"));
}

TEST_F(ArgumentsOf, HelionWritesLevelstat) {
    Config config = on("helion");

    profile(config).setOption(Dialect::Feature::levelstat, true);

    EXPECT_TRUE(has(Arguments::of(config), "-levelstat"));
}

TEST_F(ArgumentsOf, FlagWordsGoOnAsTheirCvars) {
    Config config = on("gzdoom");

    profile(config).setFlag(Flags::Word::dmflags, "1024");
    profile(config).setFlag(Flags::Word::dmflags3, "128");
    profile(config).setFlag(Flags::Word::compatflags2, "0");

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(contains(args, {"+dmflags", "1024", "+dmflags3", "128", "+compatflags2", "0"}));
}

TEST_F(ArgumentsOf, AFlagWordGoesOnInDecimal) {
    Config config = on("gzdoom");

    // The port reads a leading zero as octal.
    profile(config).setFlag(Flags::Word::dmflags, "010");

    EXPECT_TRUE(contains(Arguments::of(config), {"+dmflags", "10"}));
}

TEST_F(ArgumentsOf, AFlagWordThatIsNotANumberIsLeftOut) {
    Config config = on("gzdoom");

    for (const char *typed : {"abc", "0x10", "-4", "1 2", "4294967296"}) {
        profile(config).setFlag(Flags::Word::dmflags, typed);

        EXPECT_FALSE(has(Arguments::of(config), "+dmflags")) << typed;
    }

    profile(config).setFlag(Flags::Word::dmflags, "4294967295");

    EXPECT_TRUE(contains(Arguments::of(config), {"+dmflags", "4294967295"}));
}

TEST_F(ArgumentsOf, AFlagWordThePortDoesNotReadIsLeftOut) {
    Config config = on("zdoom");

    profile(config).setFlag(Flags::Word::dmflags3, "128");
    profile(config).setFlag(Flags::Word::zadmflags, "1");

    const Strings args = Arguments::of(config);

    EXPECT_FALSE(has(args, "+dmflags3"));
    EXPECT_FALSE(has(args, "+zadmflags"));
}

TEST_F(ArgumentsOf, ZandronumTakesItsOwnWords) {
    Config config = on("zandronum");

    profile(config).setFlag(Flags::Word::zadmflags, "64");
    profile(config).setFlag(Flags::Word::lmsWeapons, "3");

    EXPECT_TRUE(contains(Arguments::of(config), {"+zadmflags", "64", "+lmsallowedweapons", "3"}));
}

TEST_F(ArgumentsOf, EternityTakesDmflagsAsASwitch) {
    Config config = on("eternity");

    profile(config).setFlag(Flags::Word::dmflags, "32");
    profile(config).setFlag(Flags::Word::compatflags, "1");

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(contains(args, {"-dmflags", "32"}));
    EXPECT_FALSE(has(args, "+compatflags"));
}

TEST_F(ArgumentsOf, APortWithoutFlagWordsGetsNone) {
    for (const char *file : {"dsda-doom", "woof", "chocolate-doom", "helion"}) {
        Config config = on(file);

        profile(config).setFlag(Flags::Word::dmflags, "1024");

        const Strings args = Arguments::of(config);

        EXPECT_FALSE(has(args, "+dmflags")) << file;
        EXPECT_FALSE(has(args, "-dmflags")) << file;
    }
}

TEST_F(ArgumentsOf, AJoiningPlayerLeavesTheFlagsToTheHost) {
    Config config = on("gzdoom");

    profile(config).setFlag(Flags::Word::dmflags, "1024");
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.host = "10.0.0.7";

    EXPECT_FALSE(has(Arguments::of(config), "+dmflags"));

    profile(config).multiplayer.players = 2;

    EXPECT_TRUE(contains(Arguments::of(config), {"+dmflags", "1024"})) << "the host sets them";
}

TEST_F(ArgumentsOf, FlagWordsComeBeforeThePistolStartCvar) {
    Config config = on("gzdoom");

    profile(config).setFlag(Flags::Word::dmflags3, "0");
    profile(config).setOption(Dialect::Feature::pistolStart, true);

    const Strings args = Arguments::of(config);
    const auto word = std::ranges::find(args, "+dmflags3");
    const auto cvar = std::ranges::find(args, "+sv_pistolstart");

    ASSERT_NE(word, args.end());
    ASSERT_NE(cvar, args.end());
    EXPECT_LT(word, cvar);
}

TEST_F(ArgumentsOf, PistolAndCheatsGoAmongTheOtherOptions) {
    Config config = on("gzdoom");

    profile(config).setOption(Dialect::Feature::noAutoload, true);
    profile(config).setOption(Dialect::Feature::pistolStart, true);
    profile(config).setOption(Dialect::Feature::cheats, true);
    profile(config).setOption(Dialect::Feature::alwaysApplyDmflags, true);
    profile(config).setNumber(Dialect::Feature::turbo, "150");

    const Strings args = Arguments::of(config);
    const auto skip = std::ranges::find(args, "-noautoload");
    const auto pistol = std::ranges::find(args, "+sv_pistolstart");

    ASSERT_NE(skip, args.end());
    ASSERT_NE(pistol, args.end());
    EXPECT_LT(skip, pistol);
    EXPECT_TRUE(
            contains(args, {"+sv_pistolstart", "1", "+sv_cheats", "1", "+alwaysapplydmflags", "1", "-turbo", "150"}));
}

TEST_F(ArgumentsOf, AJoiningPlayerLeavesThePistolAndCheatsToTheHost) {
    Config config = on("gzdoom");

    profile(config).setOption(Dialect::Feature::pistolStart, true);
    profile(config).setOption(Dialect::Feature::cheats, true);
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.host = "10.0.0.7";

    EXPECT_FALSE(has(Arguments::of(config), "+sv_pistolstart"));
    EXPECT_FALSE(has(Arguments::of(config), "+sv_cheats"));

    profile(config).multiplayer.players = 2;

    EXPECT_TRUE(contains(Arguments::of(config), {"+sv_pistolstart", "1", "+sv_cheats", "1"})) << "the host sets them";
}

TEST_F(ArgumentsOf, AJoiningPlayerKeepsTheFileAndSoundOptions) {
    Config config = on("gzdoom");

    profile(config).setOption(Dialect::Feature::noAutoload, true);
    profile(config).setOption(Dialect::Feature::nomusic, true);
    profile(config).setOption(Dialect::Feature::nosfx, true);
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.host = "10.0.0.7";

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(has(args, "-join"));
    EXPECT_TRUE(has(args, "-noautoload"));
    EXPECT_TRUE(has(args, "-nomusic"));
    EXPECT_TRUE(has(args, "-nosfx"));
}

TEST_F(ArgumentsOf, ZdoomAndZandronumGetTheTopBitAsANegativeNumber) {
    for (const char *file : {"zdoom", "zandronum"}) {
        Config config = on(file);

        profile(config).setFlag(Flags::Word::compatflags, "3122215895");
        profile(config).setFlag(Flags::Word::compatflags2, "11");

        const Strings args = Arguments::of(config);

        EXPECT_TRUE(contains(args, {"+compatflags", "-1172751401"})) << file;
        EXPECT_TRUE(contains(args, {"+compatflags2", "11"})) << file;
    }

    Config config = on("gzdoom");

    profile(config).setFlag(Flags::Word::compatflags, "3122215895");

    EXPECT_TRUE(contains(Arguments::of(config), {"+compatflags", "3122215895"})) << "strtoll reads it whole";
}

// Doom (strict), after the port's own and Default, as each release of ZDoom fills it.
TEST_F(ArgumentsOf, AZdoomModeSendsTheWordsOfTheRelease) {
    const auto line = [](const char *version) {
        Config config = on("zdoom");

        config.engines.front().version = version;

        const Dialect::Traits traits = Dialect::of(config);

        Flags::setMode(traits.line, profile(config), 3);

        return Arguments::of(config);
    };

    EXPECT_EQ(line("2.8.1"), (Strings{"-iwad", iwad(), "+compatflags", "-1172751401", "+compatflags2", "11"}));
    EXPECT_EQ(line("2.7.1"), (Strings{"-iwad", iwad(), "+compatflags", "-1172751401", "+compatflags2", "3"}));
    EXPECT_EQ(line("2.6.0"), (Strings{"-iwad", iwad(), "+compatflags", "-1172751401", "+compatflags2", "3"}));
    EXPECT_EQ(line("2.5.0"), (Strings{"-iwad", iwad(), "+compatflags", "974732247"}));
}

TEST_F(ArgumentsOf, SkulltagTakesDmflags3From0_98cAndNoZandronumWords) {
    Config config = on("skulltag");

    profile(config).setFlag(Flags::Word::dmflags3, "5");
    profile(config).setFlag(Flags::Word::zadmflags, "16");
    profile(config).setFlag(Flags::Word::zacompatflags, "8");
    profile(config).setFlag(Flags::Word::compatflags2, "4");

    for (const char *version : {"", "0.98c"}) {
        config.engines.front().version = version;

        const Strings args = Arguments::of(config);

        EXPECT_TRUE(contains(args, {"+dmflags3", "5"})) << version;
        EXPECT_TRUE(contains(args, {"+compatflags2", "4"})) << version;
        EXPECT_FALSE(has(args, "+zadmflags")) << version;
        EXPECT_FALSE(has(args, "+zacompatflags")) << version;
    }

    config.engines.front().version = "0.98a";

    const Strings older = Arguments::of(config);

    EXPECT_FALSE(has(older, "+dmflags3"));
    EXPECT_TRUE(contains(older, {"+compatflags2", "4"}));
}

TEST_F(ArgumentsOf, VkdoomTakesPistolStartFrom25_6_0) {
    Config config = on("vkdoom");

    profile(config).setOption(Dialect::Feature::pistolStart, true);

    for (const char *version : {"", "25.6.0"}) {
        config.engines.front().version = version;

        EXPECT_TRUE(contains(Arguments::of(config), {"+sv_pistolstart", "1"})) << version;
    }

    config.engines.front().version = "0.9";

    EXPECT_FALSE(has(Arguments::of(config), "+sv_pistolstart"));
}

TEST_F(ArgumentsOf, AnOptionTurnedOnGoesOnTheLine) {
    Config config = on("crispy-doom");

    profile(config).setOption(Dialect::Feature::coopSpawns, true);
    profile(config).setOption(Dialect::Feature::flipLevels, true);

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(has(args, "-coop_spawns"));
    EXPECT_TRUE(has(args, "-fliplevels"));
}

TEST_F(ArgumentsOf, AnOptionCarriesItsOwnValue) {
    Config config = on("gzdoom");

    profile(config).setOption(Dialect::Feature::alwaysApplyDmflags, true);

    EXPECT_TRUE(contains(Arguments::of(config), {"+alwaysapplydmflags", "1"}));
}

TEST_F(ArgumentsOf, ANumberGoesOnOnlyInsideThePortsRange) {
    Config config = on("dsda-doom");

    profile(config).setNumber(Dialect::Feature::turbo, "150");
    profile(config).setNumber(Dialect::Feature::gameSpeed, "200");

    EXPECT_TRUE(contains(Arguments::of(config), {"-turbo", "150", "-game_speed", "200"}));

    profile(config).setNumber(Dialect::Feature::turbo, "300");

    EXPECT_FALSE(has(Arguments::of(config), "-turbo"));

    Config woof = on("woof");

    profile(woof).setNumber(Dialect::Feature::turbo, "300");
    profile(woof).setNumber(Dialect::Feature::gameSpeed, "200");

    EXPECT_TRUE(contains(Arguments::of(woof), {"-turbo", "300", "-speed", "200"}));
}

TEST_F(ArgumentsOf, APortGetsNoOptionItLacks) {
    Config config = on("dsda-doom");

    profile(config).setNumber(Dialect::Feature::dogs, "2");

    for (const Dialect::Feature option : {
                 Dialect::Feature::mbfBeta,
                 Dialect::Feature::doubleAmmo,
                 Dialect::Feature::coopPreset,
                 Dialect::Feature::alwaysApplyDmflags,
                 Dialect::Feature::vanillaMode,
         }) {
        profile(config).setOption(option, true);
    }

    const Strings args = Arguments::of(config);

    for (const char *flag : {"-dogs", "-beta", "-doubleammo", "-coop", "+alwaysapplydmflags", "-vanilla"}) {
        EXPECT_FALSE(has(args, flag)) << flag;
    }
}

TEST_F(ArgumentsOf, DoubleAmmoIsLeftOutWhereCrispyStopsOnIt) {
    Config config = on("crispy-doom");

    profile(config).config = "alpha.cfg";
    profile(config).setOption(Dialect::Feature::doubleAmmo, true);

    EXPECT_TRUE(has(Arguments::of(config), "-doubleammo"));

    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

    EXPECT_FALSE(has(Arguments::of(config), "-doubleammo")) << "recording";

    profile(config).replay = {};
    files(config, {"/mods/a.lmp"});

    EXPECT_FALSE(has(Arguments::of(config), "-doubleammo")) << "playing a demo";

    files(config, {});
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.players = 2;

    EXPECT_FALSE(has(Arguments::of(config), "-doubleammo")) << "in a netgame";
}

TEST_F(ArgumentsOf, DeathmatchThreeIsHostedWhereThePortHasIt) {
    for (const char *file : {"woof", "crispy-doom"}) {
        Config config = on(file);

        profile(config).multiplayer.gameType = GameType::Deathmatch3;
        profile(config).multiplayer.players = 2;

        EXPECT_TRUE(has(Arguments::of(config), "-dm3")) << file;
    }

    Config chocolate = on("chocolate-doom");

    profile(chocolate).multiplayer.gameType = GameType::Deathmatch3;
    profile(chocolate).multiplayer.players = 2;

    const Strings args = Arguments::of(chocolate);

    EXPECT_FALSE(has(args, "-dm3"));
    EXPECT_TRUE(has(args, "-deathmatch")) << "plain deathmatch where the port has no 3.0";
}

TEST_F(ArgumentsOf, MbfBetaGoesOnOnlyWithTheMbfComplevelPicked) {
    Config config = on("woof");

    profile(config).setOption(Dialect::Feature::mbfBeta, true);

    EXPECT_FALSE(has(Arguments::of(config), "-beta")) << "the port's own is MBF21, where Woof stops";

    profile(config).complevel = 21;

    EXPECT_FALSE(has(Arguments::of(config), "-beta"));

    profile(config).complevel = 11;

    EXPECT_TRUE(has(Arguments::of(config), "-beta"));
}

TEST_F(ArgumentsOf, HelperDogsAreLeftOutBelowMbfOnWoof) {
    Config config = on("woof");

    profile(config).setNumber(Dialect::Feature::dogs, "2");

    EXPECT_TRUE(contains(Arguments::of(config), {"-dogs", "2"})) << "the port's own counts";

    profile(config).complevel = 9;

    EXPECT_FALSE(has(Arguments::of(config), "-dogs"));

    profile(config).complevel = 11;

    EXPECT_TRUE(contains(Arguments::of(config), {"-dogs", "2"}));
}

TEST_F(ArgumentsOf, HelperDogsAreLeftOutBelowMbfOnThePrboomLine) {
    for (const char *file : {"prboom-plus", "glboom-plus", "prboom", "glboom"}) {
        Config config = on(file);

        profile(config).setNumber(Dialect::Feature::dogs, "2");

        EXPECT_TRUE(contains(Arguments::of(config), {"-dogs", "2"})) << file << ": the port's own counts";

        profile(config).complevel = 10;

        EXPECT_FALSE(has(Arguments::of(config), "-dogs")) << file;

        profile(config).complevel = 11;

        EXPECT_TRUE(contains(Arguments::of(config), {"-dogs", "2"})) << file;

        profile(config).complevel = 17;

        EXPECT_TRUE(contains(Arguments::of(config), {"-dogs", "2"})) << file;
    }
}

TEST_F(ArgumentsOf, AJoiningPlayerLeavesTheRulesToTheHost) {
    Config config = on("woof");

    profile(config).setOption(Dialect::Feature::coopSpawns, true);
    profile(config).setNumber(Dialect::Feature::turbo, "150");
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.host = "10.0.0.7";

    const Strings args = Arguments::of(config);

    EXPECT_FALSE(has(args, "-coop_spawns"));
    EXPECT_FALSE(has(args, "-turbo"));
}

TEST_F(ArgumentsOf, DoubleAmmoIsLeftOutWhileTheProfilePlaysItsDemo) {
    Config config = on("crispy-doom");

    profile(config).config = "alpha.cfg";
    profile(config).setOption(Dialect::Feature::doubleAmmo, true);
    profile(config).replay = {.mode = ReplayMode::Play, .file = "run1"};
    launch::write(launch::profiles() / "alpha" / "replays" / "run1.lmp", "x");

    EXPECT_FALSE(has(Arguments::of(config), "-doubleammo"));
}

TEST_F(ArgumentsOf, OfTheOtherGamesOnlyStrifeTakesTurbo) {
    for (const char *file : {"chocolate-heretic", "chocolate-hexen", "crispy-heretic", "crispy-hexen"}) {
        Config config = on(file);

        profile(config).setNumber(Dialect::Feature::turbo, "150");

        EXPECT_FALSE(has(Arguments::of(config), "-turbo")) << file;
    }

    for (const char *file : {"chocolate-strife", "crispy-strife"}) {
        Config config = on(file);

        profile(config).setNumber(Dialect::Feature::turbo, "300");

        EXPECT_TRUE(contains(Arguments::of(config), {"-turbo", "300"})) << file;
    }
}

namespace {

Strings hosted(Config config, const GameType type) {
    config.activeProfile().multiplayer.gameType = type;
    config.activeProfile().multiplayer.players = 2;

    return Arguments::of(config);
}

}

TEST_F(ArgumentsOf, HereticAndHexenHostAnAltDeathmatchAsADeathmatch) {
    for (const char *file : {"chocolate-heretic", "chocolate-hexen", "crispy-heretic", "crispy-hexen"}) {
        const Strings alt = hosted(on(file), GameType::AltDeathmatch);

        EXPECT_TRUE(has(alt, "-deathmatch")) << file;
        EXPECT_FALSE(has(alt, "-altdeath")) << file;
        EXPECT_TRUE(has(hosted(on(file), GameType::Deathmatch), "-deathmatch")) << file;
        EXPECT_FALSE(has(hosted(on(file), GameType::Coop), "-deathmatch")) << file;
    }
}

// A Strife netgame is always a deathmatch, and -altdeath makes the items respawn.
TEST_F(ArgumentsOf, StrifeHostsADeathmatchWithNoSwitch) {
    for (const char *file : {"chocolate-strife", "crispy-strife"}) {
        for (const GameType type :
             {GameType::Coop, GameType::Deathmatch, GameType::Deathmatch3, GameType::TeamDeathmatch}) {
            const Strings args = hosted(on(file), type);

            EXPECT_TRUE(has(args, "-privateserver")) << file << ' ' << static_cast<int>(type);
            EXPECT_FALSE(has(args, "-deathmatch")) << file << ' ' << static_cast<int>(type);
            EXPECT_FALSE(has(args, "-altdeath")) << file << ' ' << static_cast<int>(type);
            EXPECT_FALSE(has(args, "-dm3")) << file << ' ' << static_cast<int>(type);
        }

        const Strings alt = hosted(on(file), GameType::AltDeathmatch);

        EXPECT_TRUE(has(alt, "-altdeath")) << file;
        EXPECT_FALSE(has(alt, "-deathmatch")) << file;
    }
}

TEST_F(ArgumentsOf, ChocolateAndCrispyDoomHostBothDeathmatches) {
    for (const char *file : {"chocolate-doom", "crispy-doom"}) {
        Config config = on(file);

        profile(config).multiplayer.players = 2;
        profile(config).multiplayer.gameType = GameType::Deathmatch;

        Strings args = Arguments::of(config);

        EXPECT_TRUE(has(args, "-deathmatch")) << file;
        EXPECT_FALSE(has(args, "-altdeath")) << file;

        profile(config).multiplayer.gameType = GameType::AltDeathmatch;
        args = Arguments::of(config);

        EXPECT_TRUE(has(args, "-altdeath")) << file;
        EXPECT_FALSE(has(args, "-deathmatch")) << file;
    }
}

TEST_F(ArgumentsOf, CrispyHereticStartsWithTheWandOnlyOutsideDemosAndNetgames) {
    Config config = on("crispy-heretic");

    profile(config).config = "alpha.cfg";
    profile(config).setOption(Dialect::Feature::pistolStart, true);
    launch::write(launch::profiles() / "alpha" / "replays" / "run1.lmp", "x");

    Strings args = Arguments::of(config);

    EXPECT_TRUE(has(args, "-wandstart"));
    EXPECT_FALSE(has(args, "-pistolstart"));

    profile(config).replay = {.mode = ReplayMode::Record, .file = "run2"};
    args = Arguments::of(config);

    EXPECT_TRUE(has(args, "-record"));
    EXPECT_FALSE(has(args, "-wandstart"));

    profile(config).replay = {.mode = ReplayMode::Play, .file = "run1"};
    args = Arguments::of(config);

    EXPECT_TRUE(has(args, "-playdemo"));
    EXPECT_FALSE(has(args, "-wandstart"));

    profile(config).replay = {};
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.players = 2;
    args = Arguments::of(config);

    EXPECT_TRUE(has(args, "-server") || has(args, "-privateserver"));
    EXPECT_FALSE(has(args, "-wandstart"));
}
