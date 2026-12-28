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
#include <cstddef>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "ArgumentsTest.h"
#include "core/launch/Arguments.h"
#include "core/launch/Dialect.h"
#include "core/launch/Storage.h"
#include "core/launch/dialects/Dialects.h"

using namespace launch;

TEST_F(ArgumentsOf, ADemoInTheFilesIsPlayed) {
    Config config = on("gzdoom");

    files(config, {"/mods/run.lmp"});

    EXPECT_TRUE(contains(Arguments::of(config), {"-playdemo", "/mods/run.lmp"}));
}

TEST_F(ArgumentsOf, RecordingWritesIntoTheReplaysFolderWithTheWholeName) {
    Config config = on("gzdoom");

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

    EXPECT_TRUE(contains(Arguments::of(config),
                         {"-record", (launch::profiles() / "alpha" / "replays" / "run1.lmp").string()}));
}

TEST_F(ArgumentsOf, RecordingLeavesLmpOffForAPortThatAlwaysAddsIt) {
    Config config = on("chocolate-doom");

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

    EXPECT_TRUE(
            contains(Arguments::of(config), {"-record", (launch::profiles() / "alpha" / "replays" / "run1").string()}));
}

TEST_F(ArgumentsOf, ADottedDemoNameGoesWithoutLmpOnlyToAPortThatAppendsLmpOrNumbersTheNameAsGiven) {
    struct Case {
        const char *file;
        const char *version;
        bool whole;
    };

    const std::vector<Case> cases = {
            {"chocolate-doom", "", false},
            {"crispy-doom", "", false},
            {"woof", "", true},
            {"woof", "10.2.0", true},
            {"woof", "9.0.0", false},
            {"woof", "7.0.0", false},
            {"woof", "6.1.0", true},
            {"nugget-doom", "1.10.0", true},
            {"nugget-doom", "1.9.0", false},
            {"nugget-doom", "1.3.0", false},
            {"nugget-doom", "1.0.0", true},
            {"cherry-doom", "", true},
            {"prboom-plus", "", true},
            {"prboom", "", true},
            {"dsda-doom", "", true},
            {"nyan-doom", "", true},
            {"eternity", "", true},
            {"gzdoom", "", true},
            {"zandronum", "", true},
            {"helion", "", true},
    };

    const fs::path replays = launch::profiles() / "alpha" / "replays";

    for (const Case &each : cases) {
        Config config = on(each.file);

        config.engines.front().version = each.version;
        profile(config).config = "alpha.cfg";
        profile(config).replay = {.mode = ReplayMode::Record, .file = "e1m1.max"};

        const Strings args = Arguments::of(config);
        const std::ptrdiff_t record = at(args, "-record");

        ASSERT_LT(record + 1, std::ssize(args)) << each.file << ' ' << each.version;
        EXPECT_EQ(args[static_cast<size_t>(record + 1)],
                  (replays / (each.whole ? "e1m1.max.lmp" : "e1m1.max")).string())
                << each.file << ' ' << each.version;
    }
}

TEST_F(ArgumentsOf, Woof9RecordsWithoutLmpAndWoofNowWithIt) {
    Config config = on("woof");
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    profile(config).config = "alpha.cfg";
    profile(config).skill = 4;
    profile(config).complevel = 21;
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

    EXPECT_EQ(
            Arguments::of(config),
            (Strings{"-iwad", iwad(), "-skill", "4", "-complevel", "21", "-record", (replays / "run1.lmp").string()}));

    config.engines.front().version = "9.0.0";

    EXPECT_EQ(Arguments::of(config),
              (Strings{"-iwad", iwad(), "-skill", "4", "-complevel", "21", "-record", (replays / "run1").string()}));
}

TEST_F(ArgumentsOf, PrboomPlusRecordsIntoAnAbsoluteNameWithLmp) {
    Config config = on("prboom-plus");

    profile(config).replay = {.mode = ReplayMode::Record, .file = rooted("/demos/run1")};

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-record", rooted("/demos/run1.lmp")}));

    config.engines.front().file = "/games/chocolate-doom";

    EXPECT_EQ(Arguments::of(config),
              (Strings{"-iwad", iwad(), "-record", (fs::path(rooted("/demos")) / "run1").string()}));
}

TEST_F(ArgumentsOf, SoloNetGoesAheadOfPlayback) {
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    launch::write(replays / "run1.lmp", "x");

    for (const char *file : {"chocolate-doom", "dsda-doom"}) {
        Config config = on(file);

        profile(config).config = "alpha.cfg";
        profile(config).replay = {.mode = ReplayMode::Play, .soloNet = true, .file = "run1"};

        EXPECT_EQ(Arguments::of(config),
                  (Strings{"-iwad", iwad(), "-solo-net", "-playdemo", (replays / "run1.lmp").string()}))
                << file;
    }
}

TEST_F(ArgumentsOf, SoloNetGoesAheadOfContinue) {
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    launch::write(replays / "run1.lmp", "x");

    Config config = on("dsda-doom");

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Continue, .soloNet = true, .file = "run2", .source = "run1"};

    EXPECT_EQ(Arguments::of(config),
              (Strings{"-iwad",
                       iwad(),
                       "-complevel",
                       "0",
                       "-solo-net",
                       "-recordfromto",
                       (replays / "run1.lmp").string(),
                       (replays / "run2.lmp").string()}));

    config.engines.front().file = "/games/chocolate-doom";

    EXPECT_FALSE(has(Arguments::of(config), "-solo-net")) << "Chocolate Doom continues nothing";
}

TEST_F(ArgumentsOf, RecordingPutsTheDemoHeaderSwitchesFirst) {
    Config config = on("dsda-doom");

    profile(config).config = "alpha.cfg";
    profile(config).complevel = 21;
    profile(config).replay = {.mode = ReplayMode::Record, .longtics = true, .soloNet = true, .file = "run1.lmp"};

    EXPECT_TRUE(contains(Arguments::of(config),
                         {"-complevel",
                          "21",
                          "-longtics",
                          "-solo-net",
                          "-record",
                          (launch::profiles() / "alpha" / "replays" / "run1.lmp").string()}));
}

TEST_F(ArgumentsOf, AComplevelOutsideThePortsTableIsLeftOut) {
    Config config = on("woof");

    profile(config).config = "alpha.cfg";
    profile(config).complevel = 5;
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

    EXPECT_FALSE(has(Arguments::of(config), "-complevel"));
}

TEST_F(ArgumentsOf, AComplevelOfMinusOneIsTheDefaultAndNotPassed) {
    Config config = on("dsda-doom");

    profile(config).config = "alpha.cfg";
    profile(config).complevel = -1;
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

    EXPECT_FALSE(has(Arguments::of(config), "-complevel"));
}

TEST_F(ArgumentsOf, TheComplevelGoesOnEveryLaunch) {
    Config config = on("dsda-doom");

    profile(config).complevel = 9;

    EXPECT_TRUE(contains(Arguments::of(config), {"-complevel", "9"}));
}

TEST_F(ArgumentsOf, ADemoPlayedBackKeepsItsOwnComplevel) {
    Config config = on("dsda-doom");

    profile(config).config = "alpha.cfg";
    profile(config).complevel = 9;
    profile(config).replay = {.mode = ReplayMode::Play, .file = "run1"};
    launch::write(launch::profiles() / "alpha" / "replays" / "run1.lmp", "x");

    EXPECT_FALSE(has(Arguments::of(config), "-complevel"));

    profile(config).replay = {};
    files(config, {"/mods/a.lmp"});

    EXPECT_FALSE(has(Arguments::of(config), "-complevel")) << "a demo among the add-ons";
}

TEST_F(ArgumentsOf, LongticsAreNotAskedOfAPortWithout) {
    Config config = on("gzdoom");

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Record, .longtics = true, .soloNet = true, .file = "run1"};

    const Strings args = Arguments::of(config);

    EXPECT_FALSE(has(args, "-longtics"));
    EXPECT_FALSE(has(args, "-solo-net"));
    EXPECT_TRUE(has(args, "-record"));
}

TEST_F(ArgumentsOf, ThePrboomLineRecordsLongticsOnlyUpToBoomCompatibility) {
    for (const char *file : {"prboom-plus", "prboom"}) {
        Config config = on(file);

        profile(config).config = "alpha.cfg";
        profile(config).replay = {.mode = ReplayMode::Record, .longtics = true, .file = "run1"};

        EXPECT_TRUE(has(Arguments::of(config), "-longtics")) << file << ": the port's own counts";

        profile(config).complevel = 7;

        EXPECT_TRUE(has(Arguments::of(config), "-longtics")) << file;

        profile(config).complevel = 8;

        EXPECT_FALSE(has(Arguments::of(config), "-longtics")) << file;
        EXPECT_TRUE(has(Arguments::of(config), "-record")) << file;
    }

    Config dsda = on("dsda-doom");

    profile(dsda).config = "alpha.cfg";
    profile(dsda).complevel = 9;
    profile(dsda).replay = {.mode = ReplayMode::Record, .longtics = true, .file = "run1"};

    EXPECT_TRUE(has(Arguments::of(dsda), "-longtics")) << "DSDA-Doom sets no levels";
}

TEST_F(ArgumentsOf, PlayingBackNamesTheWholeFile) {
    Config config = on("gzdoom");

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Play, .file = "run1"};

    EXPECT_TRUE(contains(Arguments::of(config),
                         {"-playdemo", (launch::profiles() / "alpha" / "replays" / "run1.lmp").string()}));
}

TEST_F(ArgumentsOf, TimedPlaybackUsesTimedemo) {
    Config config = on("gzdoom");

    profile(config).replay = {.mode = ReplayMode::Play, .playback = Playback::Timed, .file = rooted("/demos/a.lmp")};

    EXPECT_TRUE(contains(Arguments::of(config), {"-timedemo", rooted("/demos/a.lmp")}));
}

TEST_F(ArgumentsOf, FastPlaybackFallsBackToPlaydemoOnAPortWithoutIt) {
    Config config = on("gzdoom");

    profile(config).replay = {.mode = ReplayMode::Play, .playback = Playback::Fast, .file = rooted("/demos/a.lmp")};

    EXPECT_TRUE(contains(Arguments::of(config), {"-playdemo", rooted("/demos/a.lmp")}));
}

TEST_F(ArgumentsOf, FastPlaybackUsesFastdemoWhereThereIsOne) {
    Config config = on("dsda-doom");

    profile(config).replay = {.mode = ReplayMode::Play, .playback = Playback::Fast, .file = rooted("/demos/a.lmp")};

    EXPECT_TRUE(contains(Arguments::of(config), {"-fastdemo", rooted("/demos/a.lmp")}));
}

TEST_F(ArgumentsOf, TheProfilesDemoReplacesOnesInTheFiles) {
    Config config = on("gzdoom");

    files(config, {rooted("/mods/other.lmp")});
    profile(config).replay = {.mode = ReplayMode::Play, .file = rooted("/demos/a.lmp")};

    const Strings args = Arguments::of(config);

    EXPECT_FALSE(has(args, rooted("/mods/other.lmp")));
    EXPECT_EQ(std::ranges::count(args, "-playdemo"), 1);
}

TEST_F(ArgumentsOf, CherryContinuesADemoWithoutAComplevel) {
    Config config = on("cherry-doom");
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    profile(config).config = "alpha.cfg";
    profile(config).complevel = 9;
    profile(config).replay = {.mode = ReplayMode::Continue, .file = "run2", .source = "run1"};
    launch::write(replays / "run1.lmp", "x");

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(has(args, "-recordfromto"));
    EXPECT_FALSE(has(args, "-complevel"));
}

TEST_F(ArgumentsOf, ContinuePlaysTheSourceAndRecordsIntoTheName) {
    Config config = on("prboom-plus");

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Continue, .file = "run2", .source = "run1"};

    const fs::path replays = launch::profiles() / "alpha" / "replays";

    launch::write(replays / "run1.lmp", "x");

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(contains(args, {"-recordfromto", (replays / "run1.lmp").string(), (replays / "run2.lmp").string()}));
    EXPECT_FALSE(has(args, "-complevel"));
    EXPECT_FALSE(has(args, "-record"));
}

TEST_F(ArgumentsOf, ContinueHandsAnyComplevelToAPortThatInsists) {
    Config config = on("woof");

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Continue, .file = "run2", .source = "run1"};

    EXPECT_TRUE(contains(Arguments::of(config), {"-complevel", "2", "-recordfromto"}));

    profile(config).complevel = 21;

    EXPECT_TRUE(contains(Arguments::of(config), {"-complevel", "21", "-recordfromto"}));
}

TEST_F(ArgumentsOf, ContinueAsksForLongticsWhenTheSourceHasThem) {
    Config config = on("dsda-doom");

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Continue, .file = "run2", .source = "long"};

    launch::write(launch::profiles() / "alpha" / "replays" / "long.lmp", std::string(1, '\x6f'));

    EXPECT_TRUE(has(Arguments::of(config), "-longtics"));

    launch::write(launch::profiles() / "alpha" / "replays" / "long.lmp", std::string(1, '\x6d'));

    EXPECT_FALSE(has(Arguments::of(config), "-longtics"));
}

TEST_F(ArgumentsOf, APortWithoutContinueIsHandedNoDemo) {
    Config config = on("gzdoom");

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Continue, .file = "run2", .source = "run1"};

    const Strings args = Arguments::of(config);

    EXPECT_FALSE(has(args, "-recordfromto"));
    EXPECT_FALSE(has(args, "-record"));
    EXPECT_FALSE(has(args, "-playdemo"));
}

TEST_F(ArgumentsOf, ContinueWithoutASourceIsNoDemo) {
    Config config = on("woof");

    profile(config).config = "alpha.cfg";
    profile(config).setOption(Dialect::Feature::pistolStart, true);
    profile(config).replay = {.mode = ReplayMode::Continue, .file = "next"};

    const Strings args = Arguments::of(config);

    EXPECT_FALSE(has(args, "-recordfromto"));
    EXPECT_TRUE(has(args, "-pistolstart"));
}

TEST_F(ArgumentsOf, TheReplayIsLeftOutForTheFirstReasonThatHolds) {
    using Arguments::ReplayLeftOut;

    Config config = on("woof");
    const auto leftOut = [&config] { return Arguments::replayOf(config, Dialect::of(config)).leftOut; };

    profile(config).config = "alpha.cfg";

    EXPECT_EQ(leftOut(), ReplayLeftOut::off);

    profile(config).replay = {.mode = ReplayMode::Continue, .file = "next"};

    EXPECT_EQ(leftOut(), ReplayLeftOut::noSource);

    profile(config).replay.source = "run1";

    EXPECT_EQ(leftOut(), ReplayLeftOut::none);

    profile(config).replay.file.clear();

    EXPECT_EQ(leftOut(), ReplayLeftOut::noName);

    config.engines.front().file = "/games/chocolate-doom";

    EXPECT_EQ(leftOut(), ReplayLeftOut::cannotContinue);
}

TEST_F(ArgumentsOf, APortWithoutReplaysLeavesTheReplayOut) {
    Config config = on("woof");
    Dialect::Traits traits = Dialect::of(config);

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run"};
    traits.features &= ~Dialect::Features(Dialect::Feature::replays);

    EXPECT_EQ(Arguments::replayOf(config, traits).leftOut, Arguments::ReplayLeftOut::off);
}

TEST_F(ArgumentsOf, ARelativeNameWithoutAReplaysFolderCountsAsNoName) {
    Config config = on("woof");

    profile(config).config.clear();
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run"};

    const Arguments::Replay relative = Arguments::replayOf(config, Dialect::of(config));

    EXPECT_TRUE(relative.file.empty());
    EXPECT_EQ(relative.leftOut, Arguments::ReplayLeftOut::noName);
    EXPECT_FALSE(has(Arguments::of(config), "-record"));

    profile(config).replay.file = rooted("/demos/run.lmp");

    EXPECT_EQ(Arguments::replayOf(config, Dialect::of(config)).leftOut, Arguments::ReplayLeftOut::none);
    EXPECT_TRUE(has(Arguments::of(config), "-record"));
}

TEST_F(ArgumentsOf, HelionTakesTheComplevelByName) {
    Config config = on("helion");

    profile(config).config = "alpha.cfg";

    const std::vector<std::pair<int, std::string>> named = {{2, "vanilla"}, {9, "boom"}, {11, "mbf"}, {21, "mbf21"}};

    for (const auto &[level, name] : named) {
        profile(config).complevel = level;
        profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

        const Strings args = Arguments::of(config);

        EXPECT_TRUE(contains(args, {"+complevel", name})) << level;
        EXPECT_FALSE(has(args, "-complevel")) << level;
    }

    profile(config).complevel = 17;

    EXPECT_FALSE(has(Arguments::of(config), "+complevel")) << "outside the table";
}

TEST_F(ArgumentsOf, HelionRecordsToTheWholePath) {
    Config config = on("helion");

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

    EXPECT_TRUE(contains(Arguments::of(config),
                         {"-record", (launch::profiles() / "alpha" / "replays" / "run1.lmp").string()}));
}

TEST_F(ArgumentsOf, HelionIsHandedSoloNetFrom0_9_8_0) {
    Config config = on("helion");

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Record, .soloNet = true, .file = "run1"};

    for (const char *version : {"", "0.9.8.0"}) {
        config.engines.front().version = version;

        EXPECT_TRUE(has(Arguments::of(config), "-solo-net")) << version;
    }

    config.engines.front().version = "0.9.7.0";

    EXPECT_FALSE(has(Arguments::of(config), "-solo-net"));
}

TEST_F(ArgumentsOf, RecordingKeepsTheComplevelBesideADemoAmongTheAddons) {
    Config config = on("dsda-doom");

    profile(config).config = "alpha.cfg";
    profile(config).complevel = 9;
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};
    files(config, {"/mods/a.lmp"});

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(contains(args, {"-complevel", "9"}));
    EXPECT_FALSE(has(args, "-playdemo")) << "the recording wins over the add-on demo";
}

TEST_F(ArgumentsOf, HelionTakesTheComplevelOutsideARecordingToo) {
    Config config = on("helion");

    profile(config).complevel = 21;

    EXPECT_TRUE(contains(Arguments::of(config), {"+complevel", "mbf21"}));
}

TEST_F(ArgumentsOf, ContinueOnAPortThatDoesNotInsistLeavesTheComplevelOut) {
    Config config = on("prboom-plus");
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    profile(config).config = "alpha.cfg";
    profile(config).complevel = 9;
    profile(config).replay = {.mode = ReplayMode::Continue, .file = "run2", .source = "run1"};
    launch::write(replays / "run1.lmp", "x");

    const Strings args = Arguments::of(config);

    EXPECT_TRUE(has(args, "-recordfromto"));
    EXPECT_FALSE(has(args, "-complevel"));
}

TEST_F(ArgumentsOf, AServerLaunchLeavesTheSaveAndTheReplayOut) {
    for (const char *file : {"zandronum", "skulltag"}) {
        Config config = on(file);

        config.general.profileConfigs = true;
        profile(config).config = "alpha.cfg";
        profile(config).save = {.enabled = true, .file = "save3.zds"};
        savedInProfile("save3.zds");

        ASSERT_TRUE(has(Arguments::of(config), "-loadgame")) << file;

        profile(config).multiplayer.gameType = GameType::Coop;
        profile(config).multiplayer.players = 4;

        EXPECT_FALSE(has(Arguments::of(config), "-loadgame")) << file;
        EXPECT_TRUE(contains(Arguments::of(config), {"-host", "4"})) << file;

        profile(config).save = {};
        profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

        EXPECT_FALSE(has(Arguments::of(config), "-record")) << file;
        EXPECT_EQ(Arguments::replayOf(config, Dialect::of(config)).leftOut, Arguments::ReplayLeftOut::server) << file;

        profile(config).multiplayer.players = 0;
        profile(config).multiplayer.host = "10.0.0.9";

        EXPECT_TRUE(has(Arguments::of(config), "-record")) << file << " records as a client";
    }
}

TEST_F(ArgumentsOf, ChocolateTakesItsGameVersion) {
    Config config = on("chocolate-doom");

    profile(config).complevel = Dialect::GAME_VERSIONS + 5;

    EXPECT_TRUE(contains(Arguments::of(config), {"-gameversion", "1.9"}));

    profile(config).complevel = 9;

    EXPECT_FALSE(has(Arguments::of(config), "-gameversion")) << "a complevel is no game version";

    Config dsda = on("dsda-doom");

    profile(dsda).complevel = Dialect::GAME_VERSIONS + 5;

    EXPECT_FALSE(has(Arguments::of(dsda), "-complevel")) << "a game version is no complevel";
}

TEST_F(ArgumentsOf, AGameVersionGoesOnForDemosPlayedBackToo) {
    Config config = on("chocolate-doom");

    profile(config).config = "alpha.cfg";
    profile(config).complevel = Dialect::GAME_VERSIONS + 2;
    profile(config).replay = {.mode = ReplayMode::Play, .file = "run1"};
    launch::write(launch::profiles() / "alpha" / "replays" / "run1.lmp", "x");

    EXPECT_TRUE(contains(Arguments::of(config), {"-gameversion", "1.666"})) << "Chocolate stops on another version";

    profile(config).replay = {};
    files(config, {"/mods/a.lmp"});

    EXPECT_TRUE(contains(Arguments::of(config), {"-gameversion", "1.666"})) << "a demo among the add-ons";

    files(config, {});
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run2"};

    EXPECT_TRUE(contains(Arguments::of(config), {"-gameversion", "1.666"}));
}

TEST_F(ArgumentsOf, AnOlderChocolatePlaysAndRecordsWithAGameVersionOnlyWhenItReadsIt) {
    Config config = on("chocolate-doom");

    profile(config).config = "alpha.cfg";
    launch::write(launch::profiles() / "alpha" / "replays" / "run1.lmp", "x");

    config.engines.front().version = "3.0.1";
    profile(config).complevel = Dialect::GAME_VERSIONS + 5;
    profile(config).replay = {.mode = ReplayMode::Play, .file = "run1"};

    const Strings played = Arguments::of(config);

    EXPECT_TRUE(has(played, "-playdemo"));
    EXPECT_TRUE(contains(played, {"-gameversion", "1.9"}));

    profile(config).replay = {.mode = ReplayMode::Record, .file = "run2"};

    const Strings recorded = Arguments::of(config);

    EXPECT_TRUE(has(recorded, "-record"));
    EXPECT_TRUE(contains(recorded, {"-gameversion", "1.9"}));

    config.engines.front().version = "3.1.0";
    profile(config).complevel = Dialect::GAME_VERSIONS + 1;

    const Strings unread = Arguments::of(config);

    EXPECT_TRUE(has(unread, "-record"));
    EXPECT_FALSE(has(unread, "-gameversion"));

    profile(config).replay = {.mode = ReplayMode::Play, .file = "run1"};

    const Strings unreadPlayed = Arguments::of(config);

    EXPECT_TRUE(has(unreadPlayed, "-playdemo"));
    EXPECT_FALSE(has(unreadPlayed, "-gameversion"));
}

namespace {

Dialect::Traits released(const std::string &version, const char *file = "dsda-doom") {
    return Dialect::of(Engine{.name = "Port", .file = (fs::path("/games") / file).string(), .version = version});
}

Dialect::Traits named(const char *file) {
    return Dialect::of(fs::path("/games") / file);
}

Profile recording(const ReplayMode mode, const int complevel = -1, const int skill = 0) {
    Profile profile;

    profile.replay = {.mode = mode, .file = "run"};
    profile.complevel = complevel;
    profile.skill = skill;

    return profile;
}

}

TEST(ArgumentsNeedsComplevel, RecordingWithoutOneStopsThePortsThatAskForIt) {
    EXPECT_TRUE(Arguments::needsComplevel(recording(ReplayMode::Record), named("dsda-doom")));
    EXPECT_TRUE(Arguments::needsComplevel(recording(ReplayMode::Record), named("woof")));
}

TEST(ArgumentsNeedsComplevel, ALevelThePortReadsIsEnough) {
    EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Record, 21), named("dsda-doom")));
    EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Record, 9), named("woof")));
}

TEST(ArgumentsNeedsComplevel, AnUnreadLevelCountsAsNone) {
    EXPECT_TRUE(Arguments::needsComplevel(recording(ReplayMode::Record, 5), named("woof")));
    EXPECT_TRUE(Arguments::needsComplevel(recording(ReplayMode::Record, 99), named("dsda-doom")));
}

TEST(ArgumentsNeedsComplevel, AnUnrecordableLevelIsNoBetterThanNone) {
    EXPECT_TRUE(Arguments::needsComplevel(recording(ReplayMode::Record, Dialect::ID24), named("woof")));
    EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Record, Dialect::MBF21), named("woof")));
}

TEST(ArgumentsNeedsComplevel, OnlyARecordingWithANameIsAsked) {
    Profile unnamed = recording(ReplayMode::Record);

    unnamed.replay.file.clear();

    EXPECT_FALSE(Arguments::needsComplevel(unnamed, named("dsda-doom")));
    EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Play), named("dsda-doom")));
    EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Continue), named("dsda-doom")));
    EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Off), named("dsda-doom")));
}

TEST(ArgumentsNeedsComplevel, APortThatRecordsWithoutOneIsNeverAsked) {
    EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Record), named("prboom-plus")));
    EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Record), named("gzdoom")));
    EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Record), Dialect::defined({})));
}

TEST(ArgumentsNeedsComplevel, CherryAndTheWoofReleasesBefore16NeverAsk) {
    EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Record), named("cherry-doom")));
    EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Record), released("15.0.0", "woof")));
    EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Record), released("4.0.0", "nugget-doom")));
    EXPECT_TRUE(Arguments::needsComplevel(recording(ReplayMode::Record), released("16.0.0", "woof")));
    EXPECT_TRUE(Arguments::needsComplevel(recording(ReplayMode::Record), released("6.0.0", "nugget-doom")));
}

TEST(ArgumentsNeedsComplevel, DsdaAsksFrom0_25_0) {
    for (const char *version : {"0.30.0", "0.25.0"}) {
        EXPECT_TRUE(Arguments::needsComplevel(recording(ReplayMode::Record), released(version))) << version;
    }

    for (const char *version : {"0.22.3", "0.21.1"}) {
        EXPECT_FALSE(Arguments::needsComplevel(recording(ReplayMode::Record), released(version))) << version;
    }
}

TEST(ArgumentsNeedsComplevel, ALevelOnTheLineEndsTheAsk) {
    Config config = launch::single(fs::path("/games") / "dsda-doom");

    config.activeProfile().replay = {.mode = ReplayMode::Record, .file = "run"};

    EXPECT_TRUE(Arguments::needsComplevel(config.activeProfile(), Dialect::of(config)));
    EXPECT_FALSE(has(Arguments::of(config), "-complevel"));

    config.activeProfile().complevel = 21;

    EXPECT_FALSE(Arguments::needsComplevel(config.activeProfile(), Dialect::of(config)));
    EXPECT_TRUE(contains(Arguments::of(config), {"-complevel", "21"}));
}

TEST(ArgumentsNeedsSkill, RecordingWithoutOneStopsThePortsThatAskForIt) {
    for (const char *file : {"dsda-doom", "woof", "nugget-doom", "nyan-doom"}) {
        EXPECT_TRUE(Arguments::needsSkill(recording(ReplayMode::Record), named(file))) << file;
    }
}

TEST(ArgumentsNeedsSkill, APickedSkillIsEnough) {
    EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Record, -1, 4), named("dsda-doom")));
    EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Continue, -1, 1), released("0.27.0")));
}

TEST(ArgumentsNeedsSkill, OnlyARecordingWithANameIsAsked) {
    Profile unnamed = recording(ReplayMode::Record);

    unnamed.replay.file.clear();

    EXPECT_FALSE(Arguments::needsSkill(unnamed, named("dsda-doom")));
    EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Play), named("dsda-doom")));
    EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Off), named("dsda-doom")));
}

TEST(ArgumentsNeedsSkill, APortThatRecordsWithoutOneIsNeverAsked) {
    EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Record), named("prboom-plus")));
    EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Record), named("cherry-doom")));
    EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Record), named("gzdoom")));
    EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Record), Dialect::defined({})));
}

TEST(ArgumentsNeedsSkill, TheWoofLineAsksFromWoof16AndNugget6) {
    EXPECT_TRUE(Arguments::needsSkill(recording(ReplayMode::Record), released("16.0.0", "woof")));
    EXPECT_TRUE(Arguments::needsSkill(recording(ReplayMode::Record), released("6.0.0", "nugget-doom")));
    EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Record), released("15.0.0", "woof")));
    EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Record), released("4.0.0", "nugget-doom")));
}

TEST(ArgumentsNeedsSkill, DsdaAsksRecordingFrom0_27_0) {
    for (const char *version : {"0.30.0", "0.28.0", "0.27.0"}) {
        EXPECT_TRUE(Arguments::needsSkill(recording(ReplayMode::Record), released(version))) << version;
    }

    for (const char *version : {"0.26.0", "0.25.0", "0.22.3", "0.21.1"}) {
        EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Record), released(version))) << version;
    }
}

TEST(ArgumentsNeedsSkill, DsdaAsksContinuingOnlyBefore0_28_0) {
    EXPECT_TRUE(Arguments::needsSkill(recording(ReplayMode::Continue), released("0.27.0")));

    for (const char *version : {"0.30.0", "0.28.0", "0.26.0"}) {
        EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Continue), released(version))) << version;
    }

    EXPECT_FALSE(Arguments::needsSkill(recording(ReplayMode::Continue), named("dsda-doom")));
}

TEST(ArgumentsNeedsSkill, ASkillOnTheLineEndsTheAsk) {
    Config config = launch::single(fs::path("/games") / "dsda-doom");

    config.activeProfile().replay = {.mode = ReplayMode::Record, .file = "run"};

    EXPECT_TRUE(Arguments::needsSkill(config.activeProfile(), Dialect::of(config)));
    EXPECT_FALSE(has(Arguments::of(config), "-skill"));

    config.activeProfile().skill = 4;

    EXPECT_FALSE(Arguments::needsSkill(config.activeProfile(), Dialect::of(config)));
    EXPECT_TRUE(contains(Arguments::of(config), {"-skill", "4"}));
}

TEST_F(ArgumentsOf, EachPortSaysWhatItDoesWithADemoAlreadyThere) {
    using Arguments::TakenDemo;

    struct Case {
        const char *file;
        const char *version;
        int complevel;
        TakenDemo taken;
    };

    const std::vector<Case> cases = {
            {"chocolate-doom", "", -1, TakenDemo::writesOver},
            {"crispy-doom", "", -1, TakenDemo::numbers},
            {"crispy-doom", "1.3", -1, TakenDemo::numbers},
            {"crispy-doom", "1.2", -1, TakenDemo::writesOver},
            {"crispy-heretic", "5.10.0", -1, TakenDemo::numbers},
            {"crispy-heretic", "5.9.2", -1, TakenDemo::writesOver},
            {"crispy-hexen", "7.2", -1, TakenDemo::numbers},
            {"crispy-hexen", "7.1", -1, TakenDemo::writesOver},
            {"crispy-strife", "7.2", -1, TakenDemo::numbers},
            {"crispy-strife", "7.1", -1, TakenDemo::writesOver},
            {"woof", "", -1, TakenDemo::numbers},
            {"woof", "7.0.0", -1, TakenDemo::numbers},
            {"woof", "6.3.1", -1, TakenDemo::writesOver},
            {"nugget-doom", "1.3.0", -1, TakenDemo::numbers},
            {"nugget-doom", "1.2.0", -1, TakenDemo::writesOver},
            {"cherry-doom", "", -1, TakenDemo::numbers},
            {"dsda-doom", "", 21, TakenDemo::numbers},
            {"dsda-doom", "0.19.0", 21, TakenDemo::numbers},
            {"dsda-doom", "0.18.0", 21, TakenDemo::writesOver},
            {"nyan-doom", "", 21, TakenDemo::numbers},
            {"eternity", "", -1, TakenDemo::writesOver},
            {"gzdoom", "", -1, TakenDemo::writesOver},
            {"zandronum", "", -1, TakenDemo::writesOver},
            {"helion", "", -1, TakenDemo::writesOver},
            {"prboom", "", 2, TakenDemo::continuesOrStops},
            {"prboom", "", 9, TakenDemo::continuesOrStops},
            {"prboom-plus", "", 2, TakenDemo::writesOver},
            {"prboom-plus", "", 9, TakenDemo::continuesOrWritesOver},
            {"prboom-plus", "", -1, TakenDemo::continuesOrWritesOver},
            {"prboom-plus", "2.5.1.4", 2, TakenDemo::writesOver},
            {"prboom-plus", "2.5.1.3", 2, TakenDemo::stops},
            {"prboom-plus", "2.5.1.3", 9, TakenDemo::continuesOrStops},
            {"prboom-plus", "2.5.0.3", 2, TakenDemo::stops},
            {"prboom-plus", "2.5.0.2", 2, TakenDemo::writesOver},
            {"prboom-plus", "2.5.0.2", 9, TakenDemo::continuesOrStops},
    };

    for (const Case &each : cases) {
        Config config = on(each.file);

        config.engines.front().version = each.version;
        profile(config).complevel = each.complevel;
        profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};

        EXPECT_EQ(Arguments::takenDemo(profile(config), Dialect::of(config)), each.taken)
                << each.file << ' ' << each.version << " at " << each.complevel;
    }
}

TEST_F(ArgumentsOf, AContinuedDemoWritesOverOneAlreadyThere) {
    Config config = on("prboom-plus");

    profile(config).complevel = 9;
    profile(config).replay = {.mode = ReplayMode::Continue, .file = "run2", .source = "run1"};

    EXPECT_EQ(Arguments::takenDemo(profile(config), Dialect::of(config)), Arguments::TakenDemo::writesOver);

    config.engines.front().file = "/games/dsda-doom";

    EXPECT_EQ(Arguments::takenDemo(profile(config), Dialect::of(config)), Arguments::TakenDemo::numbers);
}

TEST_F(ArgumentsOf, AJoiningZandronumClientRecordsAClientDemo) {
    Config config = on("zandronum");
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.host = "10.0.0.9";

    EXPECT_EQ(Arguments::of(config),
              (Strings{"-iwad", iwad(), "-record", (replays / "run1.cld").string(), "-connect", "10.0.0.9"}));

    profile(config).multiplayer = {};

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-record", (replays / "run1.lmp").string()}));
}

TEST_F(ArgumentsOf, AClientDemoPlaysBackThroughPlaydemoAtAnySpeed) {
    Config config = on("zandronum");
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    launch::write(replays / "run1.cld", "x");
    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Play, .playback = Playback::Timed, .file = "run1.cld"};

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-playdemo", (replays / "run1.cld").string()}));

    profile(config).replay.file = "run2.lmp";

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-timedemo", (replays / "run2.lmp").string()}));
}

TEST_F(ArgumentsOf, AnOfflineZandronumRecordingOfAClientDemoNameWritesAnOrdinaryDemo) {
    Config config = on("zandronum");
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    profile(config).config = "alpha.cfg";

    for (const char *name : {"run1.cld", "run1.CLD"}) {
        profile(config).replay = {.mode = ReplayMode::Record, .file = name};

        EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-record", (replays / "run1.lmp").string()}))
                << name;
    }
}

TEST_F(ArgumentsOf, AZandronumClientRecordingPlaysBackAsTheClientDemoAtAnySpeed) {
    Config config = on("zandronum");
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1"};
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.host = "10.0.0.9";

    EXPECT_EQ(Arguments::of(config),
              (Strings{"-iwad", iwad(), "-record", (replays / "run1.cld").string(), "-connect", "10.0.0.9"}));

    launch::write(replays / "run1.cld", "x");
    profile(config).multiplayer = {};

    for (const Playback playback : {Playback::AsRecorded, Playback::Timed}) {
        profile(config).replay.mode = ReplayMode::Play;
        profile(config).replay.playback = playback;

        EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-playdemo", (replays / "run1.cld").string()}));
        EXPECT_EQ(Storage::replayTrouble(config), "");
    }
}

TEST_F(ArgumentsOf, AClientDemoBesideThePickedDemoIsWhatZandronumPlays) {
    Config config = on("zandronum");
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    launch::write(replays / "run1.lmp", "x");
    launch::write(replays / "run1.cld", "x");
    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Play, .playback = Playback::Timed, .file = "run1.lmp"};

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-playdemo", (replays / "run1.cld").string()}));

    config.engines.front().file = "/games/gzdoom";

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-timedemo", (replays / "run1.lmp").string()}))
            << "GZDoom reads no client demo";
}

TEST_F(ArgumentsOf, AClientDemoNameInCapitalsPlaysThroughPlaydemo) {
    Config config = on("zandronum");
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    launch::write(replays / "run1.CLD", "x");
    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Play, .playback = Playback::Timed, .file = "run1.CLD"};

    EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-playdemo", (replays / "run1.CLD").string()}));
}

TEST_F(ArgumentsOf, AJoiningSkulltagClientRecordsAClientDemo) {
    Config config = on("skulltag");
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    profile(config).config = "alpha.cfg";
    profile(config).replay = {.mode = ReplayMode::Record, .file = "run1.lmp"};
    profile(config).multiplayer.gameType = GameType::Coop;
    profile(config).multiplayer.host = "10.0.0.9";

    EXPECT_EQ(Arguments::of(config),
              (Strings{"-iwad", iwad(), "-record", (replays / "run1.cld").string(), "-connect", "10.0.0.9"}));
}

TEST_F(ArgumentsOf, SoloNetGoesAheadOfPlaybackOnEveryPortThatReadsIt) {
    const fs::path replays = launch::profiles() / "alpha" / "replays";

    launch::write(replays / "run1.lmp", "x");

    for (const char *file : {"woof", "crispy-doom", "helion", "eternity"}) {
        Config config = on(file);

        profile(config).config = "alpha.cfg";
        profile(config).replay = {.mode = ReplayMode::Play, .soloNet = true, .file = "run1"};

        EXPECT_EQ(Arguments::of(config),
                  (Strings{"-iwad", iwad(), "-solo-net", "-playdemo", (replays / "run1.lmp").string()}))
                << file;

        profile(config).replay.soloNet = false;

        EXPECT_EQ(Arguments::of(config), (Strings{"-iwad", iwad(), "-playdemo", (replays / "run1.lmp").string()}))
                << file;
    }
}
